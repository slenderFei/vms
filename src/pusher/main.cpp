#include "vms_lite/utils.hpp"

#include <arpa/inet.h>
#include <cerrno>
#include <cctype>
#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <netdb.h>
#include <optional>
#include <sstream>
#include <string>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {

volatile std::sig_atomic_t g_stop = 0;

void handleSignal(int) {
    g_stop = 1;
}

struct Section {
    std::string name;
    std::string lower_name;
    std::unordered_map<std::string, std::string> values;
};

struct IniFile {
    std::vector<Section> sections;

    const Section* findSection(const std::string& name) const {
        const std::string lower = vms_lite::toLower(name);
        for (const auto& section : sections) {
            if (section.lower_name == lower) {
                return &section;
            }
        }
        return nullptr;
    }
};

struct ParsedUrl {
    std::string scheme;
    std::string host;
    std::string port;
    std::string path{"/"};
};

struct DeviceConfig {
    bool enabled{true};
    std::string device_id;
    std::string name;
    std::string source_url;
    std::string stream_path;
    std::string publish_url;
    std::string platform_rtsp_url;
    std::string ip;
    int port{554};
};

struct PusherConfig {
    std::string config_path;
    std::string server_url{"http://127.0.0.1:8080"};
    std::string publish_base{"rtsp://127.0.0.1:8554"};
    std::string platform_rtsp_base{"rtsp://127.0.0.1:8554"};
    std::string ffmpeg_bin{"ffmpeg"};
    std::string rtsp_transport{"tcp"};
    std::string ffmpeg_log_level{"warning"};
    std::string log_dir{"./logs"};
    int heartbeat_interval{15};
    int restart_interval{5};
    int startup_check_ms{1000};
    int http_timeout_ms{5000};
    bool auto_restart{true};
    bool register_on_start{true};
    std::vector<DeviceConfig> devices;
};

struct DeviceRuntime {
    DeviceConfig config;
    pid_t pid{-1};
    bool registered{false};
    std::int64_t last_start{0};
    std::int64_t next_heartbeat{0};
    std::string last_error;
};

struct HttpResponse {
    int status{0};
    std::string body;
    std::string error;
};

std::string stripInlineComment(std::string value) {
    const std::size_t hash = value.find(" #");
    if (hash != std::string::npos) {
        value = value.substr(0, hash);
    }
    const std::size_t semi = value.find(" ;");
    if (semi != std::string::npos) {
        value = value.substr(0, semi);
    }
    return vms_lite::trim(value);
}

bool parseIni(const std::string& path, IniFile& out) {
    std::ifstream in(path);
    if (!in) {
        vms_lite::logError("Pusher config not found: " + path);
        return false;
    }

    Section* current = nullptr;
    std::string line;
    std::size_t line_no = 0;
    while (std::getline(in, line)) {
        ++line_no;
        line = vms_lite::trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';') {
            continue;
        }
        if (line.front() == '[' && line.back() == ']') {
            Section section;
            section.name = vms_lite::trim(std::string_view(line).substr(1, line.size() - 2));
            section.lower_name = vms_lite::toLower(section.name);
            out.sections.push_back(std::move(section));
            current = &out.sections.back();
            continue;
        }

        const std::size_t pos = line.find('=');
        if (pos == std::string::npos || current == nullptr) {
            vms_lite::logWarn("Ignoring invalid pusher config line " + std::to_string(line_no));
            continue;
        }

        const std::string key = vms_lite::toLower(vms_lite::trim(std::string_view(line).substr(0, pos)));
        const std::string value = stripInlineComment(std::string(line.substr(pos + 1)));
        current->values[key] = value;
    }

    return true;
}

std::string sectionValue(const Section* section, const std::string& key, const std::string& fallback) {
    if (section == nullptr) {
        return fallback;
    }
    const auto it = section->values.find(vms_lite::toLower(key));
    return it == section->values.end() ? fallback : it->second;
}

int sectionInt(const Section* section, const std::string& key, int fallback) {
    const std::string value = sectionValue(section, key, "");
    if (value.empty()) {
        return fallback;
    }
    try {
        return std::stoi(value);
    } catch (const std::exception&) {
        return fallback;
    }
}

