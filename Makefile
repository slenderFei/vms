CXX ?= g++
GO ?= go
TARGET ?= vms-lite
BUILD_DIR ?= build
PUSHER_TARGET ?= $(BUILD_DIR)/vms-pusher$(EXEEXT)
UNAME_S := $(shell uname -s)
EXEEXT :=
ifeq ($(UNAME_S),Windows_NT)
EXEEXT := .exe
endif

SRCS := $(shell find src -name '*.cpp' ! -path 'src/pusher/*' | sort)
OBJS := $(SRCS:%=$(BUILD_DIR)/%.o)
PUSHER_SRCS := src/pusher/main.cpp src/common/utils.cpp
PUSHER_OBJS := $(PUSHER_SRCS:%=$(BUILD_DIR)/%.o)
MEDIAMTX_DIR ?= vendor/mediamtx
MEDIAMTX_TARGET ?= $(BUILD_DIR)/mediamtx$(EXEEXT)
MEDIAMTX_SRCS := $(shell find $(MEDIAMTX_DIR) -name '*.go' 2>/dev/null | sort)
MEDIAMTX_BUILD_SCRIPT := scripts/build_mediamtx.sh

CPPFLAGS ?= -Iinclude
CXXFLAGS ?= -std=c++17 -Os -Wall -Wextra -Wpedantic -ffunction-sections -fdata-sections
ifeq ($(UNAME_S),Darwin)
LDFLAGS ?= -Wl,-dead_strip
else
LDFLAGS ?= -Wl,--gc-sections
endif
LDLIBS ?= $(shell pkg-config --libs sqlite3 2>/dev/null || echo -lsqlite3) -pthread

.PHONY: all clean run mediamtx pusher package package-linux-x86_64

all: $(TARGET) $(MEDIAMTX_TARGET) $(PUSHER_TARGET)

mediamtx: $(MEDIAMTX_TARGET)

pusher: $(PUSHER_TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(PUSHER_TARGET): $(PUSHER_OBJS)
	$(CXX) $(LDFLAGS) -o $@ $^ -pthread

$(MEDIAMTX_TARGET): $(MEDIAMTX_SRCS) $(MEDIAMTX_DIR)/go.mod $(MEDIAMTX_DIR)/go.sum $(MEDIAMTX_BUILD_SCRIPT)
	@mkdir -p $(dir $@)
	GO=$(GO) $(MEDIAMTX_BUILD_SCRIPT) $(MEDIAMTX_DIR) "$(abspath $@)"

$(BUILD_DIR)/%.cpp.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET) -c etc/vms.ini

package:
	./scripts/package_vms_lite.sh

package-linux-x86_64:
	./scripts/package_linux_x86_64.sh

clean:
	rm -rf $(BUILD_DIR) $(TARGET) dist
