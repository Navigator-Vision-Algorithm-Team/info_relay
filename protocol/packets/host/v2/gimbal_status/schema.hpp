/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__GIMBAL_STATUS__SCHEMA_HPP
#define INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__GIMBAL_STATUS__SCHEMA_HPP

#include <cstddef>
#include <cstdint>

#include "protocol/packet/schema.hpp"

namespace info_relay::packet::host::v2::gimbal_status
{

/// 下位机云台反馈（命令号 0x0503，数据段 22 字节）
/// IMU 世界系姿态、自瞄使能与双 yaw/折叠关节角；500Hz。
inline constexpr uint16_t kCmdId = 0x0503;
inline constexpr const char * kName = "gimbal_status";
inline constexpr size_t kPayloadSize = 22;

/// 线上数据段布局（与下发的协议逐字段对应）
struct __attribute__((packed)) Payload
{
  uint8_t gimbal_enable;  ///< 云台使能，0 关闭，1 使能
  uint8_t autoaim_enabled;  ///< 1 自瞄激活，0 未激活
  float pitch_angle;  ///< 俯仰角，rad，IMU 世界系
  float yaw_angle;  ///< 偏航角，rad，IMU 世界系
  float roll_angle;  ///< 横滚角，rad，IMU 世界系
  float upper_yaw_angle;  ///< 小 yaw 关节角，rad，仅 gimbal_type=2 有效
  float fold_yaw_angle;  ///< 折叠关节角，rad，仅 gimbal_type=3 有效
};
static_assert(sizeof(Payload) == kPayloadSize, "0x0503 数据段长度应为 22");


/// 数据段字段描述（接收引擎格式化、发送引擎解析命令行共用）
inline constexpr FieldDesc kFields[] = {
  {"gimbal_enable", FieldType::U8, offsetof(Payload, gimbal_enable)},
  {"autoaim_enabled", FieldType::U8, offsetof(Payload, autoaim_enabled)},
  {"pitch_angle", FieldType::F32, offsetof(Payload, pitch_angle), 0, 0, 4},
  {"yaw_angle", FieldType::F32, offsetof(Payload, yaw_angle), 0, 0, 4},
  {"roll_angle", FieldType::F32, offsetof(Payload, roll_angle), 0, 0, 4},
  {"upper_yaw_angle", FieldType::F32, offsetof(Payload, upper_yaw_angle), 0, 0, 4},
  {"fold_yaw_angle", FieldType::F32, offsetof(Payload, fold_yaw_angle), 0, 0, 4},
};
inline constexpr PacketSchema kSchema{
  kCmdId,
  kName,
  static_cast<uint16_t>(kPayloadSize),
  kFields,
  static_cast<uint8_t>(sizeof(kFields) / sizeof(kFields[0])),
};
static_assert(ValidateSchema(kSchema), "0x0503 的数据段 schema 校验失败");

}  // namespace info_relay::packet::host::v2::gimbal_status

#endif  // INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__GIMBAL_STATUS__SCHEMA_HPP
