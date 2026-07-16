#include "vms_lite/device_manager.hpp"

#include "vms_lite/utils.hpp"

#include <algorithm>

namespace vms_lite {

DeviceManager::DeviceManager(std::size_t max_devices, std::shared_ptr<Database> database)
    : max_devices_(std::min(max_devices, kMaxDevices)), database_(std::move(database)) {}

bool DeviceManager::loadFromDatabase() {
    if (!database_) {
        return true;
    }

    const auto devices = database_->loadDevices();
    std::lock_guard<std::mutex> lock(mutex_);
    std::size_t index = 0;
    for (const auto& device : devices) {
        if (index >= max_devices_) {
            break;
        }
        devices_[index].used = true;
        devices_[index].device = device;
        devices_[index].device.protocol = toLower(device.protocol.empty() ? "gb28181" : device.protocol);
        devices_[index].device.online = devices_[index].device.protocol == "rtsp" ? true : false;
        ++index;
    }

    return true;
}

bool DeviceManager::registerDevice(const std::string& device_id,
                                   const std::string& ip,
                                   std::uint16_t port,
                                   const std::string& name) {
    if (device_id.empty()) {
        return false;
    }

    Device device;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        DeviceSlot* slot = findSlotLocked(device_id);
        if (slot == nullptr) {
            slot = firstFreeSlotLocked();
            if (slot == nullptr) {
                logWarn("Device capacity reached, rejected register: " + device_id);
                return false;
            }
            slot->used = true;
            slot->device.device_id = device_id;
            slot->device.register_time = unixTime();
        }

        slot->device.name = name.empty() ? device_id : name;
        slot->device.protocol = "gb28181";
        slot->device.ip = ip;
        slot->device.port = port;
        slot->device.rtsp_url.clear();
        slot->device.online = true;
        slot->device.last_keepalive = unixTime();
        device = slot->device;
    }

    if (database_) {
        database_->upsertDevice(device);
    }

    logInfo("Device online: " + device_id + " " + ip + ":" + std::to_string(port));
    return true;
}

bool DeviceManager::addDevice(const Device& input) {
    if (input.device_id.empty()) {
        return false;
    }

    Device device = input;
    device.protocol = toLower(device.protocol.empty() ? "gb28181" : device.protocol);
    device.name = device.name.empty() ? device.device_id : device.name;
    device.online = true;

    const auto now = unixTime();
    {
        std::lock_guard<std::mutex> lock(mutex_);
        DeviceSlot* slot = findSlotLocked(device.device_id);
        if (slot == nullptr) {
            slot = firstFreeSlotLocked();
            if (slot == nullptr) {
                logWarn("Device capacity reached, rejected add: " + device.device_id);
                return false;
            }
            slot->used = true;
            slot->device.device_id = device.device_id;
            slot->device.register_time = now;
        } else if (slot->device.register_time <= 0) {
            slot->device.register_time = now;
        }

        slot->device.name = device.name;
        slot->device.protocol = device.protocol;
        slot->device.ip = device.ip;
        slot->device.port = device.port;
        slot->device.rtsp_url = device.rtsp_url;
        slot->device.online = device.online;
        slot->device.last_keepalive = now;
        device = slot->device;
    }

    if (database_) {
        database_->upsertDevice(device);
    }

    logInfo("Device added: " + device.device_id + " protocol=" + device.protocol);
    return true;
}

bool DeviceManager::deleteDevice(const std::string& device_id) {
    bool removed = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        DeviceSlot* slot = findSlotLocked(device_id);
        if (slot == nullptr) {
            return false;
        }
        slot->used = false;
        slot->device = {};
        removed = true;
    }

    if (removed && database_) {
        database_->deleteDevice(device_id);
    }

    logInfo("Device deleted: " + device_id);
    return removed;
}

bool DeviceManager::updateKeepalive(const std::string& device_id) {
    Device device;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        DeviceSlot* slot = findSlotLocked(device_id);
        if (slot == nullptr) {
            return false;
        }
        slot->device.online = true;
        slot->device.last_keepalive = unixTime();
        device = slot->device;
    }

    if (database_) {
        database_->updateDeviceStatus(device_id, true, device.last_keepalive);
    }
    return true;
}

bool DeviceManager::unregisterDevice(const std::string& device_id) {
    std::int64_t last_seen = unixTime();
    {
        std::lock_guard<std::mutex> lock(mutex_);
        DeviceSlot* slot = findSlotLocked(device_id);
        if (slot == nullptr) {
            return false;
        }
        slot->device.online = false;
        slot->device.last_keepalive = last_seen;
    }

    if (database_) {
        database_->updateDeviceStatus(device_id, false, last_seen);
    }

    logInfo("Device offline: " + device_id);
    return true;
}

void DeviceManager::checkKeepalive(int timeout_seconds) {
    std::vector<std::string> expired;
    const auto now = unixTime();

    {
        std::lock_guard<std::mutex> lock(mutex_);
        for (std::size_t i = 0; i < max_devices_; ++i) {
            auto& slot = devices_[i];
            if (!slot.used || !slot.device.online) {
                continue;
            }
            if (toLower(slot.device.protocol) == "rtsp") {
                continue;
            }

            if (now - slot.device.last_keepalive > timeout_seconds) {
                slot.device.online = false;
                expired.push_back(slot.device.device_id);
            }
        }
    }

    for (const auto& device_id : expired) {
        if (database_) {
            database_->updateDeviceStatus(device_id, false, now);
        }
        logWarn("Device keepalive timeout: " + device_id);
    }
}

std::optional<Device> DeviceManager::findDevice(const std::string& device_id) const {
    std::lock_guard<std::mutex> lock(mutex_);
    const DeviceSlot* slot = findSlotLocked(device_id);
    if (slot == nullptr) {
        return std::nullopt;
    }
    return slot->device;
}

std::vector<Device> DeviceManager::listDevices() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<Device> devices;
    devices.reserve(max_devices_);
    for (std::size_t i = 0; i < max_devices_; ++i) {
        if (devices_[i].used) {
            devices.push_back(devices_[i].device);
        }
    }
    return devices;
}

std::size_t DeviceManager::totalCount() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<std::size_t>(std::count_if(devices_.begin(), devices_.begin() + max_devices_, [](const auto& slot) {
        return slot.used;
    }));
}

std::size_t DeviceManager::onlineCount() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<std::size_t>(std::count_if(devices_.begin(), devices_.begin() + max_devices_, [](const auto& slot) {
        return slot.used && slot.device.online;
    }));
}

DeviceManager::DeviceSlot* DeviceManager::findSlotLocked(const std::string& device_id) {
    for (std::size_t i = 0; i < max_devices_; ++i) {
        if (devices_[i].used && devices_[i].device.device_id == device_id) {
            return &devices_[i];
        }
    }
    return nullptr;
}

const DeviceManager::DeviceSlot* DeviceManager::findSlotLocked(const std::string& device_id) const {
    for (std::size_t i = 0; i < max_devices_; ++i) {
        if (devices_[i].used && devices_[i].device.device_id == device_id) {
            return &devices_[i];
        }
    }
    return nullptr;
}

DeviceManager::DeviceSlot* DeviceManager::firstFreeSlotLocked() {
    for (std::size_t i = 0; i < max_devices_; ++i) {
        if (!devices_[i].used) {
            return &devices_[i];
        }
    }
    return nullptr;
}

}  // namespace vms_lite