bool sectionBool(const Section* section, const std::string& key, bool fallback) {
    const std::string value = vms_lite::toLower(sectionValue(section, key, ""));
    if (value.empty()) {
        return fallback;
    }
    if (value == "1" || value == "true" || value == "yes" || value == "on") {
        return true;
    }
    if (value == "0" || value == "false" || value == "no" || value == "off") {
        return false;
    }
    return fallback;
}

ParsedUrl parseUrl(const std::string& value, int default_port) {
    ParsedUrl parsed;
    std::string rest = value;
    const std::size_t scheme_pos = rest.find("://");
    if (scheme_pos != std::string::npos) {
        parsed.scheme = vms_lite::toLower(rest.substr(0, scheme_pos));
        rest = rest.substr(scheme_pos + 3);
    }

    const std::size_t path_pos = rest.find('/');
    std::string authority = path_pos == std::string::npos ? rest : rest.substr(0, path_pos);
    parsed.path = path_pos == std::string::npos ? "/" : rest.substr(path_pos);

    const std::size_t at = authority.rfind('@');
    if (at != std::string::npos) {
        authority = authority.substr(at + 1);
    }

    const std::size_t colon = authority.rfind(':');
    if (colon != std::string::npos) {
        parsed.host = authority.substr(0, colon);
        parsed.port = authority.substr(colon + 1);
    } else {
        parsed.host = authority;
        parsed.port = std::to_string(default_port);
    }
    return parsed;
}

std::string joinUrl(const std::string& base, const std::string& path) {
    std::string normalized = base;
    while (!normalized.empty() && normalized.back() == '/') {
        normalized.pop_back();
    }
    std::string suffix = path;
    while (!suffix.empty() && suffix.front() == '/') {
        suffix.erase(suffix.begin());
    }
    return normalized + "/" + suffix;
}

std::string urlEncode(std::string_view value) {
    static constexpr char kHex[] = "0123456789ABCDEF";
    std::string out;
    out.reserve(value.size());
    for (const unsigned char ch : value) {
        const bool safe = std::isalnum(ch) != 0 || ch == '-' || ch == '_' || ch == '.' || ch == '~';
        if (safe) {
            out.push_back(static_cast<char>(ch));
        } else {
            out.push_back('%');
            out.push_back(kHex[(ch >> 4U) & 0x0FU]);
            out.push_back(kHex[ch & 0x0FU]);
        }
    }
    return out;
}

std::string requestPath(const std::string& server_url, const std::string& path) {
    const ParsedUrl parsed = parseUrl(server_url, 80);
    std::string base = parsed.path.empty() ? "/" : parsed.path;
    if (base == "/") {
        return path;
    }
    while (!base.empty() && base.back() == '/') {
        base.pop_back();
    }
    return base + path;
}

bool sendAll(int fd, const std::string& data, std::string& error) {
    const char* ptr = data.data();
    std::size_t remaining = data.size();
    while (remaining > 0) {
        const ssize_t sent = send(fd, ptr, remaining, 0);
        if (sent < 0) {
            if (errno == EINTR) {
                continue;
            }
            error = std::strerror(errno);
            return false;
        }
        ptr += sent;
        remaining -= static_cast<std::size_t>(sent);
    }
    return true;
}

