# MediaMTX 独立部署打包方案

## 方案概述

将 MediaMTX 和 VMS Lite 打包成独立的部署包，支持一键安装到嵌入式设备。

---

## 1. 目录结构

```
vms-lite-release-v1.0.0-arm64.tar.gz
├── bin/
│   ├── vms-lite              # VMS主程序
│   └── mediamtx              # MediaMTX二进制
├── etc/
│   ├── vms.ini               # VMS配置
│   └── mediamtx.yml          # MediaMTX配置
├── systemd/
│   ├── mediamtx.service      # MediaMTX服务
│   └── vms-lite.service      # VMS服务
├── web/
│   └── index.html            # Web界面
├── scripts/
│   ├── install.sh            # 安装脚本
│   ├── uninstall.sh          # 卸载脚本
│   └── upgrade.sh            # 升级脚本
├── LICENSE
└── README.txt
```

---

## 2. 打包脚本

### 2.1 构建脚本 (build-release.sh)

```bash
#!/bin/bash
# build-release.sh - 构建发布包

set -e

VERSION="1.0.0"
ARCH=$(uname -m)

# 映射架构名称
case "$ARCH" in
    "armv7l")
        ARCH_NAME="armv7"
        MTX_ARCH="armv7"
        ;;
    "aarch64")
        ARCH_NAME="arm64"
        MTX_ARCH="arm64v8"
        ;;
    "x86_64")
        ARCH_NAME="amd64"
        MTX_ARCH="amd64"
        ;;
    *)
        echo "不支持的架构: $ARCH"
        exit 1
        ;;
esac

RELEASE_NAME="vms-lite-v${VERSION}-${ARCH_NAME}"
RELEASE_DIR="release/${RELEASE_NAME}"

echo "========================================"
echo "构建 VMS Lite 发布包"
echo "版本: ${VERSION}"
echo "架构: ${ARCH_NAME}"
echo "========================================"

# 清理旧的发布目录
rm -rf release
mkdir -p "${RELEASE_DIR}"/{bin,etc,systemd,web,scripts}

# 1. 编译 VMS Lite
echo "步骤 1/6: 编译 VMS Lite..."
make clean
make CROSS_COMPILE=arm-linux-gnueabihf- release
cp vms-lite "${RELEASE_DIR}/bin/"
chmod +x "${RELEASE_DIR}/bin/vms-lite"

# 2. 下载 MediaMTX
echo "步骤 2/6: 下载 MediaMTX..."
MTX_VERSION="v1.5.0"
MTX_URL="https://github.com/bluenviron/mediamtx/releases/download/${MTX_VERSION}/mediamtx_${MTX_VERSION}_linux_${MTX_ARCH}.tar.gz"

wget -q -O /tmp/mediamtx.tar.gz "$MTX_URL"
tar -xzf /tmp/mediamtx.tar.gz -C /tmp
cp /tmp/mediamtx "${RELEASE_DIR}/bin/"
chmod +x "${RELEASE_DIR}/bin/mediamtx"
rm /tmp/mediamtx.tar.gz /tmp/mediamtx

# 3. 复制配置文件
echo "步骤 3/6: 复制配置文件..."
cp conf/vms.ini "${RELEASE_DIR}/etc/"
cp conf/mediamtx.yml "${RELEASE_DIR}/etc/"

# 4. 复制 systemd 服务文件
echo "步骤 4/6: 复制服务文件..."
cp systemd/mediamtx.service "${RELEASE_DIR}/systemd/"
cp systemd/vms-lite.service "${RELEASE_DIR}/systemd/"

# 5. 复制 Web 界面
echo "步骤 5/6: 复制 Web 界面..."
cp -r web/* "${RELEASE_DIR}/web/"

# 6. 创建安装脚本
echo "步骤 6/6: 创建安装脚本..."
cat > "${RELEASE_DIR}/scripts/install.sh" <<'EOF'
#!/bin/bash
# install.sh - VMS Lite 安装脚本

set -e

INSTALL_DIR="/opt/vms-lite"
DATA_DIR="/data/vms-lite"

echo "========================================"
echo "  安装 VMS Lite"
echo "========================================"

# 检查root权限
if [ "$EUID" -ne 0 ]; then
    echo "请使用root权限运行此脚本"
    exit 1
fi

# 获取脚本所在目录
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

# 1. 创建安装目录
echo "创建安装目录..."
mkdir -p "${INSTALL_DIR}"/{bin,etc,web,log}
mkdir -p "${DATA_DIR}"/{data,records,snapshots}

# 2. 安装 MediaMTX
echo "安装 MediaMTX..."
mkdir -p /opt/mediamtx
cp "${SCRIPT_DIR}/bin/mediamtx" /opt/mediamtx/
cp "${SCRIPT_DIR}/etc/mediamtx.yml" /opt/mediamtx/
chmod +x /opt/mediamtx/mediamtx

# 3. 安装 VMS Lite
echo "安装 VMS Lite..."
cp "${SCRIPT_DIR}/bin/vms-lite" "${INSTALL_DIR}/bin/"
cp "${SCRIPT_DIR}/etc/vms.ini" "${INSTALL_DIR}/etc/"
cp -r "${SCRIPT_DIR}/web"/* "${INSTALL_DIR}/web/"
chmod +x "${INSTALL_DIR}/bin/vms-lite"

# 4. 更新配置文件中的IP
LOCAL_IP=$(hostname -I | awk '{print $1}')
sed -i "s/\${LOCAL_IP}/${LOCAL_IP}/g" "${INSTALL_DIR}/etc/vms.ini"

# 5. 安装 systemd 服务
echo "安装 systemd 服务..."
cp "${SCRIPT_DIR}/systemd/mediamtx.service" /etc/systemd/system/
cp "${SCRIPT_DIR}/systemd/vms-lite.service" /etc/systemd/system/
systemctl daemon-reload

# 6. 启动服务
echo "启动服务..."
systemctl enable mediamtx
systemctl start mediamtx
sleep 2

if systemctl is-active --quiet mediamtx; then
    echo "✓ MediaMTX 启动成功"
else
    echo "✗ MediaMTX 启动失败"
    systemctl status mediamtx
    exit 1
fi

systemctl enable vms-lite
systemctl start vms-lite
sleep 2

if systemctl is-active --quiet vms-lite; then
    echo "✓ VMS Lite 启动成功"
else
    echo "✗ VMS Lite 启动失败"
    systemctl status vms-lite
    exit 1
fi

echo ""
echo "========================================"
echo "  安装完成！"
echo "========================================"
echo ""
echo "访问地址:"
echo "  Web界面: http://${LOCAL_IP}:8080"
echo "  RTSP:    rtsp://${LOCAL_IP}:8554/{stream_id}"
echo "  HLS:     http://${LOCAL_IP}:8888/{stream_id}"
echo ""
echo "服务管理:"
echo "  systemctl status mediamtx"
echo "  systemctl status vms-lite"
echo ""
EOF

chmod +x "${RELEASE_DIR}/scripts/install.sh"

# 创建卸载脚本
cat > "${RELEASE_DIR}/scripts/uninstall.sh" <<'EOF'
#!/bin/bash
# uninstall.sh - VMS Lite 卸载脚本

set -e

echo "========================================"
echo "  卸载 VMS Lite"
echo "========================================"

# 检查root权限
if [ "$EUID" -ne 0 ]; then
    echo "请使用root权限运行此脚本"
    exit 1
fi

# 停止服务
echo "停止服务..."
systemctl stop vms-lite mediamtx || true
systemctl disable vms-lite mediamtx || true

# 删除 systemd 服务
echo "删除服务文件..."
rm -f /etc/systemd/system/vms-lite.service
rm -f /etc/systemd/system/mediamtx.service
systemctl daemon-reload

# 删除安装文件
echo "删除安装文件..."
rm -rf /opt/vms-lite
rm -rf /opt/mediamtx

# 询问是否删除数据
read -p "是否删除数据目录 /data/vms-lite? (y/N): " -n 1 -r
echo
if [[ $REPLY =~ ^[Yy]$ ]]; then
    rm -rf /data/vms-lite
    echo "数据已删除"
fi

echo ""
echo "卸载完成！"
EOF

chmod +x "${RELEASE_DIR}/scripts/uninstall.sh"

# 创建升级脚本
cat > "${RELEASE_DIR}/scripts/upgrade.sh" <<'EOF'
#!/bin/bash
# upgrade.sh - VMS Lite 升级脚本

set -e

echo "========================================"
echo "  升级 VMS Lite"
echo "========================================"

# 检查root权限
if [ "$EUID" -ne 0 ]; then
    echo "请使用root权限运行此脚本"
    exit 1
fi

# 获取脚本所在目录
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

# 1. 停止服务
echo "停止服务..."
systemctl stop vms-lite mediamtx

# 2. 备份配置
echo "备份配置..."
cp /opt/vms-lite/etc/vms.ini /tmp/vms.ini.bak
cp /opt/mediamtx/mediamtx.yml /tmp/mediamtx.yml.bak

# 3. 升级二进制文件
echo "升级二进制文件..."
cp "${SCRIPT_DIR}/bin/vms-lite" /opt/vms-lite/bin/
cp "${SCRIPT_DIR}/bin/mediamtx" /opt/mediamtx/

# 4. 更新 systemd 服务
echo "更新服务文件..."
cp "${SCRIPT_DIR}/systemd/mediamtx.service" /etc/systemd/system/
cp "${SCRIPT_DIR}/systemd/vms-lite.service" /etc/systemd/system/
systemctl daemon-reload

# 5. 恢复配置（可选：合并新配置）
echo "恢复配置..."
cp /tmp/vms.ini.bak /opt/vms-lite/etc/vms.ini
cp /tmp/mediamtx.yml.bak /opt/mediamtx/mediamtx.yml

# 6. 启动服务
echo "启动服务..."
systemctl start mediamtx
sleep 2
systemctl start vms-lite
sleep 2

# 7. 检查状态
if systemctl is-active --quiet mediamtx && systemctl is-active --quiet vms-lite; then
    echo ""
    echo "✓ 升级成功！"
else
    echo ""
    echo "✗ 服务启动失败，请检查日志"
    systemctl status mediamtx
    systemctl status vms-lite
    exit 1
fi
EOF

chmod +x "${RELEASE_DIR}/scripts/upgrade.sh"

# 创建 README
cat > "${RELEASE_DIR}/README.txt" <<EOF
VMS Lite - 嵌入式GB28181视频管理平台
版本: ${VERSION}
架构: ${ARCH_NAME}

安装步骤:
1. 解压安装包
   tar -xzf ${RELEASE_NAME}.tar.gz
   cd ${RELEASE_NAME}

2. 运行安装脚本
   sudo ./scripts/install.sh

3. 访问Web界面
   http://设备IP:8080

升级:
   sudo ./scripts/upgrade.sh

卸载:
   sudo ./scripts/uninstall.sh

技术支持:
   https://github.com/your-org/vms-lite
EOF

# 复制许可证
cp LICENSE "${RELEASE_DIR}/"

# 7. 打包
echo ""
echo "打包发布文件..."
cd release
tar -czf "${RELEASE_NAME}.tar.gz" "${RELEASE_NAME}"
cd ..

# 计算校验和
echo "计算校验和..."
cd release
sha256sum "${RELEASE_NAME}.tar.gz" > "${RELEASE_NAME}.tar.gz.sha256"
cd ..

# 显示结果
echo ""
echo "========================================"
echo "  构建完成！"
echo "========================================"
echo ""
echo "发布包: release/${RELEASE_NAME}.tar.gz"
echo "大小: $(du -h release/${RELEASE_NAME}.tar.gz | awk '{print $1}')"
echo "SHA256: $(cat release/${RELEASE_NAME}.tar.gz.sha256 | awk '{print $1}')"
echo ""
ls -lh release/
```

