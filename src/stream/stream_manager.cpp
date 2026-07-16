#include "vms_lite/stream_manager.hpp"

#include "vms_lite/utils.hpp"

#include <arpa/inet.h>
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <sstream>
#include <sys/socket.h>
#include <sys/wait.h>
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

std::string makeSdpPath(const std::string& stream_id) {
    return "/tmp/vms-lite-" + sanitizeStreamId(stream_id) + ".sdp";
}

struct TcpEndpoint {
    std::string host;
    std::string port;
};

struct HttpEndpoint {
    std::string host;
    std::string port;
    std::string path;
};

struct UrlParts {
    std::string scheme;
    std::string host;
    std::string port;
    std::string path;
};

std::optional<UrlParts> parseUrlParts(std::string_view url, std::string_view default_port) {
    const std::size_t scheme_end = url.find("://");
    if (scheme_end == std::string_view::npos) {
        return std::nullopt;
    }

    UrlParts parts;
    parts.scheme = toLower(std::string(url.substr(0, scheme_end)));
    const std::size_t authority_start = scheme_end + 3;
    const std::size_t path_start = url.find('/', authority_start);
    std::string authority =
        std::string(url.substr(authority_start, path_start == std::string_view::npos ? std::string_view::npos
                                                                                    : path_start - authority_start));
    const std::size_t at = authority.rfind('@');
    if (at != std::string::npos) {
        authority = authority.substr(at + 1);
    }
    if (authority.empty()) {
        return std::nullopt;
    }

    if (authority.front() == '[') {
        const std::size_t close = authority.find(']');
        if (close == std::string::npos) {
            return std::nullopt;
        }
        parts.host = authority.substr(1, close - 1);
        if (close + 1 < authority.size() && authority[close + 1] == ':') {
            parts.port = authority.substr(close + 2);
        }
    } else {
        const std::size_t colon = authority.rfind(':');
        if (colon != std::string::npos && authority.find(':') == colon) {
            parts.host = authority.substr(0, colon);
            parts.port = authority.substr(colon + 1);
        } else {
            parts.host = authority;
        }
    }

    if (parts.port.empty()) {
        parts.port = std::string(default_port);
    }
    parts.host = toLower(trim(parts.host));
    parts.path = path_start == std::string_view::npos ? "/" : std::string(url.substr(path_start));
    const std::size_t query = parts.path.find_first_of("?#");
    if (query != std::string::npos) {
        parts.path = parts.path.substr(0, query);
    }
    if (parts.host.empty() || parts.port.empty()) {
        return std::nullopt;
    }
    return parts;
}

bool isLocalHostName(const std::string& host) {
    const std::string lower = toLower(host);
    return lower == "127.0.0.1" || lower == "localhost" || lower == "0.0.0.0" || lower == "::1";
}

bool sameRtspEndpoint(const UrlParts& source, const UrlParts& base) {
    if (source.port != base.port) {
        return false;
    }
    if (source.host == base.host) {
        return true;
    }
    return isLocalHostName(source.host) && isLocalHostName(base.host);
}

std::optional<std::string> mediamtxPathFromSourceUrl(const ConfigManager& config, const std::string& source_url) {
    const auto source = parseUrlParts(source_url, "554");
    if (!source || (source->scheme != "rtsp" && source->scheme != "rtsps")) {
        return std::nullopt;
    }

    std::vector<std::string> bases{
        config.getString("stream.mediamtx_rtsp_url", "rtsp://127.0.0.1:8554"),
    };
    const std::string publish_base = config.getString("stream.mediamtx_publish_url", "");
    if (!publish_base.empty()) {
        bases.push_back(publish_base);
    }

    for (const auto& base_url : bases) {
        const auto base = parseUrlParts(base_url, "554");
        if (!base || !sameRtspEndpoint(*source, *base)) {
            continue;
        }

        std::string path = source->path;
        while (!path.empty() && path.front() == '/') {
            path.erase(path.begin());
        }
        while (!path.empty() && path.back() == '/') {
            path.pop_back();
        }
        if (!path.empty()) {
            return path;
        }
    }

    return std::nullopt;
}

std::optional<TcpEndpoint> parseTcpEndpoint(std::string_view url) {
    std::string scheme;
    std::size_t start = 0;
    const std::size_t scheme_end = url.find("://");
    if (scheme_end != std::string_view::npos) {
        scheme = toLower(std::string(url.substr(0, scheme_end)));
        start = scheme_end + 3;
    }

    const std::size_t path = url.find('/', start);
    const std::size_t authority_end = path == std::string_view::npos ? url.size() : path;
    std::string authority = trim(url.substr(start, authority_end - start));
    const std::size_t at = authority.rfind('@');
    if (at != std::string::npos) {
        authority = authority.substr(at + 1);
    }
    if (authority.empty()) {
        return std::nullopt;
    }

    TcpEndpoint endpoint;
    if (authority.front() == '[') {
        const std::size_t close = authority.find(']');
        if (close == std::string::npos) {
            return std::nullopt;
        }
        endpoint.host = authority.substr(1, close - 1);
        if (close + 1 < authority.size() && authority[close + 1] == ':') {
            endpoint.port = authority.substr(close + 2);
        }
    } else {
        const std::size_t colon = authority.rfind(':');
        if (colon != std::string::npos && authority.find(':') == colon) {
            endpoint.host = authority.substr(0, colon);
            endpoint.port = authority.substr(colon + 1);
        } else {
            endpoint.host = authority;
        }
    }

    if (endpoint.port.empty()) {
        endpoint.port = scheme == "http" ? "80" : scheme == "https" ? "443" : "554";
    }
    if (endpoint.host.empty() || endpoint.port.empty()) {
        return std::nullopt;
    }

    return endpoint;
}

