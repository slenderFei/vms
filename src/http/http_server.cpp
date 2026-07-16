#include "vms_lite/http_server.hpp"

#include "vms_lite/utils.hpp"
#include "vms_lite/web_asset.hpp"

#include <algorithm>
#include <arpa/inet.h>
#include <array>
#include <cerrno>
#include <cctype>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <netdb.h>
#include <netinet/in.h>
#include <signal.h>
#include <sstream>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unordered_map>
#include <unistd.h>
#include <vector>

namespace vms_lite {

namespace {

void closeFd(int& fd) {
    if (fd >= 0) {
        close(fd);
        fd = -1;
    }
}

void setCloseOnExec(int fd) {
    const int flags = fcntl(fd, F_GETFD, 0);
    if (flags >= 0) {
        fcntl(fd, F_SETFD, flags | FD_CLOEXEC);
    }
}

bool sendAll(int fd, const char* data, std::size_t size) {
    std::size_t sent = 0;
    while (sent < size) {
#ifdef MSG_NOSIGNAL
        constexpr int kSendFlags = MSG_NOSIGNAL;
#else
        constexpr int kSendFlags = 0;
#endif
        const ssize_t n = send(fd, data + sent, size - sent, kSendFlags);
        if (n > 0) {
            sent += static_cast<std::size_t>(n);
            continue;
        }
        if (n < 0 && (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)) {
            continue;
        }
        return false;
    }
    return true;
}

bool isLikelyJsonObject(std::string_view body) {
    const std::string trimmed = trim(body);
    return trimmed.size() >= 2 && trimmed.front() == '{' && trimmed.back() == '}';
}

std::filesystem::path mapPositionsPath(const ConfigManager& config) {
    return config.getString("server.map_positions_path", "./data/map_positions.json");
}

std::filesystem::path cascadeConfigPath(const ConfigManager& config) {
    return config.getString("server.cascade_config_path", "./data/cascade.json");
}

std::string jsonStringField(std::string_view body, std::string_view key);
int jsonIntField(std::string_view body, std::string_view key, int default_value);

std::string jsonBoolStringField(std::string_view body, std::string_view key, const std::string& default_value) {
    const std::string raw = jsonStringField(body, key);
    if (!raw.empty()) {
        const std::string lower = toLower(raw);
        return (lower == "1" || lower == "true" || lower == "yes" || lower == "on") ? "1" : "0";
    }

    const std::string needle = "\"" + std::string(key) + "\"";
    const std::size_t key_pos = body.find(needle);
    if (key_pos == std::string_view::npos) {
        return default_value;
    }
    std::size_t pos = body.find(':', key_pos + needle.size());
    if (pos == std::string_view::npos) {
        return default_value;
    }
    ++pos;
    while (pos < body.size() && std::isspace(static_cast<unsigned char>(body[pos])) != 0) {
        ++pos;
    }
    if (body.substr(pos, 4) == "true" || body.substr(pos, 1) == "1") {
        return "1";
    }
    if (body.substr(pos, 5) == "false" || body.substr(pos, 1) == "0") {
        return "0";
    }
    return default_value;
}

std::vector<std::string> jsonStringArrayField(std::string_view body, std::string_view key) {
    std::vector<std::string> values;
    const std::string needle = "\"" + std::string(key) + "\"";
    const std::size_t key_pos = body.find(needle);
    if (key_pos == std::string_view::npos) {
        return values;
    }

    std::size_t pos = body.find(':', key_pos + needle.size());
    if (pos == std::string_view::npos) {
        return values;
    }
    ++pos;
    while (pos < body.size() && std::isspace(static_cast<unsigned char>(body[pos])) != 0) {
        ++pos;
    }
    if (pos >= body.size() || body[pos] != '[') {
        const std::string csv = jsonStringField(body, key);
        for (const auto& item : split(csv, ',')) {
            const std::string value = trim(item);
            if (!value.empty()) {
                values.push_back(value);
            }
        }
        return values;
    }
    ++pos;

    while (pos < body.size()) {
        while (pos < body.size() && (std::isspace(static_cast<unsigned char>(body[pos])) != 0 || body[pos] == ',')) {
            ++pos;
        }
        if (pos >= body.size() || body[pos] == ']') {
            break;
        }
        if (body[pos] != '"') {
            break;
        }
        ++pos;
        std::string value;
        while (pos < body.size()) {
            const char ch = body[pos++];
            if (ch == '"') {
                break;
            }
            if (ch == '\\' && pos < body.size()) {
                value.push_back(body[pos++]);
            } else {
                value.push_back(ch);
            }
        }
        value = trim(value);
        if (!value.empty()) {
            values.push_back(value);
        }
    }
    return values;
}

std::string jsonStringArray(const std::vector<std::string>& values) {
    std::ostringstream json;
    json << '[';
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i != 0) {
            json << ',';
        }
        json << '"' << jsonEscape(values[i]) << '"';
    }
    json << ']';
    return json.str();
}

std::string xmlEscape(std::string_view value) {
    std::string out;
    out.reserve(value.size() + 8);
    for (char ch : value) {
        switch (ch) {
            case '&':
                out += "&amp;";
                break;
            case '<':
                out += "&lt;";
                break;
            case '>':
                out += "&gt;";
                break;
            case '"':
                out += "&quot;";
                break;
            case '\'':
                out += "&apos;";
                break;
            default:
                out.push_back(ch);
                break;
        }
    }
    return out;
}

struct CascadeConfig {
    std::string enabled{"0"};
    std::string running{"0"};
    std::string name;
    std::string platform_id;
    std::string domain{"3402000000"};
    std::string host;
    std::uint16_t port{5060};
    std::string username;
    std::string password;
    std::vector<std::string> shared_devices;
    std::int64_t last_register_time{0};
    std::int64_t last_catalog_time{0};
    std::int64_t last_test_time{0};
    std::string last_result;
};

