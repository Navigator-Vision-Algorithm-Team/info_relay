/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__CHASSIS_STATUS__SCHEMA_HPP
#define INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__CHASSIS_STATUS__SCHEMA_HPP

#include <cstddef>
#include <cstdint>

#include "protocol/packet/schema.hpp"

namespace info_relay::packet::host::v2::chassis_status
{

/// 下位机底盘反馈（命令号 0x0502，数据段 17 字节）
/// 实测线速度/角速度与底盘航向角反馈；100Hz。
inline constexpr uint16_t kCmdId = 0x0502;
inline constexpr const char * kName = "chassis_status";
inline constexpr size_t kPayloadSize = 17;

/// 线上数据段布局（与下发的协议逐字段对应）
struct __attribute__((packed)) Payload
{
  uint8_t chassis_enabled;  ///< 底盘使能，0/1
  float speed_x;  ///< 实测前进速度，m/s，体坐标系
  float speed_y;  ///< 实测左移速度，m/s，体坐标系
  float speed_turn;  ///< 实测转向角速度，rad/s，逆时针为正
  float feedback_angle;  ///< 底盘航向角反馈，rad，世界系，逆时针为正
};
static_assert(sizeof(Payload) == kPayloadSize, "0x0502 数据段长度应为 17");


/// 数据段字段描述（接收引擎格式化、发送引擎解析命令行共用）
inline constexpr FieldDesc kFields[] = {
  {"chassis_enabled", FieldType::U8, offsetof(Payload, chassis_enabled)},
  {"speed_x", FieldType::F32, offsetof(Payload, speed_x), 0, 0, 4},
  {"speed_y", FieldType::F32, offsetof(Payload, speed_y), 0, 0, 4},
  {"speed_turn", FieldType::F32, offsetof(Payload, speed_turn), 0, 0, 4},
  {"feedback_angle", FieldType::F32, offsetof(Payload, feedback_angle), 0, 0, 4},
};
inline constexpr PacketSchema kSchema{
  kCmdId,
  kName,
  static_cast<uint16_t>(kPayloadSize),
  kFields,
  static_cast<uint8_t>(sizeof(kFields) / sizeof(kFields[0])),
};
static_assert(ValidateSchema(kSchema), "0x0502 的数据段 schema 校验失败");

}  // namespace info_relay::packet::host::v2::chassis_status

#endif  // INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__CHASSIS_STATUS__SCHEMA_HPP
