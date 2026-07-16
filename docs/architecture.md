# GB28181 视频管理平台 (VMS) 技术架构文档

## 1. 项目概述

### 1.1 项目名称
VMS - GB28181 Video Management System

### 1.2 项目目标
构建一个符合国标GB28181协议的视频管理平台，支持多协议设备接入、平台级联、多种流媒体协议输出，并满足公安部GA1400和GB35114安全标准。

### 1.3 核心功能
- 支持GB28181国标2016～2022设备接入
- 支持RTSP/ONVIF/RTMP协议设备接入
- 支持国标平台级联
- 支持多种播放协议输出（RTSP/RTMP/HLS/WebRTC等）
- 支持GB35114安全传输标准
- 支持GA1400公安视图库标准

### 1.4 技术栈选型
- **开发语言**: C++17/C++20
- **流媒体核心**: ZLMediaKit
- **界面参考**: GBS开源框架
- **数据库**: PostgreSQL / MySQL
- **缓存**: Redis
- **消息队列**: RabbitMQ / Kafka (可选)

---

## 2. 系统架构设计

### 2.1 整体架构

```
┌─────────────────────────────────────────────────────────────┐
│                        Web管理界面                            │
│                    (基于GBS框架改造)                          │
└────────────────────┬────────────────────────────────────────┘
                     │ HTTP/WebSocket
┌────────────────────┴────────────────────────────────────────┐
│                     API Gateway / 业务层                      │
│  - 设备管理  - 通道管理  - 录像管理  - 用户权限              │
└────────────────────┬────────────────────────────────────────┘
                     │
┌────────────────────┴────────────────────────────────────────┐
│                    协议接入层                                 │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐  ┌──────────┐   │
│  │ GB28181  │  │   RTSP   │  │  ONVIF   │  │   RTMP   │   │
│  │ SIP服务  │  │  Client  │  │  Client  │  │  Server  │   │
│  └──────────┘  └──────────┘  └──────────┘  └──────────┘   │
└────────────────────┬────────────────────────────────────────┘
                     │
┌────────────────────┴────────────────────────────────────────┐
│                  流媒体核心 (ZLMediaKit)                      │
│  - 流转发  - 转码  - 录像  - 截图  - 多协议输出              │
└────────────────────┬────────────────────────────────────────┘
                     │
┌────────────────────┴────────────────────────────────────────┐
│                    存储层                                     │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐                  │
│  │ 数据库   │  │  Redis   │  │ 文件存储 │                  │
│  └──────────┘  └──────────┘  └──────────┘                  │
└─────────────────────────────────────────────────────────────┘
```

### 2.2 模块划分

#### 2.2.1 SIP信令模块
- **职责**: 处理GB28181 SIP信令交互
- **功能**:
  - 设备注册/注销
  - 设备目录查询
  - 设备状态订阅
  - 历史录像查询
  - 平台级联注册
- **依赖库**: osip2 / eXosip2 或 pjsip

#### 2.2.2 流媒体模块 (基于ZLMediaKit)
- **职责**: 流接入、转发、存储
- **功能**:
  - GB28181实时流(RTP/PS)接入
  - RTSP流接入
  - RTMP流接入
  - 多协议输出 (RTSP/RTMP/HLS/FLV/WebRTC)
  - 录像存储 (MP4/FLV)
  - 实时截图
- **集成方式**: 
  - 编译ZLMediaKit作为静态库链接
  - 通过HTTP API调用ZLMediaKit服务

#### 2.2.3 设备管理模块
- **职责**: 设备生命周期管理
- **功能**:
  - 设备增删改查
  - 通道管理
  - 设备分组
  - 设备状态监控
  - 设备配置下发

#### 2.2.4 录像管理模块
- **职责**: 录像检索与回放
- **功能**:
  - 录像文件管理
  - 录像检索（按时间/通道）
  - 录像回放
  - 录像下载
  - 录像片段剪辑

#### 2.2.5 平台级联模块
- **职责**: 与上级平台对接
- **功能**:
  - 作为下级平台向上级注册
  - 推送设备目录
  - 转发实时流
  - 转发历史流
  - 推送设备状态

#### 2.2.6 安全模块 (GB35114/GA1400)
- **GB35114功能**:
  - SIP信令加密 (TLS)
  - 媒体流加密 (SRTP)
  - 密钥管理
- **GA1400功能**:
  - 视图库接口实现
  - 结构化数据存储
  - 视频特征提取接口

---

## 3. 技术实现细节

### 3.1 GB28181协议实现

