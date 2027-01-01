/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__COMMON__CRC_HPP
#define INFO_RELAY__PROTOCOL__COMMON__CRC_HPP

#include <cstdint>

namespace info_relay::proto
{

// CRC8：帧头校验（初值 0xFF，查表实现）。
// dwLength 是帧头总字节数（含末尾 1 字节校验位）：
//   Verify：校验前 dwLength-1 字节并和最后 1 字节比较，返回 1 表示通过；
//   Append：把校验值写进 pchMessage[dwLength-1]。
namespace crc8
{
uint8_t Verify_CRC8_Check_Sum(const uint8_t * pchMessage, uint32_t dwLength);
void Append_CRC8_Check_Sum(uint8_t * pchMessage, uint32_t dwLength);
}  // namespace crc8

// CRC16：整帧校验（初值 0xFFFF，查表实现）。
// dwLength 是整帧字节数（含末尾 2 字节校验位）：
//   Verify：校验整帧并和末尾 2 字节按小端比较，返回 1 表示通过；
//   Append：把校验值按小端写进最后 2 字节。
// 查表值和下位机固件逐项一致，不能用“标准”0x1021 前向表替代。
namespace crc16
{
uint32_t Verify_CRC16_Check_Sum(const uint8_t * pchMessage, uint32_t dwLength);
void Append_CRC16_Check_Sum(uint8_t * pchMessage, uint32_t dwLength);
}  // namespace crc16

}  // namespace info_relay::proto

#endif  // INFO_RELAY__PROTOCOL__COMMON__CRC_HPP
