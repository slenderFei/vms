#pragma once

#include <cstdint>
#include <string>

namespace vms_lite {

constexpr std::size_t kMaxDevices = 20;
constexpr std::size_t kMaxStreams = 10;
constexpr std::size_t kRtpBufferSize = 2048;

struct Device {
    std::string device_id;
    std::string name;
    std::string protocol{"gb28181"};
    std::string ip;
    std::uint16_t port{0};
    std::string rtsp_url;
    bool online{false};
    std::int64_t register_time{0};
    std::int64_t last_keepalive{0};
};

struct StreamInfo {
    std::string stream_id;
    std::string device_id;
    std::string channel_id;
    std::uint16_t rtp_port{0};
    bool active{false};
    std::uint64_t packets{0};
    std::uint64_t bytes{0};
    std::int64_t start_time{0};
    std::string rtsp_url;
    std::string hls_url;
    std::string rtmp_url;
    std::string webrtc_url;
    std::string flv_url;
};

}  // namespace vms_lite
