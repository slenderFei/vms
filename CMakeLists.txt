cmake_minimum_required(VERSION 3.16)
project(vms_lite VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(VMS_LITE_EMBEDDED_OPTIMIZE "Enable size-oriented embedded build flags" ON)
option(VMS_LITE_BUILD_MEDIAMTX "Build bundled MediaMTX from vendor/mediamtx" ON)
option(VMS_LITE_BUILD_VIDEOPIPE "Build the vendored VideoPipe runtime" ON)

find_package(Threads REQUIRED)
find_package(SQLite3 REQUIRED)

if(VMS_LITE_BUILD_MEDIAMTX)
    find_program(GO_EXECUTABLE go)
    if(NOT GO_EXECUTABLE)
        message(FATAL_ERROR "Go compiler not found. Install Go or configure with -DVMS_LITE_BUILD_MEDIAMTX=OFF")
    endif()

    set(MEDIAMTX_SOURCE_DIR "${PROJECT_SOURCE_DIR}/vendor/mediamtx")
    if(NOT EXISTS "${MEDIAMTX_SOURCE_DIR}/go.mod")
        message(FATAL_ERROR "MediaMTX submodule is missing. Run: git submodule update --init --recursive")
    endif()

    file(GLOB_RECURSE MEDIAMTX_GO_SOURCES CONFIGURE_DEPENDS
        "${MEDIAMTX_SOURCE_DIR}/*.go"
        "${MEDIAMTX_SOURCE_DIR}/go.mod"
        "${MEDIAMTX_SOURCE_DIR}/go.sum"
    )

    set(MEDIAMTX_BINARY "${CMAKE_BINARY_DIR}/mediamtx${CMAKE_EXECUTABLE_SUFFIX}")
    set(MEDIAMTX_BUILD_SCRIPT "${PROJECT_SOURCE_DIR}/scripts/build_mediamtx.sh")
    add_custom_command(
        OUTPUT "${MEDIAMTX_BINARY}"
        COMMAND "${CMAKE_COMMAND}" -E env "GO=${GO_EXECUTABLE}" "${MEDIAMTX_BUILD_SCRIPT}" "${MEDIAMTX_SOURCE_DIR}" "${MEDIAMTX_BINARY}"
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        DEPENDS ${MEDIAMTX_GO_SOURCES} "${MEDIAMTX_BUILD_SCRIPT}"
        COMMENT "Building bundled MediaMTX"
        VERBATIM
    )
    add_custom_target(mediamtx_bundle ALL DEPENDS "${MEDIAMTX_BINARY}")
endif()

file(GLOB_RECURSE VMS_LITE_SOURCES CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/src/*.cpp"
)
list(FILTER VMS_LITE_SOURCES EXCLUDE REGEX ".*/src/pusher/.*")
list(FILTER VMS_LITE_SOURCES EXCLUDE REGEX ".*/src/videopipe_runtime\\.cpp$")

add_executable(vms-lite ${VMS_LITE_SOURCES})
if(TARGET mediamtx_bundle)
    add_dependencies(vms-lite mediamtx_bundle)
endif()

add_executable(vms-pusher
    "${PROJECT_SOURCE_DIR}/src/pusher/main.cpp"
    "${PROJECT_SOURCE_DIR}/src/common/utils.cpp"
)

target_include_directories(vms-lite PRIVATE
    "${PROJECT_SOURCE_DIR}/include"
)
target_include_directories(vms-pusher PRIVATE
    "${PROJECT_SOURCE_DIR}/include"
)

target_link_libraries(vms-lite PRIVATE
    SQLite::SQLite3
    Threads::Threads
)
target_link_libraries(vms-pusher PRIVATE
    Threads::Threads
)

if(VMS_LITE_BUILD_VIDEOPIPE)
    find_package(OpenCV QUIET COMPONENTS core imgproc objdetect video videoio)
    if(OpenCV_FOUND)
        add_executable(vms-videopipe
            "${PROJECT_SOURCE_DIR}/src/videopipe_runtime.cpp"
            "${PROJECT_SOURCE_DIR}/vendor/videopipe/nodes/vp_node.cpp"
            "${PROJECT_SOURCE_DIR}/vendor/videopipe/nodes/vp_meta_publisher.cpp"
            "${PROJECT_SOURCE_DIR}/vendor/videopipe/nodes/vp_meta_subscriber.cpp"
            "${PROJECT_SOURCE_DIR}/vendor/videopipe/nodes/vp_src_node.cpp"
            "${PROJECT_SOURCE_DIR}/vendor/videopipe/nodes/vp_app_src_node.cpp"
            "${PROJECT_SOURCE_DIR}/vendor/videopipe/nodes/vp_des_node.cpp"
            "${PROJECT_SOURCE_DIR}/vendor/videopipe/nodes/vp_app_des_node.cpp"
            "${PROJECT_SOURCE_DIR}/vendor/videopipe/objects/vp_meta.cpp"
            "${PROJECT_SOURCE_DIR}/vendor/videopipe/objects/vp_frame_meta.cpp"
            "${PROJECT_SOURCE_DIR}/vendor/videopipe/objects/vp_frame_target.cpp"
            "${PROJECT_SOURCE_DIR}/vendor/videopipe/objects/vp_frame_face_target.cpp"
            "${PROJECT_SOURCE_DIR}/vendor/videopipe/objects/vp_frame_pose_target.cpp"
            "${PROJECT_SOURCE_DIR}/vendor/videopipe/objects/vp_frame_text_target.cpp"
            "${PROJECT_SOURCE_DIR}/vendor/videopipe/objects/ba/vp_ba_result.cpp"
            "${PROJECT_SOURCE_DIR}/vendor/videopipe/objects/vp_control_meta.cpp"
            "${PROJECT_SOURCE_DIR}/vendor/videopipe/objects/vp_image_record_control_meta.cpp"
            "${PROJECT_SOURCE_DIR}/vendor/videopipe/objects/vp_video_record_control_meta.cpp"
            "${PROJECT_SOURCE_DIR}/vendor/videopipe/objects/shapes/vp_rect.cpp"
            "${PROJECT_SOURCE_DIR}/vendor/videopipe/objects/shapes/vp_point.cpp"
            "${PROJECT_SOURCE_DIR}/vendor/videopipe/objects/shapes/vp_size.cpp"
            "${PROJECT_SOURCE_DIR}/vendor/videopipe/utils/logger/vp_logger.cpp"
            "${PROJECT_SOURCE_DIR}/vendor/videopipe/utils/logger/vp_log_file_writer.cpp"
        )
        target_include_directories(vms-videopipe PRIVATE
            "${PROJECT_SOURCE_DIR}/vendor/videopipe"
            "${OpenCV_INCLUDE_DIRS}"
        )
        target_link_libraries(vms-videopipe PRIVATE ${OpenCV_LIBS} Threads::Threads)
        target_compile_options(vms-videopipe PRIVATE -Wall -Wextra -Wpedantic)
    else()
        message(WARNING "OpenCV not found; vms-videopipe will not be built")
    endif()
endif()

target_compile_options(vms-lite PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)
target_compile_options(vms-pusher PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

if(VMS_LITE_EMBEDDED_OPTIMIZE)
    target_compile_options(vms-lite PRIVATE
        -Os
        -ffunction-sections
        -fdata-sections
    )
    target_compile_options(vms-pusher PRIVATE
        -Os
        -ffunction-sections
        -fdata-sections
    )
    if(APPLE)
        target_link_options(vms-lite PRIVATE -Wl,-dead_strip)
        target_link_options(vms-pusher PRIVATE -Wl,-dead_strip)
    else()
        target_link_options(vms-lite PRIVATE -Wl,--gc-sections)
        target_link_options(vms-pusher PRIVATE -Wl,--gc-sections)
    endif()
endif()

install(TARGETS vms-lite vms-pusher
    RUNTIME DESTINATION /opt/vms-lite/bin
)

if(TARGET vms-videopipe)
    install(TARGETS vms-videopipe RUNTIME DESTINATION /opt/vms-lite/bin)
endif()

if(VMS_LITE_BUILD_MEDIAMTX)
    install(PROGRAMS "${MEDIAMTX_BINARY}"
        DESTINATION /opt/vms-lite/bin
    )
    install(FILES conf/mediamtx.yml
        DESTINATION /opt/vms-lite/etc
    )
endif()

install(FILES etc/vms.ini etc/pusher.ini
    DESTINATION /opt/vms-lite/etc
)

message(STATUS "VMS-lite Version: ${PROJECT_VERSION}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
