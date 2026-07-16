#pragma once

#include "vms_lite/config_manager.hpp"
#include "vms_lite/types.hpp"

#include <array>
#include <atomic>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace vms_lite {

class StreamManager {
public:
    explicit StreamManager(std::shared_ptr<ConfigManager> config);
    ~StreamManager();

    bool start();
    void stop();

    std::optional<StreamInfo> startStream(const std::string& device_id, const std::string& channel_id);
    std::optional<StreamInfo> startUrlStream(const std::string& device_id,
                                             const std::string& source_url,
                                             const std::string& source_protocol);
    std::optional<StreamInfo> startRtspStream(const std::string& device_id, const std::string& rtsp_url);
    bool stopStream(const std::string& stream_id);
    std::size_t stopStreamsForDevice(const std::string& device_id);
    std::optional<StreamInfo> findByDevice(const std::string& device_id);
    std::vector<StreamInfo> listStreams();

private:
    struct StreamSlot {
        bool used{false};
        int socket_fd{-1};
        int pusher_pid{-1};
        std::atomic<bool> running{false};
        std::thread worker;
        StreamInfo info;
        std::atomic<std::uint64_t> packets{0};
        std::atomic<std::uint64_t> bytes{0};
    };

    StreamSlot* findSlotLocked(const std::string& stream_id);
    const StreamSlot* findSlotLocked(const std::string& stream_id) const;
    StreamSlot* findDeviceSlotLocked(const std::string& device_id);
    void reapExitedPushersLocked();
    StreamSlot* firstFreeSlotLocked();
    std::uint16_t allocatePortLocked() const;
    bool portInUseLocked(std::uint16_t port) const;
    void fillOutputUrls(StreamInfo& info) const;
    std::string makeRtspUrl(const std::string& stream_id) const;
    std::string makeHlsUrl(const std::string& stream_id) const;
    std::string makeRtmpUrl(const std::string& stream_id) const;
    std::string makeWebrtcUrl(const std::string& stream_id) const;
    std::string makeFlvUrl(const std::string& stream_id) const;
    std::string makeLocalHlsDir(const std::string& stream_id) const;
    std::string makeLocalHlsUrl(const std::string& stream_id) const;
    std::string makePublishRtspUrl(const std::string& stream_id) const;
    int startFfmpegPusher(StreamInfo& info) const;
    int startUrlPusher(StreamInfo& info, const std::string& source_url, const std::string& source_protocol) const;
    bool waitForPusherReady(int pid, int timeout_ms) const;
    bool waitForRemoteHlsReady(int pid, const std::string& hls_url, int timeout_ms) const;
    bool waitForLocalHlsReady(int pid, const std::string& stream_id, int timeout_ms) const;
    void stopPusher(int pid) const;
    void receiveLoop(std::size_t index);

    std::shared_ptr<ConfigManager> config_;
    std::array<StreamSlot, kMaxStreams> streams_{};
    mutable std::mutex mutex_;
    bool started_{false};
};

}  // namespace vms_lite
