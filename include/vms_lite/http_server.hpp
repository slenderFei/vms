#pragma once

#include "vms_lite/config_manager.hpp"
#include "vms_lite/device_manager.hpp"
#include "vms_lite/sip_server.hpp"
#include "vms_lite/stream_manager.hpp"

#include <atomic>
#include <memory>
#include <string>
#include <thread>

namespace vms_lite {

class HttpServer {
public:
    HttpServer(std::shared_ptr<ConfigManager> config,
               std::shared_ptr<DeviceManager> device_manager,
               std::shared_ptr<StreamManager> stream_manager,
               std::shared_ptr<SipServer> sip_server);
    ~HttpServer();

    bool start();
    void stop();

private:
    void loop();
    void handleClient(int client_fd);
    void route(int client_fd,
               const std::string& method,
               const std::string& raw_path,
               const std::string& body);
    void streamFlv(int client_fd, const std::string& stream_id);
    void sendResponse(int client_fd,
                      int status_code,
                      const std::string& reason,
                      const std::string& content_type,
                      const std::string& body);

    std::string devicesJson() const;
    std::string streamsJson() const;
    std::string statusJson() const;
    std::string deviceJson(const Device& device) const;
    std::string streamJson(const StreamInfo& stream) const;

    std::shared_ptr<ConfigManager> config_;
    std::shared_ptr<DeviceManager> device_manager_;
    std::shared_ptr<StreamManager> stream_manager_;
    std::shared_ptr<SipServer> sip_server_;
    std::atomic<bool> running_{false};
    std::thread worker_;
    int socket_fd_{-1};
    std::int64_t start_time_{0};
};

}  // namespace vms_lite
