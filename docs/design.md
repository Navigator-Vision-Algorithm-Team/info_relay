# info_relay：通信中转进程

整机唯一的下位机通信持有者。本工程只维护一套 iceoryx2 中转系统，不接入 ROS 2；
外部进程通过 iceoryx2 共享内存交换数据，ROS 2 桥接由导航侧自行维护。

---

## 1. 分层结构

| 目录 | 职责 |
| --- | --- |
| `main.cpp` | 配置加载、日志初始化、退出信号，然后进入 `src/relay` |
| `src/` | relay 主流程：启动通信链路、装配 iceoryx2 节点、收发转发与节流 |
| `tools/` | 配置、日志、路径、退出信号、IPC 自检等通用工具；`packet_rx_main.cpp` / `packet_tx_main.cpp` 是接收工具 / 发送工具的入口 |
| `IO/inc/IO.hpp` | 通信接口模板：`init` / `open` / `read` / `write` / `close` |
| `IO/inc/board.hpp` | 通信板：持有 IO 实例与 `packet::Rx`（通用接收引擎，按当前兵种×年份清单的 Rx 行收包），完成状态搬运与热量门控 |
| `IO/serial/` | 串口实现（基于 `3rdparty/serial`） |
| `IO/can/` | SocketCAN 实现与 CAN 分片层（`IO/can/protocol/`） |
| `protocol/common/` | 与兵种无关的链路层：`crc.hpp`（CRC8/CRC16）、`frame.hpp`（0xA5 分帧器 `proto::Receiver`） |
| `protocol/packet/` | 数据包机制：`schema.hpp`（字段类型 `FieldType`、字段描述 `FieldDesc`、`PacketSchema`、`ValidateSchema`）、`rx.hpp/.cpp`（全工程唯一的接收引擎 `packet::Rx`）、`tx.hpp/.cpp`（全工程唯一的发送引擎：`EncodeFrame` / `ParseArgs` / `ArgUsage` / `FormatPayload`）、`tx_frame.hpp`（发包整帧头 + CRC16） |
| `protocol/packets/` | 数据包 schema（每包一个目录，只写「数据长什么样」）：`referee/v2026/…`（10 个）、`referee/v2027/…`（9 个）裁判包；`host/v2/…`（6 个通用）下位机 Host v2 上行状态包；`host/v2/hero/gimbal_status/`（1 个，英雄专用单 yaw 0x0503，14 字节）下位机 Host v2 英雄上行包；`host/v2/tx/…`（2 个，`aim` / `nav`）下位机下行指令包 |
| `protocol/registry/role_year.hpp` | 兵种×年份清单公共类型：`Role`（兵种）、`Year`（赛季年份）、`Direction`（Rx/Tx/Both）、`RoleYearPacket`、`FindPacket` / `HasPacket`、`ValidateProfile` |
| `protocol/roles/<兵种>_<年份>.hpp` | 兵种×年份清单：数据包枚举 + `RoleYearPacket` 记录表（当前 `hero`/`infantry`/`sentry` × `2026`/`2027` 共六个） |
| `cmake/` | `active_profile.hpp.in`（生成中转进程生效清单 `Active`）、`tool_profile.hpp.in`（生成接收/发送工具目标清单 `Profile`） |
| `msg/relay_msgs.hpp` | 对外 iceoryx2 线格式契约 |

主流程严格按 `init → open → read` 启动通信链路；外部写入的指令经 `write` 发回下位机。
所有主题对任意有需求的进程开放，不区分导航与自瞄。

### 1.1 数据包：最小收发单位

**数据包 = schema（数据长什么样）+ 清单登记（谁收谁发）**，收发逻辑全工程共用引擎，不再逐包写代码：

```text
protocol/packets/<来源>/<年份>/<包名>/schema.hpp
  Payload      线上字节布局（与下位机 / 裁判系统逐字节一致）
  kCmdId       线上命令号
  kName        包名
  kSchema      PacketSchema：数据段长度 + FieldDesc 字段表
               （字段名 / FieldType / 偏移 / Bits 的位偏移与位宽 / Text 长度 / F32 精度 / 是否必填）
```

- 收 / 发方向不在包目录里写死，而是登记在 `protocol/roles/<兵种>_<年份>.hpp` 清单里：
  `Rx` = 下位机→上位机（收），`Tx` = 上位机→下位机（发）。同一个 `schema.hpp` 既可以被某个清单登记为 Rx，
  也可以被另一个清单登记为 Tx；该收就登记 Rx，该发就登记 Tx。
