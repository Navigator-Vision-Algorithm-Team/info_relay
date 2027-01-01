/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__ROBOT__COMM_HPP
#define INFO_RELAY__PROTOCOL__ROBOT__COMM_HPP

#include <cstdint>
#include <functional>
#include <optional>

#include "IO/inc/IO.hpp"
#include "protocol/common/frame.hpp"
#include "protocol/host/host.hpp"
#include "protocol/referee/referee.hpp"
#include "protocol/robot/robot.hpp"
#include "tools/types.hpp"

namespace info_relay::robot
{

/*
 * 一个兵种的通信：年份和兵种在编译时已经选好，这里不再做运行期切换。
 *
 *   收：把分帧后的帧按 cmd_id 分给下位机协议（0x05xx）或裁判协议（其余），
 *       并把能识别的帧回调出去；0x0400/0x0401 只可能是线缆回环或下位机回显，
 *       记下来但不回调。
 *   发：按兵种档案里的 IR_ROBOT_SENDS_* 决定编不编译 SendAim / SendNav。
 */
class Comm final : public proto::Protocol
{
public:
  bool OnCommand(const proto::Frame & frame) override;

  host::current::Protocol host;        // 下位机自己发的状态帧（0x0500 ~ 0x0505）
  referee::current::Protocol referee;  // 下位机转发的裁判帧（0x0001 ~ 0x0A06）

  // 最近一次回环/回显收到的下行帧，没收到过为空
  std::optional<host::current::AimFields> last_aim_downlink;
  std::optional<host::current::NavFields> last_nav_downlink;

  // 每解出一帧可识别的上行帧回调一次，参数是命令号；回显不回调
  std::function<void(uint16_t cmd_id)> on_frame;

#if IR_ROBOT_SENDS_AIM
  // 给下位机发一条自瞄指令 0x0400；写满返回 true
  bool SendAim(io::IO & io, const Command & command) const;
#endif

#if IR_ROBOT_SENDS_NAV
  // 给下位机发一条导航指令 0x0401；写满返回 true。
  // command.vy 是体坐标系左移速度（左为正），线格式里左移取负，所以打包时对 vy 取反。
  bool SendNav(io::IO & io, const NavCommand & command) const;
#endif
};

}  // namespace info_relay::robot

#endif  // INFO_RELAY__PROTOCOL__ROBOT__COMM_HPP