### 2.2 Makefile 更新

```makefile
# 添加 release 目标
.PHONY: release package

release: CXXFLAGS += -DNDEBUG
release: clean all strip

strip:
	$(CROSS_COMPILE)strip $(TARGET)

package:
	@bash scripts/build-release.sh
```

---

## 3. 使用方法

### 3.1 构建发布包

```bash
# 在开发机上构建
cd /Users/barone/code/vms
chmod +x scripts/build-release.sh
./scripts/build-release.sh

# 生成文件
# release/vms-lite-v1.0.0-arm64.tar.gz
# release/vms-lite-v1.0.0-arm64.tar.gz.sha256
```

### 3.2 部署到目标设备

```bash
# 1. 上传到目标设备
scp release/vms-lite-v1.0.0-arm64.tar.gz root@192.168.1.100:/tmp/

# 2. 在目标设备上安装
ssh root@192.168.1.100
cd /tmp
tar -xzf vms-lite-v1.0.0-arm64.tar.gz
cd vms-lite-v1.0.0-arm64
./scripts/install.sh
```

### 3.3 验证安装

```bash
# 检查服务状态
systemctl status mediamtx
systemctl status vms-lite

# 查看日志
journalctl -u mediamtx -f
journalctl -u vms-lite -f

# 测试API
curl http://localhost:8080/api/devices
curl http://localhost:9997/v3/config/global/get
```

