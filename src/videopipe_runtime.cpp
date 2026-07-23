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
#include <algorithm>
#include <cmath>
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
#include <vector>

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
    std::string pipeline_id;
    std::vector<std::string> pipeline_stages;
    std::string type{"motion"};
    std::string url;
    std::string callback;
    std::string token;
    int confidence{70};
    int region_overlap{20};
    int tracking_frames{15};
    int cooldown_seconds{30};
    std::vector<cv::Point2f> roi;
    std::vector<cv::Point2f> tripwire;
    int tripwire_count{0};
    bool record_enabled{false};
    int record_max_seconds{60};
};

std::vector<cv::Point2f> parseRoi(const std::string& value) {
    std::vector<cv::Point2f> points;
    std::stringstream input(value);
    std::string item;
    while (std::getline(input, item, ';')) {
        const auto comma = item.find(',');
        if (comma == std::string::npos) continue;
        try {
            const float x = std::stof(item.substr(0, comma));
            const float y = std::stof(item.substr(comma + 1));
            if (std::isfinite(x) && std::isfinite(y)) points.emplace_back(x, y);
        } catch (...) {
            continue;
        }
    }
    return points.size() >= 2 ? points : std::vector<cv::Point2f>{};
}

std::vector<std::string> parsePipelineStages(const std::string& value) {
    std::vector<std::string> stages;
    std::stringstream input(value);
    std::string stage;
    while (std::getline(input, stage, ',')) {
        if (!stage.empty()) stages.push_back(stage);
    }
    return stages;
}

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
        else if (key == "--pipeline-id") options.pipeline_id = value;
        else if (key == "--pipeline-stages") options.pipeline_stages = parsePipelineStages(value);
        else if (key == "--type") options.type = value;
        else if (key == "--url") options.url = value;
        else if (key == "--callback") options.callback = value;
        else if (key == "--token") options.token = value;
        else if (key == "--confidence") options.confidence = std::atoi(value.c_str());
        else if (key == "--region-overlap") options.region_overlap = std::atoi(value.c_str());
        else if (key == "--tracking-frames") options.tracking_frames = std::atoi(value.c_str());
        else if (key == "--cooldown") options.cooldown_seconds = std::atoi(value.c_str());
        else if (key == "--roi") options.roi = parseRoi(value);
        else if (key == "--tripwire") options.tripwire = parseRoi(value);
        else if (key == "--record-enabled") options.record_enabled = value == "1" || value == "true";
        else if (key == "--record-max") options.record_max_seconds = std::atoi(value.c_str());
        else return false;
    }
    options.confidence = std::clamp(options.confidence, 1, 100);
    options.region_overlap = std::clamp(options.region_overlap, 0, 100);
    options.tracking_frames = std::clamp(options.tracking_frames, 0, 300);
    options.cooldown_seconds = std::clamp(options.cooldown_seconds, 0, 3600);
    options.record_max_seconds = std::clamp(options.record_max_seconds, 1, 60);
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
               const std::string& crop_url,
               std::uint64_t frame_index,
               bool realtime = false,
               const std::string& video_url = {},
               const std::string& recovery_snapshot_url = {},
               const std::string& status = "triggered") {
    std::string host;
    std::string path;
    std::uint16_t port = 0;
    if (!parseHttpUrl(options.callback, host, path, port)) return false;

    std::ostringstream payload;
    payload << "{\"deviceId\":\"" << jsonEscape(options.device_id)
            << "\",\"planId\":\"" << jsonEscape(options.plan_id)
            << "\",\"pipelineId\":\"" << jsonEscape(options.pipeline_id)
            << "\",\"type\":\"" << jsonEscape(options.type)
            << "\",\"level\":\"重要\",\"description\":\"VideoPipe "
            << (options.type == "person" ? "HOG 人员检测" : "前景运动检测") << "\""
            << ",\"confidence\":" << confidence
            << ",\"frameIndex\":" << frame_index
            << ",\"boxes\":" << boxes
            << ",\"frameWidth\":" << width << ",\"frameHeight\":" << height
            << ",\"tripwireCount\":" << options.tripwire_count
            << ",\"status\":\"" << status << "\",\"triggerSnapshotUrl\":\"" << jsonEscape(snapshot_url)
            << "\",\"triggerCropUrl\":\"" << jsonEscape(crop_url)
            << "\",\"recoverySnapshotUrl\":\"" << jsonEscape(recovery_snapshot_url)
            << "\",\"videoUrl\":\"" << jsonEscape(video_url) << "\"";
    if (realtime) payload << ",\"realtime\":true";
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
    const char* expected_status = realtime ? " 200 " : " 201 ";
    return sent == static_cast<ssize_t>(data.size()) && received > 0 && std::string(response).find(expected_status) != std::string::npos;
}

