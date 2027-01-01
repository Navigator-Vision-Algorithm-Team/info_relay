# info_relay

<p align="center">
  <img src="assets/logo.jpg" alt="Navigator Vision Team 队徽" width="220">
</p>

**战队 / Team：** Navigator Vision Team  
**代码来源 / Source：** Navigator Vision Team，本仓库自研代码的文件头均标注来源与 MIT 标识。

串口 / CAN 通信中转进程。整机唯一持有下位机通信链路的程序：解析协议后通过 iceoryx2 发布，
并接收任意外部进程写入的指令，通过同一通信链路发回下位机。

本仓库与视觉、导航工程完全解耦：不引用其源码、头文件、构建产物或运行产物，
也不维护 ROS 2 节点；ROS 2 与 iceoryx2 的桥接由导航侧自行负责。

## 项目结构

```text
src/                     relay 中转主流程：启动链路、装配 iceoryx2 节点、转发与节流
  relay.cpp/.hpp
main.cpp                 进程入口：配置、日志、退出信号，然后进入 src/relay
tools/                   通用工具：配置加载、日志、路径、退出信号、IPC 自检；
                         packet_rx_main.cpp / packet_tx_main.cpp 为接收工具 / 发送工具入口
IO/
  inc/IO.hpp             通信方式接口模板：init / open / read / write / close
  inc/board.hpp          通信板：持有 IO 实例与通用接收引擎 packet::Rx，做状态搬运与热量门控
  io_factory.cpp         按配置创建串口或 CAN 实现
  serial/                串口实现（基于 3rdparty/serial）
  can/                   SocketCAN 实现与分片层（protocol/）
protocol/                通信协议分层（与 IO 传输解耦）
  common/                兵种无关：CRC、0xA5 分帧器（proto::Receiver）
  packet/                数据包机制：schema.hpp（字段描述与编译期校验）、
                         rx.hpp/.cpp（全工程唯一的接收引擎 packet::Rx）、
                         tx.hpp/.cpp（全工程唯一的发送引擎：编码 / 参数解析 / 用法）、
                         tx_frame.hpp（发包整帧打包）
  packets/               数据包 schema，每包一个目录，只写「数据长什么样」：
    referee/v2026/…      裁判系统 2026 各包（Payload 布局 + kSchema 字段表）
    referee/v2027/…      裁判系统 2027 各包
    host/v2/…            下位机 Host v2 各上行状态包
    host/v2/tx/…         下位机 Host v2 下行指令包（aim / nav）
  registry/role_year.hpp 兵种×年份清单的公共类型：Role / Year / Direction / RoleYearPacket / FindPacket / HasPacket
  roles/<兵种>_<年份>.hpp 兵种×年份清单：数据包枚举 + 数据包记录表（命令号 / 方向 / 枚举名 / schema）
cmake/
  active_profile.hpp.in  按 INFO_RELAY_ROBOT/REFEREE_YEAR 生成中转进程生效清单（Active）
  tool_profile.hpp.in    按 INFO_RELAY_TOOL_ROLE/YEAR 生成接收/发送工具目标清单（Profile）
msg/relay_msgs.hpp       对外 iceoryx2 线格式契约（与视觉/导航侧共用）
configs/                 运行配置
docs/                    设计说明
```

### 数据包：最小收发单位

每个数据包 = 一个 schema 目录（`protocol/packets/.../<包名>/schema.hpp`），只写这一个包「数据长什么样」：

- `Payload`：线上字节布局（与下位机 / 裁判系统逐字节一致）；
- `kCmdId` / `kName` / `kSchema`：命令号、名字、数据段长度与字段表
  （字段名、类型、偏移、位域起始与宽度、显示精度、是否必填）。

收 / 发逻辑不在包目录里写：方向由兵种×年份清单登记（`Rx` = 收，`Tx` = 发），
而接收与发送逻辑全工程各只有一份通用引擎：

- `protocol/packet/rx.hpp/.cpp` 的 `packet::Rx`：只解析清单里 `Direction::Rx` 的包，按 schema 校验长度、
  把原始载荷存入该包独立槽位，并按字段表格式化；`get<Payload>` 取回类型化载荷；