CascadeConfig parseCascadeConfig(std::string_view body, const CascadeConfig& fallback = {}) {
    CascadeConfig config = fallback;
    auto hasField = [body](std::string_view key) {
        const std::string needle = "\"" + std::string(key) + "\"";
        return body.find(needle) != std::string_view::npos;
    };
    config.enabled = jsonBoolStringField(body, "enabled", config.enabled);
    config.running = jsonBoolStringField(body, "running", config.running);
    if (hasField("name")) {
        config.name = jsonStringField(body, "name");
    }
    if (config.name.empty()) {
        config.name = jsonStringField(body, "platformName");
    }
    if (hasField("platformId")) {
        config.platform_id = jsonStringField(body, "platformId");
    }
    if (hasField("domain")) {
        config.domain = jsonStringField(body, "domain");
    }
    if (hasField("host")) {
        config.host = jsonStringField(body, "host");
    }
    const int port = jsonIntField(body, "port", config.port);
    if (port > 0 && port <= 65535) {
        config.port = static_cast<std::uint16_t>(port);
    }
    if (hasField("username")) {
        config.username = jsonStringField(body, "username");
    }
    if (hasField("password")) {
        config.password = jsonStringField(body, "password");
    }
    const auto shared = jsonStringArrayField(body, "sharedDevices");
    if (!shared.empty() || body.find("\"sharedDevices\"") != std::string_view::npos) {
        config.shared_devices = shared;
    }
    config.last_register_time = jsonIntField(body, "lastRegisterTime", static_cast<int>(config.last_register_time));
    config.last_catalog_time = jsonIntField(body, "lastCatalogTime", static_cast<int>(config.last_catalog_time));
    config.last_test_time = jsonIntField(body, "lastTestTime", static_cast<int>(config.last_test_time));
    const std::string last_result = jsonStringField(body, "lastResult");
    if (!last_result.empty()) {
        config.last_result = last_result;
    }
    return config;
}

std::string cascadeConfigJson(const CascadeConfig& config, int shared_count, int online_shared_count) {
    const std::string status = config.running == "1" ? "registered" : config.enabled == "1" ? "configured" : "disabled";
    std::ostringstream json;
    json << "{\"enabled\":\"" << jsonEscape(config.enabled) << "\","
         << "\"running\":" << (config.running == "1" ? 1 : 0) << ','
         << "\"status\":\"" << status << "\","
         << "\"name\":\"" << jsonEscape(config.name) << "\","
         << "\"platformId\":\"" << jsonEscape(config.platform_id) << "\","
         << "\"domain\":\"" << jsonEscape(config.domain) << "\","
         << "\"host\":\"" << jsonEscape(config.host) << "\","
         << "\"port\":" << config.port << ','
         << "\"username\":\"" << jsonEscape(config.username) << "\","
         << "\"password\":\"" << jsonEscape(config.password) << "\","
         << "\"sharedDevices\":" << jsonStringArray(config.shared_devices) << ','
         << "\"sharedCount\":" << shared_count << ','
         << "\"onlineSharedCount\":" << online_shared_count << ','
         << "\"lastRegisterTime\":" << config.last_register_time << ','
         << "\"lastCatalogTime\":" << config.last_catalog_time << ','
         << "\"lastTestTime\":" << config.last_test_time << ','
         << "\"lastResult\":\"" << jsonEscape(config.last_result) << "\"}";
    return json.str();
}

CascadeConfig loadCascadeConfig(const ConfigManager& config) {
    const auto file_path = cascadeConfigPath(config);
    std::ifstream file(file_path, std::ios::binary);
    if (!file) {
        return {};
    }

    std::ostringstream payload;
    payload << file.rdbuf();
    const std::string json = payload.str();
    if (!isLikelyJsonObject(json)) {
        return {};
    }
    return parseCascadeConfig(json);
}

bool saveCascadeConfig(const ConfigManager& app_config, const CascadeConfig& cascade) {
    const auto file_path = cascadeConfigPath(app_config);
    std::error_code ec;
    if (file_path.has_parent_path()) {
        std::filesystem::create_directories(file_path.parent_path(), ec);
    }
    if (ec) {
        return false;
    }

    std::ofstream file(file_path, std::ios::binary | std::ios::trunc);
    if (!file) {
        return false;
    }
    file << cascadeConfigJson(cascade,
                              static_cast<int>(cascade.shared_devices.size()),
                              0);
    return true;
}

std::string localSipIp(const ConfigManager& config) {
    const std::string bind_ip = config.getString("sip.server_ip", "0.0.0.0");
    if (!bind_ip.empty() && bind_ip != "0.0.0.0") {
        return bind_ip;
    }
    return config.getString("sip.public_ip", "127.0.0.1");
}

bool sendUdpPacket(const std::string& host, std::uint16_t port, const std::string& payload, std::string& error) {
    if (host.empty() || port == 0) {
        error = "host or port is empty";
        return false;
    }

    addrinfo hints{};
    hints.ai_socktype = SOCK_DGRAM;
    hints.ai_family = AF_UNSPEC;

    addrinfo* result = nullptr;
    const std::string port_text = std::to_string(port);
    const int rc = getaddrinfo(host.c_str(), port_text.c_str(), &hints, &result);
    if (rc != 0) {
        error = gai_strerror(rc);
        return false;
    }

    bool ok = false;
    for (addrinfo* ai = result; ai != nullptr; ai = ai->ai_next) {
        const int fd = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        if (fd < 0) {
            error = std::strerror(errno);
            continue;
        }
        const ssize_t sent = sendto(fd, payload.data(), payload.size(), 0, ai->ai_addr, ai->ai_addrlen);
        if (sent >= 0 && static_cast<std::size_t>(sent) == payload.size()) {
            ok = true;
            close(fd);
            break;
        }
        error = std::strerror(errno);
        close(fd);
    }

    freeaddrinfo(result);
    return ok;
}

std::string makeSipRegister(const CascadeConfig& cascade, const ConfigManager& config, bool unregister) {
    const std::string local_id = config.getString("sip.server_id", "34020000002000000001");
    const std::string ip = localSipIp(config);
    const int sip_port = config.getInt("sip.server_port", 5060);
    const std::string branch = "z9hG4bK" + makeRandomToken(8);
    const std::string tag = makeRandomToken(4);
    const std::string call_id = makeRandomToken(8) + "@" + local_id;
    const int expires = unregister ? 0 : config.getInt("sip.expires", 3600);

    std::ostringstream msg;
    msg << "REGISTER sip:" << cascade.platform_id << "@" << cascade.host << ":" << cascade.port << " SIP/2.0\r\n"
        << "Via: SIP/2.0/UDP " << ip << ":" << sip_port << ";branch=" << branch << "\r\n"
        << "From: <sip:" << local_id << "@" << cascade.domain << ">;tag=" << tag << "\r\n"
        << "To: <sip:" << cascade.platform_id << "@" << cascade.domain << ">\r\n"
        << "Call-ID: " << call_id << "\r\n"
        << "CSeq: 1 REGISTER\r\n"
        << "Contact: <sip:" << local_id << "@" << ip << ":" << sip_port << ">\r\n"
        << "Max-Forwards: 70\r\n"
        << "User-Agent: VMS-lite\r\n"
        << "Expires: " << expires << "\r\n"
        << "Content-Length: 0\r\n\r\n";
    return msg.str();
}

