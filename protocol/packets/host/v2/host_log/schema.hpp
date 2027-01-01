/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__HOST_LOG__SCHEMA_HPP
#define INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__HOST_LOG__SCHEMA_HPP

#include <cstddef>
#include <cstdint>

#include "protocol/packet/schema.hpp"

namespace info_relay::packet::host::v2::host_log
{

/// 下位机调试日志（命令号 0x0505，数据段 62 字节）
/// 下位机把自身日志经上位机转发到日志系统；事件驱动（建议不超过 50 帧/秒）。
inline constexpr uint16_t kCmdId = 0x0505;
inline constexpr const char * kName = "host_log";
inline constexpr size_t kPayloadSize = 62;

/// 线上数据段布局（与下发的协议逐字段对应）
struct __attribute__((packed)) Payload
{
  uint8_t level;  ///< 0 debug，1 info，2 warn，3 error
  uint8_t length;  ///< text 有效字节数，0~60
  char text[60];  ///< UTF-8 文本，不保证 NUL 结尾
};
static_assert(sizeof(Payload) == kPayloadSize, "0x0505 数据段长度应为 62");


/// 数据段字段描述（接收引擎格式化、发送引擎解析命令行共用）
inline constexpr FieldDesc kFields[] = {
  {"level", FieldType::U8, offsetof(Payload, level)},
  {"length", FieldType::U8, offsetof(Payload, length)},
  {"text", FieldType::Text, offsetof(Payload, text), 0, 60},
};
inline constexpr PacketSchema kSchema{
  kCmdId,
  kName,
  static_cast<uint16_t>(kPayloadSize),
  kFields,
  static_cast<uint8_t>(sizeof(kFields) / sizeof(kFields[0])),
};
static_assert(ValidateSchema(kSchema), "0x0505 的数据段 schema 校验失败");

}  // namespace info_relay::packet::host::v2::host_log

#endif  // INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__HOST_LOG__SCHEMA_HPP