int connectTcp(const std::string& host, const std::string& port, int timeout_ms, std::string& error) {
    addrinfo hints{};
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_family = AF_UNSPEC;

    addrinfo* result = nullptr;
    const int gai = getaddrinfo(host.c_str(), port.c_str(), &hints, &result);
    if (gai != 0) {
        error = gai_strerror(gai);
        return -1;
    }

    int connected = -1;
    for (addrinfo* addr = result; addr != nullptr; addr = addr->ai_next) {
        const int fd = socket(addr->ai_family, addr->ai_socktype, addr->ai_protocol);
        if (fd < 0) {
            continue;
        }

        const int flags = fcntl(fd, F_GETFL, 0);
        if (flags >= 0) {
            fcntl(fd, F_SETFL, flags | O_NONBLOCK);
        }

        const int rc = connect(fd, addr->ai_addr, addr->ai_addrlen);
        if (rc == 0) {
            if (flags >= 0) {
                fcntl(fd, F_SETFL, flags);
            }
            connected = fd;
            break;
        }
        if (errno != EINPROGRESS) {
            error = std::strerror(errno);
            close(fd);
            continue;
        }

        fd_set write_set;
        FD_ZERO(&write_set);
        FD_SET(fd, &write_set);
        timeval tv{};
        tv.tv_sec = timeout_ms / 1000;
        tv.tv_usec = (timeout_ms % 1000) * 1000;
        const int selected = select(fd + 1, nullptr, &write_set, nullptr, &tv);
        if (selected > 0 && FD_ISSET(fd, &write_set)) {
            int so_error = 0;
            socklen_t len = sizeof(so_error);
            if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &so_error, &len) == 0 && so_error == 0) {
                if (flags >= 0) {
                    fcntl(fd, F_SETFL, flags);
                }
                connected = fd;
                break;
            }
            error = so_error == 0 ? "connect failed" : std::strerror(so_error);
        } else if (selected == 0) {
            error = "connect timeout";
        } else if (errno != EINTR) {
            error = std::strerror(errno);
        }
        close(fd);
    }

    freeaddrinfo(result);
    return connected;
}

HttpResponse httpPostJson(const PusherConfig& config, const std::string& path, const std::string& body) {
    HttpResponse response;
    const ParsedUrl url = parseUrl(config.server_url, 80);
    if (url.scheme != "http") {
        response.error = "only http server_url is supported";
        return response;
    }
    if (url.host.empty()) {
        response.error = "empty server host";
        return response;
    }

    std::string error;
    const int fd = connectTcp(url.host, url.port, config.http_timeout_ms, error);
    if (fd < 0) {
        response.error = error.empty() ? "connect failed" : error;
        return response;
    }

    timeval tv{};
    tv.tv_sec = config.http_timeout_ms / 1000;
    tv.tv_usec = (config.http_timeout_ms % 1000) * 1000;
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));

    const std::string full_path = requestPath(config.server_url, path);
    std::ostringstream req;
    req << "POST " << full_path << " HTTP/1.1\r\n"
        << "Host: " << url.host << ":" << url.port << "\r\n"
        << "User-Agent: vms-pusher/1.0\r\n"
        << "Content-Type: application/json\r\n"
        << "Content-Length: " << body.size() << "\r\n"
        << "Connection: close\r\n\r\n"
        << body;

    if (!sendAll(fd, req.str(), response.error)) {
        close(fd);
        return response;
    }
    shutdown(fd, SHUT_WR);

    std::string raw;
    char buffer[4096];
    while (true) {
        const ssize_t n = recv(fd, buffer, sizeof(buffer), 0);
        if (n > 0) {
            raw.append(buffer, static_cast<std::size_t>(n));
            continue;
        }
        if (n == 0) {
            break;
        }
        if (errno == EINTR) {
            continue;
        }
        response.error = std::strerror(errno);
        close(fd);
        return response;
    }
    close(fd);

    const std::size_t line_end = raw.find("\r\n");
    const std::string status_line = line_end == std::string::npos ? raw : raw.substr(0, line_end);
    std::istringstream status_stream(status_line);
    std::string http_version;
    status_stream >> http_version >> response.status;

    const std::size_t body_pos = raw.find("\r\n\r\n");
    response.body = body_pos == std::string::npos ? "" : raw.substr(body_pos + 4);
    if (response.status <= 0) {
        response.error = "invalid HTTP response";
    }
    return response;
}

std::string deviceJson(const DeviceConfig& device) {
    std::ostringstream body;
    body << "{\"deviceId\":\"" << vms_lite::jsonEscape(device.device_id) << "\","
         << "\"name\":\"" << vms_lite::jsonEscape(device.name) << "\","
         << "\"protocol\":\"rtsp\","
         << "\"ip\":\"" << vms_lite::jsonEscape(device.ip) << "\","
         << "\"port\":" << device.port << ","
         << "\"sourceUrl\":\"" << vms_lite::jsonEscape(device.platform_rtsp_url) << "\","
         << "\"rtspUrl\":\"" << vms_lite::jsonEscape(device.platform_rtsp_url) << "\","
         << "\"pushMode\":true}";
    return body.str();
}

