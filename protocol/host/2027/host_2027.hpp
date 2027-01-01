/*
 * info_relay - 串口与导航通信中转进程
 * Copyright (c) 2026 Navigator Vision Team
 *
 * 代码来源 / Source: Navigator Vision Team
 * 仓库 / Repository: https://github.com/skiwal/info_relay
 * 队徽 / Team logo: assets/logo.jpg
 * SPDX-License-Identifier: MIT
 */

#ifndef INFO_RELAY__PROTOCOL__HOST__2027__HOST_2027_HPP
#define INFO_RELAY__PROTOCOL__HOST__2027__HOST_2027_HPP

#include <cstddef>
#include <cstdint>

#include "protocol/common/frame.hpp"

/*
 * 2027 年的下位机私有协议（Host 协议 v2），和下位机固件
 * boards/communication/host/include/host/protocol.h 逐字段对应，改动必须两边同步。
 *
 * 线格式和裁判系统一样（见 protocol/common/frame.hpp），用 cmd_id 区分：
 *   0x0500 ~ 0x0505  下位机发给上位机的状态帧（本文件的收：Protocol）
 *   0x0400 / 0x0401  上位机发给下位机的指令（本文件的发：encode_aim / encode_nav）
 * 下位机转发的裁判帧（0x0001 ~ 0x0A06）不在这里，在 protocol/referee/ 下按年份分开。
 *
 * 约定（沿用固件）：
 *   1. 裁判系统已有的数据（功率/热量/血量/弹量/机器人 ID/弹速）不重复上传，
 *      只传 MCU 独有或 MCU 是权威来源的数据；
 *   2. 字段只加不改不删，未知 cmd_id 静默跳过，删除的命令号不复用；
 *   3. 帧长随字段变化就提升 HOST_PROTOCOL_VERSION，上位机同步跟上。
 */