std::optional<HttpEndpoint> parseHttpEndpoint(std::string_view url, std::string& error) {
    const std::size_t scheme_end = url.find("://");
    if (scheme_end == std::string_view::npos) {
        error = "missing URL scheme";
        return std::nullopt;
    }

    const std::string scheme = toLower(std::string(url.substr(0, scheme_end)));
    if (scheme != "http") {
        error = "only http HLS URLs are supported for readiness checks";
        return std::nullopt;
    }

    const std::size_t authority_start = scheme_end + 3;
    const std::size_t path_start = url.find('/', authority_start);
    std::string authority =
        std::string(url.substr(authority_start, path_start == std::string_view::npos ? std::string_view::npos
                                                                                    : path_start - authority_start));
    const std::size_t at = authority.rfind('@');
    if (at != std::string::npos) {
        authority = authority.substr(at + 1);
    }
    if (authority.empty()) {
        error = "empty URL host";
        return std::nullopt;
    }

    HttpEndpoint endpoint;
    if (authority.front() == '[') {
        const std::size_t close = authority.find(']');
        if (close == std::string::npos) {
            error = "invalid IPv6 URL host";
            return std::nullopt;
        }
        endpoint.host = authority.substr(1, close - 1);
        if (close + 1 < authority.size() && authority[close + 1] == ':') {
            endpoint.port = authority.substr(close + 2);
        }
    } else {
        const std::size_t colon = authority.rfind(':');
        if (colon != std::string::npos && authority.find(':') == colon) {
            endpoint.host = authority.substr(0, colon);
            endpoint.port = authority.substr(colon + 1);
        } else {
            endpoint.host = authority;
        }
    }

    if (endpoint.port.empty()) {
        endpoint.port = "80";
    }
    endpoint.path = path_start == std::string_view::npos ? "/" : std::string(url.substr(path_start));
    if (endpoint.host.empty() || endpoint.port.empty()) {
        error = "invalid URL endpoint";
        return std::nullopt;
    }
    return endpoint;
}

bool tcpEndpointReachable(std::string_view url, int timeout_ms, std::string& error) {
    const auto endpoint = parseTcpEndpoint(url);
    if (!endpoint) {
        error = "invalid endpoint";
        return false;
    }

    addrinfo hints{};
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_family = AF_UNSPEC;

    addrinfo* result = nullptr;
    const int gai = getaddrinfo(endpoint->host.c_str(), endpoint->port.c_str(), &hints, &result);
    if (gai != 0) {
        error = gai_strerror(gai);
        return false;
    }

    bool reachable = false;
    for (addrinfo* ai = result; ai != nullptr && !reachable; ai = ai->ai_next) {
        const int fd = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        if (fd < 0) {
            error = std::strerror(errno);
            continue;
        }

        const int flags = fcntl(fd, F_GETFL, 0);
        if (flags >= 0) {
            fcntl(fd, F_SETFL, flags | O_NONBLOCK);
        }

        if (connect(fd, ai->ai_addr, ai->ai_addrlen) == 0) {
            reachable = true;
        } else if (errno == EINPROGRESS) {
            pollfd pfd{};
            pfd.fd = fd;
            pfd.events = POLLOUT;
            const int poll_result = poll(&pfd, 1, std::max(100, timeout_ms));
            if (poll_result > 0) {
                int socket_error = 0;
                socklen_t len = sizeof(socket_error);
                if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &socket_error, &len) == 0 && socket_error == 0) {
                    reachable = true;
                } else {
                    error = std::strerror(socket_error == 0 ? errno : socket_error);
                }
            } else if (poll_result == 0) {
                error = "connection timeout";
            } else {
                error = std::strerror(errno);
            }
        } else {
            error = std::strerror(errno);
        }

        close(fd);
    }

    freeaddrinfo(result);
    if (!reachable && error.empty()) {
        error = "connection failed";
    }
    return reachable;
}