#### 3.1.1 设备注册流程
```cpp
// 伪代码示例
class GB28181Server {
public:
    void handleRegister(const SipMessage& msg) {
        // 1. 解析注册消息
        DeviceInfo device = parseRegisterMsg(msg);
        
        // 2. 鉴权
        if (!authenticate(device)) {
            sendResponse(msg, 401, "Unauthorized");
            return;
        }
        
        // 3. 存储设备信息
        deviceManager_->addDevice(device);
        
        // 4. 返回200 OK
        sendResponse(msg, 200, "OK");
        
        // 5. 查询设备目录
        queryCatalog(device.deviceId);
    }
};
```

#### 3.1.2 实时流请求 (INVITE)
```cpp
void GB28181Server::handleInvite(const SipMessage& msg) {
    // 1. 解析INVITE消息中的SDP
    SdpInfo sdp = parseSdp(msg.body);
    
    // 2. 分配RTP端口
    uint16_t rtpPort = allocateRtpPort();
    
    // 3. 创建RTP接收器
    auto receiver = createPsRtpReceiver(rtpPort);
    
    // 4. 推送到ZLMediaKit
    receiver->onPsFrame([this](const PsFrame& frame) {
        zlmClient_->pushStream(frame);
    });
    
    // 5. 返回200 OK with SDP
    sendInviteResponse(msg, rtpPort);
}
```

### 3.2 ZLMediaKit集成方案

#### 方案A: HTTP API调用模式 (推荐)
```cpp
class ZLMClient {
public:
    // 启动独立的ZLMediaKit服务
    // 通过HTTP RESTful API与之交互
    
    bool addStreamProxy(const string& url, const string& app, const string& stream) {
        json params = {
            {"vhost", "__defaultVhost__"},
            {"app", app},
            {"stream", stream},
            {"url", url}
        };
        
        auto response = httpPost("http://127.0.0.1:80/index/api/addStreamProxy", params);
        return response["code"] == 0;
    }
    
    string getPlayUrl(const string& app, const string& stream, const string& protocol) {
        // 返回播放地址
        return fmt::format("{}://{}:{}/{}/{}", 
            protocol, serverIp_, getPort(protocol), app, stream);
    }
};
```

#### 方案B: SDK集成模式
```cpp
// 直接链接ZLMediaKit静态库
#include "Util/logger.h"
#include "Util/NoticeCenter.h"
#include "Common/config.h"
#include "Rtsp/RtspSession.h"

class ZLMEmbedded {
public:
    void init() {
        // 初始化日志
        Logger::Instance().add(std::make_shared<ConsoleChannel>());
        
        // 加载配置
        loadIniConfig();
        
        // 启动各协议服务器
        rtspSrv = std::make_shared<TcpServer>();
        rtspSrv->start<RtspSession>(554);
    }
};
```

### 3.3 RTSP/ONVIF接入

#### 3.3.1 RTSP设备接入
```cpp
class RtspDevice {
private:
    string rtspUrl_;  // rtsp://admin:pass@192.168.1.100:554/stream
    string streamId_;
    
public:
    bool start() {
        // 使用ZLMediaKit的addStreamProxy功能
        json params = {
            {"vhost", "__defaultVhost__"},
            {"app", "rtsp"},
            {"stream", streamId_},
            {"url", rtspUrl_},
            {"enable_rtsp", true},
            {"enable_rtmp", true},
            {"enable_hls", true},
            {"enable_mp4", false}
        };
        
        auto resp = zlmClient_->addStreamProxy(params);
        return resp["code"] == 0;
    }
};
```

#### 3.3.2 ONVIF设备发现与接入
```cpp
class OnvifClient {
public:
    // 设备发现 (WS-Discovery)
    vector<OnvifDevice> discover() {
        // 发送组播探测消息
        sendProbe("239.255.255.250:3702");
        
        // 解析ProbeMatch响应
        return parseProbeMatches();
    }
    
    // 获取RTSP流地址
    string getStreamUri(const string& deviceUrl, const string& profile) {
        // ONVIF GetStreamUri请求
        SoapRequest req("http://www.onvif.org/ver10/media/wsdl/GetStreamUri");
        req.addParam("ProfileToken", profile);
        
        auto resp = sendSoapRequest(deviceUrl + "/onvif/media_service", req);
        return resp["MediaUri"]["Uri"];
    }
};
```

### 3.4 平台级联实现

