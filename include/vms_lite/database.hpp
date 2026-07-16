#pragma once

#include "vms_lite/types.hpp"

#include <mutex>
#include <string>
#include <vector>

struct sqlite3;

namespace vms_lite {

class Database {
public:
    Database() = default;
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    bool open(const std::string& path);
    void close();

    bool initialize();
    bool upsertDevice(const Device& device);
    bool deleteDevice(const std::string& device_id);
    bool updateDeviceStatus(const std::string& device_id, bool online, std::int64_t last_keepalive);
    std::vector<Device> loadDevices();

private:
    bool exec(const char* sql);
    bool columnExistsLocked(const char* table, const char* column) const;

    sqlite3* db_{nullptr};
    std::mutex mutex_;
};

}  // namespace vms_lite