- `packet::Rx`（`protocol/packet/rx.hpp/.cpp`）：全工程唯一的接收引擎。构造时接收「兵种×年份清单」，
  只用其中 `Direction::Rx` 的行建立槽位；每收到一帧按 `cmd_id` 查清单 → 校验长度与 `schema.payload_size`
  → 把原始载荷存入该包独立槽位（`valid`、`count++`）→ 格式化时按 `kSchema` 字段表逐字段解释（接收工具与
  relay 的 `on_frame` 都走这里）；未登记的 `cmd_id` 记 `UnknownCommand`，长度不符记 `LengthMismatch`。
  `get<Payload>(cmd_id)` 按 schema 长度取出类型化载荷；未收到过的包为零值槽位。
- 通用发送引擎（`protocol/packet/tx.hpp/.cpp`）：`EncodeFrame(schema, ...)` 按 schema 的 `cmd_id` 与
  `payload_size` 组整帧（帧头 + 载荷 + CRC16，见 `tx_frame.hpp`）；`ParseArgs` 按 `kSchema` 字段表解析
  `--字段名 值` 并做类型 / 范围 / 位域 / 文本截断校验；`ArgUsage` 生成用法；`FormatPayload` 生成预览文本。
- 兵种×年份清单（`protocol/roles/<兵种>_<年份>.hpp`）：
  - `enum class <兵种>_<年份>_packets : uint16_t`：该组合全部数据包，枚举值 = 线上命令号（如 `GAME_STATUS = 0x0001`、`AIM = 0x0400`）；
  - `k<兵种><年份>Packets[]`（`RoleYearPacket`）：每行 = 命令号 + 方向（`Rx`/`Tx`）+ 枚举名 + 该包 `schema` 指针；
    写下这一行时该包的「收发方向 + 内部字段布局」就被清单记住，后续创建接收 / 发送直接用这个枚举和记录表；
  - 清单结构体（如 `Infantry2027`）：`kRole` / `kYear` / `kName` / `kTitle` / `PacketEnum` / `kPackets` /
    `kPacketCount`，以及给业务层用的别名（`GameStatusRx`、`RobotStatusRx`、`PowerHeatRx`、`HostVersionRx`、
    `ChassisStatusRx`、`GimbalStatusRx`、`AimTx`，以及哨兵才有的 `NavTx`）。
  - `ValidateProfile<Profile>()` 为 `static_assert` 编译期校验：schema 合法、行命令号与 schema 一致、方向合法、同方向无重复。
- 当前六个组合：Rx 侧三个兵种完全相同，2026 各 16 个 Rx（比 2027 多 `ROBOT_POS` 0x0203），2027 各 15 个 Rx；
  Tx 侧哨兵（`sentry_2026` / `sentry_2027`）2 个（`AIM 0x0400`、`NAV 0x0401`），英雄与步兵（手控底盘、只做辅助瞄准）
  各 1 个（只有 `AIM 0x0400`，不登记 `NAV`）。schema 共 28 份（10 + 9 + 7 + 2）。
- 兵种协议差异：英雄（`hero_2026` / `hero_2027`）的 `GIMBAL_STATUS 0x0503` 单独登记英雄版 schema
  （`protocol/packets/host/v2/hero/gimbal_status/schema.hpp`，14 字节，只有 `yaw_angle` 一个 yaw 值）；
  其余兵种共用通用版（`host/v2/gimbal_status/schema.hpp`，22 字节，含 `upper_yaw_angle` / `fold_yaw_angle`）。
  `IO/board.cpp` 的 `handle_gimbal` 用 `if constexpr (requires { pkt.upper_yaw_angle; })` 兼容两种布局：英雄版 upper = lower = imu_yaw。
- 收发方向差异：`NAV 0x0401` 只登记在 `sentry_2026` / `sentry_2027`。英雄与步兵的清单不含 `NAV` 枚举、记录行和 `NavTx` 别名，
  `info_relay` 只创建 `cmd_aim` 订阅，`cmd_nav` 与 `CommBoard::send(NavCommand)` 的 NAV 编码分支不会被编译/实例化。
- 新增数据包：在 `protocol/packets/.../<包名>/schema.hpp` 写一份 schema，再到目标兵种×年份清单里加枚举值、
  加一行记录（方向 + schema 指针）；不需要写任何收 / 发代码，也不改 `protocol/packet/rx.cpp`、`tx.cpp`。
  若要暴露给业务层，在清单结构体里加别名并在 `IO/board.cpp` 处理即可。

### 1.2 兵种与年份配置（编译期）

