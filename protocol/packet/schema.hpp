/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

/*
 * 数据包协议 schema：写下一个数据包时，除了线上字节布局（Payload）之外，
 * 还在这里登记「数据段每个字段长什么样」（kSchema）。
 *
 * 这份 schema 是唯一来源：
 *   - 接收引擎（protocol/packet/rx.cpp）按它把字段格式化成可读文本；
 *   - 发送引擎（protocol/packet/tx.cpp）按它解析命令行参数、编码并校验；
 *   - 兵种×年份清单（protocol/roles/ 目录下的 <兵种>_<年份>.hpp）登记每个包方向时同时挂上它的 schema；
 *   - 两个工具（ir_packet_rx / ir_packet_tx）和 relay 进程共用同一套引擎，不再逐包写代码。
 */

#ifndef INFO_RELAY__PROTOCOL__PACKET__SCHEMA_HPP
#define INFO_RELAY__PROTOCOL__PACKET__SCHEMA_HPP

#include <cstddef>
#include <cstdint>
#include <string>

namespace info_relay::packet
{

/// 单个数据段的长度上限（= proto::MAX_PAYLOAD：整帧 320 - 帧头 7 - 帧尾 2）
inline constexpr size_t kMaxPayloadSize = 311;

/// 数据段里一个字段的线上类型
enum class FieldType : uint8_t
{
  U8,
  I8,
  U16,
  I16,
  U32,
  I32,
  U64,
  I64,
  F32,
  Bits,  ///< 位域：所在字节 offset，从 bit_offset 开始共 bit_width 位（小端位序与 Payload 位域一致）
  Text,  ///< 定长文本：从 offset 开始共 bit_width 个字节
};

inline constexpr size_t FieldSize(FieldType type)
{
  switch (type) {
    case FieldType::U8:
    case FieldType::I8:
      return 1;
    case FieldType::U16:
    case FieldType::I16:
      return 2;
    case FieldType::U32:
    case FieldType::I32:
    case FieldType::F32:
      return 4;
    case FieldType::U64:
    case FieldType::I64:
      return 8;
    case FieldType::Bits:
    case FieldType::Text:
      return 0;  // 宽度看 FieldDesc::bit_width
  }
  return 0;
}

/// 数据段里一个字段的描述
struct FieldDesc
{
  const char * name;        ///< 字段名（与 Payload 成员同名）
  FieldType type;           ///< 线上类型
  uint16_t offset;          ///< 在数据段内的字节偏移（offsetof(Payload, 成员)）
  uint8_t bit_offset = 0;   ///< 仅 Bits：字节内的起始位（0~7）
  uint8_t bit_width = 0;    ///< Bits：位宽；Text：字节数
  uint8_t precision = 0;    ///< 仅 F32：显示/打印的小数位；0 = 默认最小表示
  bool required = true;     ///< 发送工具命令行里是否必须给出该字段
};

/// 一个数据包的 schema：命令号 + 名字 + 数据段长度 + 字段表
struct PacketSchema
{
  uint16_t cmd_id;
  const char * name;
  uint16_t payload_size;
  const FieldDesc * fields;
  uint8_t field_count;
};

/// 编译期校验一份 schema：长度合法、字段不越界、字段之间不重叠（Bits 可在同一字节占不同位）
constexpr bool ValidateSchema(const PacketSchema & schema)
{
  if (schema.payload_size == 0 || schema.payload_size > kMaxPayloadSize) return false;
  if (schema.name == nullptr || schema.name[0] == '\0') return false;
  if (schema.fields == nullptr || schema.field_count == 0) return false;

  // 每个字节已被占用的位（0xFF = 整字节被非位域字段占用）
  uint8_t used[kMaxPayloadSize]{};
  for (uint8_t i = 0; i < schema.field_count; ++i) {
    const FieldDesc & field = schema.fields[i];
    if (field.name == nullptr || field.name[0] == '\0') return false;
    if (field.type == FieldType::Bits) {
      if (field.bit_width == 0 || field.bit_width > 8) return false;
      if (field.bit_offset >= 8 || field.bit_offset + field.bit_width > 8) return false;
      if (field.offset >= schema.payload_size) return false;
      const uint8_t mask =
        static_cast<uint8_t>(((1u << field.bit_width) - 1u) << field.bit_offset);
      if ((used[field.offset] & mask) != 0) return false;
      used[field.offset] |= mask;
      continue;
    }
    const size_t width = field.type == FieldType::Text ? field.bit_width : FieldSize(field.type);
    if (width == 0) return false;
    if (static_cast<size_t>(field.offset) + width > schema.payload_size) return false;
    for (size_t b = 0; b < width; ++b) {
      if (used[field.offset + b] != 0) return false;
      used[field.offset + b] = 0xFF;
    }
  }
  return true;
}

/// 把一份数据段按 schema 格式化成 "字段=值 字段=值" 文本（接收展示与发送预览共用）
std::string FormatPayload(const PacketSchema & schema, const uint8_t * payload);

}  // namespace info_relay::packet

#endif  // INFO_RELAY__PROTOCOL__PACKET__SCHEMA_HPP
