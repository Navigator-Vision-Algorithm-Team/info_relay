/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__HOST_VERSION__SCHEMA_HPP
#define INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__HOST_VERSION__SCHEMA_HPP

#include <cstddef>
#include <cstdint>

#include "protocol/packet/schema.hpp"

namespace info_relay::packet::host::v2::host_version
{

/// 下位机握手与版本信息（命令号 0x0500，数据段 10 字节）
/// 下位机上电后按 1Hz 上报：协议版本、下位机认为的赛季与构型、运行时长（兼作心跳）。
inline constexpr uint16_t kCmdId = 0x0500;
inline constexpr const char * kName = "host_version";
inline constexpr size_t kPayloadSize = 10;

/// 线上数据段布局（与下发的协议逐字段对应）
struct __attribute__((packed)) Payload
{
  uint8_t host_version;  ///< 协议版本，见 HOST_PROTOCOL_VERSION（2）
  uint16_t referee_season;  ///< 2026/2027，下位机按哪套裁判协议转发（仅作参考）
  uint8_t robot_type;  ///< 1 英雄，3/4 步兵，7 哨兵，9 雷达
  uint8_t chassis_type;  ///< 0 无底盘，1 mecanum，2 omni，3 steering，4 swerve，5 legs
  uint8_t gimbal_type;  ///< 0 无云台，1 gimbal，2 gimbal_DoubleYaw，3 gimbal_Fold
  uint32_t uptime_ms;  ///< 下位机运行时间，ms
};
static_assert(sizeof(Payload) == kPayloadSize, "0x0500 数据段长度应为 10");


/// 数据段字段描述（接收引擎格式化、发送引擎解析命令行共用）
inline constexpr FieldDesc kFields[] = {
  {"host_version", FieldType::U8, offsetof(Payload, host_version)},
  {"referee_season", FieldType::U16, offsetof(Payload, referee_season)},
  {"robot_type", FieldType::U8, offsetof(Payload, robot_type)},
  {"chassis_type", FieldType::U8, offsetof(Payload, chassis_type)},
  {"gimbal_type", FieldType::U8, offsetof(Payload, gimbal_type)},
  {"uptime_ms", FieldType::U32, offsetof(Payload, uptime_ms)},
};
inline constexpr PacketSchema kSchema{
  kCmdId,
  kName,
  static_cast<uint16_t>(kPayloadSize),
  kFields,
  static_cast<uint8_t>(sizeof(kFields) / sizeof(kFields[0])),
};
static_assert(ValidateSchema(kSchema), "0x0500 的数据段 schema 校验失败");

}  // namespace info_relay::packet::host::v2::host_version

#endif  // INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__HOST_VERSION__SCHEMA_HPP
