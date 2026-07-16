#!/bin/bash
# deploy-embedded.sh - VMS Lite + MediaMTX 一键部署脚本

set -e

echo "========================================"
echo "  VMS Lite + MediaMTX 部署脚本"
echo "  适用于ARM嵌入式设备"
echo "========================================"

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# 检测架构
ARCH=$(uname -m)
echo -e "${YELLOW}检测系统架构...${NC}"
if [ "$ARCH" = "armv7l" ]; then
    MTX_ARCH="armv7"
    echo -e "${GREEN}✓ 架构: ARMv7${NC}"
elif [ "$ARCH" = "aarch64" ]; then
    MTX_ARCH="arm64v8"
    echo -e "${GREEN}✓ 架构: ARM64${NC}"
elif [ "$ARCH" = "x86_64" ]; then
    MTX_ARCH="amd64"
    echo -e "${GREEN}✓ 架构: x86_64${NC}"
else
    echo -e "${RED}✗ 不支持的架构: $ARCH${NC}"
    exit 1
fi

# 检查是否有root权限
if [ "$EUID" -ne 0 ]; then
    echo -e "${RED}请使用root权限运行此脚本${NC}"
    exit 1
fi

# 1. 安装依赖
echo ""
echo "========================================"
echo "步骤 1/7: 安装依赖包"
echo "========================================"
apt-get update -qq
apt-get install -y wget curl libosip2-dev libmicrohttpd-dev libsqlite3-dev ffmpeg > /dev/null 2>&1
echo -e "${GREEN}✓ 依赖包安装完成${NC}"

# 2. 下载MediaMTX
echo ""
echo "========================================"
echo "步骤 2/7: 下载MediaMTX"
echo "========================================"
MTX_VERSION="v1.5.0"
MTX_URL="https://github.com/bluenviron/mediamtx/releases/download/${MTX_VERSION}/mediamtx_${MTX_VERSION}_linux_${MTX_ARCH}.tar.gz"

echo "下载地址: $MTX_URL"
wget -q --show-progress -O /tmp/mediamtx.tar.gz "$MTX_URL" || {
    echo -e "${RED}✗ MediaMTX下载失败${NC}"
    exit 1
}
echo -e "${GREEN}✓ MediaMTX下载完成${NC}"

# 3. 安装MediaMTX
echo ""
echo "========================================"
echo "步骤 3/7: 安装MediaMTX"
echo "========================================"
mkdir -p /opt/mediamtx
tar -xzf /tmp/mediamtx.tar.gz -C /opt/mediamtx
chmod +x /opt/mediamtx/mediamtx
rm /tmp/mediamtx.tar.gz

MTX_SIZE=$(du -h /opt/mediamtx/mediamtx | awk '{print $1}')
echo -e "${GREEN}✓ MediaMTX安装完成 (大小: $MTX_SIZE)${NC}"

# 4. 配置MediaMTX
echo ""
echo "========================================"
echo "步骤 4/7: 配置MediaMTX"
echo "========================================"
cat > /opt/mediamtx/mediamtx.yml <<'EOF'
# MediaMTX 嵌入式优化配置

# 日志
logLevel: info
logDestinations: [file]
logFile: /opt/mediamtx/mediamtx.log

# RTSP服务器 (VMS推流入口)
rtspAddress: :8554
rtspEncryption: no
rtspAuthMethods: []

# RTMP服务器
rtmpAddress: :1935
rtmpEncryption: no

# HLS服务器 (推荐客户端使用)
hlsAddress: :8888
hlsEncryption: no
hlsAlwaysRemux: yes
hlsSegmentCount: 3
hlsSegmentDuration: 1s
hlsPartDuration: 200ms

# WebRTC (可选，注释掉节省资源)
# webrtcAddress: :8889
# webrtcEncryption: no

# 性能优化
readTimeout: 10s
writeTimeout: 10s
readBufferCount: 256

# API服务器
api: yes
apiAddress: :9997

# 路径配置
paths:
  all:
    source: publisher
    sourceOnDemand: no
    record: no
EOF

echo -e "${GREEN}✓ MediaMTX配置完成${NC}"

# 5. 创建MediaMTX systemd服务
echo ""
echo "========================================"
echo "步骤 5/7: 创建MediaMTX服务"
echo "========================================"
cat > /etc/systemd/system/mediamtx.service <<'EOF'
[Unit]
Description=MediaMTX RTSP/RTMP/HLS Server
Documentation=https://github.com/bluenviron/mediamtx
After=network.target

[Service]
Type=simple
ExecStart=/opt/mediamtx/mediamtx /opt/mediamtx/mediamtx.yml
Restart=always
RestartSec=5
User=root
LimitNOFILE=65536

