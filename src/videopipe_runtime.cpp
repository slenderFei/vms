#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/objdetect.hpp>
#include <opencv2/video.hpp>
#include <opencv2/videoio.hpp>

#include "../vendor/videopipe/nodes/vp_app_des_node.h"
#include "../vendor/videopipe/nodes/vp_app_src_node.h"
#include "../vendor/videopipe/nodes/vp_node.h"
#include "../vendor/videopipe/objects/vp_frame_meta.h"
#include "../vendor/videopipe/objects/vp_frame_target.h"
#include "../vendor/videopipe/utils/logger/vp_logger.h"

#include <arpa/inet.h>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <filesystem>
#include <memory>
#include <netdb.h>
#include <sstream>
#include <string>
#include <thread>
#include <unistd.h>

namespace {

volatile std::sig_atomic_t g_running = 1;

void stopRuntime(int) {
    g_running = 0;
}

std::string jsonEscape(const std::string& value) {
    std::string result;
    result.reserve(value.size() + 8);
    for (const char ch : value) {
        switch (ch) {
            case '\\': result += "\\\\"; break;
            case '"': result += "\\\""; break;
            case '\n': result += "\\n"; break;
            case '\r': result += "\\r"; break;
            case '\t': result += "\\t"; break;
            default: result.push_back(ch); break;
        }
    }
    return result;
}

struct Options {
    std::string device_id;
    std::string plan_id;
    std::string type{"motion"};
    std::string url;
    std::string callback;
    std::string token;
    int confidence{70};
};

bool parseOptions(int argc, char** argv, Options& options) {
    for (int index = 1; index < argc; ++index) {
        const std::string key = argv[index];
        if (key == "--help") {
            std::cout << "vms-videopipe --device-id ID --plan-id ID --url RTSP --callback URL [--token TOKEN]\n";
            return false;
        }
        if (index + 1 >= argc) return false;
        const std::string value = argv[++index];
        if (key == "--device-id") options.device_id = value;
        else if (key == "--plan-id") options.plan_id = value;
        else if (key == "--type") options.type = value;
        else if (key == "--url") options.url = value;
        else if (key == "--callback") options.callback = value;
        else if (key == "--token") options.token = value;
        else if (key == "--confidence") options.confidence = std::atoi(value.c_str());
        else return false;
    }
    return !options.device_id.empty() && !options.plan_id.empty() && !options.url.empty() && !options.callback.empty();
}

bool parseHttpUrl(const std::string& input, std::string& host, std::string& path, std::uint16_t& port) {
    constexpr const char* prefix = "http://";
    if (input.rfind(prefix, 0) != 0) return false;
    const auto authority_begin = std::strlen(prefix);
    const auto slash = input.find('/', authority_begin);
    const auto authority = input.substr(authority_begin, slash == std::string::npos ? std::string::npos : slash - authority_begin);
    path = slash == std::string::npos ? "/" : input.substr(slash);
    const auto colon = authority.rfind(':');
    host = colon == std::string::npos ? authority : authority.substr(0, colon);
    port = static_cast<std::uint16_t>(colon == std::string::npos ? 80 : std::atoi(authority.substr(colon + 1).c_str()));
    return !host.empty() && port != 0;
}

bool postEvent(const Options& options,
               const std::string& boxes,
               int width,
               int height,
               int confidence,
               const std::string& snapshot_url,
               const std::string& crop_url) {
    std::string host;
    std::string path;
    std::uint16_t port = 0;
    if (!parseHttpUrl(options.callback, host, path, port)) return false;

    std::ostringstream payload;
    payload << "{\"deviceId\":\"" << jsonEscape(options.device_id)
            << "\",\"planId\":\"" << jsonEscape(options.plan_id)
            << "\",\"type\":\"" << jsonEscape(options.type)
            << "\",\"level\":\"重要\",\"description\":\"VideoPipe 前景检测\""
            << ",\"confidence\":" << confidence
            << ",\"boxes\":" << boxes
            << ",\"frameWidth\":" << width << ",\"frameHeight\":" << height
            << ",\"status\":\"triggered\",\"triggerSnapshotUrl\":\"" << jsonEscape(snapshot_url)
            << "\",\"triggerCropUrl\":\"" << jsonEscape(crop_url) << "\"";
    if (!options.token.empty()) payload << ",\"token\":\"" << jsonEscape(options.token) << "\"";
    payload << "}";
    const std::string body = payload.str();

    addrinfo hints{};
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_family = AF_UNSPEC;
    addrinfo* addresses = nullptr;
    const std::string port_text = std::to_string(port);
    if (getaddrinfo(host.c_str(), port_text.c_str(), &hints, &addresses) != 0) return false;
    int socket_fd = -1;
    for (auto* address = addresses; address != nullptr; address = address->ai_next) {
        socket_fd = socket(address->ai_family, address->ai_socktype, address->ai_protocol);
        if (socket_fd >= 0 && connect(socket_fd, address->ai_addr, address->ai_addrlen) == 0) break;
        if (socket_fd >= 0) close(socket_fd);
        socket_fd = -1;
    }
    freeaddrinfo(addresses);
    if (socket_fd < 0) return false;
    std::ostringstream request;
    request << "POST " << path << " HTTP/1.1\r\nHost: " << host << "\r\nContent-Type: application/json\r\n"
            << "Content-Length: " << body.size() << "\r\nConnection: close\r\n\r\n" << body;
    const std::string data = request.str();
    const auto sent = send(socket_fd, data.data(), data.size(), 0);
    char response[128]{};
    const auto received = recv(socket_fd, response, sizeof(response) - 1, 0);
    close(socket_fd);
    return sent == static_cast<ssize_t>(data.size()) && received > 0 && std::string(response).find(" 201 ") != std::string::npos;
}

class MotionDetectorNode final : public vp_nodes::vp_node {
public:
    explicit MotionDetectorNode(const Options& options) : vp_node("vms_motion_detector"), options_(options) {
        background_ = cv::createBackgroundSubtractorMOG2(80, 16.0, false);
        if (options_.type == "person") {
            hog_.setSVMDetector(cv::HOGDescriptor::getDefaultPeopleDetector());
        }
        initialized();
    }