class MotionDetectorNode final : public vp_nodes::vp_node {
public:
    explicit MotionDetectorNode(const Options& options) : vp_node("vms_detector"), options_(options) {
        background_ = cv::createBackgroundSubtractorMOG2(80, 16.0, false);
        if (options_.type == "person") {
            hog_.setSVMDetector(cv::HOGDescriptor::getDefaultPeopleDetector());
        }
        initialized();
    }

    ~MotionDetectorNode() override { deinitialized(); }

protected:
    std::shared_ptr<vp_objects::vp_meta> handle_frame_meta(std::shared_ptr<vp_objects::vp_frame_meta> meta) override {
        cv::Rect best;
        double best_area = 0.0;
        double best_score = 0.0;
        bool detected = false;
        const bool detector_sampled = options_.type != "person" || meta->frame_index % 5 == 0;
        cv::Mat person_motion;
        if (options_.type == "person" && background_) {
            background_->apply(meta->frame, person_motion, 0.005);
            cv::threshold(person_motion, person_motion, 200, 255, cv::THRESH_BINARY);
            cv::morphologyEx(person_motion, person_motion, cv::MORPH_OPEN, cv::Mat(), cv::Point(-1, -1), 1);
            cv::dilate(person_motion, person_motion, cv::Mat(), cv::Point(-1, -1), 1);
        }
        if (options_.type == "person" && detector_sampled) {
            const double detector_scale = meta->frame.cols >= 960 ? 0.5 : 1.0;
            cv::Mat detector_frame;
            if (detector_scale < 1.0) {
                cv::resize(meta->frame, detector_frame, cv::Size(), detector_scale, detector_scale, cv::INTER_AREA);
            } else {
                detector_frame = meta->frame;
            }
            std::vector<cv::Rect> people;
            std::vector<double> weights;
            hog_.detectMultiScale(detector_frame, people, weights, 0.0, cv::Size(8, 8), cv::Size(32, 32), 1.05, 2.0, false);
            for (std::size_t index = 0; index < people.size(); ++index) {
                const auto& detected_rect = people[index];
                const cv::Rect rect(
                    static_cast<int>(std::lround(detected_rect.x / detector_scale)),
                    static_cast<int>(std::lround(detected_rect.y / detector_scale)),
                    static_cast<int>(std::lround(detected_rect.width / detector_scale)),
                    static_cast<int>(std::lround(detected_rect.height / detector_scale)));
                const double score = index < weights.size() ? weights[index] : 0.0;
                // HOG's default people detector is prone to chair, monitor and
                // cable false positives; require both a stronger score and
                // meaningful motion before publishing a person target.
                const double required_score = std::clamp(options_.confidence / 100.0 + 0.05, 0.65, 0.95);
                if (score < required_score ||
                    !plausiblePerson(rect, meta->frame.size()) || !insideRoi(rect, meta->frame.size()) ||
                    !hasMotionSupport(rect, person_motion, meta->frame_index)) continue;
                if (rect.area() > best_area) {
                    best = rect;
                    best_area = rect.area();
                    best_score = score;
                    detected = true;
                }
            }
        } else if (options_.type != "person" && background_) {
            const double motion_scale = meta->frame.cols >= 1280 ? 0.5 : 1.0;
            cv::Mat motion_frame;
            if (motion_scale < 1.0) {
                cv::resize(meta->frame, motion_frame, cv::Size(), motion_scale, motion_scale, cv::INTER_AREA);
            } else {
                motion_frame = meta->frame;
            }
            cv::Mat mask;
            background_->apply(motion_frame, mask, 0.005);
            cv::threshold(mask, mask, 200, 255, cv::THRESH_BINARY);
            cv::morphologyEx(mask, mask, cv::MORPH_OPEN, cv::Mat(), cv::Point(-1, -1), 1);
            cv::dilate(mask, mask, cv::Mat(), cv::Point(-1, -1), 2);
            std::vector<std::vector<cv::Point>> contours;
            cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
            for (const auto& contour : contours) {
                const cv::Rect detected_rect = cv::boundingRect(contour);
                const cv::Rect rect(
                    static_cast<int>(std::lround(detected_rect.x / motion_scale)),
                    static_cast<int>(std::lround(detected_rect.y / motion_scale)),
                    static_cast<int>(std::lround(detected_rect.width / motion_scale)),
                    static_cast<int>(std::lround(detected_rect.height / motion_scale)));
                const double area = static_cast<double>(rect.area());
                if (area > best_area && area >= (meta->frame.cols * meta->frame.rows * 0.002) && insideRoi(rect, meta->frame.size())) {
                    best = rect;
                    best_area = area;
                    best_score = 1.0;
                    detected = true;
                }
            }
        }
        const auto now = std::chrono::steady_clock::now();
        if (detector_sampled && now - last_realtime_post_ >= std::chrono::milliseconds(100)) {
            std::ostringstream realtime_boxes;
            if (detected) {
                const int realtime_confidence = options_.type == "person"
                    ? std::clamp(static_cast<int>(std::lround(45.0 + best_score * 35.0)), 1, 95)
                    : std::clamp(options_.confidence, 1, 100);
                realtime_boxes << "[{\"x\":" << static_cast<double>(best.x) / meta->frame.cols
                    << ",\"y\":" << static_cast<double>(best.y) / meta->frame.rows
                    << ",\"width\":" << static_cast<double>(best.width) / meta->frame.cols
                    << ",\"height\":" << static_cast<double>(best.height) / meta->frame.rows
                    << ",\"label\":\"" << jsonEscape(options_.type) << "\",\"confidence\":" << realtime_confidence << "}]";
                postEvent(options_, realtime_boxes.str(), meta->frame.cols, meta->frame.rows, realtime_confidence,
                          {}, {}, meta->frame_index, true);
            } else {
                postEvent(options_, "[]", meta->frame.cols, meta->frame.rows, 0, {}, {}, meta->frame_index, true);
            }
            last_realtime_post_ = now;
        }
        if (detector_sampled) {
            if (detected && sameTarget(best) && meta->frame_index - last_detection_frame_ <= 15) {
                ++consecutive_hits_;
            } else if (detected) {
                consecutive_hits_ = 1;
            } else {
                consecutive_hits_ = 0;
            }
        }
        if (detected) {
            last_target_ = best;
            last_detection_frame_ = meta->frame_index;
        }
        writeRecordingFrame(meta->frame, detected ? best : last_target_);
        if (options_.type == "intrusion" && was_detected_ && !detected && !recovery_sent_) {
            const std::string recovery_name = "vp-" + options_.device_id + "-" + std::to_string(meta->frame_index) + "-recovery.jpg";
            const auto recovery_path = (std::filesystem::path("data") / "intelligence_evidence" / recovery_name);
            std::error_code recovery_error;
            std::filesystem::create_directories(recovery_path.parent_path(), recovery_error);
            const bool saved = !recovery_error && cv::imwrite(recovery_path.string(), meta->frame, {cv::IMWRITE_JPEG_QUALITY, 82});
            postEvent(options_, "[]", meta->frame.cols, meta->frame.rows, 0, {}, {}, meta->frame_index, false,
                      recording_url_, saved ? "/api/intelligence/evidence/" + recovery_name : std::string{}, "recovered");
            recovery_sent_ = true;
        }
        if (detected) {
            was_detected_ = true;
            recovery_sent_ = false;
        }
        const bool crossed = detected && options_.type == "line-crossing" && crossedTripwire(best, meta->frame.size());
        const int required_hits = options_.tracking_frames <= 0 ? 1 : std::max(1, (options_.tracking_frames + 4) / 5);
        if (detected && consecutive_hits_ >= required_hits && (options_.type != "line-crossing" || crossed)) {
            meta->targets.push_back(std::make_shared<vp_objects::vp_frame_target>(
                best.x, best.y, best.width, best.height, 0, static_cast<float>(std::clamp(best_score, 0.01, 0.99)), meta->frame_index, meta->channel_index, options_.type));
            if (std::chrono::steady_clock::now() - last_event_ > std::chrono::seconds(options_.cooldown_seconds)) {
                const int event_confidence = options_.type == "person"
                    ? std::clamp(static_cast<int>(std::lround(45.0 + best_score * 35.0)), 1, 95)
                    : std::clamp(options_.confidence, 1, 100);
                std::ostringstream boxes;
                boxes << "[{\"x\":" << static_cast<double>(best.x) / meta->frame.cols
                      << ",\"y\":" << static_cast<double>(best.y) / meta->frame.rows
                      << ",\"width\":" << static_cast<double>(best.width) / meta->frame.cols
                      << ",\"height\":" << static_cast<double>(best.height) / meta->frame.rows
                      << ",\"label\":\"" << jsonEscape(options_.type) << "\",\"confidence\":" << event_confidence << "}]";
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
                std::string video_url;
                if (options_.record_enabled && options_.type != "person" && options_.type != "face" && options_.type != "vehicle") {
                    video_url = startRecording(meta->frame, meta->frame_index, best);
                }
                if (postEvent(options_, boxes.str(), meta->frame.cols, meta->frame.rows, event_confidence, snapshot_url, crop_url, meta->frame_index, false, video_url)) {
                    std::cout << "VideoPipe event sent: frame=" << meta->frame_index << " box=" << best.x << ',' << best.y << '\n';
                }
                last_event_ = std::chrono::steady_clock::now();
            }
        }
        return meta;
    }

private:
    std::string startRecording(const cv::Mat& frame, std::uint64_t frame_index, const cv::Rect& target) {
        if (recording_.isOpened()) return recording_url_;
        const auto evidence_dir = std::filesystem::path("data") / "intelligence_evidence";
        std::error_code fs_error;
        std::filesystem::create_directories(evidence_dir, fs_error);
        const std::string stem = "vp-" + options_.device_id + "-" + std::to_string(frame_index);
        const auto mp4_path = evidence_dir / (stem + ".mp4");
        recording_.open(mp4_path.string(), cv::VideoWriter::fourcc('m', 'p', '4', 'v'), 15.0, frame.size(), true);
        recording_url_ = "/api/intelligence/evidence/" + mp4_path.filename().string();
        if (!recording_.isOpened()) {
            const auto avi_path = evidence_dir / (stem + ".avi");
            recording_.open(avi_path.string(), cv::VideoWriter::fourcc('M', 'J', 'P', 'G'), 15.0, frame.size(), true);
            recording_url_ = "/api/intelligence/evidence/" + avi_path.filename().string();
        }
        if (!recording_.isOpened()) {
            recording_url_.clear();
            return {};
        }
        recording_started_ = std::chrono::steady_clock::now();
        writeRecordingFrame(frame, target);
        return recording_url_;
    }

