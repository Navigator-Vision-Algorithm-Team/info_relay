/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2027__GAME_ROBOT_HP__SCHEMA_HPP
#define INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2027__GAME_ROBOT_HP__SCHEMA_HPP

#include <cstddef>
#include <cstdint>

#include "protocol/packet/schema.hpp"

namespace info_relay::packet::referee::v2027::game_robot_hp
{

/// 己方机器人血量（命令号 0x0003，数据段 24 字节）
/// 己方各号机器人、前哨站与基地血量、伤害差与控制度；3Hz 广播。
inline constexpr uint16_t kCmdId = 0x0003;
inline constexpr const char * kName = "game_robot_hp";
inline constexpr size_t kPayloadSize = 24;

/// 线上数据段布局（与下发的协议逐字段对应）
struct __attribute__((packed)) Payload
{
  uint16_t ally_1_robot_HP;  ///< 己方 1 号重装血量
  uint16_t reserved;  ///< 保留位
  uint16_t ally_3_robot_HP;  ///< 己方 3 号步兵血量
  uint16_t ally_4_robot_HP;  ///< 己方 4 号步兵血量
  int16_t damage_difference;  ///< 己方与对方全队总伤害之差
  uint16_t ally_7_robot_HP;  ///< 己方 7 号哨兵血量
  uint16_t outpost_R_HP;  ///< R 方前哨血量
  uint16_t ally_base_HP;  ///< 己方基地血量
  uint16_t outpost_B_HP;  ///< B 方前哨血量
  uint16_t enemy_base_HP;  ///< 对方基地血量
  uint16_t ally_control_degree;  ///< 己方累计控制度
  uint16_t enemy_control_degree;  ///< 对方累计控制度
};
static_assert(sizeof(Payload) == kPayloadSize, "0x0003 数据段长度应为 24");


/// 数据段字段描述（接收引擎格式化、发送引擎解析命令行共用）
inline constexpr FieldDesc kFields[] = {
  {"ally_1_robot_HP", FieldType::U16, offsetof(Payload, ally_1_robot_HP)},
  {"reserved", FieldType::U16, offsetof(Payload, reserved)},
  {"ally_3_robot_HP", FieldType::U16, offsetof(Payload, ally_3_robot_HP)},
  {"ally_4_robot_HP", FieldType::U16, offsetof(Payload, ally_4_robot_HP)},
  {"damage_difference", FieldType::I16, offsetof(Payload, damage_difference)},
  {"ally_7_robot_HP", FieldType::U16, offsetof(Payload, ally_7_robot_HP)},
  {"outpost_R_HP", FieldType::U16, offsetof(Payload, outpost_R_HP)},
  {"ally_base_HP", FieldType::U16, offsetof(Payload, ally_base_HP)},
  {"outpost_B_HP", FieldType::U16, offsetof(Payload, outpost_B_HP)},
  {"enemy_base_HP", FieldType::U16, offsetof(Payload, enemy_base_HP)},
  {"ally_control_degree", FieldType::U16, offsetof(Payload, ally_control_degree)},
  {"enemy_control_degree", FieldType::U16, offsetof(Payload, enemy_control_degree)},
};
inline constexpr PacketSchema kSchema{
  kCmdId,
  kName,
  static_cast<uint16_t>(kPayloadSize),
  kFields,
  static_cast<uint8_t>(sizeof(kFields) / sizeof(kFields[0])),
};
static_assert(ValidateSchema(kSchema), "0x0003 的数据段 schema 校验失败");

}  // namespace info_relay::packet::referee::v2027::game_robot_hp

#endif  // INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2027__GAME_ROBOT_HP__SCHEMA_HPP
