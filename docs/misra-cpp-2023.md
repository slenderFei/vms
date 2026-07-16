# MISRA C++ 2023 编码规范

## 概述

MISRA C++ 2023 是针对安全关键和嵌入式系统的C++编码标准。本文档列出VMS Lite项目应遵循的核心规则。

---

## 1. 核心原则

### 1.1 强制规则 (Required)
必须遵守，不允许偏离

### 1.2 建议规则 (Advisory)
应当遵守，允许合理偏离并记录

### 1.3 文档化偏离
所有偏离必须记录原因和风险评估

---

## 2. VMS Lite 适用规则

### 2.1 类型和声明

#### Rule 3-1-1 (Required)
**对象应当只声明一次**

```cpp
// ❌ 错误：重复声明
extern int device_count;
extern int device_count;  // 重复

// ✅ 正确：只在头文件中声明一次
// device_manager.hpp
extern int device_count;

// device_manager.cpp
int device_count = 0;
```

#### Rule 3-9-1 (Required)
**类型应当明确指定，避免隐式转换**

```cpp
// ❌ 错误：隐式转换
uint16_t port = 5060;
int fd = socket(AF_INET, SOCK_DGRAM, 0);
bind(fd, addr, port);  // uint16_t隐式转为socklen_t

// ✅ 正确：显式转换
bind(fd, addr, static_cast<socklen_t>(port));
```

#### Rule 3-9-3 (Required)
**应当使用fixed-width整数类型**

```cpp
// ❌ 错误：使用平台相关类型
unsigned int device_id;  // 平台相关大小
long timestamp;

// ✅ 正确：使用固定宽度类型
#include <cstdint>

uint32_t device_id;
int64_t timestamp;
```

### 2.2 表达式和语句

#### Rule 5-0-2 (Required)
**限制表达式副作用**

```cpp
// ❌ 错误：复杂表达式
if (++index < devices.size() && devices[index++].online) {
    // index被修改两次
}

// ✅ 正确：清晰的逻辑
++index;
if (index < devices.size() && devices[index].online) {
    // 清晰明确
}
```

#### Rule 6-4-3 (Required)
**switch语句必须有default**

```cpp
// ❌ 错误：缺少default
switch (msg_type) {
    case MSG_REGISTER:
        handleRegister();
        break;
    case MSG_INVITE:
        handleInvite();
        break;
}

// ✅ 正确：包含default
switch (msg_type) {
    case MSG_REGISTER:
        handleRegister();
        break;
    case MSG_INVITE:
        handleInvite();
        break;
    default:
        logError("Unknown message type");
        break;
}
```

#### Rule 6-4-5 (Required)
**switch case必须以break/return/throw结束**

```cpp
// ❌ 错误：fall-through
switch (status) {
    case STATUS_INIT:
        initialize();
        // 缺少break，fall-through到下一个case
    case STATUS_READY:
        start();
        break;
}

// ✅ 正确：显式break
switch (status) {
    case STATUS_INIT:
        initialize();
        break;
    case STATUS_READY:
        start();
        break;
    default:
        break;
}
```

### 2.3 内存管理

#### Rule 18-4-1 (Required)
**避免使用动态内存分配**

```cpp
// ❌ 错误：在嵌入式中使用new/delete
Device* dev = new Device();
delete dev;

std::vector<Device> devices;  // 内部使用动态分配

// ✅ 正确：使用固定大小容器
#include <array>

std::array<Device, 20> devices;  // 编译期固定大小

// 或使用内存池
MemoryPool<Device, 20> device_pool;
Device* dev = device_pool.allocate();
device_pool.deallocate(dev);
```

#### Rule 18-0-3 (Required)
**C风格数组应当用std::array替代**

```cpp
// ❌ 错误：C风格数组
Device devices[20];
uint8_t buffer[2048];

// ✅ 正确：使用std::array
#include <array>

std::array<Device, 20> devices;
std::array<uint8_t, 2048> buffer;
```

### 2.4 异常处理

#### Rule 15-3-2 (Advisory)
**异常应当在适当层级捕获**

```cpp
// ✅ 在嵌入式系统中，建议禁用异常
// 编译选项: -fno-exceptions

// 使用std::optional代替异常
std::optional<Device> findDevice(const std::string& id) {
    auto it = devices.find(id);
    if (it != devices.end()) {
        return it->second;
    }
    return std::nullopt;  // 不抛出异常
}
```

#### Rule 15-5-1 (Required)
**不应当从析构函数抛出异常**

```cpp
// ❌ 错误：析构函数抛异常
class Connection {
    ~Connection() {
        if (!close()) {
            throw std::runtime_error("Close failed");  // 危险！
        }
    }
};

// ✅ 正确：析构函数不抛异常
class Connection {
    ~Connection() noexcept {
        if (!close()) {
            logError("Close failed");  // 记录错误但不抛出
        }
    }
};
```

