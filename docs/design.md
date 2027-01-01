# info_relay：通信中转进程

整机唯一的下位机通信持有者。本工程只维护一套 iceoryx2 中转系统，不接入 ROS 2；
外部进程通过 iceoryx2 共享内存交换数据，ROS 2 桥接由导航侧自行维护。

---

## 1. 分层结构

| 目录 | 职责 |
| --- | --- |
| `main.cpp` | 配置加载、日志初始化、退出信号，然后进入 `src/relay` |
| `src/` | relay 主流程：启动通信链路、装配 iceoryx2 节点、收发转发与节流 |
| `tools/` | 配置、日志、路径、退出信号、IPC 自检等通用工具 |
| `IO/inc/IO.hpp` | 通信接口模板：`init` / `open` / `read` / `write` / `close` |
| `IO/inc/board.hpp` | 通信板：持有 IO 实例与当前兵种的 `robot::Comm`，完成状态搬运与热量门控 |
| `IO/serial/` | 串口实现（基于 `3rdparty/serial`） |
| `IO/can/` | SocketCAN 实现与 CAN 分片层（`IO/can/protocol/`） |
| `protocol/common/` | 与兵种无关的链路层：`crc.hpp`（CRC8/CRC16）、`frame.hpp`（0xA5 分帧器 `proto::Receiver`） |
| `protocol/referee/` | 裁判系统协议，按年份版本化：`2026/`、`2027/`，`referee.hpp` 按 `INFO_RELAY_REFEREE_YEAR` 选 `referee::current` |
| `protocol/host/` | 下位机（电控）协议，按年份版本化：`2027/`、`2026/`，`host.hpp` 按 `INFO_RELAY_HOST_YEAR` 选 `host::current`；含上行状态与下行自瞄/导航帧编解码 |
| `protocol/robot/` | 兵种层：`robot.hpp` 按 `INFO_RELAY_ROBOT` 选兵种 profile；`hero/`、`infantry/`、`sentry/` 各自声明本兵种需要下发哪些帧；`comm.hpp/.cpp` 的 `robot::Comm` 是兵种协议对象（`proto::Protocol`），把分帧结果分给下位机协议与裁判协议 |
| `msg/relay_msgs.hpp` | 对外 iceoryx2 线格式契约 |

主流程严格按 `init → open → read` 启动通信链路；外部写入的指令经 `write` 发回下位机。
所有主题对任意有需求的进程开放，不区分导航与自瞄。

### 兵种与协议配置（编译期）

多个兵种共用同一套中继逻辑，但每个兵种的线协议不同，因此「和谁说话」由编译期选项决定：

| CMake 选项 | 取值 | 默认 | 作用 |
| --- | --- | --- | --- |
| `INFO_RELAY_ROBOT` | `hero` / `infantry` / `sentry` | `infantry` | 选择 `protocol/robot/<兵种>/profile.hpp` |
| `INFO_RELAY_REFEREE_YEAR` | `2026` / `2027` | `2027` | 选择 `protocol/referee/<年份>/` |
| `INFO_RELAY_HOST_YEAR` | `2026` / `2027` | `2027` | 选择 `protocol/host/<年份>/` |

新增兵种：在 `protocol/robot/` 下新建子目录与 `profile.hpp`，在 `robot.hpp` 增加分支即可，`src/` 与 `IO/` 不需要改动。


---

## 2. 职责边界

| info_relay 负责 | 外部进程负责 |
| --- | --- |
| 打开/关闭通信链路，断链重连 | 相机采集与 YOLO 推理 |
| 分帧、CRC、按 cmd_id 分派（0x05xx 下位机状态 / 裁判转发帧）、赛季与兵种协议解析 | PnP 解算、跟踪滤波、瞄准决策 |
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

`cmd_aim` / `cmd_nav` 两个订阅主题是否创建由兵种 profile 的 `IR_ROBOT_SENDS_AIM` / `IR_ROBOT_SENDS_NAV` 决定：
当前三个兵种都声明为 1（均创建）；若某兵种协议不包含对应下行帧，改为 0 后 relay 不再订阅该主题、也不再向下位机写该帧。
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

**下行帧 ID**（由兵种协议声明，`protocol/host/2027/host_2027.hpp` 定义，不通过运行配置修改）：

| 帧 | cmd_id | data 段 | 说明 |
| --- | --- | --- | --- |
| 自瞄控制 | `0x0400` | 9 字节 | `pitch(f32) / yaw(f32) / shoot(u8)`，兵种 profile 的 `IR_ROBOT_SENDS_AIM` 控制是否发送 |
| 导航速度 | `0x0401` | 16 字节 | `vx(f32) / vy(f32) / wz(f32) / target_angle(f32)`，兵种 profile 的 `IR_ROBOT_SENDS_NAV` 控制是否发送 |

打包/解包由 `protocol/host/2027/host_2027.cpp` 的 `encode_aim` / `encode_nav` / `decode_aim_payload` / `decode_nav_payload` 完成；
`robot::Comm` 的 `SendAim` / `SendNav` 按兵种开关决定是否编译进来，`IO/board.cpp` 的 `CommBoard::send` 只负责加锁写链路。
若线缆回环或下位机回显这两帧，`robot::Comm::OnCommand` 会按相同 ID 解包并记录到 `last_aim_downlink` / `last_nav_downlink`，不触发状态更新也不回调 `on_frame`。

**输出**（解析成功才发布）：

| 输出 | 来源帧 | 失败语义 |
| --- | --- | --- |
| `Imu` | 0x0503 + 0x0500 缓存 | 校验失败丢帧，只在 `Health.crc_errors` 累加 |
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

按兵种与年份构建（默认步兵 / 2027 裁判 / 2027 下位机）：

```bash
cmake -S . -B build -DINFO_RELAY_ROBOT=infantry -DINFO_RELAY_REFEREE_YEAR=2027 -DINFO_RELAY_HOST_YEAR=2027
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