#### 3.4.1 作为下级平台向上级注册
```cpp
class CascadePlatform {
private:
    string upperPlatformId_;     // 上级平台ID 34020000002000000001
    string upperServerIp_;       // 上级平台IP
    uint16_t upperServerPort_;   // 上级平台SIP端口
    string localPlatformId_;     // 本级平台ID 34020000001000000001
    
public:
    void registerToUpper() {
        // 构造REGISTER消息
        SipMessage msg;
        msg.method = "REGISTER";
        msg.from = localPlatformId_;
        msg.to = upperPlatformId_;
        msg.requestUri = fmt::format("sip:{}@{}:{}", 
            upperPlatformId_, upperServerIp_, upperServerPort_);
        
        // 发送注册
        sipClient_->send(msg);
        
        // 启动心跳
        startKeepalive();
    }
    
    // 推送设备目录
    void pushCatalog() {
        vector<Device> devices = deviceManager_->getAllDevices();
        
        xml_document doc;
        auto query = doc.append_child("Query");
        query.append_child("CmdType").text() = "Catalog";
        query.append_child("SN").text() = generateSN();
        query.append_child("DeviceID").text() = localPlatformId_.c_str();
        query.append_child("SumNum").text() = devices.size();
        
        auto deviceList = query.append_child("DeviceList");
        for (auto& dev : devices) {
            auto item = deviceList.append_child("Item");
            item.append_child("DeviceID").text() = dev.deviceId.c_str();
            item.append_child("Name").text() = dev.name.c_str();
            // ... 其他字段
        }
        
        sipClient_->sendMessage(upperPlatformId_, xmlToString(doc));
    }
};
```

### 3.5 多协议输出实现

#### 3.5.1 获取播放地址API
```cpp
// HTTP API: /api/v1/device/{deviceId}/play?protocol=webrtc
class PlayController {
public:
    json getPlayUrl(const string& deviceId, const string& protocol) {
        // 1. 查询设备信息
        auto device = deviceManager_->getDevice(deviceId);
        if (!device) {
            return errorResponse("Device not found");
        }
        
        // 2. 如果设备未在线推流，发起INVITE
        string streamId = fmt::format("{}_{}", device->deviceId, device->channelId);
        if (!zlmClient_->isStreamOnline("rtp", streamId)) {
            gb28181_->invitePlay(device->deviceId, device->channelId);
            // 等待流上线
            waitForStream("rtp", streamId, 5000);
        }
        
        // 3. 返回对应协议的播放地址
        string playUrl;
        if (protocol == "webrtc") {
            playUrl = zlmClient_->getWebRtcUrl("rtp", streamId);
        } else if (protocol == "hls") {
            playUrl = zlmClient_->getHlsUrl("rtp", streamId);
        } else if (protocol == "flv") {
            playUrl = zlmClient_->getFlvUrl("rtp", streamId);
        } else {  // rtsp/rtmp
            playUrl = zlmClient_->getPlayUrl("rtp", streamId, protocol);
        }
        
        return json{
            {"code", 0},
            {"url", playUrl},
            {"protocol", protocol}
        };
    }
};
```

### 3.6 GB35114安全实现

#### 3.6.1 SIP信令加密 (TLS)
```cpp
class SecureSipServer {
private:
    SSL_CTX* sslCtx_;
    
public:
    void initTls() {
        sslCtx_ = SSL_CTX_new(TLS_server_method());
        
        // 加载证书和私钥
        SSL_CTX_use_certificate_file(sslCtx_, "server.crt", SSL_FILETYPE_PEM);
        SSL_CTX_use_PrivateKey_file(sslCtx_, "server.key", SSL_FILETYPE_PEM);
        
        // 启用国密算法 (如需要)
        // SSL_CTX_set_cipher_list(sslCtx_, "SM4-SM3:ECDHE-SM2-SM4-SM3");
    }
    
    void handleConnection(int sockfd) {
        SSL* ssl = SSL_new(sslCtx_);
        SSL_set_fd(ssl, sockfd);
        
        if (SSL_accept(ssl) > 0) {
            // 处理加密的SIP消息
            processSipMessage(ssl);
        }
        
        SSL_shutdown(ssl);
        SSL_free(ssl);
    }
};
```

