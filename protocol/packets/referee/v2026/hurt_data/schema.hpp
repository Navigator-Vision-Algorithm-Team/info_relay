/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2026__HURT_DATA__SCHEMA_HPP
#define INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2026__HURT_DATA__SCHEMA_HPP

#include <cstddef>
#include <cstdint>

#include "protocol/packet/schema.hpp"

namespace info_relay::packet::referee::v2026::hurt_data
{

/// 伤害状态（命令号 0x0206，数据段 1 字节）
/// 装甲位与掉血原因；事件驱动。
inline constexpr uint16_t kCmdId = 0x0206;
inline constexpr const char * kName = "hurt_data";
inline constexpr size_t kPayloadSize = 1;

/// 线上数据段布局（与下发的协议逐字段对应）
struct __attribute__((packed)) Payload
{
  uint8_t armor_id : 4;  ///< 装甲或测速模块 ID
  uint8_t HP_deduction_reason : 4;  ///< 掉血类型
};
static_assert(sizeof(Payload) == kPayloadSize, "0x0206 数据段长度应为 1");


/// 数据段字段描述（接收引擎格式化、发送引擎解析命令行共用）
inline constexpr FieldDesc kFields[] = {
  {"armor_id", FieldType::Bits, 0, 0, 4},
  {"HP_deduction_reason", FieldType::Bits, 0, 4, 4},
};
inline constexpr PacketSchema kSchema{
  kCmdId,
  kName,
  static_cast<uint16_t>(kPayloadSize),
  kFields,
  static_cast<uint8_t>(sizeof(kFields) / sizeof(kFields[0])),
};
static_assert(ValidateSchema(kSchema), "0x0206 的数据段 schema 校验失败");

}  // namespace info_relay::packet::referee::v2026::hurt_data

#endif  // INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2026__HURT_DATA__SCHEMA_HPP