std::string makeSipOptions(const CascadeConfig& cascade, const ConfigManager& config) {
    const std::string local_id = config.getString("sip.server_id", "34020000002000000001");
    const std::string ip = localSipIp(config);
    const int sip_port = config.getInt("sip.server_port", 5060);
    const std::string branch = "z9hG4bK" + makeRandomToken(8);
    const std::string tag = makeRandomToken(4);

    std::ostringstream msg;
    msg << "OPTIONS sip:" << cascade.platform_id << "@" << cascade.host << ":" << cascade.port << " SIP/2.0\r\n"
        << "Via: SIP/2.0/UDP " << ip << ":" << sip_port << ";branch=" << branch << "\r\n"
        << "From: <sip:" << local_id << "@" << cascade.domain << ">;tag=" << tag << "\r\n"
        << "To: <sip:" << cascade.platform_id << "@" << cascade.domain << ">\r\n"
        << "Call-ID: " << makeRandomToken(8) << "@" << local_id << "\r\n"
        << "CSeq: 1 OPTIONS\r\n"
        << "Max-Forwards: 70\r\n"
        << "User-Agent: VMS-lite\r\n"
        << "Content-Length: 0\r\n\r\n";
    return msg.str();
}

std::vector<Device> sharedCascadeDevices(const CascadeConfig& cascade, const DeviceManager& device_manager) {
    const auto devices = device_manager.listDevices();
    if (cascade.shared_devices.empty()) {
        return {};
    }

    std::vector<Device> shared;
    for (const auto& id : cascade.shared_devices) {
        for (const auto& device : devices) {
            if (device.device_id == id) {
                shared.push_back(device);
                break;
            }
        }
    }
    return shared;
}

std::string cascadeCatalogXml(const CascadeConfig& cascade,
                              const ConfigManager& config,
                              const std::vector<Device>& devices) {
    const std::string local_id = config.getString("sip.server_id", "34020000002000000001");
    const std::string domain = cascade.domain.empty() ? config.getString("sip.server_domain", "3402000000") : cascade.domain;
    const std::string civil_code = domain.size() >= 6 ? domain.substr(0, 6) : domain;
    const std::string sn = std::to_string(unixTime() % 1000000);

    std::ostringstream xml;
    xml << "<?xml version=\"1.0\" encoding=\"GB2312\"?>\r\n"
        << "<Response>\r\n"
        << "<CmdType>Catalog</CmdType>\r\n"
        << "<SN>" << sn << "</SN>\r\n"
        << "<DeviceID>" << xmlEscape(local_id) << "</DeviceID>\r\n"
        << "<SumNum>" << devices.size() << "</SumNum>\r\n"
        << "<DeviceList Num=\"" << devices.size() << "\">\r\n";

    for (const auto& device : devices) {
        xml << "<Item>\r\n"
            << "<DeviceID>" << xmlEscape(device.device_id) << "</DeviceID>\r\n"
            << "<Name>" << xmlEscape(device.name.empty() ? device.device_id : device.name) << "</Name>\r\n"
            << "<Manufacturer>VMS-lite</Manufacturer>\r\n"
            << "<Model>" << xmlEscape(toLower(device.protocol.empty() ? "gb28181" : device.protocol)) << "</Model>\r\n"
            << "<Owner>VMS-lite</Owner>\r\n"
            << "<CivilCode>" << xmlEscape(civil_code) << "</CivilCode>\r\n"
            << "<Address>" << xmlEscape(device.ip) << "</Address>\r\n"
            << "<Parental>0</Parental>\r\n"
            << "<ParentID>" << xmlEscape(local_id) << "</ParentID>\r\n"
            << "<SafetyWay>0</SafetyWay>\r\n"
            << "<RegisterWay>1</RegisterWay>\r\n"
            << "<Secrecy>0</Secrecy>\r\n"
            << "<Status>" << (device.online ? "ON" : "OFF") << "</Status>\r\n"
            << "</Item>\r\n";
    }

    xml << "</DeviceList>\r\n"
        << "</Response>\r\n";
    return xml.str();
}

std::string makeSipCatalogMessage(const CascadeConfig& cascade,
                                  const ConfigManager& config,
                                  const std::vector<Device>& devices) {
    const std::string local_id = config.getString("sip.server_id", "34020000002000000001");
    const std::string ip = localSipIp(config);
    const int sip_port = config.getInt("sip.server_port", 5060);
    const std::string branch = "z9hG4bK" + makeRandomToken(8);
    const std::string tag = makeRandomToken(4);
    const std::string body = cascadeCatalogXml(cascade, config, devices);

    std::ostringstream msg;
    msg << "MESSAGE sip:" << cascade.platform_id << "@" << cascade.host << ":" << cascade.port << " SIP/2.0\r\n"
        << "Via: SIP/2.0/UDP " << ip << ":" << sip_port << ";branch=" << branch << "\r\n"
        << "From: <sip:" << local_id << "@" << cascade.domain << ">;tag=" << tag << "\r\n"
        << "To: <sip:" << cascade.platform_id << "@" << cascade.domain << ">\r\n"
        << "Call-ID: " << makeRandomToken(8) << "@" << local_id << "\r\n"
        << "CSeq: 1 MESSAGE\r\n"
        << "Content-Type: Application/MANSCDP+xml\r\n"
        << "Max-Forwards: 70\r\n"
        << "User-Agent: VMS-lite\r\n"
        << "Content-Length: " << body.size() << "\r\n\r\n"
        << body;
    return msg.str();
}

bool cascadeTargetReady(const CascadeConfig& cascade, std::string& error) {
    if (cascade.platform_id.empty()) {
        error = "platformId is required";
        return false;
    }
    if (cascade.host.empty()) {
        error = "host is required";
        return false;
    }
    if (cascade.port == 0) {
        error = "port is invalid";
        return false;
    }
    return true;
}

std::string statusText(int code) {
    switch (code) {
        case 200:
            return "OK";
        case 201:
            return "Created";
        case 400:
            return "Bad Request";
        case 404:
            return "Not Found";
        case 409:
            return "Conflict";
        case 500:
            return "Internal Server Error";
        case 502:
            return "Bad Gateway";
        case 503:
            return "Service Unavailable";
        default:
            return "Error";
    }
}

std::string errorJson(std::string_view message) {
    return "{\"error\":\"" + jsonEscape(message) + "\"}";
}