---

## 4. 多架构打包

### 4.1 批量构建脚本

```bash
#!/bin/bash
# build-all-arch.sh - 构建所有架构的发布包

ARCHITECTURES=("armv7" "arm64" "amd64")

for arch in "${ARCHITECTURES[@]}"; do
    echo "构建 ${arch} 架构..."
    
    # 设置交叉编译工具链
    case "$arch" in
        "armv7")
            export CROSS_COMPILE=arm-linux-gnueabihf-
            ;;
        "arm64")
            export CROSS_COMPILE=aarch64-linux-gnu-
            ;;
        "amd64")
            export CROSS_COMPILE=
            ;;
    esac
    
    # 构建
    ./scripts/build-release.sh
    
    echo "${arch} 构建完成"
    echo ""
done

echo "所有架构构建完成！"
ls -lh release/
```

---

## 5. 离线部署包

### 5.1 包含依赖库

```bash
# 打包依赖库
mkdir -p release/vms-lite-v1.0.0-arm64/lib

# 复制共享库
ldd bin/vms-lite | grep "=>" | awk '{print $3}' | xargs -I '{}' cp -v '{}' release/vms-lite-v1.0.0-arm64/lib/

# 修改 install.sh，添加库路径
echo 'export LD_LIBRARY_PATH=/opt/vms-lite/lib:$LD_LIBRARY_PATH' >> /etc/profile.d/vms-lite.sh
```