bool httpGetOk(std::string_view url, int timeout_ms, std::string& error) {
    std::string current_url(url);
    for (int redirect_count = 0; redirect_count < 3; ++redirect_count) {
        const auto endpoint = parseHttpEndpoint(current_url, error);
        if (!endpoint) {
            return false;
        }

        addrinfo hints{};
        hints.ai_socktype = SOCK_STREAM;
        hints.ai_family = AF_UNSPEC;

        addrinfo* result = nullptr;
        const int gai = getaddrinfo(endpoint->host.c_str(), endpoint->port.c_str(), &hints, &result);
        if (gai != 0) {
            error = gai_strerror(gai);
            return false;
        }

        int fd = -1;
        for (addrinfo* ai = result; ai != nullptr; ai = ai->ai_next) {
            fd = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
            if (fd < 0) {
                error = std::strerror(errno);
                continue;
            }

            const int flags = fcntl(fd, F_GETFL, 0);
            if (flags >= 0) {
                fcntl(fd, F_SETFL, flags | O_NONBLOCK);
            }

            bool connected = false;
            if (connect(fd, ai->ai_addr, ai->ai_addrlen) == 0) {
                connected = true;
            } else if (errno == EINPROGRESS) {
                pollfd pfd{};
                pfd.fd = fd;
                pfd.events = POLLOUT;
                const int poll_result = poll(&pfd, 1, std::max(100, timeout_ms));
                if (poll_result > 0) {
                    int socket_error = 0;
                    socklen_t len = sizeof(socket_error);
                    if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &socket_error, &len) == 0 && socket_error == 0) {
                        connected = true;
                    } else {
                        error = std::strerror(socket_error == 0 ? errno : socket_error);
                    }
                } else if (poll_result == 0) {
                    error = "connection timeout";
                } else {
                    error = std::strerror(errno);
                }
            } else {
                error = std::strerror(errno);
            }

            if (connected) {
                break;
            }
            close(fd);
            fd = -1;
        }
        freeaddrinfo(result);

        if (fd < 0) {
            if (error.empty()) {
                error = "connection failed";
            }
            return false;
        }

        const std::string request = "GET " + endpoint->path + " HTTP/1.1\r\nHost: " + endpoint->host + ":" +
                                    endpoint->port + "\r\nUser-Agent: VMS-lite\r\nConnection: close\r\n\r\n";
        std::size_t sent = 0;
        while (sent < request.size()) {
            const ssize_t n = send(fd, request.data() + sent, request.size() - sent, 0);
            if (n > 0) {
                sent += static_cast<std::size_t>(n);
                continue;
            }
            if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) {
                error = std::strerror(errno);
                close(fd);
                return false;
            }
            pollfd pfd{};
            pfd.fd = fd;
            pfd.events = POLLOUT;
            if (poll(&pfd, 1, std::max(100, timeout_ms)) <= 0) {
                error = "send timeout";
                close(fd);
                return false;
            }
        }

        std::string response;
        int elapsed_ms = 0;
        while (elapsed_ms < timeout_ms) {
            pollfd pfd{};
            pfd.fd = fd;
            pfd.events = POLLIN;
            constexpr int kStepMs = 100;
            const int poll_result = poll(&pfd, 1, kStepMs);
            elapsed_ms += kStepMs;
            if (poll_result == 0) {
                continue;
            }
            if (poll_result < 0) {
                if (errno == EINTR) {
                    continue;
                }
                error = std::strerror(errno);
                close(fd);
                return false;
            }

            std::array<char, 4096> buffer{};
            const ssize_t n = recv(fd, buffer.data(), buffer.size(), 0);
            if (n > 0) {
                response.append(buffer.data(), static_cast<std::size_t>(n));
                if (response.find("\r\n\r\n") != std::string::npos || response.find("\n\n") != std::string::npos) {
                    break;
                }
                continue;
            }
            if (n == 0) {
                break;
            }
            if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) {
                error = std::strerror(errno);
                close(fd);
                return false;
            }
        }
        close(fd);

        std::istringstream in(response);
        std::string http_version;
        int status_code = 0;
        in >> http_version >> status_code;
        if (status_code >= 200 && status_code < 300) {
            return true;
        }

        if (status_code >= 300 && status_code < 400) {
            std::string line;
            std::getline(in, line);
            std::string location;
            while (std::getline(in, line)) {
                while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) {
                    line.pop_back();
                }
                const std::size_t colon = line.find(':');
                if (colon == std::string::npos) {
                    continue;
                }
                const std::string key = toLower(trim(std::string_view(line).substr(0, colon)));
                if (key == "location") {
                    location = trim(std::string_view(line).substr(colon + 1));
                    break;
                }
            }

            if (!location.empty()) {
                if (location.rfind("http://", 0) == 0) {
                    current_url = location;
                } else if (!location.empty() && location.front() == '/') {
                    current_url = "http://" + endpoint->host + ":" + endpoint->port + location;
                } else {
                    current_url = "http://" + endpoint->host + ":" + endpoint->port + "/" + location;
                }
                continue;
            }
        }

        error = response.empty() ? "empty HTTP response" : "HTTP status " + std::to_string(status_code);
        return false;
    }

    error = "too many HTTP redirects";
    return false;
}

}  // namespace

StreamManager::StreamManager(std::shared_ptr<ConfigManager> config) : config_(std::move(config)) {}

StreamManager::~StreamManager() {
    stop();
}

bool StreamManager::start() {
    std::lock_guard<std::mutex> lock(mutex_);
    started_ = true;
    return true;
}

void StreamManager::stop() {
    std::vector<std::thread> workers;
    std::vector<int> pids;
    std::vector<std::string> sdp_paths;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!started_) {
            return;
        }

        for (auto& slot : streams_) {
            if (!slot.used) {
                continue;
            }
            slot.running = false;
            closeFd(slot.socket_fd);
            if (slot.worker.joinable()) {
                workers.push_back(std::move(slot.worker));
            }
            if (slot.pusher_pid > 0) {
                pids.push_back(slot.pusher_pid);
                sdp_paths.push_back(makeSdpPath(slot.info.stream_id));
                slot.pusher_pid = -1;
            }
        }
        started_ = false;
    }

    for (auto& worker : workers) {
        if (worker.joinable()) {
            worker.join();
        }
    }
    for (int pid : pids) {
        stopPusher(pid);
    }
    for (const auto& path : sdp_paths) {
        std::remove(path.c_str());
    }

    std::lock_guard<std::mutex> lock(mutex_);
    for (auto& slot : streams_) {
        slot.used = false;
        slot.info = {};
        slot.packets = 0;
        slot.bytes = 0;
    }
}