std::string heartbeatJson(bool online, const DeviceRuntime& runtime) {
    std::ostringstream body;
    body << "{\"online\":" << (online ? "true" : "false") << ","
         << "\"pushing\":" << (online ? "true" : "false") << ","
         << "\"publishUrl\":\"" << vms_lite::jsonEscape(runtime.config.publish_url) << "\","
         << "\"sourceUrl\":\"" << vms_lite::jsonEscape(runtime.config.source_url) << "\","
         << "\"lastError\":\"" << vms_lite::jsonEscape(runtime.last_error) << "\"}";
    return body.str();
}

bool registerDevice(const PusherConfig& config, DeviceRuntime& runtime) {
    const HttpResponse response = httpPostJson(config, "/api/devices", deviceJson(runtime.config));
    if (response.status == 200 || response.status == 201) {
        runtime.registered = true;
        vms_lite::logInfo("Registered pushed device: " + runtime.config.device_id);
        return true;
    }
    runtime.registered = false;
    runtime.last_error = "register failed: " + (response.error.empty() ? std::to_string(response.status) : response.error);
    vms_lite::logWarn(runtime.config.device_id + " " + runtime.last_error);
    return false;
}

bool sendHeartbeat(const PusherConfig& config, DeviceRuntime& runtime, bool online) {
    const std::string path = "/api/devices/" + urlEncode(runtime.config.device_id) + "/heartbeat";
    const HttpResponse response = httpPostJson(config, path, heartbeatJson(online, runtime));
    if (response.status == 200) {
        return true;
    }
    if (response.status == 404) {
        runtime.registered = false;
    }
    runtime.last_error = "heartbeat failed: " + (response.error.empty() ? std::to_string(response.status) : response.error);
    vms_lite::logWarn(runtime.config.device_id + " " + runtime.last_error);
    return false;
}

std::string logPathForDevice(const PusherConfig& config, const DeviceConfig& device) {
    return (std::filesystem::path(config.log_dir) /
            ("vms-pusher-" + vms_lite::sanitizeStreamId(device.stream_path) + ".log"))
        .string();
}

