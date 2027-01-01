/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#include "protocol/common/frame.hpp"

#include <algorithm>

#include "tools/comm_warning.hpp"

namespace info_relay::proto
{

void Receiver::Feed(const uint8_t * data, size_t size)
{
  if (data == nullptr || size == 0) return;

  uint8_t scratch[MAX_PACKET];
  for (size_t i = 0; i < size; ++i) {
    append(data[i]);

    while (available() > 0) {
      if (at(0) != SOF) {
        resync();
        continue;
      }

      if (available() < HEADER_SIZE) break;
      const size_t payload = static_cast<size_t>(at(1)) | (static_cast<size_t>(at(2)) << 8);
      const uint16_t raw_cmd =
        available() >= HEADER_SIZE + CMD_ID_SIZE ?
          static_cast<uint16_t>(
            static_cast<uint16_t>(at(HEADER_SIZE)) |
            (static_cast<uint16_t>(at(HEADER_SIZE + 1)) << 8)) :
          0;
      const uint8_t * bytes = view(0, HEADER_SIZE, scratch);
      if (!Verify_CRC8_Check_Sum(bytes, HEADER_SIZE) || payload > MAX_PAYLOAD) {
        if (payload > MAX_PAYLOAD) {
          stats_.payload_errors++;
          comm_warnings().report(
            CommWarningKind::PayloadTooLong, raw_cmd, MAX_PAYLOAD,
            static_cast<uint32_t>(payload), "serial_header");
        } else {
          stats_.crc8_errors++;
          comm_warnings().report(
            CommWarningKind::Crc8Failure, raw_cmd, HEADER_SIZE, 0, "serial_header");
        }
        resync();
        continue;
      }
      const size_t total = HEADER_SIZE + CMD_ID_SIZE + payload + TAIL_SIZE;
      if (available() < total) break;
      bytes = view(0, total, scratch);
      if (!Verify_CRC16_Check_Sum(bytes, static_cast<uint32_t>(total))) {
        stats_.crc16_errors++;
        comm_warnings().report(
          CommWarningKind::Crc16Failure, raw_cmd, static_cast<uint32_t>(total),
          static_cast<uint32_t>(available()), "serial_frame");
        resync();
        continue;
      }

      Frame frame{};
      frame.cmd_id = static_cast<uint16_t>(bytes[5]) | (static_cast<uint16_t>(bytes[6]) << 8);
      frame.data = bytes + HEADER_SIZE + CMD_ID_SIZE;
      frame.length = static_cast<uint16_t>(payload);
      stats_.frames++;
      protocol_.OnCommand(frame);
      discard(total);
    }
  }
}

void Receiver::append(uint8_t byte)
{
  if (available() == MAX_PACKET) {
    ++begin_;
    ++stats_.garbage_bytes;
  }
  buffer_[end_ % MAX_PACKET] = byte;
  ++end_;
}

const uint8_t * Receiver::view(size_t offset, size_t length, uint8_t * scratch) const
{
  const size_t start = (begin_ + offset) % MAX_PACKET;
  if (start + length <= MAX_PACKET) return buffer_ + start;
  for (size_t i = 0; i < length; ++i) {
    scratch[i] = buffer_[(begin_ + offset + i) % MAX_PACKET];
  }
  return scratch;
}

void Receiver::Reset()
{
  begin_ = 0;
  end_ = 0;
}

void Receiver::discard(size_t size)
{
  const size_t n = std::min(size, available());
  begin_ += n;
  if (begin_ == end_) {
    begin_ = 0;
    end_ = 0;
  }
}

void Receiver::resync()
{
  size_t next = 1;
  const size_t count = available();
  while (next < count && at(next) != SOF) ++next;
  stats_.garbage_bytes += next;
  discard(next);
}

}  // namespace info_relay::proto
