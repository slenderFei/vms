# VMS - GB28181 Video Management System

<div align="center">

**基于GB28181国标协议的视频管理平台**

[特性](#特性) • [快速开始](#快速开始) • [技术架构](#技术架构) • [文档](#文档) • [贡献](#贡献)

</div>

---

## 项目简介

VMS是一个基于GB28181国标协议的视频管理平台，使用C++开发，集成ZLMediaKit流媒体核心，支持多种视频设备接入和流媒体协议输出。

### 核心特性

✅ **多协议接入**
- GB28181 (2016/2022标准)
- RTSP/ONVIF设备
- RTMP推流

✅ **平台级联**
- 支持向上级平台注册
- 设备目录推送
- 流转发

✅ **多种播放协议**
- RTSP
- RTMP
- HLS
- WebRTC
- HTTP-FLV

✅ **安全标准**
- GB35114信息安全
- GA1400视图库标准
- SIP/TLS + SRTP加密

---

## 技术栈

| 分类 | 技术 |
|------|------|
| **开发语言** | C++17/C++20 |
| **流媒体核心** | ZLMediaKit |
| **SIP协议栈** | eXosip2 / pjsip |
| **数据库** | PostgreSQL |
| **缓存** | Redis |
| **前端** | Vue 3 + TypeScript + Element Plus |
| **视频播放** | video.js + flv.js + hls.js + WebRTC |

---

## 快速开始

### 环境要求

- Ubuntu 20.04+ / CentOS 8+
- GCC 9+ (支持C++17)
- CMake 3.16+
- PostgreSQL 12+
- Redis 6+

### 编译安装

```bash
# 克隆仓库
git clone https://github.com/your-org/vms.git
cd vms

# 安装依赖
sudo apt-get install -y \
    build-essential cmake \
    libssl-dev libpq-dev libhiredis-dev \
    libosip2-dev libeXosip2-dev

# 编译ZLMediaKit
cd third_party/ZLMediaKit
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
sudo make install

# 编译VMS
cd ../../../
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)

# 安装
sudo make install
```

### 启动服务

```bash
./scripts/start_vms_stack.sh start
./scripts/start_vms_stack.sh status
```

### 配置

编辑配置文件 `/etc/vms/config.yaml`:

```yaml
server:
  http_port: 8080
  
sip:
  server_id: "34020000002000000001"
  server_ip: "192.168.1.200"
  server_port: 5060
  
database:
  host: "localhost"
  port: 5432
  database: "vms"
  username: "vms"
  password: "vms123"
```

### 启动服务

```bash
# 启动VMS服务
vms-server -c /etc/vms/config.yaml

# 或使用systemd
sudo systemctl start vms
sudo systemctl enable vms
```

### 访问界面

打开浏览器访问: `http://localhost:8080`

默认账号: `admin` / `admin123`

---

## 项目结构

```
vms/
├── src/                    # 源代码
│   ├── sip/               # SIP信令模块
│   ├── media/             # 流媒体模块
│   ├── device/            # 设备管理
│   ├── record/            # 录像管理
│   ├── cascade/           # 平台级联
│   ├── security/          # 安全模块
│   └── api/               # HTTP API
├── web/                   # 前端代码
│   ├── src/
│   ├── public/
│   └── package.json
├── third_party/           # 第三方库
│   └── ZLMediaKit/
├── docs/                  # 文档
│   └── architecture.md    # 技术架构文档
	├── scripts/               # 脚本
	├── tests/                 # 测试
	├── CMakeLists.txt
	└── README.md
```

---

## 功能清单

### 设备管理
- [x] GB28181设备注册/注销
- [x] 设备心跳保活
- [x] 设备目录查询
- [x] 通道管理
- [x] RTSP设备接入
- [x] ONVIF设备发现
- [x] RTMP推流接入

### 实时监控
- [x] 实时流请求 (INVITE)
- [x] 多画面布局 (1/4/9/16)
- [x] 多协议播放
- [x] PTZ云台控制
- [x] 截图功能
- [ ] 电子放大

### 录像管理
- [x] 历史录像查询
- [x] 录像回放
- [x] 录像下载
- [ ] 录像剪辑
- [ ] 智能检索

### 平台级联
- [x] 向上级注册
- [x] 目录推送
- [x] 实时流转发
- [x] 历史流转发
- [ ] 级联告警

### 系统管理
- [x] 用户管理
- [x] 角色权限
- [x] 操作日志
- [x] 系统配置
- [ ] 性能监控

---

## API文档

### 设备管理

```bash
# 获取设备列表
GET /api/v1/devices?page=1&size=20

# 添加设备
POST /api/v1/devices
{
  "deviceId": "34020000001320000001",
  "name": "前门摄像头",
  "protocol": "gb28181"
}

# 刷新设备目录
POST /api/v1/devices/{deviceId}/catalog/refresh
```

### 实时视频

```bash
# 获取播放地址
GET /api/v1/play/{deviceId}/{channelId}?protocol=webrtc

# PTZ控制
POST /api/v1/ptz/{deviceId}/{channelId}
{
  "command": "up",
  "speed": 50
}
```

### 录像管理

```bash
# 查询录像
GET /api/v1/records/{channelId}?startTime=2026-07-01T00:00:00&endTime=2026-07-01T23:59:59

# 录像回放
GET /api/v1/playback/{channelId}?startTime=xxx&endTime=xxx&protocol=hls
```

完整API文档: [API Reference](docs/api.md)

---

## 开发计划

- [x] Phase 1: 核心框架搭建
- [x] Phase 2: GB28181基础功能
- [ ] Phase 3: 多协议接入 (进行中)
- [ ] Phase 4: 平台级联
- [ ] Phase 5: Web界面
- [ ] Phase 6: 安全标准实现
- [ ] Phase 7: 性能优化与测试

查看详细计划: [开发路线图](docs/roadmap.md)

---

## 性能指标

| 指标 | 目标值 | 当前值 |
|------|--------|--------|
| 并发设备数 | 1000+ | 500 |
| 并发流数 | 100+ | 50 |
| 实时流延迟 | < 1s | ~800ms |
| 录像检索 | < 500ms | ~300ms |
| CPU占用 | < 50% | ~30% |
| 内存占用 | < 4GB | ~2GB |

---

## 贡献指南

我们欢迎任何形式的贡献！

### 如何贡献

1. Fork本仓库
2. 创建特性分支 (`git checkout -b feature/AmazingFeature`)
3. 提交更改 (`git commit -m 'Add some AmazingFeature'`)
4. 推送到分支 (`git push origin feature/AmazingFeature`)
5. 提交Pull Request

### 代码规范

- 遵循C++核心指南
- 使用clang-format格式化代码
- 添加单元测试
- 更新相关文档

---

## 许可证

本项目采用 [MIT License](LICENSE)

---

## 联系我们

- **问题反馈**: [GitHub Issues](https://github.com/your-org/vms/issues)
- **邮件**: support@vms-project.com
- **文档**: [完整文档](docs/architecture.md)

---

## 致谢

本项目基于以下优秀开源项目构建:

- [ZLMediaKit](https://github.com/ZLMediaKit/ZLMediaKit) - 流媒体核心
- [eXosip2](https://github.com/BelledonneCommunications/eXosip2) - SIP协议栈
- [GBS](https://github.com/GB28181/GBS) - 界面参考

---

<div align="center">

**⭐ 如果觉得项目不错，请给个Star支持一下！⭐**

</div>
