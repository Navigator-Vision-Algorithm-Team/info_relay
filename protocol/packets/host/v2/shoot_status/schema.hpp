/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__SHOOT_STATUS__SCHEMA_HPP
#define INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__SHOOT_STATUS__SCHEMA_HPP

#include <cstddef>
#include <cstdint>

#include "protocol/packet/schema.hpp"

namespace info_relay::packet::host::v2::shoot_status
{

/// 下位机发射状态（命令号 0x0504，数据段 5 字节）
/// 摩擦轮/拨弹轮实测状态与累计发弹数；50Hz。
inline constexpr uint16_t kCmdId = 0x0504;
inline constexpr const char * kName = "shoot_status";
inline constexpr size_t kPayloadSize = 5;

/// 线上数据段布局（与下发的协议逐字段对应）
struct __attribute__((packed)) Payload
{
  uint8_t shoot_enable;  ///< 发射模块使能，0/1
  uint8_t fric_state;  ///< 摩擦轮实际状态：0 停，1 加速中，2 已达速
  uint8_t load_state;  ///< 拨弹轮：0 停，1 正常，2 卡弹
  uint16_t shot_count;  ///< 累计发弹数，上电清零
};
static_assert(sizeof(Payload) == kPayloadSize, "0x0504 数据段长度应为 5");


/// 数据段字段描述（接收引擎格式化、发送引擎解析命令行共用）
inline constexpr FieldDesc kFields[] = {
  {"shoot_enable", FieldType::U8, offsetof(Payload, shoot_enable)},
  {"fric_state", FieldType::U8, offsetof(Payload, fric_state)},
  {"load_state", FieldType::U8, offsetof(Payload, load_state)},
  {"shot_count", FieldType::U16, offsetof(Payload, shot_count)},
};
inline constexpr PacketSchema kSchema{
  kCmdId,
  kName,
  static_cast<uint16_t>(kPayloadSize),
  kFields,
  static_cast<uint8_t>(sizeof(kFields) / sizeof(kFields[0])),
};
static_assert(ValidateSchema(kSchema), "0x0504 的数据段 schema 校验失败");

}  // namespace info_relay::packet::host::v2::shoot_status

#endif  // INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__SHOOT_STATUS__SCHEMA_HPP
