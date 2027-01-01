/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#include "protocol/robot/comm.hpp"

#include "tools/comm_warning.hpp"

namespace info_relay::robot
{

bool Comm::OnCommand(const proto::Frame & frame)
{
  if (frame.data == nullptr) return false;

  const uint16_t cmd = frame.cmd_id;
  bool handled = false;

  if ((cmd & 0xFF00) == 0x0500) {
    // 0x05xx 是下位机自己发的状态帧
    handled = host.OnCommand(frame);
  } else if (cmd == host::current::kCmdAimDownlink) {
    // 0x0400 正常只会由本端发；线缆回环或下位机回显时记一份，不算上行数据
    host::current::AimFields fields;
    if (!host::current::decode_aim_payload(frame.data, frame.length, fields)) {
      comm_warnings().report(
        CommWarningKind::LengthMismatch, cmd, static_cast<uint32_t>(host::current::kAimDataSize),
        frame.length, "downlink_aim");
      return false;
    }
    last_aim_downlink = fields;
    return true;
  } else if (cmd == host::current::kCmdNavDownlink) {
    // 0x0401 同上，回显只记录
    host::current::NavFields fields;
    if (!host::current::decode_nav_payload(frame.data, frame.length, fields)) {
      comm_warnings().report(
        CommWarningKind::LengthMismatch, cmd, static_cast<uint32_t>(host::current::kNavDataSize),
        frame.length, "downlink_nav");
      return false;
    }
    last_nav_downlink = fields;
    return true;
  } else {
    // 其余都是下位机转发的裁判系统帧
    handled = referee.OnCommand(frame);
  }

  // 只有解出来的上行帧才回调，回显不回调，避免被当成“有新数据”
  if (handled && on_frame) on_frame(cmd);
  return handled;
}

#if IR_ROBOT_SENDS_AIM
bool Comm::SendAim(io::IO & io, const Command & command) const
{
  uint8_t frame[sizeof(host::current::SendPacket)]{};
  const size_t size = host::current::encode_aim(
    frame, sizeof(frame), static_cast<float>(command.pitch), static_cast<float>(command.yaw),
    command.shoot ? 1 : 0);
  if (size == 0) return false;
  return io.write(frame, size) == size;
}
#endif

#if IR_ROBOT_SENDS_NAV
bool Comm::SendNav(io::IO & io, const NavCommand & command) const
{
  uint8_t frame[sizeof(host::current::NavigationPacket)]{};
  // 上位机的 vy 左移为正，下位机线格式左移为负，这里取反
  const size_t size = host::current::encode_nav(
    frame, sizeof(frame), static_cast<float>(command.vx), static_cast<float>(-command.vy),
    static_cast<float>(command.wz), static_cast<float>(command.target_angle));
  if (size == 0) return false;
  return io.write(frame, size) == size;
}
#endif

}  // namespace info_relay::robot