namespace info_relay::host::v2027
{

using proto::Frame;

// 协议版本，字段布局变了就加一
constexpr uint8_t HOST_PROTOCOL_VERSION = 2;

// 下位机发给上位机的命令号；删掉的号不复用，避免新旧固件混跑时语义错位
enum Cmd : uint16_t
{
  HOST_VERSION = 0x0500,    // 协议版本与硬件构型，1Hz，兼作下位机心跳
  ROBOT_STATUS = 0x0501,    // 机器人状态汇总，1Hz + 变化即发
  CHASSIS_STATUS = 0x0502,  // 底盘速度反馈，100Hz
  GIMBAL_STATUS = 0x0503,   // 云台姿态和自瞄使能，500Hz，延迟敏感
  SHOOT_STATUS = 0x0504,    // 发射模块状态，50Hz
  HOST_LOG = 0x0505,        // 调试日志，事件驱动，可选
};

/* ===== 收：下位机发上来的状态帧 ===== */

/* ===== 0x0500 协议版本与硬件构型，10 字节，1Hz ===== */
// 收到首帧视为链路建立，超过 2s 没收到判下位机失联；uptime_ms 回落说明下位机重启。
typedef struct
{
  uint8_t host_version;    ///< 协议版本，见 HOST_PROTOCOL_VERSION
  uint16_t referee_season; ///< 2026/2027，下位机按哪套协议转发裁判帧（仅作参考，上位机按编译期配置解析）
  uint8_t robot_type;      ///< 1 英雄，3/4 步兵，7 哨兵，9 雷达
  uint8_t chassis_type;    ///< 0 无底盘，1 mecanum，2 omni，3 steering，4 swerve，5 legs
  uint8_t gimbal_type;     ///< 0 无云台，1 gimbal，2 gimbal_DoubleYaw，3 gimbal_Fold
  uint32_t uptime_ms;      ///< 下位机运行时间，ms
} __attribute__((packed)) host_version_t;
static_assert(sizeof(host_version_t) == 10, "0x0500 长度应为 10");

/* ===== 0x0501 机器人状态，6 字节，1Hz + 变化即发 ===== */
// enable 是下位机状态机的软件使能（控制意图）；裁判的电源口使能在 0x0201，血量也在裁判帧里。
typedef struct
{
  uint8_t enable;            ///< 软件使能位域：bit0 底盘，bit1 云台，bit2 发射，bit3 超电，bit4~7 保留
  uint8_t controller_online; ///< 遥控激活状态，0 关闭，1 已激活
  uint8_t robot_mode;        ///< 0 无，1 跟随，2 小陀螺，3 全自动哨兵，4 坦克模式，5 高级调试
  uint8_t fric_mode;         ///< 摩擦轮，0 停，1 preparing，2 就绪
  uint8_t shoot_mode;        ///< 发射，0 stop，1 single，2 burst
  uint8_t module_online;     ///< 在线位域：bit0 底盘，bit1 云台，bit2 发射，bit3 IMU，bit4 裁判，bit5 超电
} __attribute__((packed)) host_robot_status_t;
static_assert(sizeof(host_robot_status_t) == 6, "0x0501 长度应为 6");

/* ===== 0x0502 底盘状态，17 字节，100Hz ===== */
// 速度是体坐标系：x 前、y 左、turn 逆时针为正。
// feedback_angle 是底盘航向角反馈（世界系，IMU 零位），小陀螺模式下和 IMU 的 yaw 不同，导航必须用这个。
typedef struct
{
  uint8_t chassis_enabled; ///< 底盘使能，0/1
  float speed_x;           ///< 实测前进速度，m/s
  float speed_y;           ///< 实测左移速度，m/s
  float speed_turn;        ///< 实测转向角速度，rad/s，逆时针为正
  float feedback_angle;    ///< 底盘航向角反馈，rad，世界系，逆时针为正
} __attribute__((packed)) host_chassis_status_t;
static_assert(sizeof(host_chassis_status_t) == 17, "0x0502 长度应为 17");

/* ===== 0x0503 云台姿态与自瞄使能，22 字节，500Hz ===== */
// pitch/yaw/roll 是 IMU 世界系姿态（相机/枪管指向），自瞄闭环和延迟测量用。
// upper_yaw_angle 只在 gimbal_type=2 时有值，fold_yaw_angle 只在 gimbal_type=3 时有值，其余置 0。
// gimbal_enable 为 0 时电机不驱动但角度仍更新；autoaim_enabled 是下位机的最终裁决，上位机只服从。
typedef struct
{
  uint8_t gimbal_enable;   ///< 云台使能，0 关闭，1 使能
  uint8_t autoaim_enabled; ///< 1 自瞄激活，0 未激活
  float pitch_angle;       ///< 俯仰角，rad，IMU 世界系
  float yaw_angle;         ///< 偏航角，rad，IMU 世界系
  float roll_angle;        ///< 横滚角，rad，IMU 世界系
  float upper_yaw_angle;   ///< 小 yaw 关节角，rad，仅 gimbal_type=2 有效
  float fold_yaw_angle;    ///< 折叠关节角，rad，仅 gimbal_type=3 有效
} __attribute__((packed)) host_gimbal_status_t;
static_assert(sizeof(host_gimbal_status_t) == 22, "0x0503 长度应为 22");

/* ===== 0x0504 发射模块状态，5 字节，50Hz ===== */
// 热量、弹量、实测弹速在裁判帧里；fric_state 是实测状态，和 0x0501 的 fric_mode（控制意图）不同。
typedef struct
{
  uint8_t shoot_enable; ///< 发射模块使能，0/1
  uint8_t fric_state;   ///< 摩擦轮实际状态：0 停，1 加速中，2 已达速
  uint8_t load_state;   ///< 拨弹轮：0 停，1 正常，2 卡弹
  uint16_t shot_count;  ///< 累计发弹数，上电清零
} __attribute__((packed)) host_shoot_status_t;
static_assert(sizeof(host_shoot_status_t) == 5, "0x0504 长度应为 5");

/* ===== 0x0505 调试日志，62 字节，事件驱动，可选 ===== */
// 突发限速建议不超过 50 帧/秒；text 不是 NUL 结尾。
typedef struct
{
  uint8_t level;  ///< 0 debug，1 info，2 warn，3 error
  uint8_t length; ///< text 有效字节数，0~60
  char text[60];  ///< UTF-8 文本
} __attribute__((packed)) host_log_t;
static_assert(sizeof(host_log_t) == 62, "0x0505 长度应为 62");

// 收帧实现：每个命令按固件结构体长度严格校验，长度不符记入通信告警并丢弃，
// 未知命令静默忽略。OnCommand 在接收线程调用，其他线程读状态要自己加锁或拷贝。
class Protocol final : public proto::Protocol
{
public:
  bool OnCommand(const Frame & frame) override;

  // 没收到过的命令保持零值
  host_version_t version{};
  host_robot_status_t robot{};
  host_chassis_status_t chassis{};
  host_gimbal_status_t gimbal{};
  host_shoot_status_t shoot{};
  host_log_t log{};