- `protocol/packet/tx.hpp/.cpp`：按清单里 `Direction::Tx` 的包的 schema 组帧（帧头 + 载荷 + CRC16）、
  解析 `--字段名 值` 命令行参数并校验类型范围、生成用法说明。

哪些包属于哪个「兵种×年份」，统一登记在 `protocol/roles/<兵种>_<年份>.hpp`：

- `enum class <兵种>_<年份>_packets : uint16_t`：该组合全部数据包（枚举值 = 线上命令号），写清单、选包都直接用它；
- `k<兵种><年份>Packets[]`（`RoleYearPacket`）：每行 = 命令号 + 方向（`Rx`/`Tx`）+ 枚举名 + 该包 schema 指针；
  写下这一行时，这个包「收还是发、内部长什么样」就被清单记住了；
- 清单结构体（`Hero2026` / `Infantry2027` 等）：`kRole` / `kYear` / `kName` / `kTitle` / `PacketEnum` /
  `kPackets` / `kPacketCount`，以及给业务代码用的类型别名（`GameStatusRx` 等）。

`ValidateProfile<Profile>()` 在编译期校验清单：schema 合法、命令号与 schema 一致、同方向无重复。
没登记进清单的命令号不会进入任何一条收发路径（接收引擎按 `LengthMismatch`/`UnknownCommand` 处理，发送工具直接拒绝）。

当前六个兵种×年份组合（`hero` / `infantry` / `sentry` × `2026` / `2027`）：2026 各登记 16 个 `Rx` 包，
2027 各登记 15 个 `Rx` 包。`Tx` 包按兵种区分：哨兵（`sentry_2026` / `sentry_2027`）各登记 2 个
（`0x0400 AIM` / `0x0401 NAV`）；英雄与步兵是手控底盘、只做辅助瞄准，各登记 1 个（只有 `0x0400 AIM`，不登记 `NAV`）。
schema 共 28 份：2026 裁判 10、2027 裁判 9、下位机 v2 上行 7、下位机 v2 下行 2。

兵种间的协议差异目前只有一处：英雄的 `0x0503 GIMBAL_STATUS` 用独立 schema
（`protocol/packets/host/v2/hero/gimbal_status/schema.hpp`，14 字节）——下位机不发送大 yaw，只有一个 `yaw_angle`；
其余兵种共用 22 字节通用版（`host/v2/gimbal_status/schema.hpp`，含 `upper_yaw_angle` / `fold_yaw_angle`）。
`hero_2026` 与 `hero_2027` 清单都登记英雄版；其余包三个兵种完全一致。

收发方向上的兵种差异：`NAV 0x0401` 只登记在 `sentry_2026` / `sentry_2027`，英雄和步兵的清单里既没有这个枚举、
也没有对应记录行和 `NavTx` 别名——手控底盘不需要 relay 下发速度，`info_relay` 不会创建 `cmd_nav` 订阅、也不会发送该帧。

### 兵种与年份配置（编译期）

| CMake 选项 | 取值 | 默认 | 作用 |
| --- | --- | --- | --- |
| `INFO_RELAY_ROBOT` | `hero` / `infantry` / `sentry` | `infantry` | 中转进程 `info_relay` 的目标兵种 |
| `INFO_RELAY_REFEREE_YEAR` | `2026` / `2027` | `2027` | 中转进程的赛季年份（决定收/发包清单） |
| `INFO_RELAY_TOOL_ROLE` | `hero` / `infantry` / `sentry` | 跟随 `INFO_RELAY_ROBOT` | 接收/发送工具的目标兵种 |
| `INFO_RELAY_TOOL_YEAR` | `2026` / `2027` | 跟随 `INFO_RELAY_REFEREE_YEAR` | 接收/发送工具的目标年份 |

