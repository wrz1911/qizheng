# ADR-0337：应用月相时刻视图与只读 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternLunarPhaseViewModel`，并在 `WesternViewModel` 末尾追加
  `std::optional<WesternLunarPhaseViewModel> lunar_phases`；新增
  `make_western_lunar_phase_view_model(provider, start_jd_tdb,
  end_jd_tdb)`；`app/src/western_view_model.cpp` 调用
  `lunar_phase_times` 并经 `ut1_jd_from_tdb`/`civil_from_ut1_jd` 生成
  UT1 文本；`app/src/main.cpp` 在本命视图初始构建与每次重建后以本命
  时刻前后各 15 天（30 天窗口）填充该字段，并新增只读 LAP 状态
  `state.lunar_phases` 与 `state.lunar_phases_list`；
  `app/tests/app_test.cpp` 增加桩 provider 测试；不改变页面、盘种、
  菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0173](0173-western-lunar-phase-times.md) 的月相时刻领域
  API（新月/上弦/满月/下弦，0.25 天采样与二分，只读取日月视地心黄经，
  位于 `qizheng_core`），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 22 域“月相时刻尚未
  接入盘面或 LAP”的现状

## 背景

月相时刻领域 API 已由 ADR-0173 提供：`lunar_phase_times(provider,
start_jd_tdb, end_jd_tdb)` 在区间内捕捉日月黄经差 0°/90°/180°/270° 的
前向穿越，返回按时间、再按相位枚举序排列的新月、上弦、满月、下弦事件；
窗口须为正且不超过 400 天，只读 provider 的日月视地心黄经，不需要地点、
宫头、黄纬或地球定向。应用侧已有太阳出没与 24 行星时视图（ADR-0336），
但月相时刻仍无应用视图，LAP 无法读取；第 22 域记为“尚未接入盘面或
LAP”。本轮沿用既有语义接入做法，只做月相时刻视图与只读 LAP 状态，
不改变界面视觉；月相照度、食相、月升落与星体升落仍由领域 API 单独提供。

## 决定

1. 在应用视图模型新增 `WesternLunarPhaseViewModel`，并在
   `WesternViewModel` 末尾追加可选 `lunar_phases` 字段；其他盘种或失败
   时为空。
2. 新增 `make_western_lunar_phase_view_model(provider, start_jd_tdb,
   end_jd_tdb)`：调用 `lunar_phase_times(provider, start_jd_tdb,
   end_jd_tdb)`；每个事件的 TDB 时刻经 `ut1_jd_from_tdb`（离线 ΔT 年表，
   不是 IERS EOP/DUT1）与 `civil_from_ut1_jd`、`format_civil_time` 转为
   UT1 民用时文本。
3. `summary` 为 `窗口 {UT1 起}–{UT1 止} UT1 · N 条月相时刻` 的形式，
   如 `窗口 2025-11-05 23:58:51–2025-12-05 23:58:51 UT1 · 4 条月相时刻`。
4. `phases` 按领域顺序保存每条文本
   `下弦 2025-11-12 05:28:09 UT1`、`新月 2025-11-20 06:47:16 UT1`、
   `上弦 2025-11-28 06:58:48 UT1`、`满月 2025-12-04 23:14:05 UT1`
   等（月相名与 UT1 时刻）；`phases_text` 以 ` · ` 连接。
5. 窗口非法、provider 失败或时间换算失败时返回带 `lunar phase view`
   上下文的错误；不修改任何领域对象、不改既有视图字段。
6. 主程序在本命视图初始构建与每次输入重建后，以本命时刻前后各 15 天
   （30 天窗口，`chart.request.jd_tdb ± 15`）调用上述函数并写入
   `WesternViewModel::lunar_phases`；不新增页面、时间范围选择或选项 UI。
7. LAP 新增两个只读语义状态：`state.lunar_phases`（`summary`）与
   `state.lunar_phases_list`（`phases_text`）；视图不可用时为空；只读，
   不改变页面、盘种、布局或绘制。

## 验证

- `app/tests/app_test.cpp` 以桩 provider、本命时刻前后各 15 天独立调用
  `lunar_phase_times`，核对 `phases` 逐条文本、`phases_text` 与
  `summary`（含 UT1 窗口与条数）；核对 `start == end` 时返回错误。
- 真实 LAP 读取 `state.lunar_phases` 得
  `窗口 2025-11-05 23:58:51–2025-12-05 23:58:51 UT1 · 4 条月相时刻`；
  `state.lunar_phases_list` 得 4 条：
  `下弦 2025-11-12 05:28:09 UT1 · 新月 2025-11-20 06:47:16 UT1 · 上弦 2025-11-28 06:58:48 UT1 · 满月 2025-12-04 23:14:05 UT1`。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命 30 天窗口内的新月/上弦/满月/下弦时刻；每次
  本命视图重建多调用一次 30 天窗口月相搜索（0.25 天采样与二分），只在
  视图重建时发生，不进入每帧绘制。
- 页面、盘种、视觉与截图不变；月相照度、食相、月升落、其他星体升落、
  固定恒星升落/偕日与页面仍未接入；应用默认窗口为本命 ±15 天，其他
  窗口可由领域 API 或后续 UI 显式调用。

## 来源与边界

- 月相相位定义、采样/二分、排序、窗口与错误校验沿用
  [ADR-0173](0173-western-lunar-phase-times.md)；
- 时间换算沿用 qizheng 的离线 ΔT 年表与 `ut1_jd_from_tdb` /
  `civil_from_ut1_jd`，不声称是 IERS EOP/DUT1 实测；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
