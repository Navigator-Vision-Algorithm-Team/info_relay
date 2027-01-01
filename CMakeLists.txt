# info_relay - 串口与导航通信中转进程
# Copyright (c) 2026 Navigator Vision Team
#
# 代码来源 / Source: Navigator Vision Team
# 仓库 / Repository: https://github.com/skiwal/info_relay
# 队徽 / Team logo: assets/logo.jpg
# SPDX-License-Identifier: MIT

# =====================================================================================
#  info_relay —— 通信中转进程（独立工程）
#
#  分层：src/ 转发主流程；tools/ 通用工具与收发工具；IO/ 通信抽象与 serial/can 实现；
#        protocol/packets/ 每个数据包一份 schema（字节布局 + 字段表）；
#        protocol/packet/ 唯一的通用接收引擎 rx.* 与唯一的通用发送引擎 tx.*；
#        protocol/roles/ 每个兵种×年份的清单（决定该组合收哪些包、发哪些包）。
#  依赖：yaml-cpp、spdlog/fmt、Eigen3、iceoryx2（系统库）、3rdparty/serial。
#        刻意不依赖 ROS 2、OpenCV 与 FFmpeg —— 它们属于导航/视觉侧工程。
#
#  「写死」在代码里的东西 = 数据包的 schema + 兵种×年份清单。编译期由清单决定收/发：
#    中转进程 info_relay：INFO_RELAY_ROBOT（兵种）+ INFO_RELAY_REFEREE_YEAR（年份）
#      按 protocol/roles/<兵种>_<年份>.hpp 清单编译。
#    接收工具 ir_packet_rx / 发送工具 ir_packet_tx：INFO_RELAY_TOOL_ROLE + INFO_RELAY_TOOL_YEAR
#      两个工具共用通用 rx/tx 引擎，按目标清单里的 Rx/Tx 分组自动列出/接收/编码该组合的数据包。
# =====================================================================================
cmake_minimum_required(VERSION 3.16)

project(info_relay VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "构建类型" FORCE)
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(platform)

find_package(Threads REQUIRED)
find_package(yaml-cpp REQUIRED)
find_package(spdlog REQUIRED)
find_package(fmt REQUIRED)
find_package(Eigen3 REQUIRED)
find_package(iceoryx2-cxx REQUIRED)

message(STATUS "[info_relay] iceoryx2 配置目录 ${iceoryx2-cxx_DIR}")

add_subdirectory(3rdparty/serial)

# ---------------------------------------------------------------------------
# 兵种名与年份校验（供中转进程与收发工具共用）
# ---------------------------------------------------------------------------
# 兵种名规整：hero/infantry/sentry（也接受 1/3/7）
function(info_relay_role_slug input out_slug)
  if(input STREQUAL "hero" OR input STREQUAL "1")
    set(${out_slug} hero PARENT_SCOPE)
  elseif(input STREQUAL "infantry" OR input STREQUAL "3")
    set(${out_slug} infantry PARENT_SCOPE)
  elseif(input STREQUAL "sentry" OR input STREQUAL "7")
    set(${out_slug} sentry PARENT_SCOPE)
  else()
    message(FATAL_ERROR "[info_relay] 未知兵种 \"${input}\"：只支持 hero / infantry / sentry（或 1 / 3 / 7）")
  endif()
endfunction()

function(info_relay_validate_year option value)
  if(NOT value STREQUAL "2026" AND NOT value STREQUAL "2027")
    message(FATAL_ERROR "[info_relay] ${option}=${value} 未知：只支持 2026 / 2027")
  endif()
endfunction()

# 把兵种 slug + 年份拼成 C++ 清单结构体名，如 infantry + 2027 -> Infantry2027
function(info_relay_profile_class slug year out_class)
  string(SUBSTRING "${slug}" 0 1 _first)
  string(TOUPPER "${_first}" _first)
  string(SUBSTRING "${slug}" 1 -1 _rest)
  set(${out_class} "${_first}${_rest}${year}" PARENT_SCOPE)
endfunction()