#### 3.6.2 媒体流加密 (SRTP)
```cpp
class SrtpSession {
private:
    srtp_t srtpSession_;
    srtp_policy_t policy_;
    
public:
    bool init(const uint8_t* masterKey, size_t keyLen) {
        srtp_init();
        
        memset(&policy_, 0, sizeof(policy_));
        srtp_crypto_policy_set_aes_cm_128_hmac_sha1_80(&policy_.rtp);
        srtp_crypto_policy_set_aes_cm_128_hmac_sha1_80(&policy_.rtcp);
        
        policy_.key = const_cast<uint8_t*>(masterKey);
        policy_.ssrc.type = ssrc_any_inbound;
        
        return srtp_create(&srtpSession_, &policy_) == srtp_err_status_ok;
    }
    
    ssize_t unprotect(uint8_t* buf, size_t& len) {
        int result = srtp_unprotect(srtpSession_, buf, reinterpret_cast<int*>(&len));
        return result == srtp_err_status_ok ? len : -1;
    }
};
```

---

## 4. 数据库设计

### 4.1 核心表结构

#### 4.1.1 设备表 (devices)
```sql
CREATE TABLE devices (
    id BIGSERIAL PRIMARY KEY,
    device_id VARCHAR(20) UNIQUE NOT NULL,  -- GB28181设备编码
    name VARCHAR(255) NOT NULL,
    manufacturer VARCHAR(100),
    model VARCHAR(100),
    firmware VARCHAR(50),
    device_type VARCHAR(20),  -- IPC/NVR/DVR/Platform
    protocol VARCHAR(20),     -- gb28181/rtsp/onvif/rtmp
    ip_address VARCHAR(50),
    port INTEGER,
    username VARCHAR(100),
    password VARCHAR(255),
    status VARCHAR(20) DEFAULT 'offline',  -- online/offline
    register_time TIMESTAMP,
    last_keepalive TIMESTAMP,
    parent_id BIGINT,  -- 父设备ID(用于NVR下的通道)
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX idx_device_id ON devices(device_id);
CREATE INDEX idx_status ON devices(status);
```

#### 4.1.2 通道表 (channels)
```sql
CREATE TABLE channels (
    id BIGSERIAL PRIMARY KEY,
    device_id BIGINT REFERENCES devices(id),
    channel_id VARCHAR(20) UNIQUE NOT NULL,  -- 通道编码
    name VARCHAR(255),
    manufacturer VARCHAR(100),
    model VARCHAR(100),
    status VARCHAR(20) DEFAULT 'OFF',  -- ON/OFF
    ptz_type INTEGER DEFAULT 0,  -- 0:无 1:半球 2:球机 3:枪机
    stream_count INTEGER DEFAULT 1,
    longitude DECIMAL(10, 6),
    latitude DECIMAL(10, 6),
    parent_id VARCHAR(20),  -- 父设备编码
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX idx_channel_device ON channels(device_id);
CREATE INDEX idx_channel_id ON channels(channel_id);
```

#### 4.1.3 录像文件表 (record_files)
```sql
CREATE TABLE record_files (
    id BIGSERIAL PRIMARY KEY,
    channel_id VARCHAR(20) NOT NULL,
    file_name VARCHAR(255) NOT NULL,
    file_path VARCHAR(500) NOT NULL,
    file_size BIGINT,
    start_time TIMESTAMP NOT NULL,
    end_time TIMESTAMP NOT NULL,
    duration INTEGER,  -- 秒
    record_type VARCHAR(20),  -- time/alarm/manual
    format VARCHAR(10) DEFAULT 'mp4',  -- mp4/ps/flv
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX idx_record_channel_time ON record_files(channel_id, start_time, end_time);
CREATE INDEX idx_record_time ON record_files(start_time, end_time);
```

#### 4.1.4 级联平台表 (cascade_platforms)
```sql
CREATE TABLE cascade_platforms (
    id BIGSERIAL PRIMARY KEY,
    platform_id VARCHAR(20) UNIQUE NOT NULL,
    name VARCHAR(255) NOT NULL,
    platform_type VARCHAR(20),  -- upper/lower
    server_ip VARCHAR(50),
    server_port INTEGER,
    protocol VARCHAR(20) DEFAULT 'gb28181',
    username VARCHAR(100),
    password VARCHAR(255),
    status VARCHAR(20) DEFAULT 'offline',
    register_time TIMESTAMP,
    expires INTEGER DEFAULT 3600,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);
```

### 4.2 Redis缓存设计

```
# 设备在线状态
device:online:{deviceId} -> "1" (TTL: 120s)

# 流状态
stream:online:{app}/{streamId} -> json{url, protocol, startTime}

# SIP会话
sip:session:{callId} -> json{deviceId, channelId, ssrc, port}

# 设备目录缓存
device:catalog:{deviceId} -> json{channels: [...]}
```

---

## 5. 接口设计

### 5.1 RESTful API规范

