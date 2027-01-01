/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2026__SHOOT_DATA__SCHEMA_HPP
#define INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2026__SHOOT_DATA__SCHEMA_HPP

#include <cstddef>
#include <cstdint>

#include "protocol/packet/schema.hpp"

namespace info_relay::packet::referee::v2026::shoot_data
{

/// 实时射击（命令号 0x0207，数据段 7 字节）
/// 弹丸类型、发射机构、射速与初速度；事件驱动。
inline constexpr uint16_t kCmdId = 0x0207;
inline constexpr const char * kName = "shoot_data";
inline constexpr size_t kPayloadSize = 7;

/// 线上数据段布局（与下发的协议逐字段对应）
struct __attribute__((packed)) Payload
{
  uint8_t bullet_type;  ///< 1 为 17mm，2 为 42mm
  uint8_t shooter_number;  ///< 1 为 17mm 发射机构，3 为 42mm 发射机构
  uint8_t launching_frequency;  ///< 弹丸射速，单位 Hz
  float initial_speed;  ///< 弹丸初速度，单位 m/s
};
static_assert(sizeof(Payload) == kPayloadSize, "0x0207 数据段长度应为 7");


/// 数据段字段描述（接收引擎格式化、发送引擎解析命令行共用）
inline constexpr FieldDesc kFields[] = {
  {"bullet_type", FieldType::U8, offsetof(Payload, bullet_type)},
  {"shooter_number", FieldType::U8, offsetof(Payload, shooter_number)},
  {"launching_frequency", FieldType::U8, offsetof(Payload, launching_frequency)},
  {"initial_speed", FieldType::F32, offsetof(Payload, initial_speed), 0, 0, 4},
};
inline constexpr PacketSchema kSchema{
  kCmdId,
  kName,
  static_cast<uint16_t>(kPayloadSize),
  kFields,
  static_cast<uint8_t>(sizeof(kFields) / sizeof(kFields[0])),
};
static_assert(ValidateSchema(kSchema), "0x0207 的数据段 schema 校验失败");

}  // namespace info_relay::packet::referee::v2026::shoot_data

#endif  // INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2026__SHOOT_DATA__SCHEMA_HPP
