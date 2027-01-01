/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

/*
 * 接收工具 ir_packet_rx
 *
 * 本工具在编译期由 CMake 的 INFO_RELAY_TOOL_ROLE（兵种）与 INFO_RELAY_TOOL_YEAR（年份）
 * 选定一份兵种×年份清单（生成结果见 build/generated/tool_profile.hpp）。它不再逐包编译任何
 * 代码：唯一的通用接收引擎 protocol/packet/rx.cpp 读取清单里的 Rx 行，按 schema 解析并展示。
 *
 *   ir_packet_rx --list                                   查看本目标的 Rx 数据包（清单里的 Rx 行）
 *   ir_packet_rx --device /dev/ttyUSB0 --baud 115200      读串口、分帧、按包解码并打印
 *   ir_packet_rx --device ... --count 3                  解出 3 帧后自动退出（脚本测试用）
 *
 * 清单里没有登记的包（或登记为 Tx 的包）不会被解析，只会记为 unknown_cmd 告警。
 */

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <exception>
#include <string>
#include <string_view>

#include <array>

#include <fmt/format.h>
#include <serial/serial.h>

#include "protocol/common/frame.hpp"
#include "protocol/packet/rx.hpp"
#include "protocol/registry/role_year.hpp"
#include "tool_profile.hpp"
#include "tools/comm_warning.hpp"

namespace
{

using Profile = info_relay::registry::tool::Profile;
using info_relay::CommWarningKind;
using info_relay::comm_warnings;
using info_relay::registry::Direction;

std::atomic<bool> g_stop{false};

void OnSignal(int) { g_stop = true; }

std::string NowClock()
{
  const std::time_t t = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
  std::tm tm{};
  localtime_r(&t, &tm);
  char buffer[16];
  std::strftime(buffer, sizeof(buffer), "%H:%M:%S", &tm);
  return buffer;
}

size_t RxRowCount()
{
  size_t n = 0;
  for (size_t i = 0; i < Profile::kPacketCount; ++i) {
    if (Profile::kPackets[i].direction == Direction::Rx) ++n;
  }
  return n;
}

void PrintUsage(const char * argv0)
{
  fmt::print(
    "用法：{} [选项]\n"
    "  编译目标：{}（{}）× {}，本目标 Rx 数据包 {} 个\n"
    "  --list              列出本目标的 Rx 数据包后退出\n"
    "  --device <path>     串口设备，如 /dev/ttyUSB0（--list/--help 之外必填）\n"
    "  --baud <n>          波特率，默认 115200\n"
    "  --timeout-ms <n>    串口读超时（毫秒），默认 100\n"
    "  --count <n>         解出 n 帧后退出；0（默认）= 一直运行到 Ctrl-C\n"
    "  --no-summary        退出时不打印统计\n"
    "  -h, --help          显示本帮助\n",
    argv0, info_relay::registry::tool::kRoleTitle, info_relay::registry::tool::kRoleName,
    static_cast<unsigned>(info_relay::registry::tool::kYear), RxRowCount());
}

void PrintList()
{
  fmt::print("目标：{}（{}）× {}\n", info_relay::registry::tool::kRoleTitle,
             info_relay::registry::tool::kRoleName,
             static_cast<unsigned>(info_relay::registry::tool::kYear));
  const size_t count = RxRowCount();
  if (count == 0) {
    fmt::print("Rx 数据包：无（本目标的清单里没有 Rx 方向的数据包）\n");
    return;
  }
  fmt::print("Rx 数据包（{} 个）：\n", count);
  for (size_t i = 0; i < Profile::kPacketCount; ++i) {
    const auto & row = Profile::kPackets[i];
    if (row.direction != Direction::Rx) continue;
    fmt::print("  0x{:04X}  {:<22} {}\n", row.cmd_id, row.enum_name, row.schema->name);
  }
}

}  // namespace

