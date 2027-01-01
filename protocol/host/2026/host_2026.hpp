/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__HOST__2026__HOST_2026_HPP
#define INFO_RELAY__PROTOCOL__HOST__2026__HOST_2026_HPP

/*
 * 2026 年的下位机私有协议。
 *
 * 2026 和 2027 两个赛季电控用的是同一套上位机私有协议（Host v2，命令号 0x0400/0x0401/0x05xx），
 * 所以这里直接沿用 2027 年的定义，不再抄一份；哪天下位机按年份改了协议，再把本文件换成独立定义。
 */

#include "protocol/host/2027/host_2027.hpp"

namespace info_relay::host
{
// 给选择头用：2026 年就是 2027 年这套
namespace v2026 = v2027;
}  // namespace info_relay::host

#endif  // INFO_RELAY__PROTOCOL__HOST__2026__HOST_2026_HPP