    ~MotionDetectorNode() override { deinitialized(); }

protected:
    std::shared_ptr<vp_objects::vp_meta> handle_frame_meta(std::shared_ptr<vp_objects::vp_frame_meta> meta) override {
        cv::Mat mask;
        background_->apply(meta->frame, mask, 0.005);
        cv::threshold(mask, mask, 200, 255, cv::THRESH_BINARY);
        cv::morphologyEx(mask, mask, cv::MORPH_OPEN, cv::Mat(), cv::Point(-1, -1), 1);
        cv::dilate(mask, mask, cv::Mat(), cv::Point(-1, -1), 2);
        std::vector<std::vector<cv::Point>> contours;
        cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

        cv::Rect best;
        double best_area = 0.0;
        if (options_.type == "person" && meta->frame_index % 5 == 0) {
            std::vector<cv::Rect> people;
            std::vector<double> weights;
            hog_.detectMultiScale(meta->frame, people, weights, 0.0, cv::Size(8, 8), cv::Size(32, 32), 1.05, 2.0, false);
            for (const auto& rect : people) {
                if (rect.area() > best_area) {
                    best = rect;
                    best_area = rect.area();
                }
            }
        }
        for (const auto& contour : contours) {
            const cv::Rect rect = cv::boundingRect(contour);
            const double area = static_cast<double>(rect.area());
            if (area > best_area && area >= (meta->frame.cols * meta->frame.rows * 0.002)) {
                best = rect;
                best_area = area;
            }
        }
        if (best_area > 0.0) {
            meta->targets.push_back(std::make_shared<vp_objects::vp_frame_target>(
                best.x, best.y, best.width, best.height, 0, 0.85F, meta->frame_index, meta->channel_index, options_.type));
            if (std::chrono::steady_clock::now() - last_event_ > std::chrono::seconds(1)) {
                std::ostringstream boxes;
                boxes << "[{\"x\":" << static_cast<double>(best.x) / meta->frame.cols
                      << ",\"y\":" << static_cast<double>(best.y) / meta->frame.rows
                      << ",\"width\":" << static_cast<double>(best.width) / meta->frame.cols
                      << ",\"height\":" << static_cast<double>(best.height) / meta->frame.rows
                      << ",\"label\":\"" << jsonEscape(options_.type) << "\",\"confidence\":85}]";
                const std::string file_name = "vp-" + options_.device_id + "-" + std::to_string(meta->frame_index) + ".jpg";
                const auto evidence_dir = std::filesystem::path("data") / "intelligence_evidence";
                std::error_code fs_error;
                std::filesystem::create_directories(evidence_dir, fs_error);
                const auto evidence_path = evidence_dir / file_name;
                const bool image_saved = !fs_error && cv::imwrite(evidence_path.string(), meta->frame,
                    {cv::IMWRITE_JPEG_QUALITY, 82});
                const std::string snapshot_url = image_saved ? "/api/intelligence/evidence/" + file_name : std::string{};
                const int pad_x = std::max(12, best.width / 5);
                const int pad_y = std::max(12, best.height / 5);
                const cv::Rect frame_bounds(0, 0, meta->frame.cols, meta->frame.rows);
                const cv::Rect expanded(best.x - pad_x, best.y - pad_y,
                                        best.width + pad_x * 2, best.height + pad_y * 2);
                const cv::Rect crop_rect = expanded & frame_bounds;
                const std::string crop_file_name = "vp-" + options_.device_id + "-" + std::to_string(meta->frame_index) + "-target.jpg";
                const bool crop_saved = !fs_error && crop_rect.area() > 0 && cv::imwrite(
                    (evidence_dir / crop_file_name).string(), meta->frame(crop_rect), {cv::IMWRITE_JPEG_QUALITY, 88});
                const std::string crop_url = crop_saved ? "/api/intelligence/evidence/" + crop_file_name : std::string{};
                if (postEvent(options_, boxes.str(), meta->frame.cols, meta->frame.rows, 85, snapshot_url, crop_url)) {
                    std::cout << "VideoPipe event sent: frame=" << meta->frame_index << " box=" << best.x << ',' << best.y << '\n';
                }
                last_event_ = std::chrono::steady_clock::now();
            }
        }
        return meta;
    }

private:
    Options options_;
    cv::Ptr<cv::BackgroundSubtractor> background_;
    cv::HOGDescriptor hog_;
    std::chrono::steady_clock::time_point last_event_{};
};

}  // namespace

