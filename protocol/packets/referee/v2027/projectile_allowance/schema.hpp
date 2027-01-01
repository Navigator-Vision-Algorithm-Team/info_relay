/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2027__PROJECTILE_ALLOWANCE__SCHEMA_HPP
#define INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2027__PROJECTILE_ALLOWANCE__SCHEMA_HPP

#include <cstddef>
#include <cstdint>

#include "protocol/packet/schema.hpp"

namespace info_relay::packet::referee::v2027::projectile_allowance
{

/// 允许发弹量（命令号 0x0208，数据段 8 字节）
/// 17mm/42mm 允许发弹量、剩余金币与堡垒储备弹量；10Hz。
inline constexpr uint16_t kCmdId = 0x0208;
inline constexpr const char * kName = "projectile_allowance";
inline constexpr size_t kPayloadSize = 8;

/// 线上数据段布局（与下发的协议逐字段对应）
struct __attribute__((packed)) Payload
{
  uint16_t projectile_allowance_17mm;  ///< 17mm 允许发弹量
  uint16_t projectile_allowance_42mm;  ///< 42mm 允许发弹量
  uint16_t remaining_gold_coin;  ///< 剩余金币
  uint16_t projectile_allowance_fortress;  ///< 堡垒储备 17mm 允许发弹量
};
static_assert(sizeof(Payload) == kPayloadSize, "0x0208 数据段长度应为 8");


/// 数据段字段描述（接收引擎格式化、发送引擎解析命令行共用）
inline constexpr FieldDesc kFields[] = {
  {"projectile_allowance_17mm", FieldType::U16, offsetof(Payload, projectile_allowance_17mm)},
  {"projectile_allowance_42mm", FieldType::U16, offsetof(Payload, projectile_allowance_42mm)},
  {"remaining_gold_coin", FieldType::U16, offsetof(Payload, remaining_gold_coin)},
  {"projectile_allowance_fortress", FieldType::U16, offsetof(Payload, projectile_allowance_fortress)},
};
inline constexpr PacketSchema kSchema{
  kCmdId,
  kName,
  static_cast<uint16_t>(kPayloadSize),
  kFields,
  static_cast<uint8_t>(sizeof(kFields) / sizeof(kFields[0])),
};
static_assert(ValidateSchema(kSchema), "0x0208 的数据段 schema 校验失败");

}  // namespace info_relay::packet::referee::v2027::projectile_allowance

#endif  // INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2027__PROJECTILE_ALLOWANCE__SCHEMA_HPP