#### 5.1.1 设备管理
```
# 获取设备列表
GET /api/v1/devices?page=1&size=20&status=online

# 添加设备
POST /api/v1/devices
{
  "deviceId": "34020000001320000001",
  "name": "前门摄像头",
  "protocol": "gb28181",
  "ip": "192.168.1.100",
  "port": 5060
}

# 获取设备详情
GET /api/v1/devices/{deviceId}

# 删除设备
DELETE /api/v1/devices/{deviceId}

# 获取设备通道
GET /api/v1/devices/{deviceId}/channels

# 刷新设备目录
POST /api/v1/devices/{deviceId}/catalog/refresh
```

#### 5.1.2 实时视频
```
# 获取播放地址
GET /api/v1/play/{deviceId}/{channelId}?protocol=webrtc

# 停止播放
POST /api/v1/play/{deviceId}/{channelId}/stop

# PTZ控制
POST /api/v1/ptz/{deviceId}/{channelId}
{
  "command": "up",  // up/down/left/right/zoomin/zoomout/stop
  "speed": 50
}
```

#### 5.1.3 录像管理
```
# 查询录像列表
GET /api/v1/records/{channelId}?startTime=2026-07-01T00:00:00&endTime=2026-07-01T23:59:59

# 录像回放
GET /api/v1/playback/{channelId}?startTime=xxx&endTime=xxx&protocol=hls

# 录像下载
GET /api/v1/records/{recordId}/download
```

### 5.2 WebSocket实时推送

```javascript
// 客户端连接
ws://server:8080/ws/events

// 推送消息格式
{
  "type": "device_status",
  "data": {
    "deviceId": "34020000001320000001",
    "status": "online",
    "timestamp": 1719792000
  }
}

// 消息类型
- device_status: 设备状态变化
- alarm: 报警事件
- record_status: 录像状态
- stream_status: 流状态变化
```

---

## 6. 界面设计 (基于GBS)

### 6.1 技术栈
- **前端框架**: Vue 3 + TypeScript
- **UI组件**: Element Plus
- **视频播放**: video.js + flv.js + hls.js
- **WebRTC**: WebRTC Adapter
- **状态管理**: Pinia
- **路由**: Vue Router
- **HTTP客户端**: Axios

### 6.2 主要页面

#### 6.2.1 设备管理页面
```vue
<template>
  <div class="device-management">
    <!-- 设备列表 -->
    <el-table :data="devices" stripe>
      <el-table-column prop="deviceId" label="设备编码" />
      <el-table-column prop="name" label="设备名称" />
      <el-table-column prop="status" label="状态">
        <template #default="{ row }">
          <el-tag :type="row.status === 'online' ? 'success' : 'danger'">
            {{ row.status }}
          </el-tag>
        </template>
      </el-table-column>
      <el-table-column label="操作">
        <template #default="{ row }">
          <el-button @click="viewChannels(row)">通道</el-button>
          <el-button @click="refreshCatalog(row)">刷新</el-button>
        </template>
      </el-table-column>
    </el-table>
  </div>
</template>
```

#### 6.2.2 实时监控页面
```vue
<template>
  <div class="video-wall">
    <!-- 多画面布局 1/4/9/16 -->
    <div class="grid" :class="`grid-${layout}`">
      <div v-for="(player, idx) in players" :key="idx" class="player-container">
        <video-player 
          :stream-url="player.url"
          :protocol="player.protocol"
          @ptz-control="handlePtz"
        />
      </div>
    </div>
  </div>
</template>
```

#### 6.2.3 录像回放页面
```vue
<template>
  <div class="playback">
    <el-row :gutter="20">
      <!-- 左侧时间轴 -->
      <el-col :span="18">
        <video-player :stream-url="playbackUrl" />
        <timeline-slider 
          :records="recordList"
          @time-change="handleSeek"
        />
      </el-col>
      
      <!-- 右侧录像列表 -->
      <el-col :span="6">
        <record-list 
          :channel-id="channelId"
          :date="selectedDate"
          @play="handlePlayRecord"
        />
      </el-col>
    </el-row>
  </div>
</template>
```

### 6.3 视频播放器封装