`cmd_aim` / `cmd_nav` 两个订阅主题是否建立、`CommBoard::send` 的对应发送分支是否编译，由生效清单
`protocol/roles/<兵种>_<年份>.hpp` 里是否登记了对应 `Tx` 行（`0x0400 AIM` / `0x0401 NAV`）在编译期决定
（`registry::HasPacket<Active>` + `if constexpr`）。哨兵两个年份都登记了 `AIM` 与 `NAV`；英雄/步兵只登记 `AIM`，
因此它们的 `info_relay` 只创建 `cmd_aim` 订阅，`cmd_nav` 订阅与发送路径不会编进可执行文件。
`CommBoard::send` 本身是模板成员（默认实参 `registry::Active`），未登记方向的 `if constexpr` 分支不会实例化，
所以调用方仍可写 `board.send(NavCommand{...})` 而不会因缺少 `NavTx` 别名编译失败，只是退化为空操作。

## 职责边界

| 负责 | 不负责 |
| --- | --- |
| 打开/关闭通信链路、断链重连 | 相机采集与推理 |
| 分帧、CRC、协议解析 | PnP、跟踪、瞄准决策 |
| 解析结果发布到 iceoryx2 | 录像与图像调试流 |
| 接收外部指令并通过通信链路写回下位机 | 开火判据（由视觉侧决定） |
| — | ROS 2 节点与桥接（导航侧自行维护） |
| — | 虚拟下位机、模拟数据与录制回放 |

## 依赖

编译期（Ubuntu，`sudo apt install`）：

```bash
build-essential cmake libyaml-cpp-dev libspdlog-dev libfmt-dev libeigen3-dev
```

跨进程通信库 iceoryx2 需**系统级安装**（与外部进程共用同一份）：

```bash
git clone --depth 1 --branch v0.10.0 https://github.com/eclipse-iceoryx/iceoryx2.git
cmake -S iceoryx2 -B iceoryx2/build -DCMAKE_BUILD_TYPE=Release -DBUILD_EXAMPLES=OFF
cmake --build iceoryx2/build --parallel          # 需要 Rust 工具链（cargo）
sudo cmake --install iceoryx2/build --prefix /usr/local
```

CAN 链路使用 Linux SocketCAN，需在系统中提前配置好网络接口（如 `can0`）；
当前 CAN 协议为 8 字节分片方案，具体 CAN ID 由 `configs/info_relay.yaml` 配置。

## 构建

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

切换兵种或年份（改选项后重新 configure 即可，可任意组合）：

```bash
cmake -S . -B build -DINFO_RELAY_ROBOT=hero -DINFO_RELAY_REFEREE_YEAR=2027
cmake --build build --parallel
```

CMake configure 时会打印实际生效的编译期配置，例如 `[info_relay] 中转进程：infantry_2027（3 号兵种），清单由通用 rx/tx 引擎按 protocol/roles/infantry_2027.hpp 解释`。

产物：

| 路径 | 说明 |
| --- | --- |
| `build/info_relay` | 中转进程 |
| `build/ir_packet_rx` | 接收工具：按目标兵种×年份×包清单编译的接收可执行代码 |
| `build/ir_packet_tx` | 发送工具：按目标兵种×年份×包清单编译的发送可执行代码 |
| `build/ipc_selftest` | 依赖与共享内存自检 |

## 接收工具 / 发送工具

`ir_packet_rx`（接收工具）与 `ir_packet_tx`（发送工具）是「按兵种×年份编译出的可执行收发代码」：
给 `INFO_RELAY_TOOL_ROLE` / `INFO_RELAY_TOOL_YEAR` 指定目标，重新 configure + build，即可得到该组合专用的
接收 / 发送可执行文件。接收工具只把该清单里登记为 `Rx` 的包编进解析表，发送工具只把登记为 `Tx` 的包编进参数表
（默认与中转进程同一目标：`infantry × 2027`）。

