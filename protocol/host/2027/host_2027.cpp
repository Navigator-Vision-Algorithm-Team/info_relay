/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#include "protocol/host/2027/host_2027.hpp"

#include <cstring>

#include "protocol/common/crc.hpp"
#include "tools/comm_warning.hpp"

namespace info_relay::host::v2027
{

/* ===== 收：0x0500 ~ 0x0505 ===== */

template <typename T>
bool Protocol::Assign(const Frame & frame, T & target, size_t expected)
{
  if (expected == 0 || expected > sizeof(T)) return false;
  if (frame.length != expected) {
    comm_warnings().report(
      CommWarningKind::LengthMismatch, frame.cmd_id, static_cast<uint32_t>(expected),
      frame.length, "host_payload");
    return false;
  }
  std::memcpy(&target, frame.data, expected);
  return true;
}

bool Protocol::OnCommand(const Frame & frame)
{
  if (frame.data == nullptr) return false;

  switch (frame.cmd_id) {
    case HOST_VERSION: {
      if (!Assign(frame, version, sizeof(host_version_t))) return false;
      version_valid_ = true;
      return true;
    }
    case ROBOT_STATUS:
      return Assign(frame, robot, sizeof(host_robot_status_t));
    case CHASSIS_STATUS:
      return Assign(frame, chassis, sizeof(host_chassis_status_t));
    case GIMBAL_STATUS: {
      if (!Assign(frame, gimbal, sizeof(host_gimbal_status_t))) return false;
      gimbal_count_++;
      return true;
    }
    case SHOOT_STATUS:
      return Assign(frame, shoot, sizeof(host_shoot_status_t));
    case HOST_LOG:
      return Assign(frame, log, sizeof(host_log_t));
    default:
      // 未知或已废弃命令：静默忽略，不影响字节流同步
      comm_warnings().report(
        CommWarningKind::UnknownCommand, frame.cmd_id, 0, frame.length, "host_command");
      return false;
  }
}

/* ===== 发：0x0400 / 0x0401 ===== */

namespace
{

template <typename Packet>
size_t encode_packet(uint8_t * out, size_t capacity, const Packet & packet)
{
  if (out == nullptr || capacity < sizeof(Packet)) return 0;
  std::memcpy(out, &packet, sizeof(Packet));
  return sizeof(Packet);
}

}  // namespace

size_t encode_aim(
  uint8_t * out, size_t capacity, float pitch, float yaw, uint8_t shoot, uint8_t seq)
{
  SendPacket packet{};
  packet.header.header = proto::SOF;
  packet.header.data_length = static_cast<uint16_t>(kAimDataSize);
  packet.header.seq = seq;
  packet.header.cmd_id = kCmdAimDownlink;
  proto::crc8::Append_CRC8_Check_Sum(
    reinterpret_cast<uint8_t *>(&packet.header), sizeof(Header) - 2);

  packet.pitch = pitch;
  packet.yaw = yaw;
  packet.shoot = shoot;
  proto::crc16::Append_CRC16_Check_Sum(reinterpret_cast<uint8_t *>(&packet), sizeof(packet));
  return encode_packet(out, capacity, packet);
}

size_t encode_nav(
  uint8_t * out, size_t capacity, float vx, float vy, float wz, float target_angle, uint8_t seq)
{
  NavigationPacket packet{};
  packet.header.header = proto::SOF;
  packet.header.data_length = static_cast<uint16_t>(kNavDataSize);
  packet.header.seq = seq;
  packet.header.cmd_id = kCmdNavDownlink;
  proto::crc8::Append_CRC8_Check_Sum(
    reinterpret_cast<uint8_t *>(&packet.header), sizeof(Header) - 2);

  packet.vx = vx;
  packet.vy = vy;
  packet.wz = wz;
  packet.target_angle = target_angle;
  proto::crc16::Append_CRC16_Check_Sum(reinterpret_cast<uint8_t *>(&packet), sizeof(packet));
  return encode_packet(out, capacity, packet);
}

bool decode_aim(const uint8_t * data, size_t size, AimFields & out)
{
  if (data == nullptr || size != sizeof(SendPacket)) return false;
  if (!proto::crc8::Verify_CRC8_Check_Sum(data, sizeof(Header) - 2)) return false;
  if (!proto::crc16::Verify_CRC16_Check_Sum(data, static_cast<uint32_t>(size))) return false;

  SendPacket packet{};
  std::memcpy(&packet, data, sizeof(packet));
  if (packet.header.cmd_id != kCmdAimDownlink || packet.header.data_length != kAimDataSize) {
    return false;
  }
  out.pitch = packet.pitch;
  out.yaw = packet.yaw;
  out.shoot = packet.shoot;
  return true;
}

bool decode_nav(const uint8_t * data, size_t size, NavFields & out)
{
  if (data == nullptr || size != sizeof(NavigationPacket)) return false;
  if (!proto::crc8::Verify_CRC8_Check_Sum(data, sizeof(Header) - 2)) return false;
  if (!proto::crc16::Verify_CRC16_Check_Sum(data, static_cast<uint32_t>(size))) return false;

  NavigationPacket packet{};
  std::memcpy(&packet, data, sizeof(packet));
  if (packet.header.cmd_id != kCmdNavDownlink || packet.header.data_length != kNavDataSize) {
    return false;
  }
  out.vx = packet.vx;
  out.vy = packet.vy;
  out.wz = packet.wz;
  out.target_angle = packet.target_angle;
  return true;
}

bool decode_aim_payload(const uint8_t * data, size_t size, AimFields & out)
{
  if (data == nullptr || size != kAimDataSize) return false;
  std::memcpy(&out.pitch, data, sizeof(out.pitch));
  std::memcpy(&out.yaw, data + sizeof(out.pitch), sizeof(out.yaw));
  std::memcpy(&out.shoot, data + sizeof(out.pitch) + sizeof(out.yaw), sizeof(out.shoot));
  return true;
}

bool decode_nav_payload(const uint8_t * data, size_t size, NavFields & out)
{
  if (data == nullptr || size != kNavDataSize) return false;
  std::memcpy(&out.vx, data, sizeof(out.vx));
  std::memcpy(&out.vy, data + sizeof(out.vx), sizeof(out.vy));
  std::memcpy(&out.wz, data + sizeof(out.vx) + sizeof(out.vy), sizeof(out.wz));
  std::memcpy(
    &out.target_angle, data + sizeof(out.vx) + sizeof(out.vy) + sizeof(out.wz),
    sizeof(out.target_angle));
  return true;
}

}  // namespace info_relay::host::v2027
