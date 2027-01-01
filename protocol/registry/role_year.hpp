/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__REGISTRY__ROLE_YEAR_HPP
#define INFO_RELAY__PROTOCOL__REGISTRY__ROLE_YEAR_HPP

#include <cstddef>
#include <cstdint>

#include "protocol/packet/schema.hpp"

/*
 * 兵种×年份的基本类型：Role（兵种）、Year（赛季年份）、Direction（数据包方向）。
 * 每个组合的数据包登记在 protocol/roles/<兵种>_<年份>.hpp，例如 Hero2027。
 *
 * 清单的每一行 = 一个数据包：命令号 + 方向（Rx/Tx）+ 枚举名 + 该包的 schema。
 * 它是接收引擎（protocol/packet/rx.cpp）和发送引擎（protocol/packet/tx.cpp）唯一的输入：
 *   - 登记为 Rx 的包才会被通用接收引擎解析；
 *   - 登记为 Tx 的包才会被 relay 的 if constexpr / 发送工具选中并编码；
 *   - 没登记的命令号不会被编译进任何一条收发路径。
 */

namespace info_relay::registry
{

/// 兵种（数值与旧 CMake INFO_RELAY_ROBOT 的映射一致：hero=1 / infantry=3 / sentry=7）
enum class Role : uint8_t
{
  hero = 1,
  infantry = 3,
  sentry = 7,
};

/// 赛季年份（裁判协议按年份区分）
enum class Year : uint16_t
{
  y2026 = 2026,
  y2027 = 2027,
};

/// 数据包方向：Rx 下位机→上位机（收），Tx 上位机→下位机（发）；Both 不参与编译（需按方向登记两行）
enum class Direction : uint8_t
{
  Rx,
  Tx,
  Both,
};

inline const char * ToString(Direction direction)
{
  switch (direction) {
    case Direction::Rx:
      return "Rx";
    case Direction::Tx:
      return "Tx";
    case Direction::Both:
      return "Both";
  }
  return "?";
}

/// 兵种×年份清单里的一行「数据包记录」
struct RoleYearPacket
{
  uint16_t cmd_id;                   ///< 线上命令号
  Direction direction;               ///< 收 / 发
  const char * enum_name;            ///< 该兵种×年份枚举里的名字
  const packet::PacketSchema * schema;  ///< 该包的数据段描述（字段布局）
};

/// 按命令号和方向在一份清单里找记录；找不到返回 nullptr
constexpr const RoleYearPacket * FindPacket(
  const RoleYearPacket * rows, size_t count, uint16_t cmd_id, Direction direction)
{
  if (rows == nullptr) return nullptr;
  for (size_t i = 0; i < count; ++i) {
    if (rows[i].cmd_id == cmd_id && rows[i].direction == direction) return &rows[i];
  }
  return nullptr;
}

/// 按兵种×年份的清单类型找记录（可在 if constexpr 里使用）
template <class Profile>
constexpr const RoleYearPacket * FindPacket(uint16_t cmd_id, Direction direction)
{
  return FindPacket(Profile::kPackets, Profile::kPacketCount, cmd_id, direction);
}

/// 该兵种×年份是否登记了指定方向的数据包（编译期常量，用于 if constexpr）
template <class Profile>
constexpr bool HasPacket(uint16_t cmd_id, Direction direction)
{
  return FindPacket<Profile>(cmd_id, direction) != nullptr;
}

/// 编译期校验一份兵种×年份清单：行记录完整、schema 合法且命令号一致、同方向命令号不重复
template <class Profile>
constexpr bool ValidateProfile()
{
  if (Profile::kPackets == nullptr || Profile::kPacketCount == 0) return false;
  for (size_t i = 0; i < Profile::kPacketCount; ++i) {
    const RoleYearPacket & row = Profile::kPackets[i];
    if (row.enum_name == nullptr || row.enum_name[0] == '\0') return false;
    if (row.schema == nullptr) return false;
    if (row.schema->cmd_id != row.cmd_id) return false;
    if (row.direction != Direction::Rx && row.direction != Direction::Tx) return false;
    if (!packet::ValidateSchema(*row.schema)) return false;
    for (size_t j = 0; j < i; ++j) {
      const RoleYearPacket & previous = Profile::kPackets[j];
      if (previous.cmd_id == row.cmd_id && previous.direction == row.direction) return false;
    }
  }
  return true;
}

}  // namespace info_relay::registry

#endif  // INFO_RELAY__PROTOCOL__REGISTRY__ROLE_YEAR_HPP
