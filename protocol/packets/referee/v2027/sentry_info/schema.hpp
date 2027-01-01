/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2027__SENTRY_INFO__SCHEMA_HPP
#define INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2027__SENTRY_INFO__SCHEMA_HPP

#include <cstddef>
#include <cstdint>

#include "protocol/packet/schema.hpp"

namespace info_relay::packet::referee::v2027::sentry_info
{

/// 哨兵自主决策信息（命令号 0x020D，数据段 14 字节）
/// 兑换/复活、姿态/脱战与姿态剩余时长位域；1Hz（2027 新增 info_3）。
inline constexpr uint16_t kCmdId = 0x020D;
inline constexpr const char * kName = "sentry_info";
inline constexpr size_t kPayloadSize = 14;

/// 线上数据段布局（与下发的协议逐字段对应）
struct __attribute__((packed)) Payload
{
  uint32_t sentry_info;  ///< 兑换与复活状态位域
  uint16_t sentry_info_2;  ///< 姿态与脱战状态位域
  uint64_t sentry_info_3;  ///< 姿态剩余时长位域，2027 新增
};
static_assert(sizeof(Payload) == kPayloadSize, "0x020D 数据段长度应为 14");


/// 数据段字段描述（接收引擎格式化、发送引擎解析命令行共用）
inline constexpr FieldDesc kFields[] = {
  {"sentry_info", FieldType::U32, offsetof(Payload, sentry_info)},
  {"sentry_info_2", FieldType::U16, offsetof(Payload, sentry_info_2)},
  {"sentry_info_3", FieldType::U64, offsetof(Payload, sentry_info_3)},
};
inline constexpr PacketSchema kSchema{
  kCmdId,
  kName,
  static_cast<uint16_t>(kPayloadSize),
  kFields,
  static_cast<uint8_t>(sizeof(kFields) / sizeof(kFields[0])),
};
static_assert(ValidateSchema(kSchema), "0x020D 的数据段 schema 校验失败");

}  // namespace info_relay::packet::referee::v2027::sentry_info

#endif  // INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2027__SENTRY_INFO__SCHEMA_HPP
