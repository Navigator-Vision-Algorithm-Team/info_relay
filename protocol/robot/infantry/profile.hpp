/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__ROBOT__INFANTRY__PROFILE_HPP
#define INFO_RELAY__PROTOCOL__ROBOT__INFANTRY__PROFILE_HPP

/*
 * 步兵兵种档案：这个兵种用哪些通信，全在这里声明，编译时生效。
 * 没声明的发送指令不会编译进固件，对应的 iceoryx2 订阅也不会建立。
 */

// 日志里显示的兵种名
#define IR_ROBOT_NAME "infantry"

// 上位机会不会给下位机发自瞄指令 0x0400
#define IR_ROBOT_SENDS_AIM 1
// 上位机会不会给下位机发导航指令 0x0401
#define IR_ROBOT_SENDS_NAV 1

#endif  // INFO_RELAY__PROTOCOL__ROBOT__INFANTRY__PROFILE_HPP
