/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__PACKET__RX_HPP
#define INFO_RELAY__PROTOCOL__PACKET__RX_HPP

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <type_traits>
#include <vector>

#include "protocol/common/frame.hpp"
#include "protocol/packet/schema.hpp"
#include "protocol/registry/role_year.hpp"

namespace info_relay::packet
{

/*
 * 全工程唯一的接收引擎。
 *
 * 它本身不认识任何具体数据包：构造时把「兵种×年份清单」里方向为 Rx 的行交给它，
 * 收到一帧（proto::Frame）后：
 *   1. 按 cmd_id 在清单的 Rx 行里查 schema；
 *   2. 清单里没有 → 记 UnknownCommand 告警并忽略；
 *   3. 帧长度与该包 schema.payload_size 不一致 → 记 LengthMismatch 告警并丢弃；
 *   4. 一致 → 把数据段原样存进该包自己的槽位（valid=true、count++），再回调 on_frame(cmd_id)。
 *
 * 每个数据包的状态独立存放；没有收到过的包读出零值。on_frame 在接收线程内执行。
 * 新增一个兵种/年份只需要写 schema + 清单，不需要改这个文件。
 */
class Rx final : public proto::Protocol
{
public:
  Rx(const registry::RoleYearPacket * rows, size_t count);

  bool OnCommand(const proto::Frame & frame) override;

  /// 该命令号是否登记在清单的 Rx 方向里
  bool known(uint16_t cmd_id) const;
  /// 是否收到过该包（至少一帧长度正确的）
  bool valid(uint16_t cmd_id) const;
  /// 累计解出多少帧（重同步后的重复帧也计入）
  uint64_t count(uint16_t cmd_id) const;
  /// 该包的 schema；未登记（或只登记为 Tx）时为 nullptr
  const PacketSchema * schema(uint16_t cmd_id) const;
  /// 该包在清单里的枚举名（如 "GAME_STATUS"）；未登记时为 nullptr
  const char * enum_name(uint16_t cmd_id) const;
  /// 最近一次收到的数据段原始字节；未收到过时为 nullptr
  const uint8_t * data(uint16_t cmd_id) const;
  /// 把最近一次收到的数据段按 schema 格式化；未收到过时返回 "（未收到）"
  std::string Format(uint16_t cmd_id) const;

  /// 取最近一次解出的载荷（按 Payload 类型）；没收到过或长度不符时返回零值
  template <class Payload>
  Payload get(uint16_t cmd_id) const
  {
    static_assert(std::is_trivially_copyable_v<Payload>, "Rx::get<Payload>：Payload 必须是可平凡拷贝的线上结构");
    Payload out{};
    const Slot * slot = find(cmd_id);
    if (slot != nullptr && slot->valid && slot->schema->payload_size == sizeof(Payload)) {
      std::memcpy(&out, slot->bytes, sizeof(Payload));
    }
    return out;
  }

  /// 每解出一帧长度正确的已登记接收包回调一次（接收线程内执行），参数为命令号
  std::function<void(uint16_t cmd_id)> on_frame;

  const registry::RoleYearPacket * rows() const { return rows_; }
  size_t row_count() const { return row_count_; }

private:
  struct Slot
  {
    const PacketSchema * schema = nullptr;
    const char * enum_name = nullptr;
    alignas(8) uint8_t bytes[kMaxPayloadSize]{};
    bool valid = false;
    uint64_t count = 0;
  };

  const Slot * find(uint16_t cmd_id) const;

  std::vector<Slot> slots_;               ///< 只含 Rx 行，顺序与清单一致
  const registry::RoleYearPacket * rows_; ///< 完整清单（Rx + Tx），供工具展示
  size_t row_count_;
};

}  // namespace info_relay::packet

#endif  // INFO_RELAY__PROTOCOL__PACKET__RX_HPP