std::string jsonStringField(std::string_view body, std::string_view key) {
    const std::string needle = "\"" + std::string(key) + "\"";
    const std::size_t key_pos = body.find(needle);
    if (key_pos == std::string_view::npos) {
        return {};
    }

    std::size_t pos = body.find(':', key_pos + needle.size());
    if (pos == std::string_view::npos) {
        return {};
    }
    ++pos;
    while (pos < body.size() && std::isspace(static_cast<unsigned char>(body[pos])) != 0) {
        ++pos;
    }
    if (pos >= body.size() || body[pos] != '"') {
        return {};
    }
    ++pos;

    std::string value;
    while (pos < body.size()) {
        const char ch = body[pos++];
        if (ch == '"') {
            break;
        }
        if (ch == '\\' && pos < body.size()) {
            const char escaped = body[pos++];
            switch (escaped) {
                case '"':
                case '\\':
                case '/':
                    value.push_back(escaped);
                    break;
                case 'n':
                    value.push_back('\n');
                    break;
                case 'r':
                    value.push_back('\r');
                    break;
                case 't':
                    value.push_back('\t');
                    break;
                default:
                    value.push_back(escaped);
                    break;
            }
        } else {
            value.push_back(ch);
        }
    }

    return trim(value);
}

int jsonIntField(std::string_view body, std::string_view key, int default_value) {
    const std::string needle = "\"" + std::string(key) + "\"";
    const std::size_t key_pos = body.find(needle);
    if (key_pos == std::string_view::npos) {
        return default_value;
    }

    std::size_t pos = body.find(':', key_pos + needle.size());
    if (pos == std::string_view::npos) {
        return default_value;
    }
    ++pos;
    while (pos < body.size() && std::isspace(static_cast<unsigned char>(body[pos])) != 0) {
        ++pos;
    }

    std::size_t end = pos;
    while (end < body.size() && (std::isdigit(static_cast<unsigned char>(body[end])) != 0 || body[end] == '-')) {
        ++end;
    }

    if (end == pos) {
        return default_value;
    }

    try {
        return std::stoi(std::string(body.substr(pos, end - pos)));
    } catch (const std::exception&) {
        return default_value;
    }
}

std::string hostFromRtspUrl(std::string_view url) {
    std::size_t start = url.find("://");
    start = start == std::string_view::npos ? 0 : start + 3;

    const std::size_t path = url.find('/', start);
    const std::size_t authority_end = path == std::string_view::npos ? url.size() : path;
    std::string_view authority = url.substr(start, authority_end - start);

    const std::size_t at = authority.rfind('@');
    if (at != std::string_view::npos) {
        authority.remove_prefix(at + 1);
    }

    const std::size_t colon = authority.find(':');
    if (colon != std::string_view::npos) {
        authority = authority.substr(0, colon);
    }

    return trim(authority);
}

bool hasAnyPrefix(const std::string& value, const std::vector<std::string_view>& prefixes) {
    const std::string lower = toLower(value);
    for (const auto prefix : prefixes) {
        if (lower.rfind(prefix, 0) == 0) {
            return true;
        }
    }
    return false;
}

bool isUrlProtocol(const std::string& protocol) {
    return protocol == "rtsp" || protocol == "rtmp" || protocol == "flv" || protocol == "webrtc";
}

bool isSupportedProtocol(const std::string& protocol) {
    return protocol == "gb28181" || isUrlProtocol(protocol);
}

bool isValidSourceUrlForProtocol(const std::string& protocol, const std::string& source_url) {
    if (protocol == "rtsp") {
        return hasAnyPrefix(source_url, {"rtsp://", "rtsps://"});
    }
    if (protocol == "rtmp") {
        return hasAnyPrefix(source_url, {"rtmp://", "rtmps://", "rtmpt://", "rtmpts://"});
    }
    if (protocol == "flv") {
        return hasAnyPrefix(source_url, {"http://", "https://"});
    }
    if (protocol == "webrtc") {
        return hasAnyPrefix(source_url, {"http://", "https://", "whep://", "wheps://"});
    }
    return false;
}

std::string sourceUrlLabel(const std::string& protocol) {
    if (protocol == "rtsp") {
        return "rtspUrl";
    }
    if (protocol == "rtmp") {
        return "rtmpUrl";
    }
    if (protocol == "flv") {
        return "flvUrl";
    }
    if (protocol == "webrtc") {
        return "webrtcUrl";
    }
    return "sourceUrl";
}

bool isSafeHlsPath(std::string_view relative_path) {
    if (relative_path.empty() || relative_path.front() == '/' ||
        relative_path.find("..") != std::string_view::npos ||
        relative_path.find('\\') != std::string_view::npos) {
        return false;
    }

    for (char ch : relative_path) {
        const unsigned char c = static_cast<unsigned char>(ch);
        if (std::isalnum(c) != 0 || ch == '/' || ch == '_' || ch == '-' || ch == '.') {
            continue;
        }
        return false;
    }
    return true;
}

std::string hlsContentType(const std::string& path) {
    if (path.size() >= 5 && path.substr(path.size() - 5) == ".m3u8") {
        return "application/vnd.apple.mpegurl";
    }
    if (path.size() >= 3 && path.substr(path.size() - 3) == ".ts") {
        return "video/mp2t";
    }
    return "application/octet-stream";
}

}  // namespace

HttpServer::HttpServer(std::shared_ptr<ConfigManager> config,
                       std::shared_ptr<DeviceManager> device_manager,
                       std::shared_ptr<StreamManager> stream_manager,
                       std::shared_ptr<SipServer> sip_server)
    : config_(std::move(config)),
      device_manager_(std::move(device_manager)),
      stream_manager_(std::move(stream_manager)),
      sip_server_(std::move(sip_server)),
      start_time_(unixTime()) {}

HttpServer::~HttpServer() {
    stop();
}