| CMake 选项 | 取值 | 默认 | 作用 |
| --- | --- | --- | --- |
| `INFO_RELAY_ROBOT` | `hero` / `infantry` / `sentry` | `infantry` | 中转进程 `info_relay` 的目标兵种（选 `protocol/roles/<兵种>_<年份>.hpp`） |
| `INFO_RELAY_REFEREE_YEAR` | `2026` / `2027` | `2027` | 中转进程的赛季年份（决定实际编译进进程的收发清单） |
| `INFO_RELAY_TOOL_ROLE` | `hero` / `infantry` / `sentry` | 跟随 `INFO_RELAY_ROBOT` | 接收 / 发送工具的目标兵种 |
| `INFO_RELAY_TOOL_YEAR` | `2026` / `2027` | 跟随 `INFO_RELAY_REFEREE_YEAR` | 接收 / 发送工具的目标年份 |

CMake 在 configure 阶段解析兵种与年份，生成 `build/generated/active_profile.hpp`（`registry::Active = 目标清单`）与
`build/generated/tool_profile.hpp`（`registry::tool::Profile = 工具目标清单`）。工具可以选择与中转进程不同的兵种与年份。

**编译期裁剪（按包生效）**：

- 接收侧：`packet::Rx` 按清单只建 `Rx` 行的槽位、只解析 `Rx` 行；`packet::Rx` 是运行时按清单查表，
  但清单一经编译固定，未登记的 `cmd_id` 不进入任何解析路径，只记 `UnknownCommand`。
- 发送侧：`CommBoard::send(Command)` / `send(NavCommand)` 是模板成员（`template <class Profile = registry::Active>`），
  内部用 `if constexpr (registry::HasPacket<Profile>(0x0400/0x0401, Direction::Tx))` 决定是否实例化组帧与写链路的分支；
  未登记的 Profile（例如英雄/步兵的 NAV）不会实例化依赖 `Profile::NavTx` 的丢弃分支，退化为空操作。
  `IO/board.cpp` 末尾显式实例化 `send<registry::Active>`，供 `src/relay.cpp` 按默认实参调用。
  `src/relay.cpp` 用 `if constexpr (registry::HasPacket<registry::Active>(0x0400/0x0401, Direction::Tx))` 决定是否创建
  `cmd_aim` / `cmd_nav` 订阅与轮询路径。清单没登记该 Tx 行，对应订阅和发送代码根本不会编进 `info_relay`
  （可在二进制里检查字符串：英雄/步兵只有 `cmd_aim`，哨兵同时有 `cmd_aim` 与 `cmd_nav`）。
- 工具侧：`ir_packet_rx` 只枚举行清单的 `Rx` 行、`ir_packet_tx` 只枚举 `Tx` 行，`--list`、参数检查与可发帧集合都来自目标清单。

新增兵种×年份组合：在 `protocol/roles/` 新增一份清单（写明枚举 + 记录表 + 结构体）并在 `CMakeLists.txt` 的角色 / 年份校验处支持即可。

---

## 2. 职责边界

| info_relay 负责 | 外部进程负责 |
| --- | --- |
| 打开/关闭通信链路，断链重连 | 相机采集与 YOLO 推理 |
| 分帧、CRC、按兵种×年份清单的 schema 解析 / 编码数据包 | PnP 解算、跟踪滤波、瞄准决策 |
| 把解析结果发布到 iceoryx2 | 订阅上行数据、发布下行指令 |
| 接收外部指令并打包写回下位机 | 录像、图像调试流、开火判据 |

**不做**：任何视觉算法、坐标变换、滤波、图像处理；不引入 ROS 2 节点；
不提供虚拟下位机、模拟数据或录制回放。

---

## 3. 主题契约

主题为 `<relay_prefix>/<topic>`，默认前缀 `rm_vision`。载荷全部是定长 POD，
定义见 `msg/relay_msgs.hpp`，两侧共用同一份头文件，尺寸由 `static_assert` 固化。

| 主题 | 载荷 | 频率 | 方向 |
| --- | --- | --- | --- |
| `imu` | `Imu` | 500 Hz（有新帧才发） | relay → 外部 |
| `chassis` | `Chassis` | 100 Hz | relay → 外部 |
| `robot` | `Robot` | 1 Hz | relay → 外部 |
| `game` | `Game` | 1 Hz | relay → 外部 |
| `health` | `Health` | 10 Hz | relay → 任意 |
| `cmd_aim` | `AimCmd` | 外部帧率 | 外部 → relay |
| `cmd_nav` | `NavCmd` | 外部帧率 | 外部 → relay |