# ---------------------------------------------------------------------------
# relay_tools：配置 / 日志 / 退出信号 / 路径解析
# ---------------------------------------------------------------------------
add_library(relay_tools STATIC
    tools/logger.cpp
    tools/exiter.cpp
    tools/paths.cpp
    tools/config.cpp
)
target_include_directories(relay_tools PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_BINARY_DIR}/generated
)
target_link_libraries(relay_tools PUBLIC yaml-cpp Eigen3::Eigen Threads::Threads)

if(TARGET spdlog::spdlog)
  target_link_libraries(relay_tools PUBLIC spdlog::spdlog)
endif()
if(TARGET fmt::fmt)
  target_link_libraries(relay_tools PUBLIC fmt::fmt)
endif()

# ---------------------------------------------------------------------------
# 目标配置：中转进程按「兵种 × 年份清单」编译
# ---------------------------------------------------------------------------
set(INFO_RELAY_ROBOT "infantry" CACHE STRING "目标兵种：hero / infantry / sentry")
set_property(CACHE INFO_RELAY_ROBOT PROPERTY STRINGS hero infantry sentry)
info_relay_role_slug("${INFO_RELAY_ROBOT}" INFO_RELAY_ROBOT_SLUG)
if(INFO_RELAY_ROBOT_SLUG STREQUAL "hero")
  set(INFO_RELAY_ROBOT_ID 1)
elseif(INFO_RELAY_ROBOT_SLUG STREQUAL "infantry")
  set(INFO_RELAY_ROBOT_ID 3)
else()
  set(INFO_RELAY_ROBOT_ID 7)
endif()

set(INFO_RELAY_REFEREE_YEAR "2027" CACHE STRING "协议年份：2026 / 2027（同时决定兵种×年份清单）")
set(INFO_RELAY_HOST_YEAR "2027" CACHE STRING "下位机（Host）协议年份：2026 / 2027（兼容选项；下位机包由清单决定）")
info_relay_validate_year(INFO_RELAY_REFEREE_YEAR ${INFO_RELAY_REFEREE_YEAR})
info_relay_validate_year(INFO_RELAY_HOST_YEAR ${INFO_RELAY_HOST_YEAR})

set(INFO_RELAY_ACTIVE_PROFILE "${INFO_RELAY_ROBOT_SLUG}_${INFO_RELAY_REFEREE_YEAR}")
info_relay_profile_class("${INFO_RELAY_ROBOT_SLUG}" "${INFO_RELAY_REFEREE_YEAR}" INFO_RELAY_ACTIVE_PROFILE_CLASS)
set(_active_header "${CMAKE_SOURCE_DIR}/protocol/roles/${INFO_RELAY_ACTIVE_PROFILE}.hpp")
if(NOT EXISTS "${_active_header}")
  message(FATAL_ERROR "[info_relay] 找不到兵种×年份清单：${_active_header}")
endif()

# ---------------------------------------------------------------------------
# 目标配置：接收工具 / 发送工具按「兵种 × 年份清单」编译
# ---------------------------------------------------------------------------
set(INFO_RELAY_TOOL_ROLE "${INFO_RELAY_ROBOT}" CACHE STRING "工具的目标兵种：hero / infantry / sentry（默认跟随 INFO_RELAY_ROBOT）")
set(INFO_RELAY_TOOL_YEAR "${INFO_RELAY_REFEREE_YEAR}" CACHE STRING "工具的目标年份：2026 / 2027（默认跟随 INFO_RELAY_REFEREE_YEAR）")
info_relay_role_slug("${INFO_RELAY_TOOL_ROLE}" INFO_RELAY_TOOL_ROLE_SLUG)
info_relay_validate_year(INFO_RELAY_TOOL_YEAR ${INFO_RELAY_TOOL_YEAR})
set(INFO_RELAY_TOOL_PROFILE "${INFO_RELAY_TOOL_ROLE_SLUG}_${INFO_RELAY_TOOL_YEAR}")
info_relay_profile_class("${INFO_RELAY_TOOL_ROLE_SLUG}" "${INFO_RELAY_TOOL_YEAR}" INFO_RELAY_TOOL_PROFILE_CLASS)
set(_tool_header "${CMAKE_SOURCE_DIR}/protocol/roles/${INFO_RELAY_TOOL_PROFILE}.hpp")
if(NOT EXISTS "${_tool_header}")
  message(FATAL_ERROR "[info_relay] 找不到兵种×年份清单：${_tool_header}")
