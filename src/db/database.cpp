#include "vms_lite/database.hpp"

#include "vms_lite/utils.hpp"

#include <sqlite3.h>

namespace vms_lite {

Database::~Database() {
    close();
}

bool Database::open(const std::string& path) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (db_ != nullptr) {
        return true;
    }

    if (!ensureParentDirectory(path)) {
        return false;
    }

    if (sqlite3_open(path.c_str(), &db_) != SQLITE_OK) {
        logError(std::string("Failed to open SQLite database: ") + sqlite3_errmsg(db_));
        sqlite3_close(db_);
        db_ = nullptr;
        return false;
    }

    sqlite3_busy_timeout(db_, 3000);
    return true;
}

void Database::close() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (db_ != nullptr) {
        sqlite3_close(db_);
        db_ = nullptr;
    }
}

bool Database::initialize() {
    static constexpr const char* kSchema = R"SQL(
CREATE TABLE IF NOT EXISTS devices (
    id INTEGER PRIMARY KEY,
    device_id TEXT UNIQUE NOT NULL,
    name TEXT,
    protocol TEXT DEFAULT 'gb28181',
    ip TEXT,
    port INTEGER,
    rtsp_url TEXT,
    status INTEGER DEFAULT 0,
    register_time INTEGER,
    last_keepalive INTEGER
);

CREATE TABLE IF NOT EXISTS channels (
    id INTEGER PRIMARY KEY,
    device_id INTEGER,
    channel_id TEXT UNIQUE,
    name TEXT,
    status INTEGER DEFAULT 0,
    FOREIGN KEY(device_id) REFERENCES devices(id)
);

CREATE TABLE IF NOT EXISTS configs (
    key TEXT PRIMARY KEY,
    value TEXT
);
)SQL";

    if (!exec(kSchema)) {
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    struct ColumnMigration {
        const char* name;
        const char* sql;
    };

    const ColumnMigration migrations[] = {
        {"protocol", "ALTER TABLE devices ADD COLUMN protocol TEXT DEFAULT 'gb28181';"},
        {"rtsp_url", "ALTER TABLE devices ADD COLUMN rtsp_url TEXT;"},
    };

    for (const auto& migration : migrations) {
        if (columnExistsLocked("devices", migration.name)) {
            continue;
        }

        char* error = nullptr;
        const int rc = sqlite3_exec(db_, migration.sql, nullptr, nullptr, &error);
        if (rc != SQLITE_OK) {
            logError(std::string("SQLite migration failed: ") + (error == nullptr ? "unknown" : error));
            sqlite3_free(error);
            return false;
        }
    }

    return true;
}

bool Database::upsertDevice(const Device& device) {
    std::lock_guard<std::mutex> lock(mutex_);
    static constexpr const char* kSql = R"SQL(
INSERT INTO devices(device_id, name, protocol, ip, port, rtsp_url, status, register_time, last_keepalive)
VALUES(?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9)
ON CONFLICT(device_id) DO UPDATE SET
    name=excluded.name,
    protocol=excluded.protocol,
    ip=excluded.ip,
    port=excluded.port,
    rtsp_url=excluded.rtsp_url,
    status=excluded.status,
    register_time=excluded.register_time,
    last_keepalive=excluded.last_keepalive;
)SQL";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, kSql, -1, &stmt, nullptr) != SQLITE_OK) {
        logError(std::string("Failed to prepare upsertDevice: ") + sqlite3_errmsg(db_));
        return false;
    }

    sqlite3_bind_text(stmt, 1, device.device_id.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, device.name.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, device.protocol.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, device.ip.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 5, device.port);
    sqlite3_bind_text(stmt, 6, device.rtsp_url.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 7, device.online ? 1 : 0);
    sqlite3_bind_int64(stmt, 8, device.register_time);
    sqlite3_bind_int64(stmt, 9, device.last_keepalive);

    const bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    if (!ok) {
        logError(std::string("Failed to upsert device: ") + sqlite3_errmsg(db_));
    }
    sqlite3_finalize(stmt);
    return ok;
}

