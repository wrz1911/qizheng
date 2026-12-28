# ADR-0455：西洋主限时间键具名枚举、选项工厂与应用选项回显

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `PrimaryDirectionTimeKey`（`Ptolemy`/`Naibod`）、
  `primary_direction_time_key_name`、`primary_direction_arc_deg_per_year`
  与 `primary_direction_options_for_time_key`；`src/western.cpp` 实现；
  `app/src/western_view_model.hpp/.cpp` 的
  `make_western_primary_directions_view_model` 增加
  `PrimaryDirectionOptions` 参数（默认不变），
  `WesternPrimaryDirectionsViewModel` 回显速率/回归年天数/坐标口径；
  `app/src/main.cpp` 新增启动参数 `--primary-direction-time-key NAME`
  （默认 ptolemy）与只读 LAP 状态 `state.primary_direction_options`；
  `tests/western_test.cpp` 与 `app/tests/app_test.cpp` 增加测试；不修改
  既有主限弧算法、结果、视图行、页面、盘种、布局、绘制或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`tests/western_test.cpp`、
  `docs/WESTERN.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0202](0202-western-primary-direction-arcs.md) 的
  `PrimaryDirectionOptions` 与默认 1°/年、Naibod 近似说明，
  [ADR-0255](0255-western-primary-direction-in-zodiaco.md) 的
  `PrimaryDirectionFrame` 枚举模式，[ADR-0319](0319-app-primary-direction-summary-lap-state.md)
  的主限方向汇总视图，以及 [ADR-0452](0452-app-anchored-sidereal-view-lap-state.md)
  的启动参数与只读 LAP 状态模式

## 背景

`PrimaryDirectionOptions::arc_deg_per_year` 默认 `1.0`（Ptolemy 键），
Naibod 键此前只能由调用方手写约 `0.9856`；无具名枚举、名称函数或
速率查询，也没有把它接入应用启动选项。主限汇总视图固定使用默认
`PrimaryDirectionOptions`，不传选项、不回显选项。本轮把时间键具名化
并提供选项工厂，同时让应用视图可按选项构建并回显实际采用的值。

## 决定

1. 新增 `PrimaryDirectionTimeKey`：`Ptolemy` 为 1° = 1 年；`Naibod` 为
   太阳平均日运动，按 365.2422 天的回归年取 `360/365.2422`（约
   `0.9856473`°，59′08.33″）。`primary_direction_time_key_name` 返回
   `Ptolemy 键`/`Naibod 键`，未知枚举为空；
   `primary_direction_arc_deg_per_year` 返回对应速率，未知枚举为 `0.0`；
   `primary_direction_options_for_time_key(key)` 返回只设置
   `arc_deg_per_year` 的 `PrimaryDirectionOptions`（`year_days` 与
   `frame` 保持默认），未知键得到 `0.0` 速率，由各主限 API 既有校验
   报错。不改变 `PrimaryDirectionOptions` 字段与既有函数签名。
2. `make_western_primary_directions_view_model` 增加
   `const PrimaryDirectionOptions& options = {}` 参数并把它传给十五个
   主限方向 API；`WesternPrimaryDirectionsViewModel` 追加
   `arc_deg_per_year`/`year_days`/`frame` 回显字段。默认参数下 `rows`
   与 `angle_directions` 与既有结果完全相同。
3. 主程序新增 `--primary-direction-time-key NAME`：`ptolemy`（默认）或
   `naibod`（也接受 `Ptolemy 键`/`Naibod 键`），非法值退出 2；主限汇总
   初始与每次重建时以
   `primary_direction_options_for_time_key(options.primary_direction_time_key)`
   构建。LAP 新增只读 `state.primary_direction_options`，文本按速率识别
   键名并回显 `Ptolemy 键 · 1.000000°/年 · 365.2422 天/年 · 实际位置`
   或 `Naibod 键 · 0.985647°/年 · 365.2422 天/年 · 实际位置`；其他速率
   显示 `自定义速率`。主限视图不可用时为空。既有
   `state.primary_directions`/`state.primary_angle_directions` 不变。
4. 不把时间键接入 `ChartOptions`、不写入 `Chart`、不改变主限弧算法、
   默认输出、页面、盘种、布局、绘制或截图。

## 理由

具名枚举与速率函数把公开的两种时间键集中在一处，避免调用方各自手写
近似常数；选项工厂让「选键 → 选项」一步完成且不破坏既有
`arc_deg_per_year` 的显式覆盖能力。应用仍以默认值启动，行为与既有
一致；启动参数与 LAP 回显使 Naibod 选择可观察、可验证。

## 验证

- 桩盘测试：`primary_direction_time_key_name` 两键与未知枚举为空；
  Ptolemy 速率 `1.0`、Naibod 速率 `360/365.2422`（约 `0.9856473`）、
  未知枚举 `0.0`；工厂的速率/年天数/口径与未知键零速率；
- 应用测试：默认视图回显 `1.0`/`365.2422`/`InMundo`；Naibod 视图回显
  对应速率、15 行与四角方向文本与默认一致（弧与时间键无关）；零速率
  选项返回错误；
- 真实 LAP：默认启动读取
  `Ptolemy 键 · 1.000000°/年 · 365.2422 天/年 · 实际位置`，带
  `--primary-direction-time-key naibod` 读取
  `Naibod 键 · 0.985647°/年 · 365.2422 天/年 · 实际位置`，两次主限
  汇总均为 494 字符且含 `角度 40 条` 与 `扩展中点`；非法 `mars` 退出 2；
- 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.app` 约 8.4 秒）；
  文档相对链接 0 缺失；`git diff --check` 与 LAP 冒烟通过。

## 来源与边界

- Naibod 键为太阳平均日运动的公开说明，参考 Kerykeion
  （`primary_directions_factory` 文档：Naibod 0.98564°/年，太阳平均日
  运动）、Caelus MCP directions（Naibod 0.9856473°/年）与 moira
  `primary_directions/keys.py`（Naibod 0.9856473）；本仓库只按公开
  定义以 `360/365.2422` 自行计算，不复制其代码、表格、示例或字符串。
- 本轮不实现其他时间键（如 Cardan 或基于本命太阳的实际太阳弧）、
  不接入 Regiomontanus 极球法等体系，也不改应用页面视觉。