std::optional<StreamInfo> StreamManager::startStream(const std::string& device_id, const std::string& channel_id) {
    if (device_id.empty()) {
        return std::nullopt;
    }

    int sock = -1;
    std::size_t index = 0;
    StreamInfo info;

    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!started_) {
            return std::nullopt;
        }
        reapExitedPushersLocked();

        if (StreamSlot* existing = findDeviceSlotLocked(device_id); existing != nullptr) {
            StreamInfo snapshot = existing->info;
            snapshot.packets = existing->packets.load();
            snapshot.bytes = existing->bytes.load();
            return snapshot;
        }

        StreamSlot* slot = firstFreeSlotLocked();
        if (slot == nullptr) {
            logWarn("Stream capacity reached, rejected play: " + device_id);
            return std::nullopt;
        }
        index = static_cast<std::size_t>(slot - streams_.data());

        const std::uint16_t rtp_port = allocatePortLocked();
        if (rtp_port == 0) {
            logWarn("No RTP port available");
            return std::nullopt;
        }

        const std::string effective_channel = channel_id.empty() ? device_id : channel_id;
        const std::string stream_id = sanitizeStreamId(device_id + "_" + effective_channel);

        info.stream_id = stream_id;
        info.device_id = device_id;
        info.channel_id = effective_channel;
        info.rtp_port = rtp_port;
        info.active = true;
        info.start_time = unixTime();
        fillOutputUrls(info);

        int pusher_pid = -1;
        const bool ffmpeg_enabled = config_->getBool("stream.ffmpeg_enabled", false);
        if (ffmpeg_enabled) {
            pusher_pid = startFfmpegPusher(info);
            if (pusher_pid <= 0) {
                return std::nullopt;
            }
        } else {
            sock = socket(AF_INET, SOCK_DGRAM, 0);
            if (sock < 0) {
                logError(std::string("Failed to create RTP socket: ") + std::strerror(errno));
                return std::nullopt;
            }

            int reuse = 1;
            setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

            timeval timeout{};
            timeout.tv_sec = 1;
            timeout.tv_usec = 0;
            setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

            sockaddr_in addr{};
            addr.sin_family = AF_INET;
            addr.sin_addr.s_addr = INADDR_ANY;
            addr.sin_port = htons(rtp_port);

            if (bind(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
                logError(std::string("Failed to bind RTP port ") + std::to_string(rtp_port) + ": " +
                         std::strerror(errno));
                close(sock);
                return std::nullopt;
            }
        }

        slot->used = true;
        slot->socket_fd = sock;
        slot->pusher_pid = pusher_pid;
        slot->running = true;
        slot->info = info;
        slot->packets = 0;
        slot->bytes = 0;
        if (!ffmpeg_enabled) {
            slot->worker = std::thread(&StreamManager::receiveLoop, this, index);
        }
    }

    logInfo("Stream started: " + info.stream_id + " rtp=:" + std::to_string(info.rtp_port));
    return info;
}

std::optional<StreamInfo> StreamManager::startUrlStream(const std::string& device_id,
                                                        const std::string& source_url,
                                                        const std::string& source_protocol) {
    if (device_id.empty() || source_url.empty()) {
        return std::nullopt;
    }

    const std::string protocol = toLower(source_protocol.empty() ? "url" : source_protocol);
    StreamInfo info;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!started_) {
            return std::nullopt;
        }
        reapExitedPushersLocked();

        if (StreamSlot* existing = findDeviceSlotLocked(device_id); existing != nullptr) {
            StreamInfo snapshot = existing->info;
            snapshot.packets = existing->packets.load();
            snapshot.bytes = existing->bytes.load();
            return snapshot;
        }

        if (protocol == "rtsp") {
            const auto published_path = mediamtxPathFromSourceUrl(*config_, source_url);
            if (published_path) {
                StreamSlot* slot = firstFreeSlotLocked();
                if (slot == nullptr) {
                    logWarn("Stream capacity reached, rejected MediaMTX attach: " + device_id);
                    return std::nullopt;
                }

                info.stream_id = *published_path;
                info.device_id = device_id;
                info.channel_id = *published_path;
                info.rtp_port = 0;
                info.active = true;
                info.start_time = unixTime();
                fillOutputUrls(info);

                slot->used = true;
                slot->socket_fd = -1;
                slot->pusher_pid = -1;
                slot->running = true;
                slot->info = info;
                slot->packets = 0;
                slot->bytes = 0;

                logInfo("Attached existing MediaMTX stream: " + info.stream_id + " source=" + source_url);
                return info;
            }
        }

        StreamSlot* slot = firstFreeSlotLocked();
        if (slot == nullptr) {
            logWarn("Stream capacity reached, rejected RTSP play: " + device_id);
            return std::nullopt;
        }

        const std::string stream_id = sanitizeStreamId(device_id + "_" + protocol);
        info.stream_id = stream_id;
        info.device_id = device_id;
        info.channel_id = device_id;
        info.rtp_port = 0;
        info.active = true;
        info.start_time = unixTime();
        fillOutputUrls(info);

        const int pusher_pid = startUrlPusher(info, source_url, protocol);
        if (pusher_pid <= 0) {
            return std::nullopt;
        }
        const int startup_check_ms = config_->getInt("stream.pusher_startup_check_ms", 10000);
        const bool ready = info.hls_url.rfind("/hls/", 0) == 0
                               ? waitForLocalHlsReady(pusher_pid, info.stream_id, std::max(startup_check_ms, 5000))
                               : waitForRemoteHlsReady(pusher_pid, info.hls_url, std::max(startup_check_ms, 10000));
        if (!ready) {
            stopPusher(pusher_pid);
            std::filesystem::remove_all(makeLocalHlsDir(info.stream_id));
            return std::nullopt;
        }

        slot->used = true;
        slot->socket_fd = -1;
        slot->pusher_pid = pusher_pid;
        slot->running = true;
        slot->info = info;
        slot->packets = 0;
        slot->bytes = 0;
    }

    logInfo("URL stream started: " + info.stream_id + " protocol=" + protocol);
    return info;
}

std::optional<StreamInfo> StreamManager::startRtspStream(const std::string& device_id, const std::string& rtsp_url) {
    return startUrlStream(device_id, rtsp_url, "rtsp");
}