`cmd_aim` / `cmd_nav` 两个订阅主题是否创建，由生效清单 `protocol/roles/<兵种>_<年份>.hpp` 是否登记了
对应 Tx 行（`0x0400 AIM` / `0x0401 NAV`）在编译期决定（`registry::HasPacket<Active>` + `if constexpr`）：
哨兵（`sentry_2026` / `sentry_2027`）登记了 `AIM` 与 `NAV`，两个订阅都创建；
英雄与步兵（手控底盘、只做辅助瞄准）只登记 `AIM`，只创建 `cmd_aim`，不创建 `cmd_nav`，也不再向下位机写 `0x0401`。
其余五个发布主题与兵种无关，始终存在。

时间基准：所有 `t_ns` 都是本机 `steady_clock` 纳秒计数。同一台机器上可以直接比较，
**禁止在订阅侧重新打时间戳**，否则插值与延迟统计都会失真。

当前 `kSchemaVersion = 3`：`source_kind` 改为通信链路类型（0 serial / 1 can），
移除了 fake/replay 语义。外部侧必须同步版本与含义，否则握手会失败。

---

## 4. 通信异常告警

通信异常采用“错误点静默统计，主循环周期输出”的机制：

- CRC8 / CRC16 失败、载荷超长、固定 POD 长度不匹配、未知命令；
- CAN DLC 错误、分片校验失败、重复分片、不完整分片；
- IPC `receive()` 失败、`loan_uninit()` 失败、`send()` 失败；
- 串口读取异常。

错误发生点只调用 `comm_warnings().report(...)` 累加计数并记录少量上下文，不抛异常、不直接打日志、不改变原有丢弃/重同步流程。`relay` 主循环每秒调用一次 `flush_if_due()`，输出统一格式的 `warning`：

```text
[CommWarn] <ERROR_TYPE> total=<累计次数> new=<本次新增> cmd=0x<命令码> expected=<期望值> actual=<实际值> context=<来源> last_ns=<最近发生时刻>
```

日志同时给出累计次数与自上次输出以来的新增次数，便于区分偶发与持续异常。退出前会强制再 flush 一次。当前该机制固定开启，不属于可配置开关；严重初始化失败仍保持原有 `error` 日志和退出行为。

---

## 5. 通信输入与输出

**输入**：`IO::read(buf, size, timeout_ms)` 返回的字节流。

| 链路 | 来源 |
| --- | --- |
| `serial` | 真实串口设备，线路格式由 `protocol/` 定义 |
| `can` | Linux SocketCAN，8 字节分片重组后交给同一协议解析逻辑 |

**下行帧 ID**（由各兵种×年份清单的 Tx 行登记，不通过运行配置修改）：

| 帧 | cmd_id | data 段 | schema | 说明 |
| --- | --- | --- | --- | --- |
| 自瞄控制 | `0x0400` | 9 字节 | `protocol/packets/host/v2/tx/aim/schema.hpp` | `pitch(f32) / yaw(f32) / shoot(u8)`；三个兵种都登记 |
| 导航速度 | `0x0401` | 16 字节 | `protocol/packets/host/v2/tx/nav/schema.hpp` | `vx(f32) / vy(f32) / wz(f32) / target_angle(f32)`；仅哨兵登记 |

编码由通用发送引擎的 `EncodeFrame(schema, ...)` 完成（帧头 + schema 长度载荷 + CRC16，见 `protocol/packet/tx_frame.hpp`）；
`IO/board.cpp` 的 `CommBoard::send` 是模板成员（默认实参 `registry::Active`），用
`if constexpr (registry::HasPacket<Profile>(0x0400/0x0401, Direction::Tx))` 在编译期判断该组合是否登记了对应 Tx 行：
登记了才实例化组帧与加锁写链路；没登记（英雄/步兵的 `NAV`）则该分支不实例化、不发送，调用退化为空操作。
若线缆回环或下位机回显这两帧，命令号不在清单的 Rx 行里，会按 `UnknownCommand` 告警忽略。

**接收**：`packet::Rx`（通用接收引擎）按清单只解析 Rx 行，把每个包的原始载荷写入独立槽位；`IO/board.cpp` 在各状态包回调时
通过 `rx_.get<Payload>(cmd_id)` 消费对应槽位并更新业务状态。

**输出**（解析成功才发布）：

