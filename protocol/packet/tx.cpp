/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#include "protocol/packet/tx.hpp"

#include <algorithm>
#include <cerrno>
#include <charconv>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string_view>
#include <system_error>

#include <fmt/format.h>

#include "protocol/common/crc.hpp"
#include "protocol/packet/tx_frame.hpp"

namespace info_relay::packet
{

namespace
{

bool ParseSigned(const char * text, int64_t & out)
{
  const std::string_view s(text != nullptr ? text : "");
  if (s.empty()) return false;
  int64_t value = 0;
  const auto result = std::from_chars(s.data(), s.data() + s.size(), value);
  if (result.ec != std::errc() || result.ptr != s.data() + s.size()) return false;
  out = value;
  return true;
}

bool ParseUnsigned(const char * text, uint64_t & out)
{
  const std::string_view s(text != nullptr ? text : "");
  if (s.empty()) return false;
  uint64_t value = 0;
  const auto result = std::from_chars(s.data(), s.data() + s.size(), value);
  if (result.ec != std::errc() || result.ptr != s.data() + s.size()) return false;
  out = value;
  return true;
}

std::string DashedName(const char * name)
{
  std::string out;
  if (name == nullptr) return out;
  for (const char * p = name; *p != '\0'; ++p) out.push_back(*p == '_' ? '-' : *p);
  return out;
}

/// key 是否匹配字段名（name 原样，或把 name 里的下划线换成连字符）
bool MatchesFieldName(std::string_view key, const char * name)
{
  if (name == nullptr) return false;
  const std::string_view canonical(name);
  if (key.size() != canonical.size()) return false;
  for (size_t i = 0; i < key.size(); ++i) {
    const char expected = canonical[i] == '_' ? '-' : canonical[i];
    if (key[i] != canonical[i] && key[i] != expected) return false;
  }
  return true;
}

bool AssignField(const FieldDesc & field, const char * text, std::vector<uint8_t> & payload)
{
  uint8_t * data = payload.data();
  const size_t size = payload.size();
  switch (field.type) {
    case FieldType::U8: {
      uint64_t value = 0;
      if (!ParseUnsigned(text, value) || value > std::numeric_limits<uint8_t>::max()) return false;
      const uint8_t v = static_cast<uint8_t>(value);
      if (field.offset + sizeof(v) > size) return false;
      std::memcpy(data + field.offset, &v, sizeof(v));
      return true;
    }
    case FieldType::I8: {
      int64_t value = 0;
      if (!ParseSigned(text, value) || value < std::numeric_limits<int8_t>::min() ||
          value > std::numeric_limits<int8_t>::max()) {
        return false;
      }
      const int8_t v = static_cast<int8_t>(value);
      if (field.offset + sizeof(v) > size) return false;
      std::memcpy(data + field.offset, &v, sizeof(v));
      return true;
    }
    case FieldType::U16: {
      uint64_t value = 0;
      if (!ParseUnsigned(text, value) || value > std::numeric_limits<uint16_t>::max()) return false;
      const uint16_t v = static_cast<uint16_t>(value);
      if (field.offset + sizeof(v) > size) return false;
      std::memcpy(data + field.offset, &v, sizeof(v));
      return true;
    }
    case FieldType::I16: {
      int64_t value = 0;
      if (!ParseSigned(text, value) || value < std::numeric_limits<int16_t>::min() ||
          value > std::numeric_limits<int16_t>::max()) {
        return false;
      }
      const int16_t v = static_cast<int16_t>(value);
      if (field.offset + sizeof(v) > size) return false;
      std::memcpy(data + field.offset, &v, sizeof(v));
      return true;
    }
    case FieldType::U32: {
      uint64_t value = 0;
      if (!ParseUnsigned(text, value) || value > std::numeric_limits<uint32_t>::max()) return false;
      const uint32_t v = static_cast<uint32_t>(value);
      if (field.offset + sizeof(v) > size) return false;
      std::memcpy(data + field.offset, &v, sizeof(v));
      return true;
    }
    case FieldType::I32: {
      int64_t value = 0;
      if (!ParseSigned(text, value) || value < std::numeric_limits<int32_t>::min() ||
          value > std::numeric_limits<int32_t>::max()) {
        return false;
      }
      const int32_t v = static_cast<int32_t>(value);
      if (field.offset + sizeof(v) > size) return false;
      std::memcpy(data + field.offset, &v, sizeof(v));
      return true;
    }
    case FieldType::U64: {
      uint64_t value = 0;
      if (!ParseUnsigned(text, value)) return false;
      if (field.offset + sizeof(value) > size) return false;
      std::memcpy(data + field.offset, &value, sizeof(value));
      return true;
    }
    case FieldType::I64: {
      int64_t value = 0;
      if (!ParseSigned(text, value)) return false;
      if (field.offset + sizeof(value) > size) return false;
      std::memcpy(data + field.offset, &value, sizeof(value));
      return true;
    }
    case FieldType::F32: {
      if (text == nullptr) return false;
      errno = 0;
      char * end = nullptr;
      const float value = std::strtof(text, &end);
      if (end == text || *end != '\0' || errno != 0) return false;
      if (field.offset + sizeof(value) > size) return false;
      std::memcpy(data + field.offset, &value, sizeof(value));
      return true;
    }
    case FieldType::Bits: {
      uint64_t value = 0;
      if (!ParseUnsigned(text, value)) return false;
      if (field.bit_width == 0 || field.bit_width > 8) return false;
      const uint32_t limit = (1u << field.bit_width) - 1u;
      if (value > limit) return false;
      if (field.offset >= size) return false;
      const uint8_t mask = static_cast<uint8_t>(limit << field.bit_offset);
      data[field.offset] = static_cast<uint8_t>(
        (data[field.offset] & ~mask) | ((static_cast<uint8_t>(value) << field.bit_offset) & mask));
      return true;
    }
    case FieldType::Text: {
      if (text == nullptr) return false;
      if (field.offset + field.bit_width > size) return false;
      const size_t length = std::min(std::strlen(text), static_cast<size_t>(field.bit_width));
      std::memset(data + field.offset, 0, field.bit_width);
      std::memcpy(data + field.offset, text, length);
      return true;
    }
  }
  return false;
}

}  // namespace

size_t FrameBytes(const PacketSchema & schema)
{
  return packet::FrameBytes(static_cast<size_t>(schema.payload_size));
}

size_t EncodeFrame(
  const PacketSchema & schema, uint8_t * out, size_t capacity, uint8_t seq, const void * payload)
{
  if (out == nullptr || payload == nullptr) return 0;
  if (schema.payload_size == 0 || schema.payload_size > kMaxPayloadSize) return 0;
  const size_t total = FrameBytes(schema);
  if (capacity < total) return 0;
  packet::WriteFrameHeader(out, schema.cmd_id, schema.payload_size, seq);
  std::memcpy(out + packet::kFrameHeaderSize, payload, schema.payload_size);
  proto::crc16::Append_CRC16_Check_Sum(out, static_cast<uint32_t>(total));
  return total;
}

std::string ArgUsage(const PacketSchema & schema)
{
  std::string out;
  for (uint8_t i = 0; i < schema.field_count; ++i) {
    const FieldDesc & field = schema.fields[i];
    std::string placeholder;
    switch (field.type) {
      case FieldType::U8: placeholder = "uint8"; break;
      case FieldType::I8: placeholder = "int8"; break;
      case FieldType::U16: placeholder = "uint16"; break;
      case FieldType::I16: placeholder = "int16"; break;
      case FieldType::U32: placeholder = "uint32"; break;
      case FieldType::I32: placeholder = "int32"; break;
      case FieldType::U64: placeholder = "uint64"; break;
      case FieldType::I64: placeholder = "int64"; break;
      case FieldType::F32: placeholder = "float"; break;
      case FieldType::Bits:
        placeholder = fmt::format("0..{}", (1u << field.bit_width) - 1u);
        break;
      case FieldType::Text: placeholder = "text"; break;
    }
    if (i != 0) out.push_back(' ');
    const std::string flag = "--" + DashedName(field.name);
    if (field.required) {
      out += flag + " <" + placeholder + ">";
    } else {
      out += "[" + flag + " <" + placeholder + ">]";
    }
  }
  return out;
}

bool ParseArgs(
  const PacketSchema & schema, int argc, char * const argv[], std::vector<uint8_t> & payload,
  std::string & error)
{
  payload.assign(schema.payload_size, 0);
  std::vector<bool> seen(schema.field_count, false);

  for (int i = 0; i < argc; ++i) {
    const std::string_view arg(argv[i] != nullptr ? argv[i] : "");
    if (arg.size() < 3 || arg.substr(0, 2) != "--") {
      error = "未知参数：" + std::string(arg);
      return false;
    }
    const std::string_view key = arg.substr(2);
    int index = -1;
    for (uint8_t f = 0; f < schema.field_count; ++f) {
      if (MatchesFieldName(key, schema.fields[f].name)) {
        index = f;
        break;
      }
    }
    if (index < 0) {
      error = "未知参数：" + std::string(arg);
      return false;
    }
    if (i + 1 >= argc) {
      error = std::string(arg) + " 缺少参数值";
      return false;
    }
    const char * text = argv[++i];
    if (!AssignField(schema.fields[index], text, payload)) {
      error = "无法解析 " + std::string(arg) + " 的值：" + std::string(text != nullptr ? text : "");
      return false;
    }
    seen[index] = true;
  }

  std::string missing;
  for (uint8_t f = 0; f < schema.field_count; ++f) {
    if (!schema.fields[f].required || seen[f]) continue;
    if (!missing.empty()) missing += " / ";
    missing += "--" + DashedName(schema.fields[f].name);
  }
  if (!missing.empty()) {
    error = "缺少必填参数：" + missing + "（用法：" + ArgUsage(schema) + "）";
    return false;
  }
  return true;
}

}  // namespace info_relay::packet