endif()

message(STATUS "[info_relay] 中转进程：${INFO_RELAY_ACTIVE_PROFILE}（${INFO_RELAY_ROBOT_ID} 号兵种），清单由通用 rx/tx 引擎按 protocol/roles/${INFO_RELAY_ACTIVE_PROFILE}.hpp 解释")
message(STATUS "[info_relay] 收发工具 ir_packet_rx / ir_packet_tx：${INFO_RELAY_TOOL_PROFILE}，Rx/Tx 包分组由 protocol/roles/${INFO_RELAY_TOOL_PROFILE}.hpp 清单决定")

file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/generated)
configure_file(cmake/active_profile.hpp.in ${CMAKE_CURRENT_BINARY_DIR}/generated/active_profile.hpp @ONLY)
configure_file(cmake/tool_profile.hpp.in ${CMAKE_CURRENT_BINARY_DIR}/generated/tool_profile.hpp @ONLY)

# ---------------------------------------------------------------------------
# relay_io：IO 抽象、serial/can 实现与唯一的通用 rx/tx 引擎
# ---------------------------------------------------------------------------
add_library(relay_io OBJECT
    IO/board.cpp
    IO/io_factory.cpp
    IO/serial/serial_io.cpp
    IO/can/can_io.cpp
    IO/can/protocol/crc.cpp
    protocol/common/crc.cpp
    protocol/common/frame.cpp
    protocol/packet/rx.cpp
    protocol/packet/tx.cpp
)
target_link_libraries(relay_io PUBLIC relay_tools serial)
target_compile_definitions(relay_io PUBLIC
    INFO_RELAY_ROBOT=${INFO_RELAY_ROBOT_ID}
    INFO_RELAY_REFEREE_YEAR=${INFO_RELAY_REFEREE_YEAR}
    INFO_RELAY_HOST_YEAR=${INFO_RELAY_HOST_YEAR}
)

# ---------------------------------------------------------------------------
# info_relay 进程：入口 + src 转发主流程
# ---------------------------------------------------------------------------
add_executable(info_relay
    main.cpp
    src/relay.cpp
)
target_link_libraries(info_relay PRIVATE
    relay_io
    relay_tools
    serial
    iceoryx2-cxx::static-lib-cxx
)

# ---------------------------------------------------------------------------
# 接收工具 ir_packet_rx：通用接收引擎按目标兵种×年份清单里的 Rx 行解析并展示
# ---------------------------------------------------------------------------
add_executable(ir_packet_rx
    tools/packet_rx_main.cpp
    protocol/common/crc.cpp
    protocol/common/frame.cpp
    protocol/packet/rx.cpp
    protocol/packet/tx.cpp
)
target_compile_definitions(ir_packet_rx PRIVATE INFO_RELAY_IS_RX_TOOL=1)
target_link_libraries(ir_packet_rx PRIVATE relay_tools serial)

# ---------------------------------------------------------------------------
# 发送工具 ir_packet_tx：通用发送引擎按目标兵种×年份清单里的 Tx 行解析参数并编码
# ---------------------------------------------------------------------------
add_executable(ir_packet_tx
    tools/packet_tx_main.cpp
    protocol/common/crc.cpp
    protocol/common/frame.cpp
    protocol/packet/rx.cpp
    protocol/packet/tx.cpp
)
target_compile_definitions(ir_packet_tx PRIVATE INFO_RELAY_IS_TX_TOOL=1)
target_link_libraries(ir_packet_tx PRIVATE relay_tools serial)

# ---------------------------------------------------------------------------
# 最小发布订阅自检：只验证 iceoryx2 依赖，不参与业务逻辑
# ---------------------------------------------------------------------------
add_executable(ipc_selftest tools/ipc_selftest.cpp)
target_link_libraries(ipc_selftest PRIVATE iceoryx2-cxx::static-lib-cxx)

install(TARGETS info_relay ir_packet_rx ir_packet_tx ipc_selftest RUNTIME DESTINATION bin)
install(FILES configs/info_relay.yaml DESTINATION configs)