  bool version_valid() const { return version_valid_; }  // 0x0500 是否已收到（之后 gimbal_type 才有意义）
  uint64_t gimbal_count() const { return gimbal_count_; }  // 0x0503 累计帧数，用于统计上报频率

private:
  // 长度匹配就整体拷贝到 target；不匹配记通讯告警并返回 false
  template <typename T>
  bool Assign(const Frame & frame, T & target, size_t expected);

  bool version_valid_ = false;
  uint64_t gimbal_count_ = 0;
};

/* ===== 发：上位机发给下位机的指令 ===== */

// 下行帧命令号：0x0400 自瞄 / 0x0401 导航
constexpr uint16_t kCmdAimDownlink = 0x0400;
constexpr uint16_t kCmdNavDownlink = 0x0401;

// 裁判系统格式的帧头（5 字节），cmd_id 紧跟在后面
struct Header
{
  uint8_t header = 0xA5;      // 帧起始字节
  uint16_t data_length = 15;  // 后面 data 段的字节数
  uint8_t seq = 0;            // 包序号，目前固定 0
  uint8_t crc8 = 0;           // 帧头校验，只算前 4 字节
  uint16_t cmd_id = 0;        // 命令号
} __attribute__((packed));

// 0x0400 自瞄指令整帧，data 段 9 字节
struct SendPacket
{
  Header header;
  float pitch = 0.0f;  // 世界系绝对 pitch，rad
  float yaw = 0.0f;    // 世界系绝对 yaw，rad
  uint8_t shoot = 0;   // 1 = 允许发弹
  uint16_t crc16 = 0;  // 整帧校验
} __attribute__((packed));

// 0x0401 导航指令整帧，data 段 16 字节
struct NavigationPacket
{
  Header header;
  float vx;            // 体坐标系前进速度，m/s
  float vy;            // 体坐标系左移速度，m/s；打包前调用方已经取反
  float wz;            // 转向角速度，rad/s，逆时针为正
  float target_angle;  // 目标航向角，rad，目前固定发 0
  uint16_t crc16;      // 整帧校验
} __attribute__((packed, aligned(1)));

constexpr size_t kAimDataSize = sizeof(SendPacket) - sizeof(Header) - 2;
constexpr size_t kNavDataSize = sizeof(NavigationPacket) - sizeof(Header) - 2;

// 下行帧长必须和固件结构体完全一致（固件按 sizeof 严格校验，不一致会整帧丢弃）
static_assert(kAimDataSize == 9, "0x0400 data 段必须是 9 字节（pitch/yaw/shoot），改动要同步下位机固件");
static_assert(kNavDataSize == 16, "0x0401 data 段必须是 16 字节（vx/vy/wz/target_angle），改动要同步下位机固件");

// 0x0400 / 0x0401 的 data 段内容，回显解码用
struct AimFields
{
  float pitch = 0.0f;  // 世界系绝对 pitch，rad
  float yaw = 0.0f;    // 世界系绝对 yaw，rad
  uint8_t shoot = 0;   // 1 = 允许发弹
};

struct NavFields
{
  float vx = 0.0f;            // 前进速度，m/s
  float vy = 0.0f;            // 左移速度，m/s，线格式原值（已取反）
  float wz = 0.0f;            // 转向角速度，rad/s
  float target_angle = 0.0f;  // 目标航向角，rad
};

// 打一整帧指令：成功返回写入字节数，失败返回 0
size_t encode_aim(
  uint8_t * out, size_t capacity, float pitch, float yaw, uint8_t shoot, uint8_t seq = 0);
size_t encode_nav(
  uint8_t * out, size_t capacity, float vx, float vy, float wz, float target_angle,
  uint8_t seq = 0);

// 解一整帧指令：校验帧头、长度和 CRC，全通过才返回 true
bool decode_aim(const uint8_t * data, size_t size, AimFields & out);
bool decode_nav(const uint8_t * data, size_t size, NavFields & out);

// 只解 data 段：分帧器已经校验过帧头和 CRC，这里只按长度抄字段
bool decode_aim_payload(const uint8_t * data, size_t size, AimFields & out);
bool decode_nav_payload(const uint8_t * data, size_t size, NavFields & out);

}  // namespace info_relay::host::v2027

#endif  // INFO_RELAY__PROTOCOL__HOST__2027__HOST_2027_HPP
