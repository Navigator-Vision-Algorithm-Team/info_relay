/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__PACKET__TX_FRAME_HPP
#define INFO_RELAY__PROTOCOL__PACKET__TX_FRAME_HPP

#include <cstddef>
#include <cstdint>

#include "protocol/common/crc.hpp"
#include "protocol/common/frame.hpp"

/*
 * 整帧打包的底层工具，由唯一的发送引擎（protocol/packet/tx.cpp 的 EncodeFrame）调用：
 *
 * 线上帧格式与收包一致（见 protocol/common/frame.hpp）：
 *
 *   SOF(1) len(2) seq(1) CRC8(1)  cmd_id(2)  data(len)  CRC16(2)
 *
 * EncodeFrame 按 schema 的命令号与数据段长度：先 WriteFrameHeader，
 * 再抄数据段，最后 Append_CRC16_Check_Sum。具体数据包不再各写一份打包代码。
 */

namespace info_relay::packet
{

inline constexpr size_t kFrameHeaderSize = proto::HEADER_SIZE + proto::CMD_ID_SIZE;  // 7：SOF..cmd_id
inline constexpr size_t kFrameOverhead = kFrameHeaderSize + proto::TAIL_SIZE;         // 9：不含 data 段

/// 写帧头（5 字节，含 CRC8）与 cmd_id（2 字节小端），共 7 字节；out 至少 7 字节
inline void WriteFrameHeader(uint8_t * out, uint16_t cmd_id, uint16_t data_length, uint8_t seq)
{
  out[0] = proto::SOF;
  out[1] = static_cast<uint8_t>(data_length & 0xFF);
  out[2] = static_cast<uint8_t>((data_length >> 8) & 0xFF);
  out[3] = seq;
  out[4] = 0;
  proto::crc8::Append_CRC8_Check_Sum(out, static_cast<uint32_t>(proto::HEADER_SIZE));
  out[5] = static_cast<uint8_t>(cmd_id & 0xFF);
  out[6] = static_cast<uint8_t>((cmd_id >> 8) & 0xFF);
}

/// 一帧的总字节数 = kFrameOverhead + data 段长度
inline constexpr size_t FrameBytes(size_t data_size)
{
  return kFrameOverhead + data_size;
}

}  // namespace info_relay::packet

#endif  // INFO_RELAY__PROTOCOL__PACKET__TX_FRAME_HPP