| 输出 | 来源帧 | 失败语义 |
| --- | --- | --- |
| `Imu` | 0x0503 + 0x0500 缓存 | 校验失败丢帧，只在 `Health.crc_errors` 累加；英雄 0x0503 为单 yaw 14 字节版，upper = lower = yaw_angle（差值为 0） |
| `Chassis` | 0x0502 | 同上 |
| `Robot` | 0x0201 + 0x0202 | 未收到时保持上次值，`valid_mask` 对应位为 0 |
| `Game` | 0x0001 | 未收到时 `valid=0`、`in_battle=0` |
| `Health` | 统计量 | 链路异常时照常发布，`transport_ok=0` |

---

## 6. 订阅端接收约定

| 项 | 约定 |
| --- | --- |
| 缓冲 | 每拍把队列排空，只保留最新一条；IMU 绝不能排队，否则延迟线性累积 |
| 下行 | 外部进程发布 `AimCmd` / `NavCmd`，relay 每拍取最新值写入通信链路 |
| 失链 | 超过 `relay_timeout_ms` 无上行帧 → `transport_ok=0`；开火判据由外部侧决定 |
| 启动顺序 | 两侧可任意顺序启动；relay 未起时外部进程正常运行，只是无上行数据 |
| 版本 | `kSchemaVersion` 不符时应拒绝启动（字段顺序变化会让两端静默错位） |

---

## 7. 启动与验证

按兵种与年份构建（默认步兵 / 2027）：

```bash
cmake -S . -B build -DINFO_RELAY_ROBOT=infantry -DINFO_RELAY_REFEREE_YEAR=2027
cmake --build build --parallel
```

```bash
./build/info_relay configs/info_relay.yaml
./build/ipc_selftest     # 期望输出 PASS
```

外部侧日志出现下面两行即说明链路通：

```
[RelayClient] 已连接主题前缀 rm_vision
[RelayClient] 收到首个 IMU 样本，链路建立
```

### 接收工具与发送工具

两个工具与中转进程同源，但按 `INFO_RELAY_TOOL_ROLE` / `INFO_RELAY_TOOL_YEAR` 独立编译：
输入目标兵种 + 目标年份，configure + build 就得到「该组合专用」的接收可执行文件与发送可执行文件。
接收工具只把目标清单里登记为 `Rx` 的包编入解析表（`--list`、统计、可解析帧集合都只反映这些包），
发送工具只把登记为 `Tx` 的包编入参数表（`--list`、`--packet` 可选项、参数校验都只反映这些包）。

```bash
./build/ir_packet_rx --list
./build/ir_packet_rx --device /dev/ttyUSB0 --count 2   # 解出 2 帧后退出并打印统计
./build/ir_packet_tx --list
./build/ir_packet_tx --packet AIM --pitch 0.1 --yaw 0.2 --shoot 1
# 帧 0x0400 AIM seq=0 长度 18 字节，HEX: A5 09 00 00 4D 00 04 CD CC CC 3D CD CC 4C 3E 01 C2 50
./build/ir_packet_tx --device /dev/ttyUSB0 --packet AIM --pitch 0.1 --yaw 0.2 --shoot 1
# NAV 只在哨兵清单里；英雄/步兵目标会报「不在本目标的 Tx 清单里」
```

换目标兵种×年份（例如英雄 × 2026）：

```bash
cmake -S . -B build_hero2026 -DINFO_RELAY_TOOL_ROLE=hero -DINFO_RELAY_TOOL_YEAR=2026
cmake --build build_hero2026 --parallel
./build_hero2026/ir_packet_rx --list     # 16 个 Rx 包（含 0x0203 ROBOT_POS）
./build_hero2026/ir_packet_tx --list     # 1 个 Tx 包（0x0400 AIM）
```

验证方式：两种工具的 `--list` 会打印实际编入的兵种、年份、Rx/Tx 包清单；发送工具不给 `--device` 时只编码并打印
`载荷` 与 `HEX`；接收工具可通过 pty / 串口喂帧验证逐包解码与统计。六个兵种×年份组合均已 configure + build 验证。

---

## 8. 依赖

iceoryx2 以系统库形式安装；CMake 从 `find_package(iceoryx2-cxx REQUIRED)` 解析。
串口实现使用仓库内的 `3rdparty/serial`；CAN 实现使用 Linux SocketCAN。

```bash
git clone --depth 1 --branch v0.10.0 https://github.com/eclipse-iceoryx/iceoryx2.git
cmake -S iceoryx2 -B iceoryx2/build -DCMAKE_BUILD_TYPE=Release -DBUILD_EXAMPLES=OFF
cmake --build iceoryx2/build --parallel
sudo cmake --install iceoryx2/build --prefix /usr/local
```
