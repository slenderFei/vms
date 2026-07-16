#include "vms_lite/config_manager.hpp"
#include "vms_lite/database.hpp"
#include "vms_lite/device_manager.hpp"
#include "vms_lite/http_server.hpp"
#include "vms_lite/sip_server.hpp"
#include "vms_lite/stream_manager.hpp"
#include "vms_lite/utils.hpp"

#include <atomic>
#include <csignal>
#include <iostream>
#include <memory>
#include <string>
#include <thread>

namespace {

std::atomic<bool> g_running{true};

void handleSignal(int signal) {
    (void)signal;
    g_running = false;
}

std::string configPathFromArgs(int argc, char* argv[]) {
    std::string path = "./etc/vms.ini";
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if ((arg == "-c" || arg == "--config") && i + 1 < argc) {
            path = argv[++i];
        } else if (arg == "-h" || arg == "--help") {
            std::cout << "Usage: vms-lite [-c /path/to/vms.ini]\n";
            std::exit(0);
        }
    }
    return path;
}

}  // namespace

int main(int argc, char* argv[]) {
    std::signal(SIGINT, handleSignal);
    std::signal(SIGTERM, handleSignal);
#ifdef SIGPIPE
    std::signal(SIGPIPE, SIG_IGN);
#endif

    const std::string config_path = configPathFromArgs(argc, argv);

    auto config = std::make_shared<vms_lite::ConfigManager>();
    if (!config->load(config_path)) {
        vms_lite::logError("Failed to load config: " + config_path);
        return 1;
    }

    auto database = std::make_shared<vms_lite::Database>();
    if (!database->open(config->getString("database.db_path", "./data/vms-lite.db")) || !database->initialize()) {
        vms_lite::logError("Failed to initialize database");
        return 1;
    }

    auto device_manager = std::make_shared<vms_lite::DeviceManager>(
        static_cast<std::size_t>(config->getInt("server.max_devices", 20)), database);
    device_manager->loadFromDatabase();

    auto stream_manager = std::make_shared<vms_lite::StreamManager>(config);
    auto sip_server = std::make_shared<vms_lite::SipServer>(config, device_manager, stream_manager);
    auto http_server = std::make_shared<vms_lite::HttpServer>(config, device_manager, stream_manager, sip_server);

    if (!stream_manager->start()) {
        vms_lite::logError("Failed to start stream manager");
        return 1;
    }

    if (!sip_server->start()) {
        vms_lite::logError("Failed to start SIP server");
        return 1;
    }

    if (!http_server->start()) {
        vms_lite::logError("Failed to start HTTP server");
        return 1;
    }

    vms_lite::logInfo("VMS-lite started");
    vms_lite::logInfo("HTTP: http://0.0.0.0:" + std::to_string(config->getInt("server.http_port", 8080)));
    vms_lite::logInfo("SIP UDP: 0.0.0.0:" + std::to_string(config->getInt("sip.server_port", 5060)));

    const int keepalive_timeout = config->getInt("device.keepalive_timeout", 180);
    const int stream_timeout = config->getInt("stream.stream_timeout", 300);

    while (g_running) {
        device_manager->checkKeepalive(keepalive_timeout);

        const auto now = vms_lite::unixTime();
        for (const auto& stream : stream_manager->listStreams()) {
            if (stream_timeout > 0 && now - stream.start_time > stream_timeout) {
                stream_manager->stopStream(stream.stream_id);
            }
        }

        std::this_thread::sleep_for(std::chrono::seconds(5));
    }

    http_server->stop();
    sip_server->stop();
    stream_manager->stop();
    database->close();

    vms_lite::logInfo("VMS-lite stopped");
    return 0;
}
