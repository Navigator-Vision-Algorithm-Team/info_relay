/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__PACKET__TX_HPP
#define INFO_RELAY__PROTOCOL__PACKET__TX_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "protocol/packet/schema.hpp"

namespace info_relay::packet
{

/*
 * 全工程唯一的发送引擎（编码 / 命令行参数解析 / 用法说明）。
 *
 * 它本身不认识任何具体数据包：调用方从「兵种×年份清单」里取出方向为 Tx 的行的 schema，
 * 再交给这里：
 *   - EncodeFrame：按 schema 的 cmd_id 与 payload_size 组帧（帧头 + 数据段 + CRC16）；
 *   - ParseArgs：按 schema 的字段表解析 `--字段名 值`，写入对应字节 / 位；
 *   - ArgUsage：按 schema 的字段表生成用法说明。
 * 新增一个兵种/年份或一个包只需要写 schema + 清单登记，不需要改这个文件。
 */

/// 该数据段长度对应的整帧字节数（帧头 7 + 数据段 + 帧尾 2）
size_t FrameBytes(const PacketSchema & schema);

/// 编码一帧到 out（容量 capacity 至少 FrameBytes(schema)），返回写入字节数；参数不合法返回 0
size_t EncodeFrame(
  const PacketSchema & schema, uint8_t * out, size_t capacity, uint8_t seq, const void * payload);

/// 该包命令行的用法片段（如 "--pitch <float> --yaw <float> --shoot <uint8>"）
std::string ArgUsage(const PacketSchema & schema);

/*
 * 按 schema 解析命令行参数（argv[0..argc) 形如 `--字段名 值`）：
 *   - 字段名支持 Payload 里的下划线写法，也支持连字符写法（target_angle / target-angle）；
 *   - 整数严格解析并做类型范围检查；Bits 取值范围 0..(2^bit_width-1)；
 *   - F32 用 strtof 解析（拒绝尾随字符与溢出）；
 *   - Text 按字节拷贝并截断到字段宽度；
 *   - 未给出的 required 字段保持 0（并对最终缺失项报错）；
 *   - 成功返回 true 并把 payload 写为 schema.payload_size 字节；失败返回 false 并填 error。
 */
bool ParseArgs(
  const PacketSchema & schema, int argc, char * const argv[], std::vector<uint8_t> & payload,
  std::string & error);

}  // namespace info_relay::packet

#endif  // INFO_RELAY__PROTOCOL__PACKET__TX_HPP