### 5.2 完全离线包

```bash
# 包含 MediaMTX 二进制
# 包含所有依赖的 .so 库
# 包含安装脚本
# 不需要网络连接即可完成安装
```

---

## 6. 版本管理

### 6.1 版本号规范

```
v1.0.0
 │ │ │
 │ │ └─ 补丁版本（Bug修复）
 │ └─── 次版本（新功能）
 └───── 主版本（不兼容更新）
```

### 6.2 发布检查清单

```bash
# release-checklist.sh
#!/bin/bash

echo "发布前检查清单"
echo "==============="

# 1. 代码检查
echo "[ ] 代码已提交到git"
echo "[ ] 版本号已更新"
echo "[ ] CHANGELOG已更新"

# 2. 编译检查
echo "[ ] 编译通过"
echo "[ ] 单元测试通过"
echo "[ ] 集成测试通过"

# 3. 功能检查
echo "[ ] 设备注册功能正常"
echo "[ ] 实时视频播放正常"
echo "[ ] MediaMTX推流正常"
echo "[ ] Web界面可访问"

# 4. 性能检查
echo "[ ] 内存占用 < 200MB (20路)"
echo "[ ] CPU占用 < 50% (20路)"
echo "[ ] 启动时间 < 10秒"

# 5. 打包检查
echo "[ ] 安装脚本测试通过"
echo "[ ] 升级脚本测试通过"
echo "[ ] 卸载脚本测试通过"
echo "[ ] README文档完整"
```

---

## 7. 总结

### 优势

✅ **一键安装** - 解压即用，无需手动配置  
✅ **独立部署** - MediaMTX和VMS分离，故障隔离  
✅ **易于升级** - 平滑升级，保留配置和数据  
✅ **多架构支持** - armv7/arm64/x86_64  
✅ **离线部署** - 可选离线安装包  

### 发布物清单

```
release/
├── vms-lite-v1.0.0-armv7.tar.gz
├── vms-lite-v1.0.0-armv7.tar.gz.sha256
├── vms-lite-v1.0.0-arm64.tar.gz
├── vms-lite-v1.0.0-arm64.tar.gz.sha256
├── vms-lite-v1.0.0-amd64.tar.gz
└── vms-lite-v1.0.0-amd64.tar.gz.sha256
```

### 安装后目录

```
/opt/vms-lite/          # VMS安装目录
/opt/mediamtx/          # MediaMTX安装目录
/data/vms-lite/         # 数据目录
/etc/systemd/system/    # 服务文件
```
