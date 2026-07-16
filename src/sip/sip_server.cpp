#include "vms_lite/sip_server.hpp"

#include "vms_lite/utils.hpp"

#include <arpa/inet.h>
#include <array>
#include <cerrno>
#include <cctype>
#include <cstring>
#include <fcntl.h>
#include <netinet/in.h>
#include <sstream>
#include <sys/socket.h>
#include <unistd.h>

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

std::string stripLineEnding(std::string line) {
    while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) {
        line.pop_back();
    }
    return line;
}

std::string extractSipUser(std::string_view value) {
    const std::size_t sip = value.find("sip:");
    if (sip == std::string_view::npos) {
        return {};
    }

    std::size_t start = sip + 4;
    while (start < value.size() && value[start] == '/') {
        ++start;
    }

    std::size_t end = start;
    while (end < value.size() && value[end] != '@' && value[end] != '>' && value[end] != ';' &&
           value[end] != ':' && !std::isspace(static_cast<unsigned char>(value[end]))) {
        ++end;
    }

    return std::string(value.substr(start, end - start));
}

int parseIntOrDefault(const std::string& value, int default_value) {
    try {
        return std::stoi(trim(value));
    } catch (const std::exception&) {
        return default_value;
    }
}

std::string xmlValue(std::string_view body, std::string_view tag) {
    const std::string open = "<" + std::string(tag) + ">";
    const std::string close = "</" + std::string(tag) + ">";
    const std::size_t begin = body.find(open);
    if (begin == std::string_view::npos) {
        return {};
    }
    const std::size_t value_begin = begin + open.size();
    const std::size_t end = body.find(close, value_begin);
    if (end == std::string_view::npos) {
        return {};
    }
    return trim(body.substr(value_begin, end - value_begin));
}

}  // namespace

SipServer::SipServer(std::shared_ptr<ConfigManager> config,
                     std::shared_ptr<DeviceManager> device_manager,
                     std::shared_ptr<StreamManager> stream_manager)
    : config_(std::move(config)),
      device_manager_(std::move(device_manager)),
      stream_manager_(std::move(stream_manager)) {}

SipServer::~SipServer() {
    stop();
}