### 2.5 指针和引用

#### Rule 5-2-12 (Required)
**不应当使用多级指针**

```cpp
// ❌ 错误：多级指针
void processDevice(Device** dev) {
    *dev = new Device();  // 混乱的所有权
}

// ✅ 正确：使用引用或智能指针
void processDevice(Device& dev) {
    // 清晰的语义
}

// 或使用unique_ptr
void processDevice(std::unique_ptr<Device>& dev) {
    dev = std::make_unique<Device>();
}
```

#### Rule 7-5-1 (Required)
**函数应当返回值或引用，不应返回指向局部变量的指针**

```cpp
// ❌ 错误：返回局部变量指针
const char* getDeviceName() {
    char name[64] = "Device";
    return name;  // 悬空指针！
}

// ✅ 正确：返回string或string_view
std::string getDeviceName() {
    return "Device";
}

std::string_view getDeviceName() {
    static constexpr const char* name = "Device";
    return name;
}
```

### 2.6 初始化

#### Rule 8-5-2 (Required)
**所有变量必须初始化**

```cpp
// ❌ 错误：未初始化变量
int device_count;
uint32_t ssrc;
bool online;

// ✅ 正确：初始化所有变量
int device_count = 0;
uint32_t ssrc = 0;
bool online = false;

// 或使用初始化列表
struct Device {
    uint32_t id{0};
    bool online{false};
    std::string name{};
};
```

### 2.7 类型转换

#### Rule 5-2-2 (Required)
**应当使用C++风格的类型转换**

```cpp
// ❌ 错误：C风格转换
void* ptr = malloc(size);
Device* dev = (Device*)ptr;

// ✅ 正确：C++风格转换
auto* dev = static_cast<Device*>(ptr);
auto* data = reinterpret_cast<uint8_t*>(buffer);
```

#### Rule 5-2-4 (Required)
**不应使用reinterpret_cast在指针和整数间转换**

```cpp
// ❌ 错误：指针转整数
uintptr_t addr = reinterpret_cast<uintptr_t>(ptr);

// ✅ 正确：如果必须，使用std::bit_cast (C++20)
// 或明确记录为MISRA偏离
```

### 2.8 并发

#### Rule 17-0-2 (Required)
**名称不应在多个命名空间中声明**

```cpp
// ❌ 错误：重复名称
namespace sip {
    class Device {};
}
namespace http {
    class Device {};  // 容易混淆
}

// ✅ 正确：使用清晰的名称
namespace sip {
    class SipDevice {};
}
namespace http {
    class HttpEndpoint {};
}
```

### 2.9 资源管理 (RAII)

#### Rule 15-1-1 (Required)
**应当使用RAII管理资源**

```cpp
// ❌ 错误：手动管理资源
int fd = socket(AF_INET, SOCK_DGRAM, 0);
// ... 使用fd
close(fd);  // 可能忘记或异常时不执行

// ✅ 正确：RAII封装
class Socket {
private:
    int fd_{-1};
    
public:
    Socket() : fd_(socket(AF_INET, SOCK_DGRAM, 0)) {
        if (fd_ < 0) {
            throw std::runtime_error("Socket creation failed");
        }
    }
    
    ~Socket() {
        if (fd_ >= 0) {
            close(fd_);
        }
    }
    
    // 禁止拷贝
    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;
    
    // 允许移动
    Socket(Socket&& other) noexcept : fd_(other.fd_) {
        other.fd_ = -1;
    }
    
    int get() const { return fd_; }
};
```

---

## 3. 静态分析工具

### 3.1 推荐工具

```bash
# 1. Clang-Tidy (支持MISRA检查)
clang-tidy --checks='*,misra-*' \
    --config-file=.clang-tidy \
    src/*.cpp

# 2. Cppcheck (MISRA插件)
cppcheck --addon=misra \
    --enable=all \
    --suppress=missingIncludeSystem \
    src/

# 3. PC-lint Plus (商业，最全面)
pclp64 \
    au-misra-cpp-2023.lnt \
    src/*.cpp
```

### 3.2 .clang-tidy 配置

```yaml
# .clang-tidy
Checks: >
  *,
  -readability-magic-numbers,
  -cppcoreguidelines-avoid-magic-numbers,
  -cppcoreguidelines-pro-bounds-array-to-pointer-decay,
  misra-*

CheckOptions:
  - key: readability-identifier-naming.ClassCase
    value: CamelCase
  - key: readability-identifier-naming.FunctionCase
    value: camelBack
  - key: readability-identifier-naming.VariableCase
    value: lower_case
  - key: readability-identifier-naming.ConstantCase
    value: UPPER_CASE
```

### 3.3 编译选项

