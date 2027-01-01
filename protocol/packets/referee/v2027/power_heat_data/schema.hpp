/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2027__POWER_HEAT_DATA__SCHEMA_HPP
#define INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2027__POWER_HEAT_DATA__SCHEMA_HPP

#include <cstddef>
#include <cstdint>

#include "protocol/packet/schema.hpp"

namespace info_relay::packet::referee::v2027::power_heat_data
{

/// 缓冲能量与射击热量（命令号 0x0202，数据段 14 字节）
/// 缓冲能量与 17mm/42mm 枪管热量；10Hz。
inline constexpr uint16_t kCmdId = 0x0202;
inline constexpr const char * kName = "power_heat_data";
inline constexpr size_t kPayloadSize = 14;

/// 线上数据段布局（与下发的协议逐字段对应）
struct __attribute__((packed)) Payload
{
  uint16_t reserved_0;  ///< 保留位
  uint16_t reserved_1;  ///< 保留位
  float reserved_2;  ///< 保留位
  uint16_t buffer_energy;  ///< 缓冲能量，单位 J
  uint16_t shooter_17mm_barrel_heat;  ///< 17mm 射击热量
  uint16_t shooter_42mm_barrel_heat;  ///< 42mm 射击热量
};
static_assert(sizeof(Payload) == kPayloadSize, "0x0202 数据段长度应为 14");


/// 数据段字段描述（接收引擎格式化、发送引擎解析命令行共用）
inline constexpr FieldDesc kFields[] = {
  {"reserved_0", FieldType::U16, offsetof(Payload, reserved_0)},
  {"reserved_1", FieldType::U16, offsetof(Payload, reserved_1)},
  {"reserved_2", FieldType::F32, offsetof(Payload, reserved_2), 0, 0, 4},
  {"buffer_energy", FieldType::U16, offsetof(Payload, buffer_energy)},
  {"shooter_17mm_barrel_heat", FieldType::U16, offsetof(Payload, shooter_17mm_barrel_heat)},
  {"shooter_42mm_barrel_heat", FieldType::U16, offsetof(Payload, shooter_42mm_barrel_heat)},
};
inline constexpr PacketSchema kSchema{
  kCmdId,
  kName,
  static_cast<uint16_t>(kPayloadSize),
  kFields,
  static_cast<uint8_t>(sizeof(kFields) / sizeof(kFields[0])),
};
static_assert(ValidateSchema(kSchema), "0x0202 的数据段 schema 校验失败");

}  // namespace info_relay::packet::referee::v2027::power_heat_data

#endif  // INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2027__POWER_HEAT_DATA__SCHEMA_HPP
