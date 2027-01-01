/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2027__GAME_STATUS__SCHEMA_HPP
#define INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2027__GAME_STATUS__SCHEMA_HPP

#include <cstddef>
#include <cstdint>

#include "protocol/packet/schema.hpp"

namespace info_relay::packet::referee::v2027::game_status
{

/// 比赛状态（命令号 0x0001，数据段 11 字节）
/// 比赛类型、阶段、剩余时间与 NTP 时间戳；1Hz 广播。
inline constexpr uint16_t kCmdId = 0x0001;
inline constexpr const char * kName = "game_status";
inline constexpr size_t kPayloadSize = 11;

/// 线上数据段布局（与下发的协议逐字段对应）
struct __attribute__((packed)) Payload
{
  uint8_t game_type : 4;  ///< 1 超级对抗赛，2 单项赛，3 ICRA，4 联盟赛，5 步兵对抗
  uint8_t game_progress : 4;  ///< 0 未开始，1 准备，2 自检，3 倒计时，4 比赛中，5 结算
  uint16_t stage_remain_time;  ///< 当前阶段剩余时间，单位秒
  uint64_t SyncTimeStamp;  ///< NTP 同步的 UNIX 时间
};
static_assert(sizeof(Payload) == kPayloadSize, "0x0001 数据段长度应为 11");


/// 数据段字段描述（接收引擎格式化、发送引擎解析命令行共用）
inline constexpr FieldDesc kFields[] = {
  {"game_type", FieldType::Bits, 0, 0, 4},
  {"game_progress", FieldType::Bits, 0, 4, 4},
  {"stage_remain_time", FieldType::U16, offsetof(Payload, stage_remain_time)},
  {"SyncTimeStamp", FieldType::U64, offsetof(Payload, SyncTimeStamp)},
};
inline constexpr PacketSchema kSchema{
  kCmdId,
  kName,
  static_cast<uint16_t>(kPayloadSize),
  kFields,
  static_cast<uint8_t>(sizeof(kFields) / sizeof(kFields[0])),
};
static_assert(ValidateSchema(kSchema), "0x0001 的数据段 schema 校验失败");

}  // namespace info_relay::packet::referee::v2027::game_status

#endif  // INFO_RELAY__PROTOCOL__PACKETS__REFEREE__V2027__GAME_STATUS__SCHEMA_HPP