    void writeRecordingFrame(const cv::Mat& frame, const cv::Rect& target) {
        if (!recording_.isOpened() || frame.empty()) return;
        cv::Mat output = frame.clone();
        if (target.area() > 0) {
            cv::rectangle(output, target, cv::Scalar(57, 199, 255), std::max(2, output.cols / 640));
            cv::putText(output, options_.type, cv::Point(std::max(4, target.x), std::max(20, target.y - 8)),
                        cv::FONT_HERSHEY_SIMPLEX, .7, cv::Scalar(57, 199, 255), 2, cv::LINE_AA);
        }
        recording_.write(output);
        if (std::chrono::steady_clock::now() - recording_started_ >= std::chrono::seconds(options_.record_max_seconds)) {
            recording_.release();
        }
    }

    bool plausiblePerson(const cv::Rect& rect, const cv::Size& frame_size) const {
        const double frame_area = static_cast<double>(frame_size.area());
        const double area_ratio = frame_area > 0.0 ? rect.area() / frame_area : 0.0;
        const double aspect = rect.height > 0 ? static_cast<double>(rect.width) / rect.height : 0.0;
        const int border = std::max(8, static_cast<int>(std::lround(std::min(frame_size.width, frame_size.height) * 0.015)));
        const bool away_from_border = rect.x > border && rect.y > border &&
            rect.x + rect.width < frame_size.width - border && rect.y + rect.height < frame_size.height - border;
        return rect.area() > 0 && area_ratio >= 0.006 && area_ratio <= 0.55 &&
            aspect >= 0.20 && aspect <= 0.90 && away_from_border;
    }

