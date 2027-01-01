/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__HOST__HOST_HPP
#define INFO_RELAY__PROTOCOL__HOST__HOST_HPP

/*
 * 下位机私有协议的年份选择头：编译时由 INFO_RELAY_HOST_YEAR 决定用哪一年，没选中的年份不编译。
 *
 * 每年一份放在 protocol/host/<年份>/ 下，包含两件事：
 *   收  下位机发上来的状态帧 0x0500 ~ 0x0505
 *   发  上位机发下去的指令      0x0400 自瞄、0x0401 导航
 * 目前只有 2026、2027 两份（2026 年沿用 2027 年的定义）；以后电控按年份改协议时，
 * 新建 protocol/host/<年份>/ 目录并在这里加一个分支。
 *
 * 选中的命名空间是 info_relay::host::current，业务代码只认它，不写年份。
 */

#if INFO_RELAY_HOST_YEAR == 2026
#include "protocol/host/2026/host_2026.hpp"
namespace info_relay::host
{
namespace current = v2026;
}  // namespace info_relay::host
#elif INFO_RELAY_HOST_YEAR == 2027
#include "protocol/host/2027/host_2027.hpp"
namespace info_relay::host
{
namespace current = v2027;
}  // namespace info_relay::host
#else
#error "INFO_RELAY_HOST_YEAR 只能是 2026 或 2027"
#endif

#endif  // INFO_RELAY__PROTOCOL__HOST__HOST_HPP