```typescript
// VideoPlayer.vue
export default defineComponent({
  props: {
    streamUrl: String,
    protocol: String  // rtsp/rtmp/hls/flv/webrtc
  },
  
  setup(props) {
    const playerRef = ref<HTMLVideoElement>();
    let player: any;
    
    const initPlayer = () => {
      if (props.protocol === 'webrtc') {
        initWebRtcPlayer();
      } else if (props.protocol === 'flv') {
        initFlvPlayer();
      } else if (props.protocol === 'hls') {
        initHlsPlayer();
      }
    };
    
    const initWebRtcPlayer = async () => {
      const pc = new RTCPeerConnection();
      
      pc.ontrack = (event) => {
        playerRef.value!.srcObject = event.streams[0];
      };
      
      // 与ZLMediaKit WebRTC信令交互
      const offer = await pc.createOffer();
      await pc.setLocalDescription(offer);
      
      const response = await axios.post(props.streamUrl, {
        sdp: offer.sdp,
        type: 'offer'
      });
      
      await pc.setRemoteDescription({
        type: 'answer',
        sdp: response.data.sdp
      });
    };
    
    return { playerRef, initPlayer };
  }
});
```

---

## 7. 部署方案

### 7.1 单机部署

```bash
# 目录结构
/opt/vms/
├── bin/
│   ├── vms-server          # 主服务程序
│   └── zlmediakit          # 流媒体服务
├── conf/
│   ├── config.yaml         # 主配置
│   └── zlm_config.ini      # ZLMediaKit配置
├── data/
│   ├── records/            # 录像文件
│   └── snapshots/          # 截图文件
├── logs/
└── web/                    # 前端静态文件
```

### 7.2 集群部署架构

```
                    ┌─────────────┐
                    │   Nginx     │
                    │  (Load LB)  │
                    └──────┬──────┘
                           │
        ┌──────────────────┼──────────────────┐
        │                  │                  │
   ┌────▼────┐       ┌────▼────┐       ┌────▼────┐
   │ VMS-1   │       │ VMS-2   │       │ VMS-3   │
   └────┬────┘       └────┬────┘       └────┬────┘
        │                  │                  │
        └──────────────────┼──────────────────┘
                           │
        ┌──────────────────┼──────────────────┐
        │                  │                  │
   ┌────▼────┐       ┌────▼────┐       ┌────▼────┐
   │   PG    │       │  Redis  │       │  ZLM    │
   │ Cluster │       │ Cluster │       │ Cluster │
   └─────────┘       └─────────┘       └─────────┘
```

---

## 8. 性能优化

### 8.1 并发优化
- 使用C++协程 (C++20 coroutines) 处理并发请求
- 线程池处理CPU密集型任务
- 异步I/O (io_uring / epoll)

### 8.2 流媒体优化
- RTP包缓存池，减少内存分配
- PS流解析优化，零拷贝
- 多码率转码，适应不同带宽

### 8.3 数据库优化
- 设备状态缓存到Redis
- 录像检索使用时间分区表
- 连接池复用

---

## 9. 安全设计

### 9.1 认证授权
- JWT Token认证
- RBAC权限模型
- API签名验证

### 9.2 数据安全
- 敏感数据加密存储
- HTTPS/WSS传输
- SQL注入防护

### 9.3 GB35114合规
- SIP信令TLS加密
- 媒体流SRTP加密
- 国密算法支持 (可选)

---

## 10. 开发计划

### 10.1 Phase 1: 核心框架 (1-2个月)
- [ ] 项目基础架构搭建
- [ ] SIP信令模块 (基于eXosip2)
- [ ] ZLMediaKit集成
- [ ] 数据库设计与实现
- [ ] 基础设备管理API

### 10.2 Phase 2: GB28181实现 (2-3个月)
- [ ] 设备注册/注销
- [ ] 目录查询/订阅
- [ ] 实时流INVITE (PS over RTP)
- [ ] 历史流回放
- [ ] PTZ控制
- [ ] 设备告警

### 10.3 Phase 3: 多协议接入 (1-2个月)
- [ ] RTSP设备接入
- [ ] ONVIF设备发现与接入
- [ ] RTMP推流接入
- [ ] 协议自动识别

### 10.4 Phase 4: 平台级联 (1个月)
- [ ] 向上级平台注册
- [ ] 推送设备目录
- [ ] 转发实时/历史流
- [ ] 状态订阅与通知

### 10.5 Phase 5: Web界面 (2个月)
- [ ] 基于GBS改造界面框架
- [ ] 设备管理页面
- [ ] 实时监控页面 (多画面)
- [ ] 录像回放页面
- [ ] 系统配置页面

### 10.6 Phase 6: 安全与标准 (1-2个月)
- [ ] GB35114 SIP/TLS
- [ ] GB35114 SRTP
- [ ] GA1400视图库接口
- [ ] 安全认证与审计

### 10.7 Phase 7: 测试与优化 (1个月)
- [ ] 性能压测 (1000+设备并发)
- [ ] 稳定性测试
- [ ] 国标符合性测试
- [ ] 文档完善

