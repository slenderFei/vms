-- VMS数据库初始化脚本
-- PostgreSQL 12+

-- 设备表
CREATE TABLE IF NOT EXISTS devices (
    id BIGSERIAL PRIMARY KEY,
    device_id VARCHAR(20) UNIQUE NOT NULL,
    name VARCHAR(255) NOT NULL,
    manufacturer VARCHAR(100),
    model VARCHAR(100),
    firmware VARCHAR(50),
    device_type VARCHAR(20) NOT NULL,  -- IPC/NVR/DVR/Platform
    protocol VARCHAR(20) NOT NULL DEFAULT 'gb28181',  -- gb28181/rtsp/onvif/rtmp
    ip_address VARCHAR(50),
    port INTEGER,
    username VARCHAR(100),
    password VARCHAR(255),
    status VARCHAR(20) DEFAULT 'offline',  -- online/offline
    register_time TIMESTAMP,
    last_keepalive TIMESTAMP,
    parent_id BIGINT REFERENCES devices(id) ON DELETE CASCADE,
    longitude DECIMAL(10, 6),
    latitude DECIMAL(10, 6),
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX idx_device_id ON devices(device_id);
CREATE INDEX idx_device_status ON devices(status);
CREATE INDEX idx_device_type ON devices(device_type);
CREATE INDEX idx_device_protocol ON devices(protocol);

COMMENT ON TABLE devices IS '设备表';
COMMENT ON COLUMN devices.device_id IS 'GB28181设备编码(20位)';
COMMENT ON COLUMN devices.device_type IS '设备类型: IPC-网络摄像机, NVR-网络硬盘录像机, DVR-数字硬盘录像机, Platform-平台';

-- 通道表
CREATE TABLE IF NOT EXISTS channels (
    id BIGSERIAL PRIMARY KEY,
    device_id BIGINT NOT NULL REFERENCES devices(id) ON DELETE CASCADE,
    channel_id VARCHAR(20) UNIQUE NOT NULL,
    name VARCHAR(255),
    manufacturer VARCHAR(100),
    model VARCHAR(100),
    owner VARCHAR(100),
    civil_code VARCHAR(20),
    address VARCHAR(255),
    status VARCHAR(20) DEFAULT 'OFF',  -- ON/OFF
    ptz_type INTEGER DEFAULT 0,  -- 0:无 1:半球 2:球机 3:枪机
    stream_count INTEGER DEFAULT 1,
    longitude DECIMAL(10, 6),
    latitude DECIMAL(10, 6),
    parent_id VARCHAR(20),
    safety_way INTEGER DEFAULT 0,  -- 0:不支持 2:S/MIME签名 3:S/MIME加密签名 4:数字摘要
    register_way INTEGER DEFAULT 1,  -- 1:符合IETF RFC3261 2:基于口令认证 3:基于数字摘要认证
    secrecy INTEGER DEFAULT 0,  -- 保密属性: 0:不涉密 1:涉密
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX idx_channel_device ON channels(device_id);
CREATE INDEX idx_channel_id ON channels(channel_id);
CREATE INDEX idx_channel_status ON channels(status);

COMMENT ON TABLE channels IS '通道表';
COMMENT ON COLUMN channels.channel_id IS 'GB28181通道编码(20位)';

-- 录像文件表(按月分区)
CREATE TABLE IF NOT EXISTS record_files (
    id BIGSERIAL,
    channel_id VARCHAR(20) NOT NULL,
    file_name VARCHAR(255) NOT NULL,
    file_path VARCHAR(500) NOT NULL,
    file_size BIGINT,
    start_time TIMESTAMP NOT NULL,
    end_time TIMESTAMP NOT NULL,
    duration INTEGER,  -- 秒
    record_type VARCHAR(20) DEFAULT 'time',  -- time:定时录像 alarm:告警录像 manual:手动录像
    format VARCHAR(10) DEFAULT 'mp4',  -- mp4/ps/flv
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id, start_time)
) PARTITION BY RANGE (start_time);

CREATE INDEX idx_record_channel_time ON record_files(channel_id, start_time, end_time);
CREATE INDEX idx_record_type ON record_files(record_type);

COMMENT ON TABLE record_files IS '录像文件表(按月分区)';

-- 创建分区(示例: 2026年各月)
CREATE TABLE IF NOT EXISTS record_files_2026_01 PARTITION OF record_files
    FOR VALUES FROM ('2026-01-01') TO ('2026-02-01');
CREATE TABLE IF NOT EXISTS record_files_2026_02 PARTITION OF record_files
    FOR VALUES FROM ('2026-02-01') TO ('2026-03-01');
CREATE TABLE IF NOT EXISTS record_files_2026_03 PARTITION OF record_files
    FOR VALUES FROM ('2026-03-01') TO ('2026-04-01');
CREATE TABLE IF NOT EXISTS record_files_2026_04 PARTITION OF record_files
    FOR VALUES FROM ('2026-04-01') TO ('2026-05-01');
CREATE TABLE IF NOT EXISTS record_files_2026_05 PARTITION OF record_files
    FOR VALUES FROM ('2026-05-01') TO ('2026-06-01');
CREATE TABLE IF NOT EXISTS record_files_2026_06 PARTITION OF record_files
    FOR VALUES FROM ('2026-06-01') TO ('2026-07-01');
CREATE TABLE IF NOT EXISTS record_files_2026_07 PARTITION OF record_files
    FOR VALUES FROM ('2026-07-01') TO ('2026-08-01');
CREATE TABLE IF NOT EXISTS record_files_2026_08 PARTITION OF record_files
    FOR VALUES FROM ('2026-08-01') TO ('2026-09-01');
CREATE TABLE IF NOT EXISTS record_files_2026_09 PARTITION OF record_files
    FOR VALUES FROM ('2026-09-01') TO ('2026-10-01');
CREATE TABLE IF NOT EXISTS record_files_2026_10 PARTITION OF record_files
    FOR VALUES FROM ('2026-10-01') TO ('2026-11-01');
CREATE TABLE IF NOT EXISTS record_files_2026_11 PARTITION OF record_files
    FOR VALUES FROM ('2026-11-01') TO ('2026-12-01');
CREATE TABLE IF NOT EXISTS record_files_2026_12 PARTITION OF record_files
    FOR VALUES FROM ('2026-12-01') TO ('2027-01-01');

-- 级联平台表
CREATE TABLE IF NOT EXISTS cascade_platforms (
    id BIGSERIAL PRIMARY KEY,
    platform_id VARCHAR(20) UNIQUE NOT NULL,
    name VARCHAR(255) NOT NULL,
    platform_type VARCHAR(20) NOT NULL,  -- upper:上级平台 lower:下级平台
    server_ip VARCHAR(50) NOT NULL,
    server_port INTEGER NOT NULL,
    protocol VARCHAR(20) DEFAULT 'gb28181',
    username VARCHAR(100),
    password VARCHAR(255),
    status VARCHAR(20) DEFAULT 'offline',  -- online/offline
    register_time TIMESTAMP,
    last_keepalive TIMESTAMP,
    expires INTEGER DEFAULT 3600,
    enabled BOOLEAN DEFAULT true,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX idx_platform_id ON cascade_platforms(platform_id);
CREATE INDEX idx_platform_type ON cascade_platforms(platform_type);

COMMENT ON TABLE cascade_platforms IS '级联平台表';

-- 用户表
CREATE TABLE IF NOT EXISTS users (
    id BIGSERIAL PRIMARY KEY,
    username VARCHAR(50) UNIQUE NOT NULL,
    password VARCHAR(255) NOT NULL,  -- bcrypt hash
    real_name VARCHAR(100),
    email VARCHAR(100),
    phone VARCHAR(20),
    role VARCHAR(20) DEFAULT 'user',  -- admin/operator/user
    status VARCHAR(20) DEFAULT 'active',  -- active/disabled
    last_login_time TIMESTAMP,
    last_login_ip VARCHAR(50),
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX idx_username ON users(username);

COMMENT ON TABLE users IS '用户表';

-- 插入默认管理员账户(密码: admin123)
INSERT INTO users (username, password, real_name, role)
VALUES ('admin', '$2a$10$X7d3VxKvI8zOHDEm5kXYc.HlVSd6BzJ7qRvmvqKW0gxCYrPz.ZWaO', '系统管理员', 'admin')
ON CONFLICT (username) DO NOTHING;

-- 操作日志表
CREATE TABLE IF NOT EXISTS operation_logs (
    id BIGSERIAL PRIMARY KEY,
    user_id BIGINT REFERENCES users(id) ON DELETE SET NULL,
    username VARCHAR(50),
    operation VARCHAR(100) NOT NULL,
    method VARCHAR(10),  -- GET/POST/PUT/DELETE
    path VARCHAR(500),
    ip_address VARCHAR(50),
    user_agent VARCHAR(500),
    request_body TEXT,
    response_status INTEGER,
    duration INTEGER,  -- 毫秒
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX idx_log_user ON operation_logs(user_id);
CREATE INDEX idx_log_time ON operation_logs(created_at);

COMMENT ON TABLE operation_logs IS '操作日志表';

-- 告警记录表
CREATE TABLE IF NOT EXISTS alarm_records (
    id BIGSERIAL PRIMARY KEY,
    device_id BIGINT REFERENCES devices(id) ON DELETE CASCADE,
    channel_id BIGINT REFERENCES channels(id) ON DELETE CASCADE,
    alarm_type VARCHAR(50) NOT NULL,  -- motion_detect/video_loss/video_shelter等
    alarm_level VARCHAR(20) DEFAULT 'warning',  -- info/warning/error/critical
    alarm_time TIMESTAMP NOT NULL,
    description TEXT,
    snapshot_path VARCHAR(500),
    status VARCHAR(20) DEFAULT 'unhandled',  -- unhandled/handling/handled
    handler_id BIGINT REFERENCES users(id) ON DELETE SET NULL,
    handle_time TIMESTAMP,
    handle_remark TEXT,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX idx_alarm_device ON alarm_records(device_id);
CREATE INDEX idx_alarm_channel ON alarm_records(channel_id);
CREATE INDEX idx_alarm_time ON alarm_records(alarm_time);
CREATE INDEX idx_alarm_status ON alarm_records(status);

COMMENT ON TABLE alarm_records IS '告警记录表';

-- 流会话表
CREATE TABLE IF NOT EXISTS stream_sessions (
    id BIGSERIAL PRIMARY KEY,
    session_id VARCHAR(100) UNIQUE NOT NULL,
    device_id VARCHAR(20) NOT NULL,
    channel_id VARCHAR(20) NOT NULL,
    stream_type VARCHAR(20) NOT NULL,  -- realtime/playback
    protocol VARCHAR(20),  -- rtsp/rtmp/hls/flv/webrtc
    ssrc VARCHAR(20),
    rtp_port INTEGER,
    start_time TIMESTAMP NOT NULL,
    end_time TIMESTAMP,
    status VARCHAR(20) DEFAULT 'active',  -- active/stopped
    client_ip VARCHAR(50),
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX idx_session_id ON stream_sessions(session_id);
CREATE INDEX idx_session_device ON stream_sessions(device_id, channel_id);
CREATE INDEX idx_session_status ON stream_sessions(status);

COMMENT ON TABLE stream_sessions IS '流会话表';

-- 系统配置表
CREATE TABLE IF NOT EXISTS system_configs (
    id BIGSERIAL PRIMARY KEY,
    config_key VARCHAR(100) UNIQUE NOT NULL,
    config_value TEXT,
    config_type VARCHAR(20) DEFAULT 'string',  -- string/number/boolean/json
    description VARCHAR(500),
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX idx_config_key ON system_configs(config_key);

COMMENT ON TABLE system_configs IS '系统配置表';

-- 创建更新时间触发器函数
CREATE OR REPLACE FUNCTION update_updated_at_column()
RETURNS TRIGGER AS $$
BEGIN
    NEW.updated_at = CURRENT_TIMESTAMP;
    RETURN NEW;
END;
$$ language 'plpgsql';

-- 为各表添加更新时间触发器
CREATE TRIGGER update_devices_updated_at BEFORE UPDATE ON devices
    FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();

CREATE TRIGGER update_channels_updated_at BEFORE UPDATE ON channels
    FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();

CREATE TRIGGER update_cascade_platforms_updated_at BEFORE UPDATE ON cascade_platforms
    FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();

CREATE TRIGGER update_users_updated_at BEFORE UPDATE ON users
    FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();

CREATE TRIGGER update_system_configs_updated_at BEFORE UPDATE ON system_configs
    FOR EACH ROW EXECUTE FUNCTION update_updated_at_column();