int main(int argc, char** argv) {
    Options options;
    if (!parseOptions(argc, argv, options)) return argc > 1 ? 2 : 0;
    std::signal(SIGINT, stopRuntime);
    std::signal(SIGTERM, stopRuntime);
    VP_SET_LOG_LEVEL(vp_utils::vp_log_level::WARN);
    vp_utils::vp_logger::get_logger().log_dir = "/tmp/vms-videopipe";
    vp_utils::vp_logger::get_logger().log_to_file = false;
    VP_LOGGER_INIT();

    cv::VideoCapture capture;
    if (!capture.open(options.url, cv::CAP_FFMPEG)) {
        std::cerr << "VideoPipe cannot open RTSP source: " << options.url << '\n';
        return 3;
    }
    auto source = std::make_shared<vp_nodes::vp_app_src_node>("vms_rtsp_source", 0);
    auto detector = std::make_shared<MotionDetectorNode>(options);
    auto sink = std::make_shared<vp_nodes::vp_app_des_node>("vms_event_sink", 0);
    detector->attach_to({source});
    sink->attach_to({detector});
    source->start();
    cv::Mat frame;
    while (g_running && capture.read(frame) && !frame.empty()) {
        source->push_frames({frame});
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
    }
    source->stop();
    detector->detach_recursively();
    std::cout << "VideoPipe runtime stopped for " << options.device_id << '\n';
    return 0;
}
