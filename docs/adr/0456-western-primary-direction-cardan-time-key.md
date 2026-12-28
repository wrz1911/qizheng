# ADR-0456：西洋主限 Cardan 时间键

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 的
  `PrimaryDirectionTimeKey` 新增 `Cardan`，`primary_direction_time_key_name`
  返回 `Cardan 键`，`primary_direction_arc_deg_per_year` 返回
  `59′12″` 弧（`0.986666…`，即 74/75）；`src/western.cpp` 实现；
  `primary_direction_options_for_time_key` 对 Cardan 设置该速率，
  `year_days`/`frame` 保持默认；`app/src/main.cpp` 的
  `--primary-direction-time-key` 接受 `cardan` 与 `Cardan 键`，
  `state.primary_direction_options` 识别并回显 `Cardan 键`；
  `tests/western_test.cpp`、`app/tests/app_test.cpp` 与真实 LAP 验证；
  不改变 Ptolemy/Naibod 速率、既有主限弧算法、结果、视图行、页面、
  盘种、布局、绘制或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`tests/western_test.cpp`、
  `docs/WESTERN.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0202](0202-western-primary-direction-arcs.md) 的
  `PrimaryDirectionOptions` 与默认 1°/年，以及
  [ADR-0455](0455-western-primary-direction-time-key.md) 的具名时间键、
  速率函数、选项工厂与应用选项回显

## 背景

ADR-0455 提供 `PrimaryDirectionTimeKey` 的 `Ptolemy`（1°/年）与 `Naibod`
（太阳平均日运动 `360/365.2422` ≈ 0.9856473°/年）两个具名键。主限传统与
软件中另有 Cardan 键：1 年 = 59′12″ 弧，即 `0.986666…`°/年（74/75°）。
本轮把它加入同一枚举、速率函数与应用启动参数/LAP 回显，保持 static
key 语义与既有选项机制。

## 决定

1. `PrimaryDirectionTimeKey` 追加 `Cardan`；
   `primary_direction_time_key_name` 返回 `Cardan 键`（未知仍为空）；
   `primary_direction_arc_deg_per_year` 返回
   `(59×60 + 12)/3600` = `0.986666…`（未知仍为 `0.0`）；
   `primary_direction_options_for_time_key(Cardan)` 仅设置该速率，
   `year_days` 仍默认 365.2422、`frame` 仍默认 `InMundo`。
2. 主程序 `--primary-direction-time-key` 接受 `cardan`（以及
   `Cardan 键`），与 `ptolemy`/`naibod` 同级；非法值仍退出 2；
   `state.primary_direction_options` 按速率识别并回显
   `Cardan 键 · 0.986667°/年 · 365.2422 天/年 · 实际位置`。
3. 不改变 `PrimaryDirectionOptions` 字段、既有主限弧算法与默认结果、
   既有 `Ptolemy`/`Naibod` 行为、页面或视觉。

## 理由

Cardan 键是传统主限常用的静态时间键之一，与 Ptolemy、Naibod 同为
「弧 → 年」的固定换算；把它纳入具名枚举可避免调用方手写
`0.986666…`，并让应用启动参数与 LAP 回显覆盖三种公开键。

## 验证

- 桩盘测试：`primary_direction_time_key_name(Cardan)` 为 `Cardan 键`；
  速率等于 `(59×60 + 12)/3600`（约 `0.9866667`）；工厂设置该速率且
  `year_days`/`frame` 默认；未知枚举仍为空/`0.0`；
- 应用测试：Cardan 选项的视图回显速率 `0.986667` 级、`year_days=365.2422`、
  `frame=InMundo`，15 行与四角方向文本与默认一致；
- 真实 LAP：`--primary-direction-time-key cardan` 启动 7.88 秒，读取
  `Cardan 键 · 0.986667°/年 · 365.2422 天/年 · 实际位置`，主限汇总
  494 字符；默认与 naibod 启动仍分别回显 `Ptolemy 键 · 1.000000°/年`
  与 `Naibod 键 · 0.985647°/年`；非法 `mars` 退出 2；
- 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.app` 约 8.4 秒）；
  文档相对链接 0 缺失；`git diff --check` 与 LAP 冒烟通过。

## 来源与边界

- Cardan 键 1 年 = 59′12″ 弧（0.986666…°/年）的公开说明参考 Moira
  wiki 的 primary directions time-key doctrine（`1 year = 59′12″ of arc`，
  `0.986666... degrees per year`）、Alabe 的 Rate for Primary Directions
  （Cardan `1 year per 59'12"`）与 Skyscript Astrology Forum 的讨论
  （`"Cardan" key of 59' 12" of arc = 1 year`）；本仓库只按公开定义自行
  计算 `(59×60 + 12)/3600`，不复制其代码、表格、字符串或示例。
- 本轮不实现其他动态/符号时间键（如 Placidus、Simmonite、Symbolic
  系列）、不改时间键与几何/方向空间的分离原则，也不动页面视觉。
