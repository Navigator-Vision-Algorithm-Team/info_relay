/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#include "IO/serial/protocol/dispatch.hpp"

#include "tools/comm_warning.hpp"
#include "tools/logger.hpp"

namespace info_relay
{

bool MinipcLink::select_referee_season(uint16_t season)
{
  // 0x0500 每 1Hz 到达，同年不重复切换/告警。
  if (season == last_seen_season_) return active_season_ == season;
  last_seen_season_ = season;

  switch (season) {
    case 2027:
      referee = &referee_2027;
      referee_2027 = referee_comm::v2027::Protocol{};
      active_season_ = 2027;
      return true;

    case 2026:
      referee = &referee_2026;
      referee_2026 = referee_comm::v2026::Protocol{};
      active_season_ = 2026;
      return true;

    default:
      // 未找到对应年份的裁判协议：保留当前解码器，仅告警一次。
      logger()->warn(
        "[MinipcLink] 未找到 referee_season={} 对应的裁判协议，继续按 {} 赛季解析", season,
        active_season_);
      return false;
  }
}

bool MinipcLink::OnCommand(const referee_comm::Frame & frame)
{
  // 下行帧正常只由本端发送；若线缆回环或下位机回显，按新 ID 解包并记录。
  if (frame.cmd_id == kCmdAimDownlink) {
    AimFields fields;
    if (!decode_aim_payload(frame.data, frame.length, fields)) {
      comm_warnings().report(
        CommWarningKind::LengthMismatch, frame.cmd_id, static_cast<uint32_t>(kAimDataSize),
        frame.length, "downlink_aim");
      return false;
    }
    last_aim_downlink = fields;
    return true;
  }
  if (frame.cmd_id == kCmdNavDownlink) {
    NavFields fields;
    if (!decode_nav_payload(frame.data, frame.length, fields)) {
      comm_warnings().report(
        CommWarningKind::LengthMismatch, frame.cmd_id, static_cast<uint32_t>(kNavDataSize),
        frame.length, "downlink_nav");
      return false;
    }
    last_nav_downlink = fields;
    return true;
  }

  // 号段 0x05xx 是 MCU 上行 host 帧，其余裁判 0x0xxx 走赛季协议。
  const uint16_t segment = static_cast<uint16_t>(frame.cmd_id & 0xFF00);
  bool handled = false;
  if (segment == 0x0500) {
    handled = host.OnCommand(frame);
    // 0x0500 携带年份：据此自动加载对应赛季的裁判解包器。
    if (handled && frame.cmd_id == host_comm::HOST_VERSION) {
      select_referee_season(host.version.referee_season);
    }
  } else {
    handled = referee->OnCommand(frame);
  }

  // 只有被识别并成功解出的上行帧才回调，避免下行回显触发“有新 IMU”判断。
  if (handled && on_frame) on_frame(frame.cmd_id);
  return handled;
}

}  // namespace info_relay
