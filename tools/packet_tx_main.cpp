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
 * 发送工具 ir_packet_tx
 *
 * 本工具在编译期由 CMake 的 INFO_RELAY_TOOL_ROLE（兵种）与 INFO_RELAY_TOOL_YEAR（年份）
 * 选定一份兵种×年份清单（生成结果见 build/generated/tool_profile.hpp）。它不再逐包编译任何
 * 代码：唯一的通用发送引擎 protocol/packet/tx.cpp 读取清单里的 Tx 行，按 schema 解析参数并编码。
 *
 *   ir_packet_tx --list                                   列出本目标的 Tx 数据包及各自的参数用法
 *   ir_packet_tx --packet AIM --pitch 0 --yaw 0 --shoot 0 只编码打印（TEST：不发送）
 *   ir_packet_tx --device /dev/ttyUSB0 --packet NAV --vx 1 --vy 0 --wz 0.5
 *                                                         编码并写入串口
 *
 * --packet 可用枚举名（如 AIM、NAV，大小写不敏感）或命令号（如 0x0400，也可写 0x400）。
 * --packet 之后剩下的参数原样交给通用发送引擎按该包 schema 的字段表解析（也可用 `--` 分隔）。
 */

#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <string>
#include <string_view>
#include <vector>

#include <array>

#include <fmt/format.h>
#include <serial/serial.h>

#include "protocol/packet/schema.hpp"
#include "protocol/packet/tx.hpp"
#include "protocol/registry/role_year.hpp"
#include "tool_profile.hpp"

namespace
{

using Profile = info_relay::registry::tool::Profile;
using info_relay::registry::Direction;

std::string ToUpper(std::string_view text)
{
  std::string result(text);
  for (char & c : result) {
    if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
  }
  return result;
}

// 把 0x400 / 0X0400 这类命令号解析成数值；不是命令号写法返回 false
bool ParseHexCommand(std::string_view text, uint16_t & out)
{
  const std::string upper = ToUpper(text);
  if (upper.size() < 3 || upper[0] != '0' || upper[1] != 'X') return false;
  for (size_t i = 2; i < upper.size(); ++i) {
    const char c = upper[i];
    const bool hex_digit = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F');
    if (!hex_digit) return false;
  }
  errno = 0;
  char * end = nullptr;
  const unsigned long value = std::strtoul(upper.c_str() + 2, &end, 16);
  if (errno != 0 || end == upper.c_str() + 2 || *end != '\0' || value > 0xFFFFul) return false;
  out = static_cast<uint16_t>(value);
  return true;
}

std::string HexDump(const uint8_t * data, size_t size)
{
  static constexpr char kDigits[] = "0123456789ABCDEF";
  std::string result;
  result.reserve(size * 3);
  for (size_t i = 0; i < size; ++i) {
    if (i != 0) result.push_back(' ');
    result.push_back(kDigits[(data[i] >> 4) & 0x0F]);
    result.push_back(kDigits[data[i] & 0x0F]);
  }
  return result;
}

size_t TxRowCount()
{
  size_t n = 0;
  for (size_t i = 0; i < Profile::kPacketCount; ++i) {
    if (Profile::kPackets[i].direction == Direction::Tx) ++n;
  }
  return n;
}

void PrintUsage(const char * argv0)
{
  fmt::print(
    "用法：{} [选项] [--] <数据包参数...>\n"
    "  编译目标：{}（{}）× {}，本目标 Tx 数据包 {} 个\n"
    "  --list                    列出本目标的 Tx 数据包及参数用法后退出\n"
    "  --packet <枚举名|命令号>  要发送的数据包，如 AIM / 0x0400 / NAV / 0x0401\n"
    "  --device <path>           串口设备；不给则只编码不发送\n"
    "  --baud <n>                波特率，默认 115200\n"
    "  --seq <0..255>            帧序号，默认 0\n"
    "  --timeout-ms <n>          串口读超时（毫秒），默认 100\n"
    "  -h, --help                显示本帮助\n"
    "  --packet 之后（或 `--` 之后）的参数交给通用发送引擎按该包 schema 解析：\n",
    argv0, info_relay::registry::tool::kRoleTitle, info_relay::registry::tool::kRoleName,
    static_cast<unsigned>(info_relay::registry::tool::kYear), TxRowCount());
  for (size_t i = 0; i < Profile::kPacketCount; ++i) {
    const auto & row = Profile::kPackets[i];
    if (row.direction != Direction::Tx) continue;
    fmt::print("    0x{:04X} {:<22} {}\n", row.cmd_id, row.enum_name,
               info_relay::packet::ArgUsage(*row.schema));
  }
}

void PrintList()
{
  fmt::print("目标：{}（{}）× {}\n", info_relay::registry::tool::kRoleTitle,
             info_relay::registry::tool::kRoleName,
             static_cast<unsigned>(info_relay::registry::tool::kYear));
  const size_t count = TxRowCount();
  if (count == 0) {
    fmt::print("Tx 数据包：无（本目标的清单里没有 Tx 方向的数据包）\n");
    return;
  }
  fmt::print("Tx 数据包（{} 个）：\n", count);
  for (size_t i = 0; i < Profile::kPacketCount; ++i) {
    const auto & row = Profile::kPackets[i];
    if (row.direction != Direction::Tx) continue;
    fmt::print("  0x{:04X}  {:<22} {:<26} {}\n", row.cmd_id, row.enum_name, row.schema->name,
               info_relay::packet::ArgUsage(*row.schema));
  }
}

}  // namespace