    bool hasMotionSupport(const cv::Rect& rect, const cv::Mat& motion, std::uint64_t frame_index) const {
        if (motion.empty() || frame_index < 80) return false;
        const cv::Rect clipped = rect & cv::Rect(0, 0, motion.cols, motion.rows);
        if (clipped.area() <= 0) return false;
        const double ratio = static_cast<double>(cv::countNonZero(motion(clipped))) / clipped.area();
        return ratio >= 0.08;
    }

    bool insideRoi(const cv::Rect& rect, const cv::Size& frame_size) const {
        if (options_.roi.size() < 3) return true;
        std::vector<cv::Point> polygon;
        polygon.reserve(options_.roi.size());
        for (const auto& point : options_.roi) {
            polygon.emplace_back(static_cast<int>(std::lround(point.x * frame_size.width / 1000.0F)),
                                 static_cast<int>(std::lround(point.y * frame_size.height / 563.0F)));
        }
        cv::Mat mask(frame_size, CV_8UC1, cv::Scalar(0));
        cv::fillPoly(mask, std::vector<std::vector<cv::Point>>{polygon}, cv::Scalar(255));
        cv::Rect clipped = rect & cv::Rect(0, 0, frame_size.width, frame_size.height);
        if (clipped.area() <= 0) return false;
        const double overlap = static_cast<double>(cv::countNonZero(mask(clipped))) / rect.area() * 100.0;
        return overlap >= options_.region_overlap;
    }

