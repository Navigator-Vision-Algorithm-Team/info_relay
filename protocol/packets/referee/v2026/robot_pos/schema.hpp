/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2026__ROBOT_POS__SCHEMA_HPP
#define INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2026__ROBOT_POS__SCHEMA_HPP

#include <cstddef>
#include <cstdint>

#include "protocol/packet/schema.hpp"

namespace info_relay::packet::referee::v2026::robot_pos
{

/// 机器人位置（命令号 0x0203，数据段 12 字节）
/// 机器人坐标与测速模块朝向；1Hz。
inline constexpr uint16_t kCmdId = 0x0203;
inline constexpr const char * kName = "robot_pos";
inline constexpr size_t kPayloadSize = 12;

/// 线上数据段布局（与下发的协议逐字段对应）
struct __attribute__((packed)) Payload
{
  float x;  ///< x 坐标，单位 m
  float y;  ///< y 坐标，单位 m
  float angle;  ///< 测速模块朝向，单位度，正北为 0
};
static_assert(sizeof(Payload) == kPayloadSize, "0x0203 数据段长度应为 12");


/// 数据段字段描述（接收引擎格式化、发送引擎解析命令行共用）
inline constexpr FieldDesc kFields[] = {
  {"x", FieldType::F32, offsetof(Payload, x), 0, 0, 4},
  {"y", FieldType::F32, offsetof(Payload, y), 0, 0, 4},
  {"angle", FieldType::F32, offsetof(Payload, angle), 0, 0, 4},
};
inline constexpr PacketSchema kSchema{
  kCmdId,
  kName,
  static_cast<uint16_t>(kPayloadSize),
  kFields,
  static_cast<uint8_t>(sizeof(kFields) / sizeof(kFields[0])),
};
static_assert(ValidateSchema(kSchema), "0x0203 的数据段 schema 校验失败");

}  // namespace info_relay::packet::referee::v2026::robot_pos

#endif  // INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2026__ROBOT_POS__SCHEMA_HPP