[Install]
WantedBy=multi-user.target
EOF

systemctl daemon-reload
echo -e "${GREEN}✓ MediaMTX服务创建完成${NC}"

# 6. 创建VMS Lite目录结构
echo ""
echo "========================================"
echo "步骤 6/7: 创建VMS Lite目录"
echo "========================================"
mkdir -p /opt/vms-lite/{bin,etc,data,log}

# 7. 配置VMS Lite
echo ""
echo "========================================"
echo "步骤 7/7: 配置VMS Lite"
echo "========================================"

# 获取本机IP
LOCAL_IP=$(hostname -I | awk '{print $1}')

cat > /opt/vms-lite/etc/vms.ini <<EOF
[server]
http_port=8080
max_devices=20
max_streams=10

[sip]
server_id=34020000002000000001
server_domain=3402000000
server_ip=0.0.0.0
server_port=5060
username=admin
password=admin123
expires=3600

[stream]
# MediaMTX配置
mediamtx_rtsp_url=rtsp://localhost:8554
mediamtx_api_url=http://localhost:9997
mediamtx_hls_url=http://${LOCAL_IP}:8888

# RTP端口范围
rtp_port_start=10000
rtp_port_end=10020

# 流超时时间(秒)
stream_timeout=300

[database]
db_path=/opt/vms-lite/data/vms.db

[log]
level=info
file=/opt/vms-lite/log/vms.log
max_size=10
EOF

echo -e "${GREEN}✓ VMS Lite配置完成${NC}"

# 创建VMS Lite systemd服务
cat > /etc/systemd/system/vms-lite.service <<'EOF'
[Unit]
Description=VMS Lite - Embedded GB28181 Platform
Documentation=https://github.com/your-org/vms
After=network.target mediamtx.service
Requires=mediamtx.service

[Service]
Type=simple
ExecStart=/opt/vms-lite/bin/vms-lite -c /opt/vms-lite/etc/vms.ini
Restart=always
RestartSec=5
User=root
LimitNOFILE=65536

[Install]
WantedBy=multi-user.target
EOF

systemctl daemon-reload
echo -e "${GREEN}✓ VMS Lite服务创建完成${NC}"

# 8. 启动MediaMTX
echo ""
echo "========================================"
echo "启动服务"
echo "========================================"
systemctl enable mediamtx > /dev/null 2>&1
systemctl start mediamtx

echo -n "等待MediaMTX启动..."
sleep 3

# 检查MediaMTX状态
if systemctl is-active --quiet mediamtx; then
    echo -e " ${GREEN}✓${NC}"
    echo -e "${GREEN}✓ MediaMTX运行正常${NC}"
else
    echo -e " ${RED}✗${NC}"
    echo -e "${RED}✗ MediaMTX启动失败${NC}"
    systemctl status mediamtx
    exit 1
fi

# 测试MediaMTX API
if curl -s http://localhost:9997/v3/config/global/get > /dev/null; then
    echo -e "${GREEN}✓ MediaMTX API响应正常${NC}"
else
    echo -e "${YELLOW}⚠ MediaMTX API未响应${NC}"
fi

echo ""
echo "========================================"
echo "  部署完成！"
echo "========================================"
echo ""
echo "服务地址:"
echo "  MediaMTX RTSP:  rtsp://${LOCAL_IP}:8554/{stream_id}"
echo "  MediaMTX HLS:   http://${LOCAL_IP}:8888/{stream_id}"
echo "  MediaMTX API:   http://${LOCAL_IP}:9997"
echo "  VMS Lite Web:   http://${LOCAL_IP}:8080 (待启动)"
echo ""
echo "日志文件:"
echo "  MediaMTX: /opt/mediamtx/mediamtx.log"
echo "  VMS Lite: /opt/vms-lite/log/vms.log"
echo ""
echo "服务管理:"
echo "  systemctl status mediamtx   # 查看MediaMTX状态"
echo "  systemctl status vms-lite   # 查看VMS状态"
echo "  systemctl restart mediamtx  # 重启MediaMTX"
echo ""
echo "下一步:"
echo "  1. 编译VMS Lite: make"
echo "  2. 复制可执行文件: cp vms-lite /opt/vms-lite/bin/"
echo "  3. 启动VMS: systemctl start vms-lite"
echo ""
echo -e "${YELLOW}注意: 请确保防火墙开放以下端口:${NC}"
echo "  5060/udp  - SIP信令"
echo "  8080/tcp  - VMS Web界面"
echo "  8554/tcp  - RTSP"
echo "  8888/tcp  - HLS"
echo "  10000-10020/udp - RTP"
echo ""