int main(int argc, char ** argv)
{
  std::string device;
  int baud = 115200;
  int timeout_ms = 100;
  uint64_t count_limit = 0;
  bool summary = true;

  for (int i = 1; i < argc; ++i) {
    const std::string_view arg(argv[i]);
    auto next_value = [&](std::string_view name) -> const char * {
      if (i + 1 >= argc) {
        fmt::print(stderr, "错误：{} 缺少参数值\n", name);
        std::exit(2);
      }
      return argv[++i];
    };
    if (arg == "-h" || arg == "--help") {
      PrintUsage(argv[0]);
      return 0;
    } else if (arg == "--list") {
      PrintList();
      return 0;
    } else if (arg == "--device") {
      device = next_value(arg);
    } else if (arg == "--baud") {
      baud = std::atoi(next_value(arg));
    } else if (arg == "--timeout-ms") {
      timeout_ms = std::atoi(next_value(arg));
    } else if (arg == "--count") {
      count_limit = std::strtoull(next_value(arg), nullptr, 10);
    } else if (arg == "--no-summary") {
      summary = false;
    } else {
      fmt::print(stderr, "错误：未知参数 {}\n", arg);
      PrintUsage(argv[0]);
      return 2;
    }
  }

  if (device.empty()) {
    fmt::print(stderr, "错误：缺少 --device <path>（用 --list 只查看本目标的 Rx 数据包）\n");
    return 2;
  }

  fmt::print("ir_packet_rx：{}（{}）× {}，Rx 数据包 {} 个，串口 {} @ {}\n",
             info_relay::registry::tool::kRoleTitle, info_relay::registry::tool::kRoleName,
             static_cast<unsigned>(info_relay::registry::tool::kYear), RxRowCount(), device, baud);

  serial::Serial port;
  try {
    port.setPort(device);
    port.setBaudrate(static_cast<uint32_t>(baud));
    port.setBytesize(serial::eightbits);
    port.setParity(serial::parity_none);
    port.setStopbits(serial::stopbits_one);
    port.setFlowcontrol(serial::flowcontrol_none);
    serial::Timeout timeout = serial::Timeout::simpleTimeout(static_cast<uint32_t>(timeout_ms));
    port.setTimeout(timeout);
    port.open();
  } catch (const std::exception & e) {
    fmt::print(stderr, "错误：打开串口 {} 失败：{}\n", device, e.what());
    return 1;
  }

  std::signal(SIGINT, OnSignal);
  std::signal(SIGTERM, OnSignal);

  info_relay::packet::Rx rx(Profile::kPackets, Profile::kPacketCount);
  uint64_t decoded = 0;
  rx.on_frame = [&](uint16_t cmd_id) {
    decoded++;
    const info_relay::packet::PacketSchema * schema = rx.schema(cmd_id);
    fmt::print("[{}] 0x{:04X} {:<20} #{:<5} {}\n", NowClock(), cmd_id,
               schema != nullptr ? schema->name : "?", rx.count(cmd_id), rx.Format(cmd_id));
  };

  info_relay::proto::Receiver receiver(rx);
  std::array<uint8_t, 512> buffer{};
  while (!g_stop) {
    size_t got = 0;
    try {
      got = port.read(buffer.data(), buffer.size());
    } catch (const std::exception & e) {
      fmt::print(stderr, "错误：读取串口失败：{}\n", e.what());
      break;
    }
    if (got > 0) receiver.Feed(buffer.data(), got);
    if (count_limit > 0 && decoded >= count_limit) break;
  }

  try {
    if (port.isOpen()) port.close();
  } catch (...) {
  }

  if (summary) {
    fmt::print("\n-- 接收统计（{} × {}）--\n", info_relay::registry::tool::kRoleTitle,
               static_cast<unsigned>(info_relay::registry::tool::kYear));
    for (size_t i = 0; i < Profile::kPacketCount; ++i) {
      const auto & row = Profile::kPackets[i];
      if (row.direction != Direction::Rx) continue;
      fmt::print("  {:<20} 0x{:04X}  收到 {:<6} 最近值：{}\n", row.schema->name, row.cmd_id,
                 rx.count(row.cmd_id), rx.Format(row.cmd_id));
    }
    const auto & stats = receiver.stats();
    fmt::print("  分帧：frames={} crc8_err={} crc16_err={} payload_err={} garbage_bytes={}\n",
               stats.frames, stats.crc8_errors, stats.crc16_errors, stats.payload_errors,
               stats.garbage_bytes);
    const auto & warnings = comm_warnings();
    fmt::print(
      "  告警：total={} unknown_cmd={} length_mismatch={} crc8={} crc16={} payload_too_long={}\n",
      warnings.total(), warnings.count(CommWarningKind::UnknownCommand),
      warnings.count(CommWarningKind::LengthMismatch), warnings.count(CommWarningKind::Crc8Failure),
      warnings.count(CommWarningKind::Crc16Failure),
      warnings.count(CommWarningKind::PayloadTooLong));
  }
  return 0;
}
