/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__ROBOT_STATUS__SCHEMA_HPP
#define INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__ROBOT_STATUS__SCHEMA_HPP

#include <cstddef>
#include <cstdint>

#include "protocol/packet/schema.hpp"

namespace info_relay::packet::host::v2::robot_status
{

/// 下位机机器人状态（命令号 0x0501，数据段 6 字节）
/// 软件使能、遥控激活、模式与模块在线位域；1Hz + 变化即发。
inline constexpr uint16_t kCmdId = 0x0501;
inline constexpr const char * kName = "robot_status";
inline constexpr size_t kPayloadSize = 6;

/// 线上数据段布局（与下发的协议逐字段对应）
struct __attribute__((packed)) Payload
{
  uint8_t enable;  ///< 软件使能位域：bit0 底盘，bit1 云台，bit2 发射，bit3 超电
  uint8_t controller_online;  ///< 遥控激活状态：0 关闭，1 已激活
  uint8_t robot_mode;  ///< 0 无，1 跟随，2 小陀螺，3 全自动哨兵，4 坦克模式，5 高级调试
  uint8_t fric_mode;  ///< 摩擦轮控制意图：0 停，1 preparing，2 就绪
  uint8_t shoot_mode;  ///< 发射模式：0 stop，1 single，2 burst
  uint8_t module_online;  ///< 在线位域：bit0 底盘，bit1 云台，bit2 发射，bit3 IMU，bit4 裁判，bit5 超电
};
static_assert(sizeof(Payload) == kPayloadSize, "0x0501 数据段长度应为 6");


/// 数据段字段描述（接收引擎格式化、发送引擎解析命令行共用）
inline constexpr FieldDesc kFields[] = {
  {"enable", FieldType::U8, offsetof(Payload, enable)},
  {"controller_online", FieldType::U8, offsetof(Payload, controller_online)},
  {"robot_mode", FieldType::U8, offsetof(Payload, robot_mode)},
  {"fric_mode", FieldType::U8, offsetof(Payload, fric_mode)},
  {"shoot_mode", FieldType::U8, offsetof(Payload, shoot_mode)},
  {"module_online", FieldType::U8, offsetof(Payload, module_online)},
};
inline constexpr PacketSchema kSchema{
  kCmdId,
  kName,
  static_cast<uint16_t>(kPayloadSize),
  kFields,
  static_cast<uint8_t>(sizeof(kFields) / sizeof(kFields[0])),
};
static_assert(ValidateSchema(kSchema), "0x0501 的数据段 schema 校验失败");

}  // namespace info_relay::packet::host::v2::robot_status

#endif  // INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__ROBOT_STATUS__SCHEMA_HPP
