/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__ROLES__INFANTRY_2026_HPP
#define INFO_RELAY__PROTOCOL__ROLES__INFANTRY_2026_HPP

/*
 * 兵种×年份清单：步兵（infantry）× 2026 赛季
 *
 * 这里是「步兵 × 2026」这一个组合下数据包的唯一登记处：
 *   - infantry_2026_packets 枚举：该组合的全部数据包（枚举值 = 线上命令号）；
 *   - kInfantry2026Packets 表：每一行 = 命令号 + 方向（Rx/Tx）+ 枚举名 + 该包的 schema 指针。
 *
 * 每个数据包只写一份「数据长什么样」的 schema（protocol/packets/.../schema.hpp），
 * 里面包含线上字节布局（Payload）和字段表（kSchema）；本清单把该组合要收/要发的包登记进来，
 * 通用接收引擎（protocol/packet/rx.cpp）只解析登记为 Rx 的包，
 * 通用发送引擎（protocol/packet/tx.cpp）与 relay 的 if constexpr 只编码登记为 Tx 的包。
 * 新增兵种/年份只需要写 schema 并新增/修改一份清单，不需要写任何收包/发包代码。
 */


#include "protocol/registry/role_year.hpp"
#include "protocol/packets/referee/v2026/game_status/schema.hpp"
#include "protocol/packets/referee/v2026/game_result/schema.hpp"
#include "protocol/packets/referee/v2026/game_robot_hp/schema.hpp"
#include "protocol/packets/referee/v2026/robot_status/schema.hpp"
#include "protocol/packets/referee/v2026/power_heat_data/schema.hpp"
#include "protocol/packets/referee/v2026/robot_pos/schema.hpp"
#include "protocol/packets/referee/v2026/hurt_data/schema.hpp"
#include "protocol/packets/referee/v2026/shoot_data/schema.hpp"
#include "protocol/packets/referee/v2026/projectile_allowance/schema.hpp"
#include "protocol/packets/referee/v2026/sentry_info/schema.hpp"
#include "protocol/packets/host/v2/tx/aim/schema.hpp"
#include "protocol/packets/host/v2/tx/nav/schema.hpp"
#include "protocol/packets/host/v2/host_version/schema.hpp"
#include "protocol/packets/host/v2/robot_status/schema.hpp"
#include "protocol/packets/host/v2/chassis_status/schema.hpp"
#include "protocol/packets/host/v2/gimbal_status/schema.hpp"
#include "protocol/packets/host/v2/shoot_status/schema.hpp"
#include "protocol/packets/host/v2/host_log/schema.hpp"