```makefile
# Makefile - MISRA合规编译选项
CXXFLAGS += -std=c++17
CXXFLAGS += -Wall -Wextra -Wpedantic
CXXFLAGS += -Werror
CXXFLAGS += -Wconversion           # 隐式转换警告
CXXFLAGS += -Wsign-conversion      # 符号转换警告
CXXFLAGS += -Wcast-qual            # const转换警告
CXXFLAGS += -Wfloat-equal          # 浮点比较警告
CXXFLAGS += -Wformat=2             # printf格式检查
CXXFLAGS += -fno-exceptions        # 禁用异常（嵌入式）
CXXFLAGS += -fno-rtti              # 禁用RTTI（减小体积）
```

---

## 4. MISRA偏离记录

### 4.1 偏离模板

```cpp
// MISRA Deviation: Rule 18-4-1
// Reason: 使用内存池管理，虽然内部使用placement new，
//         但已通过内存池封装确保安全
// Risk Assessment: Low - 内存池预分配，无碎片风险
// Alternative: 使用固定数组，但需要更多内存
template<typename T, size_t N>
class MemoryPool {
    // ... 实现
};
```

### 4.2 偏离记录表

| 规则编号 | 类型 | 文件 | 行号 | 原因 | 风险 | 批准人 |
|---------|------|------|------|------|------|--------|
| 18-4-1 | Required | memory_pool.hpp | 45 | 内存池使用placement new | Low | 张三 |
| 5-2-4 | Required | rtp_handler.cpp | 123 | 硬件寄存器地址转换 | Low | 李四 |

---

## 5. 代码审查清单

### 5.1 MISRA检查清单

```markdown
## 类型和声明
- [ ] 所有变量已初始化
- [ ] 使用固定宽度整数类型 (uint32_t, int64_t)
- [ ] 避免隐式类型转换

## 控制流
- [ ] switch语句包含default
- [ ] 所有case以break/return结束
- [ ] 避免复杂的表达式副作用

## 内存管理
- [ ] 避免动态内存分配 (new/delete)
- [ ] 使用std::array代替C数组
- [ ] RAII管理所有资源

## 指针
- [ ] 避免多级指针
- [ ] 不返回局部变量指针
- [ ] 使用引用代替指针（当可能时）

## 并发
- [ ] 避免数据竞争
- [ ] 正确使用std::atomic
- [ ] 互斥锁正确配对

## 异常
- [ ] 考虑禁用异常 (-fno-exceptions)
- [ ] 使用std::optional代替异常
- [ ] 析构函数标记noexcept
```

---

## 6. VMS Lite 项目特定规则

### 6.1 嵌入式系统规则

```cpp
// 1. 禁用异常和RTTI
// CMakeLists.txt
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fno-exceptions -fno-rtti")

// 2. 使用固定大小容器
constexpr size_t MAX_DEVICES = 20;
std::array<Device, MAX_DEVICES> devices;

// 3. 避免递归（嵌入式栈空间有限）
// ❌ 错误：递归
void processTree(Node* node) {
    if (node) {
        processTree(node->left);
        processTree(node->right);
    }
}

// ✅ 正确：迭代
void processTree(Node* root) {
    std::array<Node*, 100> stack;
    size_t top = 0;
    stack[top++] = root;
    
    while (top > 0) {
        Node* node = stack[--top];
        // 处理...
    }
}
```

### 6.2 实时性规则

```cpp
// 1. 避免不确定性操作
// ❌ 错误：动态分配（时间不确定）
std::vector<RtpPacket> packets;
packets.push_back(packet);  // 可能触发realloc

// ✅ 正确：固定大小环形缓冲区
RingBuffer<RtpPacket, 256> packets;
packets.push(packet);  // O(1)时间

// 2. 限制循环次数
// ❌ 错误：无界循环
while (hasData()) {
    process();  // 可能无限循环
}

// ✅ 正确：限制最大次数
constexpr size_t MAX_ITERATIONS = 1000;
size_t count = 0;
while (hasData() && count++ < MAX_ITERATIONS) {
    process();
}
```

---

## 7. 总结

### 7.1 核心要点

✅ **类型安全** - 使用固定宽度类型，避免隐式转换  
✅ **内存安全** - 避免动态分配，使用RAII  
✅ **确定性** - 避免递归，限制循环  
✅ **可追溯** - 记录所有偏离  
✅ **工具验证** - 使用静态分析工具  

### 7.2 VMS Lite特定实践

- 禁用异常和RTTI（减小体积）
- 使用内存池代替动态分配
- 固定大小容器（std::array）
- 环形缓冲区实现实时性
- 所有资源RAII管理

### 7.3 持续改进

```bash
# 每次提交前运行检查
make check-misra

# CI/CD集成
# .github/workflows/misra-check.yml
- name: MISRA Check
  run: |
    clang-tidy --checks='misra-*' src/*.cpp
    cppcheck --addon=misra src/
```