bool StreamManager::stopStream(const std::string& stream_id) {
    std::thread worker;
    int pusher_pid = -1;
    StreamInfo info;

    {
        std::lock_guard<std::mutex> lock(mutex_);
        StreamSlot* slot = findSlotLocked(stream_id);
        if (slot == nullptr) {
            return false;
        }

        slot->running = false;
        closeFd(slot->socket_fd);
        if (slot->worker.joinable()) {
            worker = std::move(slot->worker);
        }
        if (slot->pusher_pid > 0) {
            pusher_pid = slot->pusher_pid;
            slot->pusher_pid = -1;
        }
        info = slot->info;
    }

    if (worker.joinable()) {
        worker.join();
    }
    if (pusher_pid > 0) {
        stopPusher(pusher_pid);
        std::remove(makeSdpPath(info.stream_id).c_str());
        std::error_code ec;
        std::filesystem::remove_all(makeLocalHlsDir(info.stream_id), ec);
    }

    {
        std::lock_guard<std::mutex> lock(mutex_);
        StreamSlot* slot = findSlotLocked(stream_id);
        if (slot != nullptr) {
            slot->used = false;
            slot->info = {};
            slot->packets = 0;
            slot->bytes = 0;
        }
    }

    logInfo("Stream stopped: " + info.stream_id);
    return true;
}

std::size_t StreamManager::stopStreamsForDevice(const std::string& device_id) {
    std::vector<std::string> stream_ids;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        reapExitedPushersLocked();
        for (const auto& slot : streams_) {
            if (slot.used && slot.info.device_id == device_id) {
                stream_ids.push_back(slot.info.stream_id);
            }
        }
    }

    std::size_t stopped = 0;
    for (const auto& stream_id : stream_ids) {
        if (stopStream(stream_id)) {
            ++stopped;
        }
    }
    return stopped;
}

std::optional<StreamInfo> StreamManager::findByDevice(const std::string& device_id) {
    std::lock_guard<std::mutex> lock(mutex_);
    reapExitedPushersLocked();
    for (const auto& slot : streams_) {
        if (slot.used && slot.info.device_id == device_id) {
            StreamInfo snapshot = slot.info;
            snapshot.packets = slot.packets.load();
            snapshot.bytes = slot.bytes.load();
            return snapshot;
        }
    }
    return std::nullopt;
}

std::vector<StreamInfo> StreamManager::listStreams() {
    std::lock_guard<std::mutex> lock(mutex_);
    reapExitedPushersLocked();
    std::vector<StreamInfo> streams;
    streams.reserve(kMaxStreams);
    for (const auto& slot : streams_) {
        if (!slot.used) {
            continue;
        }
        StreamInfo snapshot = slot.info;
        snapshot.packets = slot.packets.load();
        snapshot.bytes = slot.bytes.load();
        streams.push_back(std::move(snapshot));
    }
    return streams;
}

StreamManager::StreamSlot* StreamManager::findSlotLocked(const std::string& stream_id) {
    for (auto& slot : streams_) {
        if (slot.used && slot.info.stream_id == stream_id) {
            return &slot;
        }
    }
    return nullptr;
}

const StreamManager::StreamSlot* StreamManager::findSlotLocked(const std::string& stream_id) const {
    for (const auto& slot : streams_) {
        if (slot.used && slot.info.stream_id == stream_id) {
            return &slot;
        }
    }
    return nullptr;
}

StreamManager::StreamSlot* StreamManager::findDeviceSlotLocked(const std::string& device_id) {
    for (auto& slot : streams_) {
        if (slot.used && slot.info.device_id == device_id) {
            return &slot;
        }
    }
    return nullptr;
}

void StreamManager::reapExitedPushersLocked() {
    for (auto& slot : streams_) {
        if (!slot.used || slot.pusher_pid <= 0) {
            continue;
        }

        int status = 0;
        const pid_t pid = static_cast<pid_t>(slot.pusher_pid);
        const pid_t result = waitpid(pid, &status, WNOHANG);
        if (result == 0) {
            continue;
        }
        if (result < 0 && errno != ECHILD) {
            logWarn(std::string("Failed to reap ffmpeg pusher pid=") + std::to_string(slot.pusher_pid) + ": " +
                    std::strerror(errno));
            continue;
        }

        const std::string stream_id = slot.info.stream_id;
        if (result == pid) {
            logWarn("ffmpeg pusher exited, stream stopped: " + stream_id + " status=" + std::to_string(status));
        } else {
            logWarn("ffmpeg pusher disappeared, stream stopped: " + stream_id);
        }

        slot.running = false;
        closeFd(slot.socket_fd);
        slot.pusher_pid = -1;
        slot.used = false;
        slot.info = {};
        slot.packets = 0;
        slot.bytes = 0;
        std::remove(makeSdpPath(stream_id).c_str());
        std::error_code ec;
        std::filesystem::remove_all(makeLocalHlsDir(stream_id), ec);
    }
}

StreamManager::StreamSlot* StreamManager::firstFreeSlotLocked() {
    const int configured = config_->getInt("server.max_streams", static_cast<int>(kMaxStreams));
    const std::size_t max_streams = static_cast<std::size_t>(std::max(0, std::min(configured, static_cast<int>(kMaxStreams))));
    for (std::size_t i = 0; i < max_streams; ++i) {
        if (!streams_[i].used) {
            return &streams_[i];
        }
    }
    return nullptr;
}

std::uint16_t StreamManager::allocatePortLocked() const {
    const int start = config_->getInt("stream.rtp_port_start", 10000);
    const int end = config_->getInt("stream.rtp_port_end", 10020);
    if (start <= 0 || end < start || end > 65535) {
        return 0;
    }

    for (int port = start; port <= end; ++port) {
        if (!portInUseLocked(static_cast<std::uint16_t>(port))) {
            return static_cast<std::uint16_t>(port);
        }
    }
    return 0;
}