    bool sameTarget(const cv::Rect& rect) const {
        if (last_target_.area() <= 0) return false;
        const cv::Rect intersection = rect & last_target_;
        const double union_area = rect.area() + last_target_.area() - intersection.area();
        return union_area > 0.0 && static_cast<double>(intersection.area()) / union_area >= 0.25;
    }

    bool crossedTripwire(const cv::Rect& rect, const cv::Size& frame_size) {
        if (options_.tripwire.size() != 2) return false;
        const cv::Point2f first = options_.tripwire[0];
        const cv::Point2f second = options_.tripwire[1];
        const cv::Point2f center(
            (static_cast<float>(rect.x) + rect.width * .5F) * 1000.0F / std::max(1, frame_size.width),
            (static_cast<float>(rect.y) + rect.height * .5F) * 563.0F / std::max(1, frame_size.height));
        const float side = (second.x - first.x) * (center.y - first.y) - (second.y - first.y) * (center.x - first.x);
        if (std::abs(side) < 12.0F) return false;
        if (last_tripwire_side_ == 0.0F) {
            last_tripwire_side_ = side;
            return false;
        }
        const bool crossed = (side > 0.0F) != (last_tripwire_side_ > 0.0F);
        if (crossed) options_.tripwire_count += side > last_tripwire_side_ ? 1 : -1;
        last_tripwire_side_ = side;
        return crossed;
    }

    Options options_;
    cv::Ptr<cv::BackgroundSubtractor> background_;
    cv::HOGDescriptor hog_;
    cv::Rect last_target_;
    int consecutive_hits_{0};
    std::uint64_t last_detection_frame_{0};
    std::chrono::steady_clock::time_point last_realtime_post_{};
    std::chrono::steady_clock::time_point last_event_{};
    float last_tripwire_side_{0.0F};
    bool was_detected_{false};
    bool recovery_sent_{false};
    cv::VideoWriter recording_;
    std::chrono::steady_clock::time_point recording_started_{};
    std::string recording_url_;
};

class PipelineStageNode final : public vp_nodes::vp_node {
public:
    explicit PipelineStageNode(const std::string& name) : vp_node(name) { initialized(); }
    ~PipelineStageNode() override { deinitialized(); }

protected:
    std::shared_ptr<vp_objects::vp_meta> handle_frame_meta(std::shared_ptr<vp_objects::vp_frame_meta> meta) override {
        return meta;
    }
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
    capture.set(cv::CAP_PROP_BUFFERSIZE, 1);
    auto source = std::make_shared<vp_nodes::vp_app_src_node>("vms_rtsp_source", 0);
    auto detector = std::make_shared<MotionDetectorNode>(options);
    auto sink = std::make_shared<vp_nodes::vp_app_des_node>("vms_event_sink", 0);
    std::vector<std::shared_ptr<vp_nodes::vp_node>> stages;
    std::shared_ptr<vp_nodes::vp_node> previous = source;
    bool detector_attached = false;
    const auto pipeline_stages = options.pipeline_stages.empty()
        ? std::vector<std::string>{"input", "detector", "tracker", "rule", "output"}
        : options.pipeline_stages;
    for (const auto& stage : pipeline_stages) {
        if (stage == "input") continue;
        if (stage == "detector") {
            detector->attach_to({previous});
            previous = detector;
            detector_attached = true;
            continue;
        }
        if (stage == "output") {
            sink->attach_to({previous});
            previous = sink;
            continue;
        }
        auto pipeline_stage = std::make_shared<PipelineStageNode>("vms_pipeline_" + stage);
        pipeline_stage->attach_to({previous});
        previous = pipeline_stage;
        stages.push_back(std::move(pipeline_stage));
    }
    if (!detector_attached) {
        detector->attach_to({previous});
        previous = detector;
        sink->attach_to({previous});
    }
    source->start();
    cv::Mat frame;
    while (g_running && capture.read(frame) && !frame.empty()) {
        source->push_frames({frame});
        // Keep the detector queue close to live time; HOG is intentionally sampled
        // at a lower rate than the camera stream to avoid accumulating stale frames.
        std::this_thread::sleep_for(std::chrono::milliseconds(70));
    }
    source->stop();
    detector->detach_recursively();
    std::cout << "VideoPipe runtime stopped for " << options.device_id << '\n';
    return 0;
}