bool SipServer::start() {
    if (running_) {
        return true;
    }

    socket_fd_ = socket(AF_INET, SOCK_DGRAM, 0);
    if (socket_fd_ < 0) {
        logError(std::string("Failed to create SIP socket: ") + std::strerror(errno));
        return false;
    }
    setCloseOnExec(socket_fd_);

    int reuse = 1;
    setsockopt(socket_fd_, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    timeval timeout{};
    timeout.tv_sec = 1;
    timeout.tv_usec = 0;
    setsockopt(socket_fd_, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<std::uint16_t>(config_->getInt("sip.server_port", 5060)));

    const std::string bind_ip = config_->getString("sip.server_ip", "0.0.0.0");
    if (inet_pton(AF_INET, bind_ip.c_str(), &addr.sin_addr) != 1) {
        logError("Invalid SIP bind IP: " + bind_ip);
        closeFd(socket_fd_);
        return false;
    }

    if (bind(socket_fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        logError(std::string("Failed to bind SIP socket: ") + std::strerror(errno));
        closeFd(socket_fd_);
        return false;
    }

    running_ = true;
    worker_ = std::thread(&SipServer::loop, this);
    logInfo("SIP server listening on " + bind_ip + ":" + std::to_string(ntohs(addr.sin_port)));
    return true;
}

void SipServer::stop() {
    if (!running_ && socket_fd_ < 0) {
        return;
    }

    running_ = false;
    closeFd(socket_fd_);
    if (worker_.joinable()) {
        worker_.join();
    }
}

bool SipServer::sendInvite(const Device& device, const StreamInfo& stream) {
    const std::string local_ip = localSipIp();
    const std::string server_id = config_->getString("sip.server_id", "34020000002000000001");
    const int sip_port = config_->getInt("sip.server_port", 5060);
    const std::string branch = "z9hG4bK" + makeRandomToken(8);
    const std::string tag = makeRandomToken(4);
    const std::string call_id = makeRandomToken(8) + "@" + server_id;
    const std::uint32_t cseq = cseq_.fetch_add(1);
    const std::string ssrc = "0" + std::to_string(100000000 + (cseq % 899999999));
    const std::string target = stream.channel_id.empty() ? device.device_id : stream.channel_id;

    std::ostringstream sdp;
    sdp << "v=0\r\n"
        << "o=" << server_id << " 0 0 IN IP4 " << local_ip << "\r\n"
        << "s=Play\r\n"
        << "c=IN IP4 " << local_ip << "\r\n"
        << "t=0 0\r\n"
        << "m=video " << stream.rtp_port << " RTP/AVP 96\r\n"
        << "a=recvonly\r\n"
        << "a=rtpmap:96 PS/90000\r\n"
        << "y=" << ssrc << "\r\n"
        << "f=\r\n";

    const std::string body = sdp.str();

    std::ostringstream msg;
    msg << "INVITE sip:" << target << "@" << device.ip << ":" << device.port << " SIP/2.0\r\n"
        << "Via: SIP/2.0/UDP " << local_ip << ":" << sip_port << ";branch=" << branch << "\r\n"
        << "From: <sip:" << server_id << "@" << local_ip << ":" << sip_port << ">;tag=" << tag << "\r\n"
        << "To: <sip:" << target << "@" << device.ip << ":" << device.port << ">\r\n"
        << "Call-ID: " << call_id << "\r\n"
        << "CSeq: " << cseq << " INVITE\r\n"
        << "Contact: <sip:" << server_id << "@" << local_ip << ":" << sip_port << ">\r\n"
        << "Content-Type: Application/SDP\r\n"
        << "Subject: " << target << ":" << ssrc << "," << server_id << ":0\r\n"
        << "Max-Forwards: 70\r\n"
        << "Content-Length: " << body.size() << "\r\n\r\n"
        << body;

    return sendTo(device.ip, device.port == 0 ? 5060 : device.port, msg.str());
}

bool SipServer::sendBye(const Device& device, const StreamInfo& stream) {
    const std::string local_ip = localSipIp();
    const std::string server_id = config_->getString("sip.server_id", "34020000002000000001");
    const int sip_port = config_->getInt("sip.server_port", 5060);
    const std::string branch = "z9hG4bK" + makeRandomToken(8);
    const std::string tag = makeRandomToken(4);
    const std::string call_id = makeRandomToken(8) + "@" + server_id;
    const std::uint32_t cseq = cseq_.fetch_add(1);
    const std::string target = stream.channel_id.empty() ? device.device_id : stream.channel_id;

    std::ostringstream msg;
    msg << "BYE sip:" << target << "@" << device.ip << ":" << device.port << " SIP/2.0\r\n"
        << "Via: SIP/2.0/UDP " << local_ip << ":" << sip_port << ";branch=" << branch << "\r\n"
        << "From: <sip:" << server_id << "@" << local_ip << ":" << sip_port << ">;tag=" << tag << "\r\n"
        << "To: <sip:" << target << "@" << device.ip << ":" << device.port << ">\r\n"
        << "Call-ID: " << call_id << "\r\n"
        << "CSeq: " << cseq << " BYE\r\n"
        << "Max-Forwards: 70\r\n"
        << "Content-Length: 0\r\n\r\n";

    return sendTo(device.ip, device.port == 0 ? 5060 : device.port, msg.str());
}

void SipServer::loop() {
    std::array<char, 8192> buffer{};

    while (running_) {
        sockaddr_in source{};
        socklen_t source_len = sizeof(source);
        const ssize_t n = recvfrom(socket_fd_,
                                   buffer.data(),
                                   buffer.size() - 1,
                                   0,
                                   reinterpret_cast<sockaddr*>(&source),
                                   &source_len);

        if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR || !running_) {
                continue;
            }
            logWarn(std::string("SIP recvfrom failed: ") + std::strerror(errno));
            continue;
        }

        char source_ip[INET_ADDRSTRLEN] = {};
        inet_ntop(AF_INET, &source.sin_addr, source_ip, sizeof(source_ip));
        const std::uint16_t source_port = ntohs(source.sin_port);

        std::string packet(buffer.data(), static_cast<std::size_t>(n));
        auto request = parseRequest(packet, source_ip, source_port);
        if (!request) {
            continue;
        }
        handleRequest(*request);
    }
}