```bash
./build/ir_packet_rx --list                  # 列出本可执行文件编入的 Rx 数据包
./build/ir_packet_rx --device /dev/ttyUSB0   # 监听串口，逐帧打印解出的包；Ctrl-C 或 --count N 退出并打印统计

./build/ir_packet_tx --list                  # 列出本可执行文件编入的 Tx 数据包及每个包的参数用法
./build/ir_packet_tx --packet AIM --pitch 0.1 --yaw 0.2 --shoot 1   # 不给 --device：只编码，打印载荷与 HEX
./build/ir_packet_tx --device /dev/ttyUSB0 --packet AIM --pitch 0.1 --yaw 0.2 --shoot 1
# NAV 只有哨兵清单登记；默认步兵/英雄目标会报「不在本目标的 Tx 清单里」
```

`ir_packet_tx --packet` 接受该兵种×年份清单里的包名（与清单 `PacketEnum` 的枚举名一致，大小写不敏感）或命令号
（如 `0x0400`），但只能选该清单登记为 `Tx` 的包；选了未登记的包会直接报错并列出可用包。

切换工具目标兵种×年份（示例：英雄 × 2026，清单里 16 个 Rx 自动成为接收工具的全部可解析包，只有 1 个 Tx（`AIM 0x0400`）成为发送工具的全部可发帧）：

```bash
cmake -S . -B build_tool_hero2026 -DINFO_RELAY_TOOL_ROLE=hero -DINFO_RELAY_TOOL_YEAR=2026
cmake --build build_tool_hero2026 --parallel
./build_tool_hero2026/ir_packet_rx --list     # 16 个 Rx 包（含 0x0203 ROBOT_POS）
./build_tool_hero2026/ir_packet_tx --list     # 1 个 Tx 包（0x0400 AIM；英雄不发 NAV）
```

## 运行

```bash
./build/info_relay configs/info_relay.yaml
# 或省略参数，等价于使用 <仓库根>/configs/info_relay.yaml
./build/info_relay
```

自检（不启动业务，只验证 iceoryx2 通路）：

```bash
./build/ipc_selftest        # 期望输出 PASS
```

## 路径约定

所有运行产物默认落在本仓库内，与启动时的当前目录无关：

| 用途 | 默认位置 | 可否修改 |
| --- | --- | --- |
| 运行日志 | `<repo>/logs/<启动时刻>.log` | 配置 `log_dir` |
| 默认配置 | `<repo>/configs/info_relay.yaml` | 命令行参数 |
| 构建产物 | `<repo>/build/` | 由构建命令决定 |

仓库根按以下顺序确定：环境变量 `INFO_RELAY_HOME` → 可执行文件所在目录（在 `build/` 下则取其父目录）
→ 当前工作目录（并打印一次 warn）。因此从任意目录启动都写回仓库内。

## 与其他进程的契约

主题为 `<relay_prefix>/<topic>`，默认前缀 `rm_vision`。载荷为定长 POD，
定义见 `msg/relay_msgs.hpp`。所有主题对任何有需求的进程开放，不区分导航与自瞄。

| 主题 | 载荷 | 频率 | 方向 |
| --- | --- | --- | --- |
| `imu` | `Imu` | 500 Hz | relay → 外部 |
| `chassis` | `Chassis` | 100 Hz | relay → 外部 |
| `robot` / `game` | `Robot` / `Game` | 1 Hz | relay → 外部 |
| `health` | `Health` | 10 Hz | relay → 任意 |
| `cmd_aim` | `AimCmd` | 外部帧率 | 外部 → relay |
| `cmd_nav` | `NavCmd` | 外部帧率 | 外部 → relay |

`Health.schema_version` 用于运行期握手。当前 `kSchemaVersion = 3`：`source_kind` 语义已改为
通信链路类型（0 serial / 1 can），移除了 fake/replay。外部侧必须同步 `kSchemaVersion` 与字段语义，
否则链路会被判为契约不匹配。

## 许可证

本仓库自研代码由 Navigator Vision Team 所有，采用 **MIT License** 发布，完整条款见 [`LICENSE`](LICENSE)。
每个自研代码文件头部均带有 `SPDX-License-Identifier: MIT` 标识。

`3rdparty/serial` 为第三方代码，保留其上游版权声明与许可证；这部分文件不适用本仓库的上述 MIT 授权声明。
