/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__COMMON__FRAME_HPP
#define INFO_RELAY__PROTOCOL__COMMON__FRAME_HPP

#include <cstddef>
#include <cstdint>

#include "protocol/common/crc.hpp"

/*
 * 裁判系统帧格式（0xA5 帧头），串口上的每一帧都是这个样子：
 *
 *   frame_header                   cmd_id   data        frame_tail
 *   SOF(1) len(2) seq(1) CRC8(1)   (2)      (len 字节)  CRC16(2)
 *
 * len 是 data 段的字节数（不算 cmd_id 和两段校验）；CRC8 只算帧头前 4 字节，
 * CRC16 算从 SOF 到 data 结尾的全部字节。一帧归谁由 cmd_id 决定：
 *
 *   0x0001 ~ 0x0A06  裁判系统帧，下位机转发上来，schema 在 protocol/packets/referee/<年份>/<包名>/
 *   0x0400 / 0x0401  上位机发给下位机的指令，schema 在 protocol/packets/host/v2/tx/<包名>/
 *   0x0500 ~ 0x0505  下位机发给上位机的状态帧，schema 在 protocol/packets/host/v2/<包名>/
 *
 * 本文件只做分帧和校验，不关心 cmd_id 的含义；通过校验的帧交给唯一的通用接收引擎
 * packet::Rx（protocol/packet/rx.hpp），由它按当前兵种×年份清单里的 Rx 行用 schema 解码。
 */

namespace info_relay::proto
{

constexpr uint8_t SOF = 0xA5;                // 帧起始字节
constexpr size_t HEADER_SIZE = 5;            // SOF(1) + len(2) + seq(1) + CRC8(1)
constexpr size_t CMD_ID_SIZE = 2;            // cmd_id 占 2 字节
constexpr size_t TAIL_SIZE = 2;              // 帧尾 CRC16 占 2 字节
constexpr size_t MAX_PACKET = 320;           // 单帧最大字节数：要装得下 300 字节的 data 段
constexpr size_t MAX_PAYLOAD = MAX_PACKET - HEADER_SIZE - CMD_ID_SIZE - TAIL_SIZE;

using crc8::Append_CRC8_Check_Sum;
using crc8::Verify_CRC8_Check_Sum;
using crc16::Append_CRC16_Check_Sum;
using crc16::Verify_CRC16_Check_Sum;

// 一帧通过 CRC16 校验的数据；data 指向分帧器内部缓存，只在 OnCommand 调用期间有效
struct Frame
{
  uint16_t cmd_id = 0;             // 命令号
  const uint8_t * data = nullptr;  // data 段首地址
  uint16_t length = 0;             // data 段的字节数
};

// 一类协议的接收接口：一帧来了，按 cmd_id 把 data 段抄进自己的状态
class Protocol
{
public:
  virtual ~Protocol() = default;

  // 处理一帧已通过校验的数据；命令号被识别并处理返回 true
  virtual bool OnCommand(const Frame & frame) = 0;
};

// 分帧统计，用于运行期自检和日志
struct Stats
{
  uint64_t frames = 0;          // 校验通过并已交给协议的帧数
  uint64_t payload_errors = 0;  // len 超过 MAX_PAYLOAD 的帧头个数
  uint64_t crc8_errors = 0;     // 帧头 CRC8 校验失败次数
  uint64_t crc16_errors = 0;    // 整帧 CRC16 校验失败次数
  uint64_t garbage_bytes = 0;   // 失步重同步时丢掉的字节数
};

// 字节流分帧器：负责半包、粘包、校验失败和失步后重新找帧头。
// 只能在一个线程里调用 Feed()（本项目是 CommBoard 的接收线程）。
class Receiver
{
public:
  explicit Receiver(Protocol & protocol) : protocol_(protocol) {}

  // 输入一段任意长度的字节流：切帧、校验，再把通过校验的数据交给协议
  void Feed(const uint8_t * data, size_t size);

  // 丢掉暂存的半包（链路重连时调用），统计量不清零
  void Reset();

  // 分帧统计，只增不减
  const Stats & stats() const { return stats_; }

private:
  size_t available() const { return static_cast<size_t>(end_ - begin_); }
  uint8_t at(size_t offset) const { return buffer_[(begin_ + offset) % MAX_PACKET]; }
  // 取从 offset 开始的 length 个连续字节；跨过缓冲区末尾时先拷进 scratch
  const uint8_t * view(size_t offset, size_t length, uint8_t * scratch) const;
  void append(uint8_t byte);
  void discard(size_t size);
  // 丢掉当前帧头的第一个字节，一直丢到下一个 SOF 或丢空为止
  void resync();

  Protocol & protocol_;
  uint8_t buffer_[MAX_PACKET]{};  // 循环缓冲区，尚未处理的字节是 [begin_, end_) 对 MAX_PACKET 取模
  uint64_t begin_ = 0;            // 队首下标，只增不减
  uint64_t end_ = 0;              // 队尾下标，只增不减；available() = end_ - begin_
  Stats stats_{};
};

}  // namespace info_relay::proto

#endif  // INFO_RELAY__PROTOCOL__COMMON__FRAME_HPP