namespace info_relay::registry
{

/// 步兵 × 2026 赛季的数据包枚举（命令号）
enum class infantry_2026_packets : uint16_t
{
  GAME_STATUS = 0x0001,
  GAME_RESULT = 0x0002,
  GAME_ROBOT_HP = 0x0003,
  ROBOT_STATUS = 0x0201,
  POWER_HEAT_DATA = 0x0202,
  ROBOT_POS = 0x0203,
  HURT_DATA = 0x0206,
  SHOOT_DATA = 0x0207,
  PROJECTILE_ALLOWANCE = 0x0208,
  SENTRY_INFO = 0x020D,
  AIM = 0x0400,
  NAV = 0x0401,
  HOST_VERSION = 0x0500,
  HOST_ROBOT_STATUS = 0x0501,
  CHASSIS_STATUS = 0x0502,
  GIMBAL_STATUS = 0x0503,
  SHOOT_STATUS = 0x0504,
  HOST_LOG = 0x0505,
};

/// 步兵 × 2026 的数据包记录表（命令号 = 线上 ID、方向 = 收/发、枚举名、该包的 schema）
inline constexpr RoleYearPacket kInfantry2026Packets[] = {
  {0x0001, Direction::Rx, "GAME_STATUS", &packet::referee::v2026::game_status::kSchema},
  {0x0002, Direction::Rx, "GAME_RESULT", &packet::referee::v2026::game_result::kSchema},
  {0x0003, Direction::Rx, "GAME_ROBOT_HP", &packet::referee::v2026::game_robot_hp::kSchema},
  {0x0201, Direction::Rx, "ROBOT_STATUS", &packet::referee::v2026::robot_status::kSchema},
  {0x0202, Direction::Rx, "POWER_HEAT_DATA", &packet::referee::v2026::power_heat_data::kSchema},
  {0x0203, Direction::Rx, "ROBOT_POS", &packet::referee::v2026::robot_pos::kSchema},
  {0x0206, Direction::Rx, "HURT_DATA", &packet::referee::v2026::hurt_data::kSchema},
  {0x0207, Direction::Rx, "SHOOT_DATA", &packet::referee::v2026::shoot_data::kSchema},
  {0x0208, Direction::Rx, "PROJECTILE_ALLOWANCE", &packet::referee::v2026::projectile_allowance::kSchema},
  {0x020D, Direction::Rx, "SENTRY_INFO", &packet::referee::v2026::sentry_info::kSchema},
  {0x0400, Direction::Tx, "AIM", &packet::host::v2::tx::aim::kSchema},
  {0x0401, Direction::Tx, "NAV", &packet::host::v2::tx::nav::kSchema},
  {0x0500, Direction::Rx, "HOST_VERSION", &packet::host::v2::host_version::kSchema},
  {0x0501, Direction::Rx, "HOST_ROBOT_STATUS", &packet::host::v2::robot_status::kSchema},
  {0x0502, Direction::Rx, "CHASSIS_STATUS", &packet::host::v2::chassis_status::kSchema},
  {0x0503, Direction::Rx, "GIMBAL_STATUS", &packet::host::v2::gimbal_status::kSchema},
  {0x0504, Direction::Rx, "SHOOT_STATUS", &packet::host::v2::shoot_status::kSchema},
  {0x0505, Direction::Rx, "HOST_LOG", &packet::host::v2::host_log::kSchema},
};

/// 步兵 × 2026 赛季清单
struct Infantry2026
{
  static constexpr Role kRole = Role::infantry;
  static constexpr Year kYear = Year::y2026;
  static constexpr const char * kName = "infantry";
  static constexpr const char * kTitle = "步兵";
  using PacketEnum = infantry_2026_packets;
  static constexpr const RoleYearPacket * kPackets = kInfantry2026Packets;
  static constexpr size_t kPacketCount = sizeof(kInfantry2026Packets) / sizeof(kInfantry2026Packets[0]);

  // 业务要直接读/写的 schema 别名（按年份指向本年份的 schema；board 只认这些别名）
  struct GameStatusRx {
    using Payload = packet::referee::v2026::game_status::Payload;
    static constexpr uint16_t kCmdId = packet::referee::v2026::game_status::kCmdId;
  };
  struct RobotStatusRx {
    using Payload = packet::referee::v2026::robot_status::Payload;
    static constexpr uint16_t kCmdId = packet::referee::v2026::robot_status::kCmdId;
  };
  struct PowerHeatRx {
    using Payload = packet::referee::v2026::power_heat_data::Payload;
    static constexpr uint16_t kCmdId = packet::referee::v2026::power_heat_data::kCmdId;
  };
  struct HostVersionRx {
    using Payload = packet::host::v2::host_version::Payload;
    static constexpr uint16_t kCmdId = packet::host::v2::host_version::kCmdId;
  };
  struct ChassisStatusRx {
    using Payload = packet::host::v2::chassis_status::Payload;
    static constexpr uint16_t kCmdId = packet::host::v2::chassis_status::kCmdId;
  };
  struct GimbalStatusRx {
    using Payload = packet::host::v2::gimbal_status::Payload;
    static constexpr uint16_t kCmdId = packet::host::v2::gimbal_status::kCmdId;
  };
  struct AimTx {
    using Payload = packet::host::v2::tx::aim::Payload;
    static constexpr uint16_t kCmdId = packet::host::v2::tx::aim::kCmdId;
  };
  struct NavTx {
    using Payload = packet::host::v2::tx::nav::Payload;
    static constexpr uint16_t kCmdId = packet::host::v2::tx::nav::kCmdId;
  };
};

/// 编译期校验本清单（schema 合法、命令号一致、方向合法、无重复）
static_assert(ValidateProfile<Infantry2026>(), "infantry_2026 清单校验失败");

}  // namespace info_relay::registry

#endif  // INFO_RELAY__PROTOCOL__ROLES__INFANTRY_2026_HPP
