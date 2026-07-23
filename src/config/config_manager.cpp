#include "vms_lite/config_manager.hpp"

#include "vms_lite/utils.hpp"

#include <fstream>

namespace vms_lite {

bool ConfigManager::load(const std::string& path) {
    values_.clear();
    setDefaults();
    path_ = path;

    std::ifstream in(path);
    if (!in) {
        logWarn("Config file not found, using defaults: " + path);
        return true;
    }

    std::string section;
    std::string line;
    std::size_t line_no = 0;

    while (std::getline(in, line)) {
        ++line_no;
        line = trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';') {
            continue;
        }

        if (line.front() == '[' && line.back() == ']') {
            section = toLower(trim(std::string_view(line).substr(1, line.size() - 2)));
            continue;
        }

        const std::size_t pos = line.find('=');
        if (pos == std::string::npos) {
            logWarn("Ignoring invalid config line " + std::to_string(line_no));
            continue;
        }

        const std::string key = toLower(trim(std::string_view(line).substr(0, pos)));
        std::string value = trim(std::string_view(line).substr(pos + 1));
        const std::size_t comment = value.find(" #");
        if (comment != std::string::npos) {
            value = trim(std::string_view(value).substr(0, comment));
        }

        const std::string full_key = section.empty() ? key : section + "." + key;
        values_[full_key] = value;
    }

    return true;
}

std::string ConfigManager::getString(const std::string& key, const std::string& default_value) const {
    return getRaw(toLower(key)).value_or(default_value);
}

int ConfigManager::getInt(const std::string& key, int default_value) const {
    const auto raw = getRaw(toLower(key));
    if (!raw) {
        return default_value;
    }

    try {
        return std::stoi(*raw);
    } catch (const std::exception&) {
        return default_value;
    }
}

bool ConfigManager::getBool(const std::string& key, bool default_value) const {
    const auto raw = getRaw(toLower(key));
    if (!raw) {
        return default_value;
    }

    const std::string value = toLower(trim(*raw));
    if (value == "1" || value == "true" || value == "yes" || value == "on") {
        return true;
    }
    if (value == "0" || value == "false" || value == "no" || value == "off") {
        return false;
    }
    return default_value;
}

std::optional<std::string> ConfigManager::getRaw(const std::string& key) const {
    const auto it = values_.find(key);
    if (it == values_.end()) {
        return std::nullopt;
    }
    return it->second;
}

void ConfigManager::setDefaults() {
    values_["server.http_port"] = "8080";
    values_["server.max_devices"] = "20";
    values_["server.max_streams"] = "10";
    values_["server.map_positions_path"] = "./data/map_positions.json";
    values_["server.cascade_config_path"] = "./data/cascade.json";
    values_["server.intelligence_config_path"] = "./data/intelligence.json";
    values_["server.intelligence_events_path"] = "./data/intelligence_events.ndjson";
    values_["server.intelligence_event_retention"] = "2000";
    values_["server.intelligence_evidence_retention_days"] = "7";
    values_["server.videopipe_runtime_path"] = "./build/vms-videopipe";

    values_["sip.server_id"] = "34020000002000000001";
    values_["sip.server_domain"] = "3402000000";
    values_["sip.server_ip"] = "0.0.0.0";
    values_["sip.public_ip"] = "127.0.0.1";
    values_["sip.server_port"] = "5060";
    values_["sip.expires"] = "3600";

    values_["stream.mediamtx_rtsp_url"] = "rtsp://127.0.0.1:8554";
    values_["stream.mediamtx_publish_url"] = "";
    values_["stream.mediamtx_hls_url"] = "http://127.0.0.1:8888";
    values_["stream.mediamtx_rtmp_url"] = "rtmp://127.0.0.1:1935";
    values_["stream.mediamtx_webrtc_url"] = "http://127.0.0.1:8889";
    values_["stream.flv_url_base"] = "/flv";
    values_["stream.local_hls_dir"] = "./data/hls";
    values_["stream.rtp_port_start"] = "10000";
    values_["stream.rtp_port_end"] = "10020";
    values_["stream.stream_timeout"] = "300";
    values_["stream.forward_enabled"] = "false";
    values_["stream.forward_host"] = "127.0.0.1";
    values_["stream.forward_port"] = "0";
    values_["stream.ffmpeg_enabled"] = "true";
    values_["stream.ffmpeg_bin"] = "ffmpeg";
    values_["stream.ffmpeg_input_host"] = "0.0.0.0";
    values_["stream.rtsp_transport"] = "tcp";
    values_["stream.pusher_startup_check_ms"] = "10000";

    values_["database.db_path"] = "./data/vms-lite.db";
    values_["device.keepalive_timeout"] = "180";
}

}  // namespace vms_lite