std::optional<SipServer::SipRequest> SipServer::parseRequest(const std::string& packet,
                                                             const std::string& source_ip,
                                                             std::uint16_t source_port) const {
    SipRequest request;
    request.source_ip = source_ip;
    request.source_port = source_port;

    std::size_t header_end = packet.find("\r\n\r\n");
    std::size_t delimiter_len = 4;
    if (header_end == std::string::npos) {
        header_end = packet.find("\n\n");
        delimiter_len = 2;
    }

    const std::string headers = header_end == std::string::npos ? packet : packet.substr(0, header_end);
    request.body = header_end == std::string::npos ? std::string{} : packet.substr(header_end + delimiter_len);

    std::istringstream in(headers);
    std::string line;
    if (!std::getline(in, line)) {
        return std::nullopt;
    }

    line = stripLineEnding(line);
    const auto first = split(line, ' ');
    if (first.size() < 2) {
        return std::nullopt;
    }

    request.method = first[0];
    request.uri = first[1];
    request.version = first.size() >= 3 ? first[2] : "SIP/2.0";

    if (request.method.rfind("SIP/", 0) == 0) {
        return std::nullopt;
    }

    while (std::getline(in, line)) {
        line = stripLineEnding(line);
        const std::size_t pos = line.find(':');
        if (pos == std::string::npos) {
            continue;
        }

        const std::string key = toLower(trim(std::string_view(line).substr(0, pos)));
        const std::string value = trim(std::string_view(line).substr(pos + 1));
        request.headers[key] = value;
    }

    return request;
}

void SipServer::handleRequest(const SipRequest& request) {
    const std::string method = toLower(request.method);
    if (method == "register") {
        handleRegister(request);
        return;
    }

    if (method == "message") {
        handleMessage(request);
        return;
    }

    if (method == "bye") {
        const std::string device_id = extractDeviceId(request);
        if (!device_id.empty()) {
            stream_manager_->stopStreamsForDevice(device_id);
        }
        sendResponse(request, 200, "OK");
        return;
    }

    if (method == "ack") {
        return;
    }

    if (method == "options") {
        sendResponse(request, 200, "OK");
        return;
    }

    sendResponse(request, 501, "Not Implemented");
}

void SipServer::handleRegister(const SipRequest& request) {
    const std::string device_id = extractDeviceId(request);
    if (device_id.empty()) {
        sendResponse(request, 400, "Bad Request");
        return;
    }

    int expires = config_->getInt("sip.expires", 3600);
    const std::string expires_header = header(request, "expires");
    if (!expires_header.empty()) {
        expires = parseIntOrDefault(expires_header, expires);
    }
    const std::string contact = header(request, "contact");
    if (toLower(contact).find("expires=0") != std::string::npos) {
        expires = 0;
    }

    if (expires <= 0) {
        device_manager_->unregisterDevice(device_id);
        stream_manager_->stopStreamsForDevice(device_id);
        sendResponse(request, 200, "OK");
        return;
    }

    const std::uint16_t contact_port = extractContactPort(request);
    device_manager_->registerDevice(device_id, request.source_ip, contact_port == 0 ? request.source_port : contact_port);
    sendResponse(request, 200, "OK");
}