bool Database::deleteDevice(const std::string& device_id) {
    std::lock_guard<std::mutex> lock(mutex_);

    static constexpr const char* kDeleteChannels =
        "DELETE FROM channels WHERE device_id IN (SELECT id FROM devices WHERE device_id=?1);";
    static constexpr const char* kDeleteDevice = "DELETE FROM devices WHERE device_id=?1;";

    char* error = nullptr;
    if (sqlite3_exec(db_, "BEGIN IMMEDIATE;", nullptr, nullptr, &error) != SQLITE_OK) {
        logError(std::string("SQLite begin failed: ") + (error == nullptr ? "unknown" : error));
        sqlite3_free(error);
        return false;
    }

    auto runDelete = [this, &device_id](const char* sql) {
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) {
            return false;
        }
        sqlite3_bind_text(stmt, 1, device_id.c_str(), -1, SQLITE_TRANSIENT);
        const bool ok = sqlite3_step(stmt) == SQLITE_DONE;
        sqlite3_finalize(stmt);
        return ok;
    };

    const bool ok = runDelete(kDeleteChannels) && runDelete(kDeleteDevice);
    if (ok) {
        sqlite3_exec(db_, "COMMIT;", nullptr, nullptr, nullptr);
    } else {
        sqlite3_exec(db_, "ROLLBACK;", nullptr, nullptr, nullptr);
        logError(std::string("Failed to delete device: ") + sqlite3_errmsg(db_));
    }
    return ok;
}

bool Database::updateDeviceStatus(const std::string& device_id, bool online, std::int64_t last_keepalive) {
    std::lock_guard<std::mutex> lock(mutex_);
    static constexpr const char* kSql =
        "UPDATE devices SET status=?1, last_keepalive=?2 WHERE device_id=?3;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, kSql, -1, &stmt, nullptr) != SQLITE_OK) {
        logError(std::string("Failed to prepare updateDeviceStatus: ") + sqlite3_errmsg(db_));
        return false;
    }

    sqlite3_bind_int(stmt, 1, online ? 1 : 0);
    sqlite3_bind_int64(stmt, 2, last_keepalive);
    sqlite3_bind_text(stmt, 3, device_id.c_str(), -1, SQLITE_TRANSIENT);

    const bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    if (!ok) {
        logError(std::string("Failed to update device status: ") + sqlite3_errmsg(db_));
    }
    sqlite3_finalize(stmt);
    return ok;
}

std::vector<Device> Database::loadDevices() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<Device> devices;
    static constexpr const char* kSql =
        "SELECT device_id, COALESCE(name, ''), COALESCE(protocol, 'gb28181'), "
        "COALESCE(ip, ''), port, COALESCE(rtsp_url, ''), status, register_time, last_keepalive "
        "FROM devices ORDER BY id ASC;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, kSql, -1, &stmt, nullptr) != SQLITE_OK) {
        logError(std::string("Failed to prepare loadDevices: ") + sqlite3_errmsg(db_));
        return devices;
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Device device;
        device.device_id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        device.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        device.protocol = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        device.ip = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        device.port = static_cast<std::uint16_t>(sqlite3_column_int(stmt, 4));
        device.rtsp_url = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
        device.online = sqlite3_column_int(stmt, 6) != 0;
        device.register_time = sqlite3_column_int64(stmt, 7);
        device.last_keepalive = sqlite3_column_int64(stmt, 8);
        devices.push_back(std::move(device));
    }

    sqlite3_finalize(stmt);
    return devices;
}

bool Database::exec(const char* sql) {
    std::lock_guard<std::mutex> lock(mutex_);
    char* error = nullptr;
    const int rc = sqlite3_exec(db_, sql, nullptr, nullptr, &error);
    if (rc != SQLITE_OK) {
        logError(std::string("SQLite exec failed: ") + (error == nullptr ? "unknown" : error));
        sqlite3_free(error);
        return false;
    }
    return true;
}

bool Database::columnExistsLocked(const char* table, const char* column) const {
    std::string sql = "PRAGMA table_info(" + std::string(table) + ");";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    bool found = false;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const auto* name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        if (name != nullptr && std::string(name) == column) {
            found = true;
            break;
        }
    }

    sqlite3_finalize(stmt);
    return found;
}

}  // namespace vms_lite