bool StreamManager::portInUseLocked(std::uint16_t port) const {
    for (const auto& slot : streams_) {
        if (slot.used && slot.info.rtp_port == port) {
            return true;
        }
    }
    return false;
}

std::string StreamManager::makeRtspUrl(const std::string& stream_id) const {
    std::string base = config_->getString("stream.mediamtx_rtsp_url", "rtsp://127.0.0.1:8554");
    if (!base.empty() && base.back() == '/') {
        base.pop_back();
    }
    return base + "/" + stream_id;
}

void StreamManager::fillOutputUrls(StreamInfo& info) const {
    info.rtsp_url = makeRtspUrl(info.stream_id);
    info.hls_url = makeHlsUrl(info.stream_id);
    info.rtmp_url = makeRtmpUrl(info.stream_id);
    info.webrtc_url = makeWebrtcUrl(info.stream_id);
    info.flv_url = makeFlvUrl(info.stream_id);
}

std::string StreamManager::makeHlsUrl(const std::string& stream_id) const {
    std::string base = config_->getString("stream.mediamtx_hls_url", "http://127.0.0.1:8888");
    if (!base.empty() && base.back() == '/') {
        base.pop_back();
    }
    return base + "/" + stream_id + "/index.m3u8";
}

std::string StreamManager::makeRtmpUrl(const std::string& stream_id) const {
    std::string base = config_->getString("stream.mediamtx_rtmp_url", "rtmp://127.0.0.1:1935");
    if (!base.empty() && base.back() == '/') {
        base.pop_back();
    }
    return base + "/" + stream_id;
}

std::string StreamManager::makeWebrtcUrl(const std::string& stream_id) const {
    std::string base = config_->getString("stream.mediamtx_webrtc_url", "http://127.0.0.1:8889");
    if (!base.empty() && base.back() == '/') {
        base.pop_back();
    }
    return base + "/" + stream_id + "/";
}

std::string StreamManager::makeFlvUrl(const std::string& stream_id) const {
    std::string base = config_->getString("stream.flv_url_base", "/flv");
    if (!base.empty() && base.back() == '/') {
        base.pop_back();
    }
    return base + "/" + stream_id + ".flv";
}

std::string StreamManager::makeLocalHlsDir(const std::string& stream_id) const {
    std::filesystem::path base = config_->getString("stream.local_hls_dir", "./data/hls");
    return (base / sanitizeStreamId(stream_id)).string();
}

std::string StreamManager::makeLocalHlsUrl(const std::string& stream_id) const {
    return "/hls/" + sanitizeStreamId(stream_id) + "/index.m3u8";
}

std::string StreamManager::makePublishRtspUrl(const std::string& stream_id) const {
    std::string base = config_->getString("stream.mediamtx_publish_url", "");
    if (base.empty()) {
        base = config_->getString("stream.mediamtx_rtsp_url", "rtsp://127.0.0.1:8554");
    }
    if (!base.empty() && base.back() == '/') {
        base.pop_back();
    }
    return base + "/" + stream_id;
}

int StreamManager::startFfmpegPusher(StreamInfo& info) const {
    const std::string ffmpeg_bin = config_->getString("stream.ffmpeg_bin", "ffmpeg");
    const std::string input_host = config_->getString("stream.ffmpeg_input_host", "0.0.0.0");
    const std::string sdp_path = makeSdpPath(info.stream_id);
    const std::string publish_url = makePublishRtspUrl(info.stream_id);
    std::string endpoint_error;
    const bool use_mediamtx = tcpEndpointReachable(publish_url, 700, endpoint_error);
    std::string hls_index;
    std::string hls_segment_pattern;
    if (!use_mediamtx) {
        logWarn("MediaMTX publish endpoint unavailable: " + publish_url + " (" + endpoint_error +
                "), using local HLS output");
        const std::string hls_dir = makeLocalHlsDir(info.stream_id);
        std::error_code ec;
        std::filesystem::remove_all(hls_dir, ec);
        if (!std::filesystem::create_directories(hls_dir, ec) && ec) {
            logError("Failed to create local HLS directory: " + hls_dir + " (" + ec.message() + ")");
            return -1;
        }
        hls_index = (std::filesystem::path(hls_dir) / "index.m3u8").string();
        hls_segment_pattern = (std::filesystem::path(hls_dir) / "segment_%05d.ts").string();
        info.hls_url = makeLocalHlsUrl(info.stream_id);
        info.rtsp_url.clear();
        info.rtmp_url.clear();
        info.webrtc_url.clear();
        info.flv_url.clear();
    }

    {
        std::ofstream sdp(sdp_path, std::ios::trunc);
        if (!sdp) {
            logError("Failed to create ffmpeg SDP file: " + sdp_path);
            return -1;
        }
        sdp << "v=0\r\n"
            << "o=- 0 0 IN IP4 " << input_host << "\r\n"
            << "s=" << info.stream_id << "\r\n"
            << "c=IN IP4 " << input_host << "\r\n"
            << "t=0 0\r\n"
            << "m=video " << info.rtp_port << " RTP/AVP 96\r\n"
            << "a=recvonly\r\n"
            << "a=rtpmap:96 MP2P/90000\r\n";
    }

    const pid_t pid = fork();
    if (pid < 0) {
        logError(std::string("Failed to fork ffmpeg pusher: ") + std::strerror(errno));
        std::remove(sdp_path.c_str());
        return -1;
    }

    if (pid == 0) {
        if (use_mediamtx) {
            execlp(ffmpeg_bin.c_str(),
                   ffmpeg_bin.c_str(),
                   "-hide_banner",
                   "-loglevel",
                   "error",
                   "-protocol_whitelist",
                   "file,rtp,udp",
                   "-fflags",
                   "nobuffer",
                   "-analyzeduration",
                   "1000000",
                   "-i",
                   sdp_path.c_str(),
                   "-c",
                   "copy",
                   "-f",
                   "rtsp",
                   publish_url.c_str(),
                   static_cast<char*>(nullptr));
        } else {
            execlp(ffmpeg_bin.c_str(),
                   ffmpeg_bin.c_str(),
                   "-hide_banner",
                   "-loglevel",
                   "error",
                   "-protocol_whitelist",
                   "file,rtp,udp",
                   "-fflags",
                   "nobuffer",
                   "-analyzeduration",
                   "1000000",
                   "-i",
                   sdp_path.c_str(),
                   "-c",
                   "copy",
                   "-f",
                   "hls",
                   "-hls_time",
                   "1",
                   "-hls_list_size",
                   "5",
                   "-hls_flags",
                   "delete_segments+omit_endlist+program_date_time",
                   "-hls_segment_filename",
                   hls_segment_pattern.c_str(),
                   hls_index.c_str(),
                   static_cast<char*>(nullptr));
        }
        _exit(127);
    }

    logInfo("ffmpeg pusher started pid=" + std::to_string(pid) + " input=" + sdp_path +
            " output=" + (use_mediamtx ? publish_url : hls_index));
    return static_cast<int>(pid);
}

