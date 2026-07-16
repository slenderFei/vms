#pragma once

#include "vms_lite/database.hpp"
#include "vms_lite/types.hpp"

#include <array>
#include <memory>
#include <mutex>
#include <optional>
#include <vector>

namespace vms_lite {

class DeviceManager {
public:
    DeviceManager(std::size_t max_devices, std::shared_ptr<Database> database);

    bool loadFromDatabase();
    bool registerDevice(const std::string& device_id,
                        const std::string& ip,
                        std::uint16_t port,
                        const std::string& name = {});
    bool addDevice(const Device& device);
    bool deleteDevice(const std::string& device_id);
    bool updateKeepalive(const std::string& device_id);
    bool unregisterDevice(const std::string& device_id);
    void checkKeepalive(int timeout_seconds);

    std::optional<Device> findDevice(const std::string& device_id) const;
    std::vector<Device> listDevices() const;
    std::size_t totalCount() const;
    std::size_t onlineCount() const;

private:
    struct DeviceSlot {
        bool used{false};
        Device device;
    };

    DeviceSlot* findSlotLocked(const std::string& device_id);
    const DeviceSlot* findSlotLocked(const std::string& device_id) const;
    DeviceSlot* firstFreeSlotLocked();

    std::array<DeviceSlot, kMaxDevices> devices_{};
    std::size_t max_devices_{kMaxDevices};
    std::shared_ptr<Database> database_;
    mutable std::mutex mutex_;
};

}  // namespace vms_lite
