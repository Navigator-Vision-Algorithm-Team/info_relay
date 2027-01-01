/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__ROBOT__ROBOT_HPP
#define INFO_RELAY__PROTOCOL__ROBOT__ROBOT_HPP

/*
 * 兵种选择头：编译时由 INFO_RELAY_ROBOT 选出一个兵种档案，并把档案里的宏暴露给全部代码。
 * 数值和下位机 0x0500 robot_type 一致：1 英雄，3 步兵，7 哨兵。
 * 入口在 protocol/robot/<兵种>/profile.hpp，选中的兵种会编译，没选中的不进编译。
 */

#if INFO_RELAY_ROBOT == 1
#include "protocol/robot/hero/profile.hpp"
#elif INFO_RELAY_ROBOT == 3
#include "protocol/robot/infantry/profile.hpp"
#elif INFO_RELAY_ROBOT == 7
#include "protocol/robot/sentry/profile.hpp"
#else
#error "INFO_RELAY_ROBOT 没设置或不是已知兵种：1 英雄，3 步兵，7 哨兵"
#endif

#endif  // INFO_RELAY__PROTOCOL__ROBOT__ROBOT_HPP