int StreamManager::startUrlPusher(StreamInfo& info,
                                  const std::string& source_url,
                                  const std::string& source_protocol) const {
    const std::string ffmpeg_bin = config_->getString("stream.ffmpeg_bin", "ffmpeg");
    const std::string transport = toLower(config_->getString("stream.rtsp_transport", "tcp"));
    const std::string publish_url = makePublishRtspUrl(info.stream_id);
    std::string endpoint_error;
    const bool use_mediamtx = tcpEndpointReachable(publish_url, 700, endpoint_error);
    std::string hls_index;
    std::string hls_segment_pattern;
    if (!use_mediamtx) {
        logWarn("MediaMTX publish endpoint unavailable: " + publish_url + " (" + endpoint_error +
                "), using local HLS output");
        const std::string hls_dir = makeLocalHlsDir(info.stream_id);
        std::error_code ec;
        std::filesystem::remove_all(hls_dir, ec);
        if (!std::filesystem::create_directories(hls_dir, ec) && ec) {
            logError("Failed to create local HLS directory: " + hls_dir + " (" + ec.message() + ")");
            return -1;
        }
        hls_index = (std::filesystem::path(hls_dir) / "index.m3u8").string();
        hls_segment_pattern = (std::filesystem::path(hls_dir) / "segment_%05d.ts").string();
        info.hls_url = makeLocalHlsUrl(info.stream_id);
        info.rtsp_url.clear();
        info.rtmp_url.clear();
        info.webrtc_url.clear();
        info.flv_url.clear();
    }

    const pid_t pid = fork();
    if (pid < 0) {
        logError(std::string("Failed to fork RTSP pusher: ") + std::strerror(errno));
        return -1;
    }

    if (pid == 0) {
        std::vector<std::string> args{ffmpeg_bin, "-hide_banner", "-nostdin", "-loglevel", "error"};
        if (source_protocol == "rtsp" && !transport.empty() && transport != "auto") {
            args.push_back("-rtsp_transport");
            args.push_back(transport);
        }
        if (source_protocol == "rtmp") {
            args.push_back("-rtmp_live");
            args.push_back("live");
        }
        if (source_protocol == "flv") {
            args.push_back("-reconnect");
            args.push_back("1");
            args.push_back("-reconnect_streamed");
            args.push_back("1");
            args.push_back("-reconnect_delay_max");
            args.push_back("2");
        }
        args.push_back("-fflags");
        args.push_back("nobuffer");
        args.push_back("-flags");
        args.push_back("low_delay");
        args.push_back("-analyzeduration");
        args.push_back("1000000");
        args.push_back("-probesize");
        args.push_back("1000000");
        args.push_back("-i");
        args.push_back(source_url);
        args.push_back("-map");
        args.push_back("0:v:0?");
        args.push_back("-map");
        args.push_back("0:a:0?");
        args.push_back("-dn");
        args.push_back("-c");
        args.push_back("copy");
        if (use_mediamtx) {
            args.push_back("-rtsp_transport");
            args.push_back("tcp");
            args.push_back("-f");
            args.push_back("rtsp");
            args.push_back(publish_url);
        } else {
            args.push_back("-f");
            args.push_back("hls");
            args.push_back("-hls_time");
            args.push_back("1");
            args.push_back("-hls_list_size");
            args.push_back("5");
            args.push_back("-hls_flags");
            args.push_back("delete_segments+omit_endlist+program_date_time");
            args.push_back("-hls_segment_filename");
            args.push_back(hls_segment_pattern);
            args.push_back(hls_index);
        }

        std::vector<char*> argv;
        argv.reserve(args.size() + 1);
        for (auto& arg : args) {
            argv.push_back(arg.data());
        }
        argv.push_back(nullptr);

        execvp(ffmpeg_bin.c_str(), argv.data());
        _exit(127);
    }

    logInfo("URL pusher started pid=" + std::to_string(pid) + " protocol=" + source_protocol +
            " input=" + source_url +
            " output=" + (use_mediamtx ? publish_url : hls_index));
    return static_cast<int>(pid);
}

