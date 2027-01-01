/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__REFEREE__REFEREE_HPP
#define INFO_RELAY__PROTOCOL__REFEREE__REFEREE_HPP

/*
 * 裁判系统协议的年份选择头：编译时由 INFO_RELAY_REFEREE_YEAR 决定用哪一年，没选中的年份不编译。
 *
 * 每年一份放在 protocol/referee/<年份>/ 下（下位机转发上来的 0x0001 ~ 0x0A06 解析）。
 * 目前只有 2026、2027 两份；以后有新年份协议时，新建 protocol/referee/<年份>/ 目录并在这里加分支。
 *
 * 选中的命名空间是 info_relay::referee::current，业务代码只认它，不写年份。
 */

#if INFO_RELAY_REFEREE_YEAR == 2026
#include "protocol/referee/2026/referee_2026.hpp"
namespace info_relay::referee
{
namespace current = v2026;
}  // namespace info_relay::referee
#elif INFO_RELAY_REFEREE_YEAR == 2027
#include "protocol/referee/2027/referee_2027.hpp"
namespace info_relay::referee
{
namespace current = v2027;
}  // namespace info_relay::referee
#else
#error "INFO_RELAY_REFEREE_YEAR 只能是 2026 或 2027"
#endif

#endif  // INFO_RELAY__PROTOCOL__REFEREE__REFEREE_HPP
