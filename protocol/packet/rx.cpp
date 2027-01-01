/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#include "protocol/packet/rx.hpp"

#include <cstring>
#include <iterator>
#include <string_view>

#include <fmt/format.h>

#include "tools/comm_warning.hpp"

namespace info_relay::packet
{

namespace
{
constexpr size_t kMaxPayloadSizeCheck = kMaxPayloadSize;
static_assert(kMaxPayloadSizeCheck == proto::MAX_PAYLOAD, "schema.hpp 的 kMaxPayloadSize 应与 proto::MAX_PAYLOAD 一致");

template <class T>
T LoadValue(const uint8_t * base, size_t offset)
{
  T value{};
  std::memcpy(&value, base + offset, sizeof(T));
  return value;
}
}  // namespace

Rx::Rx(const registry::RoleYearPacket * rows, size_t count)
  : rows_(rows), row_count_(count)
{
  if (rows == nullptr) return;
  slots_.reserve(count);
  for (size_t i = 0; i < count; ++i) {
    const auto & row = rows[i];
    if (row.direction != registry::Direction::Rx) continue;
    if (row.schema == nullptr) continue;
    Slot slot;
    slot.schema = row.schema;
    slot.enum_name = row.enum_name;
    slots_.push_back(slot);
  }
}

const Rx::Slot * Rx::find(uint16_t cmd_id) const
{
  for (const auto & slot : slots_) {
    if (slot.schema != nullptr && slot.schema->cmd_id == cmd_id) return &slot;
  }
  return nullptr;
}

bool Rx::OnCommand(const proto::Frame & frame)
{
  if (frame.data == nullptr) return false;

  Slot * slot = nullptr;
  for (auto & candidate : slots_) {
    if (candidate.schema != nullptr && candidate.schema->cmd_id == frame.cmd_id) {
      slot = &candidate;
      break;
    }
  }

  if (slot == nullptr) {
    const char * context = (frame.cmd_id & 0xFF00) == 0x0500 ? "host_command" : "referee_command";
    comm_warnings().report(
      CommWarningKind::UnknownCommand, frame.cmd_id, 0, frame.length, context);
    return false;
  }

  const uint16_t expected = slot->schema->payload_size;
  if (frame.length != expected) {
    const char * context = (frame.cmd_id & 0xFF00) == 0x0500 ? "host_payload" : "referee_payload";
    comm_warnings().report(
      CommWarningKind::LengthMismatch, frame.cmd_id, expected, frame.length, context);
    return false;
  }

  std::memset(slot->bytes, 0, sizeof(slot->bytes));
  std::memcpy(slot->bytes, frame.data, expected);
  slot->valid = true;
  slot->count++;
  if (on_frame) on_frame(frame.cmd_id);
  return true;
}

bool Rx::known(uint16_t cmd_id) const { return find(cmd_id) != nullptr; }

bool Rx::valid(uint16_t cmd_id) const
{
  const Slot * slot = find(cmd_id);
  return slot != nullptr && slot->valid;
}

uint64_t Rx::count(uint16_t cmd_id) const
{
  const Slot * slot = find(cmd_id);
  return slot != nullptr ? slot->count : 0;
}

const PacketSchema * Rx::schema(uint16_t cmd_id) const
{
  const Slot * slot = find(cmd_id);
  return slot != nullptr ? slot->schema : nullptr;
}

const char * Rx::enum_name(uint16_t cmd_id) const
{
  const Slot * slot = find(cmd_id);
  return slot != nullptr ? slot->enum_name : nullptr;
}

const uint8_t * Rx::data(uint16_t cmd_id) const
{
  const Slot * slot = find(cmd_id);
  return slot != nullptr && slot->valid ? slot->bytes : nullptr;
}

std::string Rx::Format(uint16_t cmd_id) const
{
  const Slot * slot = find(cmd_id);
  if (slot == nullptr || !slot->valid) return "（未收到）";
  return FormatPayload(*slot->schema, slot->bytes);
}

std::string FormatPayload(const PacketSchema & schema, const uint8_t * payload)
{
  static const uint8_t kZeros[kMaxPayloadSize]{};
  const uint8_t * data = payload != nullptr ? payload : kZeros;

  std::string out;
  for (uint8_t i = 0; i < schema.field_count; ++i) {
    const FieldDesc & field = schema.fields[i];
    if (i != 0) out.push_back(' ');
    switch (field.type) {
      case FieldType::U8:
        fmt::format_to(std::back_inserter(out), "{}={}", field.name, static_cast<uint64_t>(LoadValue<uint8_t>(data, field.offset)));
        break;
      case FieldType::I8:
        fmt::format_to(std::back_inserter(out), "{}={}", field.name, static_cast<int64_t>(LoadValue<int8_t>(data, field.offset)));
        break;
      case FieldType::U16:
        fmt::format_to(std::back_inserter(out), "{}={}", field.name, static_cast<uint64_t>(LoadValue<uint16_t>(data, field.offset)));
        break;
      case FieldType::I16:
        fmt::format_to(std::back_inserter(out), "{}={}", field.name, static_cast<int64_t>(LoadValue<int16_t>(data, field.offset)));
        break;
      case FieldType::U32:
        fmt::format_to(std::back_inserter(out), "{}={}", field.name, static_cast<uint64_t>(LoadValue<uint32_t>(data, field.offset)));
        break;
      case FieldType::I32:
        fmt::format_to(std::back_inserter(out), "{}={}", field.name, static_cast<int64_t>(LoadValue<int32_t>(data, field.offset)));
        break;
      case FieldType::U64:
        fmt::format_to(std::back_inserter(out), "{}={}", field.name, LoadValue<uint64_t>(data, field.offset));
        break;
      case FieldType::I64:
        fmt::format_to(std::back_inserter(out), "{}={}", field.name, LoadValue<int64_t>(data, field.offset));
        break;
      case FieldType::F32: {
        const float value = LoadValue<float>(data, field.offset);
        if (field.precision > 0) {
          fmt::format_to(std::back_inserter(out), "{}={:.{}f}", field.name, value, field.precision);
        } else {
          fmt::format_to(std::back_inserter(out), "{}={}", field.name, value);
        }
        break;
      }
      case FieldType::Bits: {
        const uint8_t byte = data[field.offset];
        const uint32_t mask = (1u << field.bit_width) - 1u;
        const uint64_t value = (byte >> field.bit_offset) & mask;
        fmt::format_to(std::back_inserter(out), "{}={}", field.name, value);
        break;
      }
      case FieldType::Text: {
        size_t length = 0;
        const uint8_t * text = data + field.offset;
        while (length < field.bit_width && text[length] != '\0') ++length;
        fmt::format_to(
          std::back_inserter(out), "{}=\"{}\"", field.name,
          std::string_view(reinterpret_cast<const char *>(text), length));
        break;
      }
    }
  }
  return out;
}

}  // namespace info_relay::packet