---

## 11. 关键技术难点

### 11.1 PS流解析
GB28181采用PS (Program Stream) 封装格式，需要实现PS解复用器：
```cpp
class PsParser {
public:
    // 解析PS包头
    bool parsePsHeader(const uint8_t* data, size_t len);
    
    // 解析PES包
    bool parsePes(const uint8_t* data, size_t len, PesPacket& pes);
    
    // 提取H.264/H.265
    bool extractVideo(const PesPacket& pes, VideoFrame& frame);
    
    // 提取音频
    bool extractAudio(const PesPacket& pes, AudioFrame& frame);
};
```

### 11.2 RTP接收与时序处理
- RTP包乱序重排
- 丢包检测与恢复
- 时间戳同步

### 11.3 SSRC冲突处理
多设备同时推流时可能出现SSRC冲突，需要动态分配和管理。

### 11.4 WebRTC信令对接
ZLMediaKit的WebRTC需要实现标准的Offer/Answer交互：
```javascript
// 客户端代码示例
async function playWebRTC(streamUrl) {
  const pc = new RTCPeerConnection();
  
  pc.addTransceiver('video', { direction: 'recvonly' });
  pc.addTransceiver('audio', { direction: 'recvonly' });
  
  const offer = await pc.createOffer();
  await pc.setLocalDescription(offer);
  
  const response = await fetch(streamUrl, {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({
      api: 'rtc',
      streamurl: streamUrl,
      sdp: offer.sdp
    })
  });
  
  const { sdp } = await response.json();
  await pc.setRemoteDescription({ type: 'answer', sdp });
  
  pc.ontrack = (event) => {
    document.querySelector('video').srcObject = event.streams[0];
  };
}
```

---

## 12. 依赖库清单

### 12.1 C++核心库
```cmake
# CMakeLists.txt
find_package(OpenSSL REQUIRED)
find_package(PostgreSQL REQUIRED)
find_package(hiredis REQUIRED)
find_package(Boost COMPONENTS system thread REQUIRED)

# SIP协议栈
target_link_libraries(vms-server osip2 osipparser2 eXosip2)

# 流媒体
# ZLMediaKit作为独立服务通过HTTP API调用，或编译为静态库链接

# JSON处理
# 使用nlohmann/json (header-only)

# HTTP服务器
# 使用cpp-httplib或自建基于Boost.Beast

# 日志
# 使用spdlog
```

### 12.2 推荐的开源组件
| 组件 | 用途 | 仓库地址 |
|------|------|----------|
| ZLMediaKit | 流媒体核心 | https://github.com/ZLMediaKit/ZLMediaKit |
| eXosip2 | SIP协议栈 | https://github.com/BelledonneCommunications/eXosip2 |
| libsrtp | SRTP加密 | https://github.com/cisco/libsrtp |
| GBS | 前端界面参考 | https://github.com/GB28181/GBS |
| nlohmann/json | JSON解析 | https://github.com/nlohmann/json |
| spdlog | 日志库 | https://github.com/gabime/spdlog |

---

## 13. 配置文件示例

### 13.1 主配置文件 (config.yaml)
```yaml
server:
  http_port: 8080
  ws_port: 8081
  
sip:
  server_id: "34020000002000000001"
  server_domain: "3402000000"
  server_ip: "192.168.1.200"
  server_port: 5060
  username: "admin"
  password: "admin123"
  expires: 3600
  
zlmediakit:
  api_url: "http://127.0.0.1:80"
  api_secret: "035c73f7-bb6b-4889-a715-d9eb2d1925cc"
  rtp_port_range: "10000-10500"
  
database:
  host: "localhost"
  port: 5432
  database: "vms"
  username: "vms"
  password: "vms123"
  pool_size: 20
  
redis:
  host: "localhost"
  port: 6379
  password: ""
  db: 0
  
security:
  enable_tls: false
  cert_file: "/etc/vms/server.crt"
  key_file: "/etc/vms/server.key"
  enable_srtp: false
  
cascade:
  upper_platforms:
    - platform_id: "34020000001000000001"
      name: "上级平台1"
      server_ip: "192.168.1.100"
      server_port: 5060
      username: "34020000002000000001"
      password: "12345678"
      enabled: true
```

