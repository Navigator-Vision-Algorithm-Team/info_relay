/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#include "protocol/referee/2026/referee_2026.hpp"

#include <cstring>

#include "tools/comm_warning.hpp"

namespace info_relay::referee::v2026
{

using proto::Frame;

template <typename T>
bool Protocol::Assign(const Frame & frame, T & target, size_t expected)
{
  if (expected == 0 || expected > sizeof(T)) return false;
  if (frame.length != expected) {
    info_relay::comm_warnings().report(
      info_relay::CommWarningKind::LengthMismatch,
      frame.cmd_id, static_cast<uint32_t>(expected), frame.length, "referee_payload");
    return false;
  }
  std::memcpy(&target, frame.data, expected);
  return true;
}

bool Protocol::OnCommand(const Frame & frame)
{
  if (frame.data == nullptr) return false;

  switch (frame.cmd_id) {
    case GAME_STATUS:
      return Assign(frame, game_status, sizeof(game_status_t));
    case GAME_RESULT:
      return Assign(frame, game_result, sizeof(game_result_t));
    case GAME_ROBOT_HP:
      return Assign(frame, game_robot_hp, sizeof(game_robot_HP_t));
    case ROBOT_STATUS:
      return Assign(frame, robot_status, sizeof(robot_status_t));
    case POWER_HEAT_DATA:
      return Assign(frame, power_heat_data, sizeof(power_heat_data_t));
    case ROBOT_POS:
      return Assign(frame, robot_pos, sizeof(robot_pos_t));
    case HURT_DATA:
      return Assign(frame, hurt_data, sizeof(hurt_data_t));
    case SHOOT_DATA:
      return Assign(frame, shoot_data, sizeof(shoot_data_t));
    case PROJECTILE_ALLOWANCE:
      return Assign(frame, projectile_allowance, sizeof(projectile_allowance_t));
    case SENTRY_INFO:
      return Assign(frame, sentry_info, sizeof(sentry_info_t));

    default:
      /* 未知或已废弃命令：静默忽略，不影响字节流同步 */
      info_relay::comm_warnings().report(
        info_relay::CommWarningKind::UnknownCommand, frame.cmd_id, 0, frame.length,
        "referee_command");
      return false;
  }
}

bool Protocol::IsInBattle() const
{
  // 0x0001 的 game_progress 为 4 表示比赛中。
  return game_status.game_progress == 4;
}

bool Protocol::IsDead() const
{
  return robot_status.current_HP == 0;
}

uint16_t Protocol::BufferEnergy() const
{
  return power_heat_data.buffer_energy;
}

uint16_t Protocol::BarrelHeat17mm() const
{
  return power_heat_data.shooter_17mm_barrel_heat;
}

uint16_t Protocol::BulletAllowance17mm() const
{
  return projectile_allowance.projectile_allowance_17mm;
}


GameStatus Protocol::GameInfo() const
{
  GameStatus out;
  out.game_type = static_cast<uint8_t>(game_status.game_type);
  out.game_progress = static_cast<uint8_t>(game_status.game_progress);
  out.stage_remain_time = game_status.stage_remain_time;
  out.sync_timestamp = game_status.SyncTimeStamp;
  return out;
}

RobotStatus Protocol::RobotInfo() const
{
  RobotStatus out;
  out.robot_id = robot_status.robot_id;
  out.robot_level = robot_status.robot_level;
  out.remain_hp = robot_status.current_HP;
  out.max_hp = robot_status.maximum_HP;
  out.shooter_cooling_rate = robot_status.shooter_barrel_cooling_value;
  out.shooter_heat_limit = robot_status.shooter_barrel_heat_limit;
  out.chassis_power_limit = robot_status.chassis_power_limit;
  // 2026 的 0x0201 没有 bullet_speed_limit 字段，置 0 表示未知
  out.bullet_speed_limit = 0.0f;
  out.mains_power_gimbal = robot_status.power_management_gimbal_output != 0;
  out.mains_power_chassis = robot_status.power_management_chassis_output != 0;
  out.mains_power_shooter = robot_status.power_management_shooter_output != 0;
  return out;
}

}  // namespace info_relay::referee::v2026
