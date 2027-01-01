/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2027__ROBOT_STATUS__SCHEMA_HPP
#define INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2027__ROBOT_STATUS__SCHEMA_HPP

#include <cstddef>
#include <cstdint>

#include "protocol/packet/schema.hpp"

namespace info_relay::packet::referee::v2027::robot_status
{

/// 机器人性能体系（命令号 0x0201，数据段 17 字节）
/// 本机等级、血量、热量与功率上限、弹速上限与电源输出；10Hz（2027 新增弹速上限）。
inline constexpr uint16_t kCmdId = 0x0201;
inline constexpr const char * kName = "robot_status";
inline constexpr size_t kPayloadSize = 17;

/// 线上数据段布局（与下发的协议逐字段对应）
struct __attribute__((packed)) Payload
{
  uint8_t robot_id;  ///< 本机器人 ID
  uint8_t robot_level;  ///< 机器人等级
  uint16_t current_HP;  ///< 当前血量
  uint16_t maximum_HP;  ///< 血量上限
  uint16_t shooter_barrel_cooling_value;  ///< 射击热量每秒冷却值
  uint16_t shooter_barrel_heat_limit;  ///< 射击热量上限
  uint16_t chassis_power_limit;  ///< 底盘功率上限
  float bullet_speed_limit;  ///< 射击初速度上限，2027 新增
  uint8_t power_management_gimbal_output : 1;  ///< gimbal 口 24V 输出
  uint8_t power_management_chassis_output : 1;  ///< chassis 口 24V 输出
  uint8_t power_management_shooter_output : 1;  ///< shooter 口 24V 输出
};
static_assert(sizeof(Payload) == kPayloadSize, "0x0201 数据段长度应为 17");


/// 数据段字段描述（接收引擎格式化、发送引擎解析命令行共用）
inline constexpr FieldDesc kFields[] = {
  {"robot_id", FieldType::U8, offsetof(Payload, robot_id)},
  {"robot_level", FieldType::U8, offsetof(Payload, robot_level)},
  {"current_HP", FieldType::U16, offsetof(Payload, current_HP)},
  {"maximum_HP", FieldType::U16, offsetof(Payload, maximum_HP)},
  {"shooter_barrel_cooling_value", FieldType::U16, offsetof(Payload, shooter_barrel_cooling_value)},
  {"shooter_barrel_heat_limit", FieldType::U16, offsetof(Payload, shooter_barrel_heat_limit)},
  {"chassis_power_limit", FieldType::U16, offsetof(Payload, chassis_power_limit)},
  {"bullet_speed_limit", FieldType::F32, offsetof(Payload, bullet_speed_limit), 0, 0, 4},
  {"power_management_gimbal_output", FieldType::Bits, 16, 0, 1},
  {"power_management_chassis_output", FieldType::Bits, 16, 1, 1},
  {"power_management_shooter_output", FieldType::Bits, 16, 2, 1},
};
inline constexpr PacketSchema kSchema{
  kCmdId,
  kName,
  static_cast<uint16_t>(kPayloadSize),
  kFields,
  static_cast<uint8_t>(sizeof(kFields) / sizeof(kFields[0])),
};
static_assert(ValidateSchema(kSchema), "0x0201 的数据段 schema 校验失败");

}  // namespace info_relay::packet::referee::v2027::robot_status

#endif  // INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2027__ROBOT_STATUS__SCHEMA_HPP