### 13.2 ZLMediaKit配置 (zlm_config.ini)
```ini
[api]
apiDebug=0
secret=035c73f7-bb6b-4889-a715-d9eb2d1925cc

[general]
enableVhost=0
flowThreshold=1024

[http]
port=80
sslport=443

[rtsp]
port=554
sslport=322

[rtmp]
port=1935
sslport=19350

[rtp]
port=10000
timeoutSec=15

[rtp_proxy]
port=10000
timeoutSec=15
dumpDir=

[record]
appName=record
filePath=./www/record/
fileSecond=3600
fastStart=1
```

---

## 14. 测试方案

### 14.1 国标设备测试
使用以下工具模拟国标设备：
- **GBSimulator**: GB28181设备模拟器
- **SIPp**: SIP压力测试工具
- **FFmpeg**: 推送PS流测试

```bash
# 使用FFmpeg推送PS流
ffmpeg -re -i test.mp4 -vcodec h264 -acodec aac -f rtp_mpegts rtp://192.168.1.200:10000
```

### 14.2 性能测试指标
- 并发设备数: 1000+
- 并发流数: 100+
- 录像检索响应时间: < 500ms
- 实时流延迟: < 1s (LAN)
- CPU占用: < 50% (正常负载)
- 内存占用: < 4GB (1000设备)

### 14.3 国标符合性测试
按照GB/T 28181-2022标准进行测试：
- [ ] 信令流程符合性
- [ ] 编码格式符合性
- [ ] 控制命令符合性
- [ ] 级联流程符合性

---

## 15. 运维监控

### 15.1 监控指标
```yaml
# Prometheus metrics
vms_devices_total: 在线设备总数
vms_devices_online: 在线设备数
vms_streams_active: 活跃流数
vms_rtp_packets_received: RTP包接收数
vms_rtp_packets_lost: RTP包丢失数
vms_api_requests_total: API请求总数
vms_api_request_duration: API响应时间
```

### 15.2 日志规范
```cpp
// 使用spdlog分级日志
SPDLOG_TRACE("Device {} register attempt", deviceId);
SPDLOG_DEBUG("Received SIP message: {}", msg);
SPDLOG_INFO("Device {} registered successfully", deviceId);
SPDLOG_WARN("Device {} keepalive timeout", deviceId);
SPDLOG_ERROR("Failed to invite device {}: {}", deviceId, error);
SPDLOG_CRITICAL("Database connection lost");
```

### 15.3 告警规则
- 设备离线率 > 10%
- 流媒体服务异常
- 数据库连接失败
- 磁盘空间 < 10%
- 内存占用 > 80%

---

## 16. 参考资料

### 16.1 国标文档
- GB/T 28181-2022: 公共安全视频监控联网系统信息传输、交换、控制技术要求
- GB 35114-2017: 公共安全视频监控联网信息安全技术要求
- GA/T 1400-2017: 公安视频图像信息应用系统

### 16.2 技术文档
- [ZLMediaKit Wiki](https://github.com/ZLMediaKit/ZLMediaKit/wiki)
- [eXosip2 Documentation](http://www.antisip.com/doc/exosip2/)
- [RFC 3261 - SIP](https://www.rfc-editor.org/rfc/rfc3261)
- [RFC 3550 - RTP](https://www.rfc-editor.org/rfc/rfc3550)
- [RFC 2326 - RTSP](https://www.rfc-editor.org/rfc/rfc2326)

### 16.3 开源项目参考
- [wvp-GB28181-pro](https://github.com/648540858/wvp-GB28181-pro): Java实现的GB28181平台
- [GBS](https://github.com/GB28181/GBS): Golang实现的GB28181平台
- [LiveGBS](https://github.com/GB28181/LiveGBS): 商业化GB28181平台

---

## 17. 总结

本技术文档为VMS项目提供了完整的技术架构设计：

**核心优势**:
1. **C++高性能**: 使用现代C++开发，保证高并发、低延迟
2. **ZLMediaKit成熟方案**: 成熟的流媒体核心，支持多协议输出
3. **标准符合性**: 完整实现GB28181、GB35114、GA1400标准
4. **可扩展架构**: 模块化设计，便于功能扩展和维护
5. **Web化界面**: 参考GBS框架，提供现代化管理界面

**技术难点**:
- PS流解析与处理
- 多协议设备兼容性
- 大并发下的性能优化
- 国密算法集成（GB35114）

**开发周期**: 预计10-12个月完成核心功能开发和测试

**团队配置建议**:
- C++后端开发 2-3人
- 前端开发 1-2人
- 测试工程师 1人
- 项目周期: 10-12个月

---

**文档版本**: v1.0  
**创建日期**: 2026-07-01  
**作者**: VMS项目组  
**联系方式**: [待补充]