void SipServer::handleMessage(const SipRequest& request) {
    std::string device_id = xmlValue(request.body, "DeviceID");
    if (device_id.empty()) {
        device_id = extractDeviceId(request);
    }

    if (!device_id.empty()) {
        if (!device_manager_->updateKeepalive(device_id)) {
            device_manager_->registerDevice(device_id, request.source_ip, request.source_port);
        }
    }

    sendResponse(request, 200, "OK");
}

void SipServer::sendResponse(const SipRequest& request, int status_code, const std::string& reason) {
    std::ostringstream response;
    response << "SIP/2.0 " << status_code << " " << reason << "\r\n";

    for (const char* name : {"via", "from", "to", "call-id", "cseq"}) {
        const std::string value = header(request, name);
        if (!value.empty()) {
            std::string canonical = name;
            if (canonical == "call-id") {
                canonical = "Call-ID";
            } else if (canonical == "cseq") {
                canonical = "CSeq";
            } else {
                canonical[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(canonical[0])));
            }
            response << canonical << ": " << value << "\r\n";
        }
    }

    const std::string contact = header(request, "contact");
    if (!contact.empty()) {
        response << "Contact: " << contact << "\r\n";
    }
    response << "Content-Length: 0\r\n\r\n";
    sendTo(request.source_ip, request.source_port, response.str());
}

bool SipServer::sendTo(const std::string& ip, std::uint16_t port, const std::string& payload) {
    if (socket_fd_ < 0 || ip.empty() || port == 0) {
        return false;
    }

    sockaddr_in target{};
    target.sin_family = AF_INET;
    target.sin_port = htons(port);
    if (inet_pton(AF_INET, ip.c_str(), &target.sin_addr) != 1) {
        logWarn("Invalid SIP target IP: " + ip);
        return false;
    }

    const ssize_t sent = sendto(socket_fd_,
                                payload.data(),
                                payload.size(),
                                0,
                                reinterpret_cast<const sockaddr*>(&target),
                                sizeof(target));
    if (sent < 0 || static_cast<std::size_t>(sent) != payload.size()) {
        logWarn(std::string("Failed to send SIP packet to ") + ip + ":" + std::to_string(port) + ": " +
                std::strerror(errno));
        return false;
    }

    return true;
}

std::string SipServer::header(const SipRequest& request, const std::string& name) const {
    const auto it = request.headers.find(toLower(name));
    if (it == request.headers.end()) {
        return {};
    }
    return it->second;
}

std::string SipServer::extractDeviceId(const SipRequest& request) const {
    std::string id = extractSipUser(header(request, "from"));
    if (!id.empty()) {
        return id;
    }
    id = extractSipUser(header(request, "contact"));
    if (!id.empty()) {
        return id;
    }
    return extractSipUser(request.uri);
}

std::uint16_t SipServer::extractContactPort(const SipRequest& request) const {
    const std::string contact = header(request, "contact");
    const std::size_t sip = contact.find("sip:");
    const std::size_t at = contact.find('@', sip == std::string::npos ? 0 : sip);
    if (at == std::string::npos) {
        return 0;
    }

    const std::size_t colon = contact.find(':', at + 1);
    if (colon == std::string::npos) {
        return 0;
    }

    std::size_t end = colon + 1;
    while (end < contact.size() && std::isdigit(static_cast<unsigned char>(contact[end])) != 0) {
        ++end;
    }

    if (end == colon + 1) {
        return 0;
    }

    const int port = parseIntOrDefault(contact.substr(colon + 1, end - colon - 1), 0);
    if (port <= 0 || port > 65535) {
        return 0;
    }
    return static_cast<std::uint16_t>(port);
}

std::string SipServer::localSipIp() const {
    const std::string bind_ip = config_->getString("sip.server_ip", "0.0.0.0");
    const std::string public_ip = config_->getString("sip.public_ip", "127.0.0.1");
    if (bind_ip.empty() || bind_ip == "0.0.0.0") {
        return public_ip;
    }
    return bind_ip;
}

}  // namespace vms_lite
