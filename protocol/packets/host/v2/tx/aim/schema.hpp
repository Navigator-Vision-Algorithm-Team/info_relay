/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__TX__AIM__SCHEMA_HPP
#define INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__TX__AIM__SCHEMA_HPP

#include <cstddef>
#include <cstdint>

#include "protocol/packet/schema.hpp"

namespace info_relay::packet::host::v2::tx::aim
{

/// 上位机下发：云台与发射控制（下位机 Host v2，命令号 0x0400，数据段 9 字节）
/// 下位机按 gimbal_status.autoaim_enabled 做最终裁决，同时结合 shoot 决定是否发弹。
inline constexpr uint16_t kCmdId = 0x0400;
inline constexpr const char * kName = "aim";
inline constexpr size_t kDataSize = 9;
inline constexpr size_t kPayloadSize = kDataSize;

/// 数据段布局（整帧 = 帧头 7 字节 + 9 字节 + 帧尾 CRC16 2 字节 = 18 字节）
struct __attribute__((packed)) Payload
{
  float pitch;   ///< 世界系绝对 pitch，rad
  float yaw;     ///< 世界系绝对 yaw，rad
  uint8_t shoot; ///< 1 = 允许发弹
};
static_assert(sizeof(Payload) == kDataSize, "0x0400 数据段长度应为 9");


/// 数据段字段描述（接收引擎格式化、发送引擎解析命令行共用）
inline constexpr FieldDesc kFields[] = {
  {"pitch", FieldType::F32, offsetof(Payload, pitch), 0, 0, 4},
  {"yaw", FieldType::F32, offsetof(Payload, yaw), 0, 0, 4},
  {"shoot", FieldType::U8, offsetof(Payload, shoot)},
};
inline constexpr PacketSchema kSchema{
  kCmdId,
  kName,
  static_cast<uint16_t>(kPayloadSize),
  kFields,
  static_cast<uint8_t>(sizeof(kFields) / sizeof(kFields[0])),
};
static_assert(ValidateSchema(kSchema), "0x0400 的数据段 schema 校验失败");

}  // namespace info_relay::packet::host::v2::tx::aim

#endif  // INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__TX__AIM__SCHEMA_HPP
