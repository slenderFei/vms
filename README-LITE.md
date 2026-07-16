# VMS Lite - 嵌入式GB28181视频管理平台

<div align="center">

**超轻量级嵌入式视频管理平台**

[特性](#特性) • [快速开始](#快速开始) • [硬件要求](#硬件要求) • [文档](#文档)

</div>

---

## 项目简介

VMS Lite是VMS项目的嵌入式轻量版本，专为ARM嵌入式设备设计，支持20路以内摄像头接入，内存占用<256MB。

### 核心特性

✅ **超轻量** - 可执行文件<2MB，运行时内存<256MB  
✅ **GB28181** - 支持国标2016/2022设备接入  
✅ **RTSP接入** - 支持RTSP摄像头  
✅ **边缘推流** - vms-pusher 支持内网 RTSP 主动推送到公网平台  
✅ **实时流转发** - RTSP/RTMP/HLS输出  
✅ **平台级联** - 向上级平台注册  
✅ **零依赖** - 无需Redis/PostgreSQL，使用SQLite  

### 不支持功能

❌ 历史录像回放 (建议使用设备本地SD卡)  
❌ 本地录像存储  
❌ WebRTC输出  
❌ GB35114安全标准  
❌ GA1400视图库  

---

## 技术栈

| 分类 | 技术 |
|------|------|
| **开发语言** | C++17 |
| **SIP协议栈** | 轻量 UDP SIP 处理器 |
| **HTTP服务器** | 内置轻量 HTTP 服务 |
| **数据库** | SQLite |
| **视频流** | 透传模式 (零解析) |

---

## 硬件要求

### 最低配置
- **CPU**: ARM Cortex-A7 单核 800MHz
- **内存**: 256MB RAM
- **存储**: 100MB ROM/Flash
- **网络**: 100Mbps以太网

### 推荐配置
- **CPU**: ARM Cortex-A53 双核 1.5GHz
- **内存**: 512MB RAM
- **存储**: 512MB
- **网络**: 1000Mbps以太网

### 典型平台
- 海思 Hi3516/Hi3518/Hi3536
- 瑞芯微 RK3288/RK3399
- 全志 H3/H5/H6
- 树莓派 Zero 2 W / Pi 3+

---

## 性能指标

| 负载 | CPU占用 | 内存占用 | 网络带宽 |
|------|---------|----------|----------|
| 空载 | 2% | 30MB | - |
| 5路 720P | 15% | 50MB | 10Mbps |
| 10路 720P | 25% | 100MB | 20Mbps |
| 20路 720P | 45% | 200MB | 40Mbps |

*测试平台: ARM Cortex-A53 1.5GHz 双核*

---

## 快速开始

### 生成部署包

部署包内包含本机编译出的 `vms-lite`、`mediamtx` 和 `vms-pusher`，必须在相同 OS/CPU 架构上运行。比如 `darwin-arm64` 包只能在 Apple Silicon macOS 上运行，不能直接放到 Ubuntu/Linux 上运行。

```bash
# 当前机器本机构建并打包
make package

# 在 Ubuntu x86_64 构建 Linux 包
make package-linux-x86_64
```

生成结果示例：

```text
dist/vms-lite-1.0.0-linux-x86_64.tar.gz
```

解压运行：

```bash
tar -xzf dist/vms-lite-1.0.0-linux-x86_64.tar.gz
cd vms-lite-1.0.0-linux-x86_64
./start.sh start
```

### 内网 RTSP 主动推流

公网 VMS-lite 不能直接访问 `192.168.x.x` 内网摄像头时，将部署包放到摄像头同一局域网机器上，修改 `etc/pusher.ini`：

```ini
[pusher]
server_url=http://公网VMS地址:8080
publish_base=rtsp://公网VMS地址:8554
platform_rtsp_base=rtsp://127.0.0.1:8554

[device.camera-001]
enabled=true
name=入口摄像头
source_url=rtsp://192.168.13.104:8554/stream0
stream_path=camera-001
```

启动 pusher：

```bash
./start_pusher.sh start
```

`vms-pusher` 会用 ffmpeg 拉取内网 RTSP，推送到公网 MediaMTX，并向 VMS-lite 注册设备、定时上报在线状态。

### 从源码编译

#### 1. 安装依赖
```bash
# Ubuntu/Debian
sudo apt-get install -y \
    build-essential cmake pkg-config \
    libsqlite3-dev golang-go ffmpeg
```

#### 2. 编译
```bash
git clone https://github.com/your-org/vms-lite.git
cd vms-lite
git submodule update --init --recursive

# 本地编译
make
```

#### 3. macOS 交叉生成 Ubuntu x86_64 包
```bash
# 需要 Linux x86_64 C++ 交叉编译器，以及 Linux 版 sqlite3 头文件和库
CXX=x86_64-linux-gnu-g++ \
SQLITE3_INCLUDE_DIR=/path/to/linux/sysroot/usr/include \
SQLITE3_LIBRARY=/path/to/linux/sysroot/usr/lib/x86_64-linux-gnu/libsqlite3.so \
./scripts/package_linux_x86_64.sh
```

更推荐直接在 Ubuntu x86_64 构建机上执行 `make package-linux-x86_64`。

### 配置文件
```ini
[server]
http_port=8080
max_devices=20

[sip]
server_id=34020000002000000001
server_ip=0.0.0.0
server_port=5060
username=admin
password=admin123

[stream]
rtsp_port=554
rtp_port_start=10000
rtp_port_end=10020

[database]
db_path=/opt/vms-lite/data/vms.db
```

### 访问界面

打开浏览器访问: `http://设备IP:8080`

---

## 项目结构

```
vms-lite/
├── src/                  # 源代码
│   ├── main.cpp         # 主程序
│   ├── sip/             # SIP信令
│   ├── stream/          # RTP接收与流管理
│   ├── device/          # 设备管理
│   ├── http/            # HTTP API与内嵌Web
│   ├── db/              # SQLite数据库
│   ├── config/          # INI配置
│   └── common/          # 工具函数
├── include/             # 头文件
├── web/                 # Web界面(单页面)
│   └── index.html
├── etc/                 # 配置文件
│   └── vms.ini
├── Makefile
└── README.md
```

---

## API文档

### 设备管理
```bash
# 获取设备列表
GET /api/devices

# 响应示例
{
  "devices": [
    {
      "deviceId": "34020000001320000001",
      "name": "前门摄像头",
      "status": 1
    }
  ]
}
```

### 实时视频
```bash
# 开始播放
POST /api/devices/{deviceId}/play

# 响应示例
{
  "code": 0,
  "url": "rtsp://192.168.1.100:554/rtp/34020000001320000001"
}

# 停止播放
POST /api/devices/{deviceId}/stop
```

### 系统状态
```bash
# 获取系统状态
GET /api/status

# 响应示例
{
  "version": "1.0.0",
  "uptime": 3600,
  "devices": 5,
  "streams": 3,
  "memory": 102400,  # KB
  "cpu": 25          # %
}
```

---

## 与标准版对比

| 特性 | VMS标准版 | VMS Lite |
|------|-----------|----------|
| 适用平台 | x86服务器 | ARM嵌入式 |
| 最大设备数 | 1000+ | 20 |
| 内存占用 | ~2GB | ~200MB |
| 可执行文件 | ~50MB | ~2MB |
| 实时流 | ✅ | ✅ |
| 历史回放 | ✅ | ❌ |
| 本地录像 | ✅ | ❌ |
| WebRTC | ✅ | ❌ |
| GB35114 | ✅ | ❌ |
| 数据库 | PostgreSQL | SQLite |
| 缓存 | Redis | 内存 |

---

## 常见问题

### Q: 支持哪些摄像头？
A: 支持所有符合GB28181标准的摄像头，以及RTSP摄像头。

### Q: 可以支持超过20路吗？
A: 可以修改配置，但需要相应增加内存。建议每增加10路预留100MB内存。

### Q: 为什么不支持WebRTC？
A: WebRTC需要较大的CPU和内存开销，不适合嵌入式场景。建议使用RTSP或HLS。

### Q: 可以本地录像吗？
A: 轻量版不支持。建议使用摄像头自带SD卡录像，或升级到标准版。

### Q: 如何升级到标准版？
A: 设备数据可以导出，在标准版中重新导入。配置需要重新设置。

---

## 开发计划

- [x] 核心框架
- [x] GB28181设备注册
- [x] 实时流转发
- [ ] RTSP设备接入 (进行中)
- [ ] 平台级联
- [ ] Web界面优化
- [ ] 性能优化

---

## 贡献指南

欢迎提交Issue和Pull Request！

### 如何贡献
1. Fork本仓库
2. 创建特性分支 (`git checkout -b feature/AmazingFeature`)
3. 提交更改 (`git commit -m 'Add some AmazingFeature'`)
4. 推送到分支 (`git push origin feature/AmazingFeature`)
5. 提交Pull Request

---

## 许可证

MIT License

---

## 联系我们

- **文档**: [完整文档](docs/embedded-architecture.md)
- **问题反馈**: [GitHub Issues](https://github.com/your-org/vms-lite/issues)

---

<div align="center">

**⭐ 如果觉得项目不错，请给个Star支持一下！⭐**

</div>
