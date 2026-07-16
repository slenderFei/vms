#pragma once

#include "vms_lite/config_manager.hpp"
#include "vms_lite/device_manager.hpp"
#include "vms_lite/stream_manager.hpp"

#include <atomic>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <unordered_map>

namespace vms_lite {

class SipServer {
public:
    SipServer(std::shared_ptr<ConfigManager> config,
              std::shared_ptr<DeviceManager> device_manager,
              std::shared_ptr<StreamManager> stream_manager);
    ~SipServer();

    bool start();
    void stop();

    bool sendInvite(const Device& device, const StreamInfo& stream);
    bool sendBye(const Device& device, const StreamInfo& stream);

private:
    struct SipRequest {
        std::string method;
        std::string uri;
        std::string version;
        std::unordered_map<std::string, std::string> headers;
        std::string body;
        std::string source_ip;
        std::uint16_t source_port{0};
    };

    void loop();
    std::optional<SipRequest> parseRequest(const std::string& packet,
                                           const std::string& source_ip,
                                           std::uint16_t source_port) const;
    void handleRequest(const SipRequest& request);
    void handleRegister(const SipRequest& request);
    void handleMessage(const SipRequest& request);
    void sendResponse(const SipRequest& request, int status_code, const std::string& reason);
    bool sendTo(const std::string& ip, std::uint16_t port, const std::string& payload);
    std::string header(const SipRequest& request, const std::string& name) const;
    std::string extractDeviceId(const SipRequest& request) const;
    std::uint16_t extractContactPort(const SipRequest& request) const;
    std::string localSipIp() const;

    std::shared_ptr<ConfigManager> config_;
    std::shared_ptr<DeviceManager> device_manager_;
    std::shared_ptr<StreamManager> stream_manager_;
    std::atomic<bool> running_{false};
    std::thread worker_;
    int socket_fd_{-1};
    std::atomic<std::uint32_t> cseq_{1};
};

}  // namespace vms_lite