bool HttpServer::start() {
    if (running_) {
        return true;
    }

    socket_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd_ < 0) {
        logError(std::string("Failed to create HTTP socket: ") + std::strerror(errno));
        return false;
    }
    setCloseOnExec(socket_fd_);

    int reuse = 1;
    setsockopt(socket_fd_, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(static_cast<std::uint16_t>(config_->getInt("server.http_port", 8080)));

    if (bind(socket_fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        logError(std::string("Failed to bind HTTP socket: ") + std::strerror(errno));
        closeFd(socket_fd_);
        return false;
    }

    if (listen(socket_fd_, 16) != 0) {
        logError(std::string("Failed to listen HTTP socket: ") + std::strerror(errno));
        closeFd(socket_fd_);
        return false;
    }

    running_ = true;
    worker_ = std::thread(&HttpServer::loop, this);
    logInfo("HTTP server listening on 0.0.0.0:" + std::to_string(ntohs(addr.sin_port)));
    return true;
}

void HttpServer::stop() {
    if (!running_ && socket_fd_ < 0) {
        return;
    }

    running_ = false;
    closeFd(socket_fd_);
    if (worker_.joinable()) {
        worker_.join();
    }
}

void HttpServer::loop() {
    while (running_) {
        sockaddr_in client{};
        socklen_t client_len = sizeof(client);
        const int client_fd = accept(socket_fd_, reinterpret_cast<sockaddr*>(&client), &client_len);
        if (client_fd < 0) {
            if (errno == EINTR || !running_) {
                continue;
            }
            logWarn(std::string("HTTP accept failed: ") + std::strerror(errno));
            continue;
        }

        setCloseOnExec(client_fd);
        std::thread(&HttpServer::handleClient, this, client_fd).detach();
    }
}

void HttpServer::handleClient(int client_fd) {
    std::array<char, 8192> buffer{};
    const ssize_t n = recv(client_fd, buffer.data(), buffer.size() - 1, 0);
    if (n <= 0) {
        close(client_fd);
        return;
    }

    std::string request(buffer.data(), static_cast<std::size_t>(n));
    std::size_t header_end = request.find("\r\n\r\n");
    std::size_t delimiter_len = 4;
    if (header_end == std::string::npos) {
        header_end = request.find("\n\n");
        delimiter_len = 2;
    }

    const std::string header_text = header_end == std::string::npos ? request : request.substr(0, header_end);
    std::string body = header_end == std::string::npos ? std::string{} : request.substr(header_end + delimiter_len);

    std::istringstream in(header_text);
    std::string method;
    std::string path;
    std::string version;
    in >> method >> path >> version;

    if (method.empty() || path.empty()) {
        sendResponse(client_fd, 400, statusText(400), "application/json", errorJson("invalid request"));
        close(client_fd);
        return;
    }

    std::unordered_map<std::string, std::string> headers;
    std::string line;
    std::getline(in, line);
    while (std::getline(in, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) {
            line.pop_back();
        }
        const std::size_t pos = line.find(':');
        if (pos == std::string::npos) {
            continue;
        }
        headers[toLower(trim(std::string_view(line).substr(0, pos)))] =
            trim(std::string_view(line).substr(pos + 1));
    }

    std::size_t content_length = 0;
    if (const auto it = headers.find("content-length"); it != headers.end()) {
        try {
            content_length = static_cast<std::size_t>(std::stoul(it->second));
        } catch (const std::exception&) {
            content_length = 0;
        }
    }

    while (body.size() < content_length) {
        const ssize_t extra = recv(client_fd, buffer.data(), buffer.size(), 0);
        if (extra <= 0) {
            break;
        }
        body.append(buffer.data(), static_cast<std::size_t>(extra));
    }
    if (body.size() > content_length) {
        body.resize(content_length);
    }

    route(client_fd, method, path, body);
    close(client_fd);
}

void HttpServer::route(int client_fd,
                       const std::string& method,
                       const std::string& raw_path,
                       const std::string& body) {
    const std::size_t query = raw_path.find('?');
    const std::string path = query == std::string::npos ? raw_path : raw_path.substr(0, query);

    if (method == "OPTIONS") {
        sendResponse(client_fd, 200, "OK", "application/json", "{\"code\":0}");
        return;
    }

    if (method == "GET" && (path == "/" || path == "/index.html")) {
        sendResponse(client_fd, 200, "OK", "text/html; charset=utf-8", std::string(embeddedIndexHtml()));
        return;
    }

    if (method == "GET" && path.rfind("/flv/", 0) == 0) {
        std::string stream_id = urlDecode(path.substr(5));
        if (stream_id.size() > 4 && stream_id.substr(stream_id.size() - 4) == ".flv") {
            stream_id.resize(stream_id.size() - 4);
        }
        if (stream_id.empty() || stream_id.find('/') != std::string::npos ||
            sanitizeStreamId(stream_id) != stream_id) {
            sendResponse(client_fd, 400, statusText(400), "application/json", errorJson("invalid stream id"));
            return;
        }
        streamFlv(client_fd, stream_id);
        return;
    }

    if (method == "GET" && path.rfind("/hls/", 0) == 0) {
        const std::string relative_path = urlDecode(path.substr(5));
        if (!isSafeHlsPath(relative_path)) {
            sendResponse(client_fd, 400, statusText(400), "application/json", errorJson("invalid hls path"));
            return;
        }

        const std::filesystem::path base = config_->getString("stream.local_hls_dir", "./data/hls");
        const std::filesystem::path file_path = base / relative_path;
        std::ifstream file(file_path, std::ios::binary);
        if (!file) {
            sendResponse(client_fd, 404, statusText(404), "application/json", errorJson("hls segment not found"));
            return;
        }

        std::ostringstream payload;
        payload << file.rdbuf();
        sendResponse(client_fd, 200, "OK", hlsContentType(file_path.string()), payload.str());
        return;
    }

    if (method == "GET" && path == "/api/status") {
        sendResponse(client_fd, 200, "OK", "application/json", statusJson());
        return;
    }

    if (method == "GET" && path == "/api/map/positions") {
        const auto file_path = mapPositionsPath(*config_);
        std::ifstream file(file_path, std::ios::binary);
        if (!file) {
            sendResponse(client_fd, 200, "OK", "application/json", "{}");
            return;
        }

        std::ostringstream payload;
        payload << file.rdbuf();
        const std::string json = payload.str();
        sendResponse(client_fd, 200, "OK", "application/json", isLikelyJsonObject(json) ? json : "{}");
        return;
    }

    if (method == "POST" && path == "/api/map/positions") {
        constexpr std::size_t kMaxMapPayload = 128 * 1024;
        if (body.size() > kMaxMapPayload || !isLikelyJsonObject(body)) {
            sendResponse(client_fd, 400, statusText(400), "application/json", errorJson("invalid map positions"));
            return;
        }

        const auto file_path = mapPositionsPath(*config_);
        std::error_code ec;
        if (file_path.has_parent_path()) {
            std::filesystem::create_directories(file_path.parent_path(), ec);
        }
        if (ec) {
            sendResponse(client_fd, 500, statusText(500), "application/json", errorJson("failed to create map data dir"));
            return;
        }

        std::ofstream file(file_path, std::ios::binary | std::ios::trunc);
        if (!file) {
            sendResponse(client_fd, 500, statusText(500), "application/json", errorJson("failed to save map positions"));
            return;
        }
        file << trim(body);
        sendResponse(client_fd, 200, "OK", "application/json", "{\"code\":0}");
        return;
    }

    if (method == "GET" && path == "/api/cascade") {
        const auto cascade = loadCascadeConfig(*config_);
        const auto shared = sharedCascadeDevices(cascade, *device_manager_);
        const int online_shared = static_cast<int>(std::count_if(shared.begin(), shared.end(), [](const auto& device) {
            return device.online;
        }));
        sendResponse(client_fd,
                     200,
                     "OK",
                     "application/json",
                     cascadeConfigJson(cascade, static_cast<int>(shared.size()), online_shared));
        return;
    }

    if (method == "POST" && path == "/api/cascade") {
        if (!isLikelyJsonObject(body)) {
            sendResponse(client_fd, 400, statusText(400), "application/json", errorJson("invalid cascade config"));
            return;
        }
        auto cascade = parseCascadeConfig(body, loadCascadeConfig(*config_));
        if (cascade.enabled != "1") {
            cascade.running = "0";
        }
        cascade.last_result = "配置已保存";
        if (!saveCascadeConfig(*config_, cascade)) {
            sendResponse(client_fd, 500, statusText(500), "application/json", errorJson("failed to save cascade config"));
            return;
        }
        const auto shared = sharedCascadeDevices(cascade, *device_manager_);
        const int online_shared = static_cast<int>(std::count_if(shared.begin(), shared.end(), [](const auto& device) {
            return device.online;
        }));
        sendResponse(client_fd,
                     200,
                     "OK",
                     "application/json",
                     cascadeConfigJson(cascade, static_cast<int>(shared.size()), online_shared));
        return;
    }

    if (method == "POST" && path == "/api/cascade/share") {
        if (!isLikelyJsonObject(body)) {
            sendResponse(client_fd, 400, statusText(400), "application/json", errorJson("invalid shared devices"));
            return;
        }
        auto cascade = loadCascadeConfig(*config_);
        cascade.shared_devices = jsonStringArrayField(body, "sharedDevices");
        cascade.last_result = "共享目录已更新";
        if (!saveCascadeConfig(*config_, cascade)) {
            sendResponse(client_fd, 500, statusText(500), "application/json", errorJson("failed to save shared devices"));
            return;
        }
        const auto shared = sharedCascadeDevices(cascade, *device_manager_);
        const int online_shared = static_cast<int>(std::count_if(shared.begin(), shared.end(), [](const auto& device) {
            return device.online;
        }));
        sendResponse(client_fd,
                     200,
                     "OK",
                     "application/json",
                     cascadeConfigJson(cascade, static_cast<int>(shared.size()), online_shared));
        return;
    }

    if (method == "GET" && path == "/api/cascade/catalog.xml") {
        const auto cascade = loadCascadeConfig(*config_);
        const auto shared = sharedCascadeDevices(cascade, *device_manager_);
        sendResponse(client_fd, 200, "OK", "application/xml; charset=GB2312", cascadeCatalogXml(cascade, *config_, shared));
        return;
    }

    if (method == "GET" && path == "/api/cascade/catalog") {
        const auto cascade = loadCascadeConfig(*config_);
        const auto shared = sharedCascadeDevices(cascade, *device_manager_);
        std::ostringstream json;
        json << "{\"devices\":[";
        for (std::size_t i = 0; i < shared.size(); ++i) {
            if (i != 0) {
                json << ',';
            }
            json << deviceJson(shared[i]);
        }
        json << "],\"xmlUrl\":\"/api/cascade/catalog.xml\"}";
        sendResponse(client_fd, 200, "OK", "application/json", json.str());
        return;
    }

    if (method == "POST" && (path == "/api/cascade/test" || path == "/api/cascade/start" ||
                             path == "/api/cascade/stop" || path == "/api/cascade/catalog")) {
        auto cascade = loadCascadeConfig(*config_);
        std::string error;
        if (!cascadeTargetReady(cascade, error)) {
            sendResponse(client_fd, 400, statusText(400), "application/json", errorJson(error));
            return;
        }

        std::string payload;
        std::string action_text;
        const auto shared = sharedCascadeDevices(cascade, *device_manager_);
        if (path == "/api/cascade/test") {
            payload = makeSipOptions(cascade, *config_);
            action_text = "连通测试报文已发送";
        } else if (path == "/api/cascade/start") {
            cascade.enabled = "1";
            payload = makeSipRegister(cascade, *config_, false);
            action_text = "REGISTER 已发送";
        } else if (path == "/api/cascade/stop") {
            payload = makeSipRegister(cascade, *config_, true);
            action_text = "注销 REGISTER 已发送";
        } else {
            if (shared.empty()) {
                sendResponse(client_fd, 409, statusText(409), "application/json", errorJson("no shared devices"));
                return;
            }
            payload = makeSipCatalogMessage(cascade, *config_, shared);
            action_text = "目录 MESSAGE 已发送";
        }

        if (!sendUdpPacket(cascade.host, cascade.port, payload, error)) {
            cascade.last_result = error;
            saveCascadeConfig(*config_, cascade);
            sendResponse(client_fd, 502, statusText(502), "application/json", errorJson(error));
            return;
        }

        const auto now = unixTime();
        if (path == "/api/cascade/start") {
            cascade.running = "1";
            cascade.last_register_time = now;
        } else if (path == "/api/cascade/stop") {
            cascade.running = "0";
            cascade.enabled = "0";
            cascade.last_register_time = now;
        } else if (path == "/api/cascade/test") {
            cascade.last_test_time = now;
        } else {
            cascade.last_catalog_time = now;
        }
        cascade.last_result = action_text;
        if (!saveCascadeConfig(*config_, cascade)) {
            sendResponse(client_fd, 500, statusText(500), "application/json", errorJson("failed to update cascade state"));
            return;
        }

        const int online_shared = static_cast<int>(std::count_if(shared.begin(), shared.end(), [](const auto& device) {
            return device.online;
        }));
        sendResponse(client_fd,
                     200,
                     "OK",
                     "application/json",
                     cascadeConfigJson(cascade, static_cast<int>(shared.size()), online_shared));
        return;
    }

    if (method == "GET" && path == "/api/devices") {
        sendResponse(client_fd, 200, "OK", "application/json", devicesJson());
        return;
    }

    if (method == "POST" && path == "/api/devices") {
        const std::string device_id = jsonStringField(body, "deviceId");
        const std::string name = jsonStringField(body, "name");
        const std::string protocol_value = jsonStringField(body, "protocol");
        const std::string protocol = toLower(protocol_value.empty() ? "gb28181" : protocol_value);
        std::string ip = jsonStringField(body, "ip");
        std::string source_url = jsonStringField(body, "sourceUrl");
        if (source_url.empty()) {
            source_url = jsonStringField(body, "rtspUrl");
        }
        int port = jsonIntField(body, "port", protocol == "rtsp" ? 554 : protocol == "rtmp" ? 1935 : 5060);

        if (device_id.empty()) {
            sendResponse(client_fd, 400, statusText(400), "application/json", errorJson("deviceId is required"));
            return;
        }
        if (!isSupportedProtocol(protocol)) {
            sendResponse(client_fd, 400, statusText(400), "application/json", errorJson("protocol is invalid"));
            return;
        }
        if (isUrlProtocol(protocol)) {
            if (source_url.empty() || !isValidSourceUrlForProtocol(protocol, source_url)) {
                sendResponse(client_fd,
                             400,
                             statusText(400),
                             "application/json",
                             errorJson(sourceUrlLabel(protocol) + " is required"));
                return;
            }
            if (ip.empty()) {
                ip = hostFromRtspUrl(source_url);
            }
            if (port <= 0 || port > 65535) {
                port = protocol == "rtsp" ? 554 : protocol == "rtmp" ? 1935 : 80;
            }
        }
        if (ip.empty()) {
            sendResponse(client_fd, 400, statusText(400), "application/json", errorJson("ip is required"));
            return;
        }
        if (port <= 0 || port > 65535) {
            sendResponse(client_fd, 400, statusText(400), "application/json", errorJson("port is invalid"));
            return;
        }

        Device device;
        device.device_id = device_id;
        device.name = name;
        device.protocol = protocol;
        device.ip = ip;
        device.port = static_cast<std::uint16_t>(port);
        device.rtsp_url = source_url;
        device.online = true;

        if (!device_manager_->addDevice(device)) {
            sendResponse(client_fd, 503, statusText(503), "application/json", errorJson("device capacity reached"));
            return;
        }

        const auto saved_device = device_manager_->findDevice(device_id);
        sendResponse(client_fd,
                     201,
                     statusText(201),
                     "application/json",
                     saved_device ? deviceJson(*saved_device) : "{\"code\":0}");
        return;
    }

    if (method == "GET" && path == "/api/streams") {
        sendResponse(client_fd, 200, "OK", "application/json", streamsJson());
        return;
    }

    const auto parts = split(std::string_view(path).substr(path.size() > 0 && path[0] == '/' ? 1 : 0), '/');
    if (parts.size() == 3 && method == "GET" && parts[0] == "api" && parts[1] == "devices") {
        const auto device = device_manager_->findDevice(urlDecode(parts[2]));
        if (!device) {
            sendResponse(client_fd, 404, statusText(404), "application/json", errorJson("device not found"));
            return;
        }
        sendResponse(client_fd, 200, "OK", "application/json", deviceJson(*device));
        return;
    }

    if (parts.size() == 3 && method == "DELETE" && parts[0] == "api" && parts[1] == "devices") {
        const std::string device_id = urlDecode(parts[2]);
        const auto device = device_manager_->findDevice(device_id);
        if (!device) {
            sendResponse(client_fd, 404, statusText(404), "application/json", errorJson("device not found"));
            return;
        }

        const auto stream = stream_manager_->findByDevice(device_id);
        if (stream) {
            if (toLower(device->protocol) == "gb28181") {
                sip_server_->sendBye(*device, *stream);
            }
            stream_manager_->stopStream(stream->stream_id);
        }

        if (!device_manager_->deleteDevice(device_id)) {
            sendResponse(client_fd, 500, statusText(500), "application/json", errorJson("failed to delete device"));
            return;
        }

        sendResponse(client_fd, 200, "OK", "application/json", "{\"code\":0}");
        return;
    }

    if (parts.size() == 4 && method == "POST" && parts[0] == "api" && parts[1] == "devices") {
        const std::string device_id = urlDecode(parts[2]);
        const std::string action = parts[3];
        const auto device = device_manager_->findDevice(device_id);
        if (!device) {
            sendResponse(client_fd, 404, statusText(404), "application/json", errorJson("device not found"));
            return;
        }

        if (action == "heartbeat") {
            const bool online = jsonBoolStringField(body, "online", "1") == "1";
            const bool updated = online ? device_manager_->updateKeepalive(device_id)
                                        : device_manager_->unregisterDevice(device_id);
            if (!updated) {
                sendResponse(client_fd, 404, statusText(404), "application/json", errorJson("device not found"));
                return;
            }

            sendResponse(client_fd,
                         200,
                         "OK",
                         "application/json",
                         std::string("{\"code\":0,\"online\":") + (online ? "true" : "false") + "}");
            return;
        }

        if (action == "play") {
            const std::string protocol = toLower(device->protocol.empty() ? "gb28181" : device->protocol);
            if (protocol == "gb28181" && !device->online) {
                sendResponse(client_fd, 409, statusText(409), "application/json", errorJson("device is offline"));
                return;
            }

            const auto stream = isUrlProtocol(protocol)
                                    ? stream_manager_->startUrlStream(device_id, device->rtsp_url, protocol)
                                    : stream_manager_->startStream(device_id, device_id);
            if (!stream) {
                const std::string message = isUrlProtocol(protocol)
                                                ? "failed to start " + protocol +
                                                      " stream; check source URL, ffmpeg and MediaMTX publish endpoint"
                                                : "no stream slot or RTP port";
                sendResponse(client_fd, 503, statusText(503), "application/json", errorJson(message));
                return;
            }

            if (protocol == "gb28181" && !sip_server_->sendInvite(*device, *stream)) {
                stream_manager_->stopStream(stream->stream_id);
                sendResponse(client_fd, 502, statusText(502), "application/json", errorJson("failed to send SIP INVITE"));
                return;
            }

            std::ostringstream body;
            body << "{\"code\":0,\"streamId\":\"" << jsonEscape(stream->stream_id) << "\","
                 << "\"rtpPort\":" << stream->rtp_port << ","
                 << "\"rtspUrl\":\"" << jsonEscape(stream->rtsp_url) << "\","
                 << "\"hlsUrl\":\"" << jsonEscape(stream->hls_url) << "\","
                 << "\"rtmpUrl\":\"" << jsonEscape(stream->rtmp_url) << "\","
                 << "\"webrtcUrl\":\"" << jsonEscape(stream->webrtc_url) << "\","
                 << "\"flvUrl\":\"" << jsonEscape(stream->flv_url) << "\"}";
            sendResponse(client_fd, 200, "OK", "application/json", body.str());
            return;
        }

        if (action == "stop") {
            const auto stream = stream_manager_->findByDevice(device_id);
            if (stream) {
                if (toLower(device->protocol) == "gb28181") {
                    sip_server_->sendBye(*device, *stream);
                }
                stream_manager_->stopStream(stream->stream_id);
            }
            sendResponse(client_fd, 200, "OK", "application/json", "{\"code\":0}");
            return;
        }
    }

    sendResponse(client_fd, 404, statusText(404), "application/json", errorJson("not found"));
}

void HttpServer::streamFlv(int client_fd, const std::string& stream_id) {
    std::string rtsp_url;
    for (const auto& stream : stream_manager_->listStreams()) {
        if (stream.stream_id == stream_id) {
            rtsp_url = stream.rtsp_url;
            break;
        }
    }

    if (rtsp_url.empty()) {
        sendResponse(client_fd, 404, statusText(404), "application/json", errorJson("stream not found"));
        return;
    }

    int pipe_fd[2]{-1, -1};
    if (pipe(pipe_fd) != 0) {
        sendResponse(client_fd, 500, statusText(500), "application/json", errorJson("failed to create flv pipe"));
        return;
    }

    const pid_t pid = fork();
    if (pid < 0) {
        close(pipe_fd[0]);
        close(pipe_fd[1]);
        sendResponse(client_fd, 500, statusText(500), "application/json", errorJson("failed to start flv pusher"));
        return;
    }

    if (pid == 0) {
        close(pipe_fd[0]);
        dup2(pipe_fd[1], STDOUT_FILENO);
        close(pipe_fd[1]);
        int devnull = open("/dev/null", O_RDONLY);
        if (devnull >= 0) {
            dup2(devnull, STDIN_FILENO);
            close(devnull);
        }
        devnull = open("/dev/null", O_WRONLY);
        if (devnull >= 0) {
            dup2(devnull, STDERR_FILENO);
            close(devnull);
        }

        const std::string ffmpeg_bin = config_->getString("stream.ffmpeg_bin", "ffmpeg");
        execlp(ffmpeg_bin.c_str(),
               ffmpeg_bin.c_str(),
               "-hide_banner",
               "-loglevel",
               "error",
               "-rtsp_transport",
               "tcp",
               "-fflags",
               "nobuffer",
               "-flags",
               "low_delay",
               "-analyzeduration",
               "1000000",
               "-probesize",
               "1000000",
               "-i",
               rtsp_url.c_str(),
               "-c",
               "copy",
               "-f",
               "flv",
               "-flvflags",
               "no_duration_filesize",
               "pipe:1",
               static_cast<char*>(nullptr));
        _exit(127);
    }

    close(pipe_fd[1]);
    const std::string header =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: video/x-flv\r\n"
        "Cache-Control: no-cache\r\n"
        "Pragma: no-cache\r\n"
        "X-Accel-Buffering: no\r\n"
        "Connection: close\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "\r\n";
    if (!sendAll(client_fd, header.data(), header.size())) {
        close(pipe_fd[0]);
        kill(pid, SIGTERM);
        waitpid(pid, nullptr, 0);
        return;
    }

    std::array<char, 16 * 1024> buffer{};
    while (true) {
        const ssize_t n = read(pipe_fd[0], buffer.data(), buffer.size());
        if (n <= 0) {
            break;
        }
        if (!sendAll(client_fd, buffer.data(), static_cast<std::size_t>(n))) {
            break;
        }
    }

    close(pipe_fd[0]);
    kill(pid, SIGTERM);
    for (int i = 0; i < 10; ++i) {
        const pid_t result = waitpid(pid, nullptr, WNOHANG);
        if (result == pid || result < 0) {
            return;
        }
        usleep(50000);
    }
    kill(pid, SIGKILL);
    waitpid(pid, nullptr, 0);
}

void HttpServer::sendResponse(int client_fd,
                              int status_code,
                              const std::string& reason,
                              const std::string& content_type,
                              const std::string& body) {
    std::ostringstream response;
    response << "HTTP/1.1 " << status_code << ' ' << reason << "\r\n"
             << "Content-Type: " << content_type << "\r\n"
             << "Content-Length: " << body.size() << "\r\n"
             << "Connection: close\r\n"
             << "Access-Control-Allow-Origin: *\r\n"
             << "Access-Control-Allow-Methods: GET,POST,DELETE,OPTIONS\r\n"
             << "Access-Control-Allow-Headers: Content-Type\r\n"
             << "\r\n"
             << body;

    const std::string payload = response.str();
    sendAll(client_fd, payload.data(), payload.size());
}

std::string HttpServer::devicesJson() const {
    const auto devices = device_manager_->listDevices();
    std::ostringstream json;
    json << "{\"devices\":[";
    for (std::size_t i = 0; i < devices.size(); ++i) {
        if (i != 0) {
            json << ',';
        }
        json << deviceJson(devices[i]);
    }
    json << "]}";
    return json.str();
}

std::string HttpServer::streamsJson() const {
    const auto streams = stream_manager_->listStreams();
    std::ostringstream json;
    json << "{\"streams\":[";
    for (std::size_t i = 0; i < streams.size(); ++i) {
        if (i != 0) {
            json << ',';
        }
        json << streamJson(streams[i]);
    }
    json << "]}";
    return json.str();
}

std::string HttpServer::statusJson() const {
    std::ostringstream json;
    json << "{\"version\":\"1.0.0\","
         << "\"uptime\":" << (unixTime() - start_time_) << ','
         << "\"devices\":" << device_manager_->totalCount() << ','
         << "\"online\":" << device_manager_->onlineCount() << ','
         << "\"streams\":" << stream_manager_->listStreams().size() << ','
         << "\"memoryKb\":0,"
         << "\"cpu\":0}";
    return json.str();
}

std::string HttpServer::deviceJson(const Device& device) const {
    std::ostringstream json;
    json << "{\"deviceId\":\"" << jsonEscape(device.device_id) << "\","
         << "\"name\":\"" << jsonEscape(device.name) << "\","
         << "\"protocol\":\"" << jsonEscape(device.protocol.empty() ? "gb28181" : device.protocol) << "\","
         << "\"ip\":\"" << jsonEscape(device.ip) << "\","
         << "\"port\":" << device.port << ','
         << "\"rtspUrl\":\"" << jsonEscape(device.rtsp_url) << "\","
         << "\"sourceUrl\":\"" << jsonEscape(device.rtsp_url) << "\","
         << "\"status\":" << (device.online ? 1 : 0) << ','
         << "\"registerTime\":" << device.register_time << ','
         << "\"lastKeepalive\":" << device.last_keepalive << '}';
    return json.str();
}

std::string HttpServer::streamJson(const StreamInfo& stream) const {
    std::ostringstream json;
    json << "{\"streamId\":\"" << jsonEscape(stream.stream_id) << "\","
         << "\"deviceId\":\"" << jsonEscape(stream.device_id) << "\","
         << "\"channelId\":\"" << jsonEscape(stream.channel_id) << "\","
         << "\"rtpPort\":" << stream.rtp_port << ','
         << "\"active\":" << (stream.active ? 1 : 0) << ','
         << "\"packets\":" << stream.packets << ','
         << "\"bytes\":" << stream.bytes << ','
         << "\"startTime\":" << stream.start_time << ','
         << "\"rtspUrl\":\"" << jsonEscape(stream.rtsp_url) << "\","
         << "\"hlsUrl\":\"" << jsonEscape(stream.hls_url) << "\","
         << "\"rtmpUrl\":\"" << jsonEscape(stream.rtmp_url) << "\","
         << "\"webrtcUrl\":\"" << jsonEscape(stream.webrtc_url) << "\","
         << "\"flvUrl\":\"" << jsonEscape(stream.flv_url) << "\"}";
    return json.str();
}

}  // namespace vms_lite