bool startFfmpeg(const PusherConfig& config, DeviceRuntime& runtime) {
    std::filesystem::create_directories(config.log_dir);

    const std::string log_path = logPathForDevice(config, runtime.config);
    const pid_t pid = fork();
    if (pid < 0) {
        runtime.last_error = std::string("fork failed: ") + std::strerror(errno);
        vms_lite::logError(runtime.config.device_id + " " + runtime.last_error);
        return false;
    }

    if (pid == 0) {
        setsid();
        const int log_fd = open(log_path.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
        if (log_fd >= 0) {
            dup2(log_fd, STDOUT_FILENO);
            dup2(log_fd, STDERR_FILENO);
            close(log_fd);
        }

        std::vector<std::string> args{
            config.ffmpeg_bin,
            "-hide_banner",
            "-nostdin",
            "-loglevel",
            config.ffmpeg_log_level,
        };
        if (vms_lite::toLower(config.rtsp_transport) != "auto") {
            args.push_back("-rtsp_transport");
            args.push_back(config.rtsp_transport);
        }
        args.insert(args.end(),
                    {"-fflags",
                     "nobuffer",
                     "-flags",
                     "low_delay",
                     "-analyzeduration",
                     "1000000",
                     "-probesize",
                     "1000000",
                     "-i",
                     runtime.config.source_url,
                     "-map",
                     "0:v:0?",
                     "-map",
                     "0:a:0?",
                     "-dn",
                     "-c",
                     "copy",
                     "-rtsp_transport",
                     "tcp",
                     "-f",
                     "rtsp",
                     runtime.config.publish_url});

        std::vector<char*> argv;
        argv.reserve(args.size() + 1);
        for (auto& arg : args) {
            argv.push_back(arg.data());
        }
        argv.push_back(nullptr);
        execvp(config.ffmpeg_bin.c_str(), argv.data());
        std::cerr << "execvp failed: " << std::strerror(errno) << '\n';
        _exit(127);
    }

    runtime.pid = pid;
    runtime.last_start = vms_lite::unixTime();
    runtime.last_error.clear();
    vms_lite::logInfo("Started pusher device=" + runtime.config.device_id + " pid=" + std::to_string(pid) +
                      " input=" + runtime.config.source_url + " output=" + runtime.config.publish_url +
                      " log=" + log_path);

    if (config.startup_check_ms > 0) {
        usleep(static_cast<useconds_t>(config.startup_check_ms) * 1000U);
        int status = 0;
        const pid_t result = waitpid(pid, &status, WNOHANG);
        if (result == pid) {
            runtime.pid = -1;
            runtime.last_error = "ffmpeg exited during startup, status=" + std::to_string(status);
            vms_lite::logWarn(runtime.config.device_id + " " + runtime.last_error);
            return false;
        }
    }

    return true;
}

bool checkFfmpeg(DeviceRuntime& runtime) {
    if (runtime.pid <= 0) {
        return false;
    }

    int status = 0;
    const pid_t result = waitpid(runtime.pid, &status, WNOHANG);
    if (result == 0) {
        return true;
    }
    if (result == runtime.pid) {
        runtime.last_error = "ffmpeg exited, status=" + std::to_string(status);
        vms_lite::logWarn(runtime.config.device_id + " " + runtime.last_error);
        runtime.pid = -1;
        return false;
    }
    if (result < 0 && errno == ECHILD) {
        runtime.last_error = "ffmpeg process disappeared";
        runtime.pid = -1;
        return false;
    }
    if (result < 0) {
        runtime.last_error = std::string("waitpid failed: ") + std::strerror(errno);
        vms_lite::logWarn(runtime.config.device_id + " " + runtime.last_error);
    }
    return false;
}

void stopFfmpeg(DeviceRuntime& runtime) {
    if (runtime.pid <= 0) {
        return;
    }
    const pid_t pid = runtime.pid;
    vms_lite::logInfo("Stopping pusher device=" + runtime.config.device_id + " pid=" + std::to_string(pid));
    kill(pid, SIGTERM);
    for (int i = 0; i < 30; ++i) {
        int status = 0;
        const pid_t result = waitpid(pid, &status, WNOHANG);
        if (result == pid || (result < 0 && errno == ECHILD)) {
            runtime.pid = -1;
            return;
        }
        usleep(100 * 1000);
    }
    kill(pid, SIGKILL);
    waitpid(pid, nullptr, 0);
    runtime.pid = -1;
}

PusherConfig loadConfig(const std::string& path) {
    IniFile ini;
    PusherConfig config;
    config.config_path = path;
    if (!parseIni(path, ini)) {
        return config;
    }

    const Section* pusher = ini.findSection("pusher");
    config.server_url = sectionValue(pusher, "server_url", config.server_url);
    config.publish_base = sectionValue(pusher, "publish_base", config.publish_base);
    config.platform_rtsp_base = sectionValue(pusher, "platform_rtsp_base", config.platform_rtsp_base);
    config.ffmpeg_bin = sectionValue(pusher, "ffmpeg_bin", config.ffmpeg_bin);
    config.rtsp_transport = vms_lite::toLower(sectionValue(pusher, "rtsp_transport", config.rtsp_transport));
    config.ffmpeg_log_level = sectionValue(pusher, "ffmpeg_log_level", config.ffmpeg_log_level);
    config.log_dir = sectionValue(pusher, "log_dir", config.log_dir);
    config.heartbeat_interval = sectionInt(pusher, "heartbeat_interval", config.heartbeat_interval);
    config.restart_interval = sectionInt(pusher, "restart_interval", config.restart_interval);
    config.startup_check_ms = sectionInt(pusher, "startup_check_ms", config.startup_check_ms);
    config.http_timeout_ms = sectionInt(pusher, "http_timeout_ms", config.http_timeout_ms);
    config.auto_restart = sectionBool(pusher, "auto_restart", config.auto_restart);
    config.register_on_start = sectionBool(pusher, "register_on_start", config.register_on_start);

    for (const auto& section : ini.sections) {
        if (section.lower_name.rfind("device.", 0) != 0) {
            continue;
        }

        DeviceConfig device;
        device.device_id = vms_lite::trim(section.name.substr(std::string("device.").size()));
        device.enabled = sectionBool(&section, "enabled", true);
        device.name = sectionValue(&section, "name", device.device_id);
        device.source_url = sectionValue(&section, "source_url", "");
        device.stream_path = sectionValue(&section, "stream_path", vms_lite::sanitizeStreamId(device.device_id));
        device.publish_url = joinUrl(config.publish_base, device.stream_path);
        device.platform_rtsp_url = joinUrl(config.platform_rtsp_base, device.stream_path);

        const ParsedUrl source = parseUrl(device.source_url, 554);
        device.ip = sectionValue(&section, "ip", source.host);
        device.port = sectionInt(&section, "port", 554);
        if (!source.port.empty()) {
            try {
                device.port = sectionInt(&section, "port", std::stoi(source.port));
            } catch (const std::exception&) {
                device.port = sectionInt(&section, "port", 554);
            }
        }

        if (device.device_id.empty() || device.source_url.empty()) {
            vms_lite::logWarn("Ignoring pusher device with empty id or source_url in section [" + section.name + "]");
            continue;
        }
        config.devices.push_back(std::move(device));
    }

    return config;
}

void printUsage(const char* argv0) {
    std::cout << "Usage: " << argv0 << " [-c etc/pusher.ini] [--check-config]\n";
}

}  // namespace

