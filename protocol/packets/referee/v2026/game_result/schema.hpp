/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2026__GAME_RESULT__SCHEMA_HPP
#define INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2026__GAME_RESULT__SCHEMA_HPP

#include <cstddef>
#include <cstdint>

#include "protocol/packet/schema.hpp"

namespace info_relay::packet::referee::v2026::game_result
{

/// 比赛结果（命令号 0x0002，数据段 1 字节）
/// 0 平局，1 红方胜，2 蓝方胜；比赛结束后广播。
inline constexpr uint16_t kCmdId = 0x0002;
inline constexpr const char * kName = "game_result";
inline constexpr size_t kPayloadSize = 1;

/// 线上数据段布局（与下发的协议逐字段对应）
struct __attribute__((packed)) Payload
{
  uint8_t winner;  ///< 0 平局，1 红方胜，2 蓝方胜
};
static_assert(sizeof(Payload) == kPayloadSize, "0x0002 数据段长度应为 1");


/// 数据段字段描述（接收引擎格式化、发送引擎解析命令行共用）
inline constexpr FieldDesc kFields[] = {
  {"winner", FieldType::U8, offsetof(Payload, winner)},
};
inline constexpr PacketSchema kSchema{
  kCmdId,
  kName,
  static_cast<uint16_t>(kPayloadSize),
  kFields,
  static_cast<uint8_t>(sizeof(kFields) / sizeof(kFields[0])),
};
static_assert(ValidateSchema(kSchema), "0x0002 的数据段 schema 校验失败");

}  // namespace info_relay::packet::referee::v2026::game_result

#endif  // INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2026__GAME_RESULT__SCHEMA_HPP
