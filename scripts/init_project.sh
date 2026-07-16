# VMS项目初始化脚本

## 创建基础目录结构

```bash
#!/bin/bash

# 项目根目录
PROJECT_ROOT="/Users/barone/code/vms"
cd $PROJECT_ROOT

# 创建源代码目录
mkdir -p src/{sip,media,device,record,cascade,security,api,common,config}

# 创建头文件目录
mkdir -p include/vms/{sip,media,device,record,cascade,security,api,common,config}

# 创建第三方库目录
mkdir -p third_party

# 创建测试目录
mkdir -p tests/{unit,integration,performance}

# 创建配置文件目录
mkdir -p conf

# 创建数据目录
mkdir -p data/{records,snapshots}

# 创建日志目录
mkdir -p logs

# 创建脚本目录
mkdir -p scripts

# 创建前端目录
mkdir -p web/{src,public}

echo "目录结构创建完成！"
