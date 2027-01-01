/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__HERO__GIMBAL_STATUS__SCHEMA_HPP
#define INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__HERO__GIMBAL_STATUS__SCHEMA_HPP

#include <cstddef>
#include <cstdint>

#include "protocol/packet/schema.hpp"

namespace info_relay::packet::host::v2::hero::gimbal_status
{

/// 英雄专用：下位机云台反馈（命令号 0x0503，数据段 14 字节）
/// 英雄下位机不下发大 yaw，只上报一个 yaw 值（yaw_angle）；
/// 其余字段（使能位、自瞄裁决、IMU 世界系 pitch/roll、500Hz）与通用 0x0503 完全一致。
/// 通用版（22 字节，含 upper_yaw_angle / fold_yaw_angle）见 host/v2/gimbal_status/schema.hpp。
inline constexpr uint16_t kCmdId = 0x0503;
inline constexpr const char * kName = "gimbal_status";
inline constexpr size_t kPayloadSize = 14;

/// 线上数据段布局（与下发的协议逐字段对应）
struct __attribute__((packed)) Payload
{
  uint8_t gimbal_enable;  ///< 云台使能，0 关闭，1 使能
  uint8_t autoaim_enabled;  ///< 1 自瞄激活，0 未激活
  float pitch_angle;  ///< 俯仰角，rad，IMU 世界系
  float yaw_angle;  ///< 唯一 yaw 值，rad，IMU 世界系（英雄为单 yaw 构型）
  float roll_angle;  ///< 横滚角，rad，IMU 世界系
};
static_assert(sizeof(Payload) == kPayloadSize, "0x0503 英雄版数据段长度应为 14");


/// 数据段字段描述（接收引擎格式化、发送引擎解析命令行共用）
inline constexpr FieldDesc kFields[] = {
  {"gimbal_enable", FieldType::U8, offsetof(Payload, gimbal_enable)},
  {"autoaim_enabled", FieldType::U8, offsetof(Payload, autoaim_enabled)},
  {"pitch_angle", FieldType::F32, offsetof(Payload, pitch_angle), 0, 0, 4},
  {"yaw_angle", FieldType::F32, offsetof(Payload, yaw_angle), 0, 0, 4},
  {"roll_angle", FieldType::F32, offsetof(Payload, roll_angle), 0, 0, 4},
};
inline constexpr PacketSchema kSchema{
  kCmdId,
  kName,
  static_cast<uint16_t>(kPayloadSize),
  kFields,
  static_cast<uint8_t>(sizeof(kFields) / sizeof(kFields[0])),
};
static_assert(ValidateSchema(kSchema), "0x0503 英雄版数据段 schema 校验失败");

}  // namespace info_relay::packet::host::v2::hero::gimbal_status

#endif  // INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__HERO__GIMBAL_STATUS__SCHEMA_HPP
