/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__TX__NAV__SCHEMA_HPP
#define INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__TX__NAV__SCHEMA_HPP

#include <cstddef>
#include <cstdint>

#include "protocol/packet/schema.hpp"

namespace info_relay::packet::host::v2::tx::nav
{

/// 上位机下发：底盘导航控制（下位机 Host v2，命令号 0x0401，数据段 16 字节）
/// 与 aim 包互相独立：不发导航指令时只发 0x0400，反之亦然。
inline constexpr uint16_t kCmdId = 0x0401;
inline constexpr const char * kName = "nav";
inline constexpr size_t kDataSize = 16;
inline constexpr size_t kPayloadSize = kDataSize;

/// 数据段布局（整帧 = 帧头 7 字节 + 16 字节 + 帧尾 CRC16 2 字节 = 25 字节）
struct __attribute__((packed)) Payload
{
  float vx;           ///< 体坐标系前进速度，m/s
  float vy;           ///< 体坐标系横向速度，m/s；下位机线格式左移为负（上位机 NavCommand 左移为正，发送前取反）
  float wz;           ///< 转向角速度，rad/s，逆时针为正
  float target_angle; ///< 目标航向角，rad，目前固定发 0
};
static_assert(sizeof(Payload) == kDataSize, "0x0401 数据段长度应为 16");


/// 数据段字段描述（接收引擎格式化、发送引擎解析命令行共用）
inline constexpr FieldDesc kFields[] = {
  {"vx", FieldType::F32, offsetof(Payload, vx), 0, 0, 3},
  {"vy", FieldType::F32, offsetof(Payload, vy), 0, 0, 3},
  {"wz", FieldType::F32, offsetof(Payload, wz), 0, 0, 3},
  {"target_angle", FieldType::F32, offsetof(Payload, target_angle), 0, 0, 4, false},
};
inline constexpr PacketSchema kSchema{
  kCmdId,
  kName,
  static_cast<uint16_t>(kPayloadSize),
  kFields,
  static_cast<uint8_t>(sizeof(kFields) / sizeof(kFields[0])),
};
static_assert(ValidateSchema(kSchema), "0x0401 的数据段 schema 校验失败");

}  // namespace info_relay::packet::host::v2::tx::nav

#endif  // INFO_RELAY__PROTOCOL__PACKETS__HOST__V2__TX__NAV__SCHEMA_HPP