bool StreamManager::waitForPusherReady(int pid, int timeout_ms) const {
    if (pid <= 0 || timeout_ms <= 0) {
        return pid > 0;
    }

    int elapsed_ms = 0;
    while (elapsed_ms < timeout_ms) {
        int status = 0;
        const pid_t result = waitpid(static_cast<pid_t>(pid), &status, WNOHANG);
        if (result == static_cast<pid_t>(pid)) {
            logWarn("ffmpeg pusher exited during startup, status=" + std::to_string(status));
            return false;
        }
        if (result < 0) {
            logWarn(std::string("Failed to check ffmpeg pusher: ") + std::strerror(errno));
            return false;
        }

        constexpr int kStepMs = 100;
        usleep(kStepMs * 1000);
        elapsed_ms += kStepMs;
    }

    return true;
}

bool StreamManager::waitForRemoteHlsReady(int pid, const std::string& hls_url, int timeout_ms) const {
    if (pid <= 0 || timeout_ms <= 0) {
        return pid > 0;
    }

    std::string last_error;
    int elapsed_ms = 0;
    while (elapsed_ms < timeout_ms) {
        int status = 0;
        const pid_t result = waitpid(static_cast<pid_t>(pid), &status, WNOHANG);
        if (result == static_cast<pid_t>(pid)) {
            logWarn("ffmpeg RTSP pusher exited during HLS startup, status=" + std::to_string(status));
            return false;
        }
        if (result < 0) {
            logWarn(std::string("Failed to check RTSP pusher: ") + std::strerror(errno));
            return false;
        }

        std::string error;
        if (httpGetOk(hls_url, 800, error)) {
            return true;
        }
        last_error = error;

        constexpr int kStepMs = 250;
        usleep(kStepMs * 1000);
        elapsed_ms += kStepMs;
    }

    logWarn("Timed out waiting for MediaMTX HLS playlist: " + hls_url +
            (last_error.empty() ? "" : " (" + last_error + ")"));
    return false;
}

bool StreamManager::waitForLocalHlsReady(int pid, const std::string& stream_id, int timeout_ms) const {
    if (pid <= 0 || timeout_ms <= 0) {
        return pid > 0;
    }

    const std::filesystem::path playlist = std::filesystem::path(makeLocalHlsDir(stream_id)) / "index.m3u8";
    int elapsed_ms = 0;
    while (elapsed_ms < timeout_ms) {
        int status = 0;
        const pid_t result = waitpid(static_cast<pid_t>(pid), &status, WNOHANG);
        if (result == static_cast<pid_t>(pid)) {
            logWarn("ffmpeg local HLS pusher exited during startup, status=" + std::to_string(status));
            return false;
        }
        if (result < 0) {
            logWarn(std::string("Failed to check local HLS pusher: ") + std::strerror(errno));
            return false;
        }

        std::error_code ec;
        if (std::filesystem::exists(playlist, ec) && std::filesystem::file_size(playlist, ec) > 0) {
            return true;
        }

        constexpr int kStepMs = 100;
        usleep(kStepMs * 1000);
        elapsed_ms += kStepMs;
    }

    logWarn("Timed out waiting for local HLS playlist: " + playlist.string());
    return false;
}

void StreamManager::stopPusher(int pid) const {
    if (pid <= 0) {
        return;
    }

    kill(static_cast<pid_t>(pid), SIGTERM);
    for (int i = 0; i < 20; ++i) {
        const pid_t result = waitpid(static_cast<pid_t>(pid), nullptr, WNOHANG);
        if (result == static_cast<pid_t>(pid) || result < 0) {
            return;
        }
        usleep(50000);
    }

    kill(static_cast<pid_t>(pid), SIGKILL);
    waitpid(static_cast<pid_t>(pid), nullptr, 0);
}

void StreamManager::receiveLoop(std::size_t index) {
    std::array<std::uint8_t, kRtpBufferSize> buffer{};
    sockaddr_in forward_addr{};
    bool forward_enabled = false;
    int forward_sock = -1;

    if (config_->getBool("stream.forward_enabled", false)) {
        const int forward_port = config_->getInt("stream.forward_port", 0);
        const std::string forward_host = config_->getString("stream.forward_host", "127.0.0.1");
        if (forward_port > 0 && forward_port <= 65535) {
            forward_sock = socket(AF_INET, SOCK_DGRAM, 0);
            if (forward_sock >= 0) {
                forward_addr.sin_family = AF_INET;
                forward_addr.sin_port = htons(static_cast<std::uint16_t>(forward_port));
                if (inet_pton(AF_INET, forward_host.c_str(), &forward_addr.sin_addr) == 1) {
                    forward_enabled = true;
                }
            }
        }
    }

    while (true) {
        int fd = -1;
        bool running = false;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (index >= streams_.size() || !streams_[index].used) {
                break;
            }
            running = streams_[index].running.load();
            fd = streams_[index].socket_fd;
        }

        if (!running || fd < 0) {
            break;
        }

        sockaddr_in source{};
        socklen_t source_len = sizeof(source);
        const ssize_t n = recvfrom(fd,
                                   buffer.data(),
                                   buffer.size(),
                                   0,
                                   reinterpret_cast<sockaddr*>(&source),
                                   &source_len);

        if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) {
                continue;
            }
            break;
        }

        if (n == 0) {
            continue;
        }

        streams_[index].packets.fetch_add(1, std::memory_order_relaxed);
        streams_[index].bytes.fetch_add(static_cast<std::uint64_t>(n), std::memory_order_relaxed);

        if (forward_enabled && forward_sock >= 0) {
            sendto(forward_sock,
                   buffer.data(),
                   static_cast<std::size_t>(n),
                   0,
                   reinterpret_cast<const sockaddr*>(&forward_addr),
                   sizeof(forward_addr));
        }
    }

    closeFd(forward_sock);
}

}  // namespace vms_lite