int main(int argc, char** argv) {
    std::string config_path = "etc/pusher.ini";
    bool check_config = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if ((arg == "-c" || arg == "--config") && i + 1 < argc) {
            config_path = argv[++i];
        } else if (arg == "--check-config") {
            check_config = true;
        } else if (arg == "-h" || arg == "--help") {
            printUsage(argv[0]);
            return 0;
        } else {
            std::cerr << "Unknown argument: " << arg << '\n';
            printUsage(argv[0]);
            return 2;
        }
    }

    PusherConfig config = loadConfig(config_path);
    if (config.devices.empty()) {
        vms_lite::logError("No enabled pusher devices configured");
        return 1;
    }

    if (check_config) {
        std::cout << "server_url=" << config.server_url << '\n'
                  << "publish_base=" << config.publish_base << '\n'
                  << "platform_rtsp_base=" << config.platform_rtsp_base << '\n'
                  << "devices=" << config.devices.size() << '\n';
        for (const auto& device : config.devices) {
            std::cout << "  " << device.device_id << " enabled=" << (device.enabled ? "true" : "false")
                      << " source=" << device.source_url << " publish=" << device.publish_url
                      << " platform=" << device.platform_rtsp_url << '\n';
        }
        return 0;
    }

    std::signal(SIGINT, handleSignal);
    std::signal(SIGTERM, handleSignal);

    std::vector<DeviceRuntime> runtimes;
    runtimes.reserve(config.devices.size());
    for (const auto& device : config.devices) {
        DeviceRuntime runtime;
        runtime.config = device;
        runtimes.push_back(std::move(runtime));
    }

    for (auto& runtime : runtimes) {
        if (!runtime.config.enabled) {
            vms_lite::logInfo("Device disabled: " + runtime.config.device_id);
            continue;
        }
        startFfmpeg(config, runtime);
        if (config.register_on_start) {
            registerDevice(config, runtime);
        }
        sendHeartbeat(config, runtime, runtime.pid > 0);
        runtime.next_heartbeat = vms_lite::unixTime() + config.heartbeat_interval;
    }

    while (g_stop == 0) {
        const std::int64_t now = vms_lite::unixTime();
        for (auto& runtime : runtimes) {
            if (!runtime.config.enabled) {
                continue;
            }

            bool running = checkFfmpeg(runtime);
            if (!running && config.auto_restart && now - runtime.last_start >= config.restart_interval) {
                startFfmpeg(config, runtime);
                running = runtime.pid > 0;
            }

            if (runtime.next_heartbeat <= now) {
                if (!runtime.registered && config.register_on_start) {
                    registerDevice(config, runtime);
                }
                sendHeartbeat(config, runtime, running);
                runtime.next_heartbeat = now + config.heartbeat_interval;
            }
        }
        sleep(1);
    }

    for (auto& runtime : runtimes) {
        stopFfmpeg(runtime);
        sendHeartbeat(config, runtime, false);
    }

    vms_lite::logInfo("vms-pusher stopped");
    return 0;
}