int main(int argc, char ** argv)
{
  std::string device;
  int baud = 115200;
  int timeout_ms = 100;
  int seq = 0;
  std::string packet_selector;
  std::vector<std::string> packet_args;

  for (int i = 1; i < argc; ++i) {
    const std::string_view arg(argv[i]);
    auto next_value = [&](std::string_view name) -> const char * {
      if (i + 1 >= argc) {
        fmt::print(stderr, "错误：{} 缺少参数值\n", name);
        std::exit(2);
      }
      return argv[++i];
    };
    if (arg == "--") {
      for (int j = i + 1; j < argc; ++j) packet_args.emplace_back(argv[j]);
      break;
    } else if (arg == "-h" || arg == "--help") {
      PrintUsage(argv[0]);
      return 0;
    } else if (arg == "--list") {
      PrintList();
      return 0;
    } else if (arg == "--packet") {
      packet_selector = next_value(arg);
    } else if (arg == "--device") {
      device = next_value(arg);
    } else if (arg == "--baud") {
      baud = std::atoi(next_value(arg));
    } else if (arg == "--seq") {
      seq = std::atoi(next_value(arg));
    } else if (arg == "--timeout-ms") {
      timeout_ms = std::atoi(next_value(arg));
    } else {
      // 其余参数属于数据包自身（如 --pitch / --yaw / --shoot），原样转交
      packet_args.emplace_back(arg);
    }
  }

  if (seq < 0 || seq > 255) {
    fmt::print(stderr, "错误：--seq 必须在 0..255 之间，收到 {}\n", seq);
    return 2;
  }

  const size_t tx_count = TxRowCount();
  // 解析 --packet：枚举名或命令号；没给且当前清单只有 1 个 Tx 包时直接用它
  const info_relay::registry::RoleYearPacket * target = nullptr;
  if (packet_selector.empty()) {
    if (tx_count == 1) {
      for (size_t i = 0; i < Profile::kPacketCount && target == nullptr; ++i) {
        if (Profile::kPackets[i].direction == Direction::Tx) target = &Profile::kPackets[i];
      }
    } else if (tx_count == 0) {
      fmt::print(stderr, "错误：本目标（{}×{}）的 Tx 清单为空\n",
                 info_relay::registry::tool::kRoleName,
                 static_cast<unsigned>(info_relay::registry::tool::kYear));
      return 2;
    } else {
      fmt::print(stderr, "错误：请用 --packet 指定要发送的数据包（本目标有 {} 个 Tx 包可用）\n",
                 tx_count);
      return 2;
    }
  } else {
    uint16_t cmd_value = 0;
    const bool is_hex = ParseHexCommand(packet_selector, cmd_value);
    const std::string selector_upper = ToUpper(packet_selector);
    for (size_t i = 0; i < Profile::kPacketCount; ++i) {
      const auto & row = Profile::kPackets[i];
      if (row.direction != Direction::Tx) continue;
      const bool match = is_hex ? (row.cmd_id == cmd_value) : (selector_upper == row.enum_name);
      if (match) {
        target = &row;
        break;
      }
    }
    if (target == nullptr) {
      std::string available;
      for (size_t i = 0; i < Profile::kPacketCount; ++i) {
        const auto & row = Profile::kPackets[i];
        if (row.direction != Direction::Tx) continue;
        available += fmt::format(" {}(0x{:04X})", row.enum_name, row.cmd_id);
      }
      fmt::print(stderr, "错误：数据包 \"{}\" 不在本目标的 Tx 清单里；可用：{}\n", packet_selector,
                 available.empty() ? "（无）" : available);
      return 2;
    }
  }
  if (target == nullptr) return 2;

  std::vector<char *> arg_ptrs;
  arg_ptrs.reserve(packet_args.size());
  for (std::string & arg : packet_args) arg_ptrs.push_back(arg.data());

  std::vector<uint8_t> payload;
  std::string error;
  if (!info_relay::packet::ParseArgs(*target->schema, static_cast<int>(arg_ptrs.size()),
                                     arg_ptrs.data(), payload, error)) {
    fmt::print(stderr, "错误（0x{:04X} {}）：{}\n", target->cmd_id, target->enum_name, error);
    fmt::print(stderr, "用法：{} --packet {} -- {}\n", argv[0], target->enum_name,
               info_relay::packet::ArgUsage(*target->schema));
    return 2;
  }

  std::array<uint8_t, 320> frame{};
  const size_t frame_size = info_relay::packet::EncodeFrame(
    *target->schema, frame.data(), frame.size(), static_cast<uint8_t>(seq), payload.data());
  if (frame_size == 0) {
    fmt::print(stderr, "错误：编码 0x{:04X} {} 失败\n", target->cmd_id, target->enum_name);
    return 1;
  }

  fmt::print("帧 0x{:04X} {}  seq={}  长度 {} 字节\n", target->cmd_id, target->enum_name, seq,
             frame_size);
  fmt::print("载荷 {}\n", info_relay::packet::FormatPayload(*target->schema, payload.data()));
  fmt::print("HEX: {}\n", HexDump(frame.data(), frame_size));

  if (device.empty()) {
    fmt::print("（未指定 --device，只编码未发送）\n");
    return 0;
  }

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
    const size_t written = port.write(frame.data(), frame_size);
    if (port.isOpen()) port.close();
    if (written != frame_size) {
      fmt::print(stderr, "错误：串口 {} 只写入了 {}/{} 字节\n", device, written, frame_size);
      return 1;
    }
    fmt::print("已写入 {} 字节到 {} @ {}\n", written, device, baud);
    return 0;
  } catch (const std::exception & e) {
    fmt::print(stderr, "错误：通过串口 {} 发送失败：{}\n", device, e.what());
    return 1;
  }
}
