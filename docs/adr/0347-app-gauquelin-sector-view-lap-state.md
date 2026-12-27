# ADR-0347：应用高奎林 36 扇区视图及只读 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternGauquelinViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternGauquelinViewModel> gauquelin`；新增
  `make_western_gauquelin_view_model(chart)`；
  `app/src/western_view_model.cpp` 调用
  `gauquelin_sector_statistics(chart)` 生成摘要、十曜扇区文本与 36 扇区
  计数文本；`app/src/main.cpp` 在本命视图初始构建与每次重建后填充该
  字段，并新增只读 LAP 状态 `state.gauquelin`、
  `state.gauquelin_bodies` 与 `state.gauquelin_sectors`；
  `app/tests/app_test.cpp` 增加桩 provider 测试；不改变页面、盘种、
  菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0287](0287-western-gauquelin-sectors.md) 的高奎林 36 扇区
  领域 API（`gauquelin_sectors`/`gauquelin_sector_of`，位于
  `qizheng_core`）与
  [ADR-0298](0298-western-gauquelin-sector-classification-statistics.md)
  的正区/中性区分区与盘级统计 `gauquelin_sector_statistics(chart)`，
  以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 21 域“高奎林 36
  扇区尚未接入应用”的现状

## 背景

高奎林 36 扇区领域 API 已由 ADR-0287 提供：由地方视恒星时、真黄赤交角
与地理纬度求 36 个扇区边界黄经（扇区 1 起于上升、10 起于中天、19 起于
下降、28 起于天底，每象限按 Placidus 比例半日弧九等分），并提供扇区
归属查询。ADR-0298 追加正区/中性区分区（正区为各角点起的三个扇区，
其余 24 个为中性区）与盘级统计 `gauquelin_sector_statistics(chart)`，
返回十曜扇区归属、每扇区星体数与正区/中性区计数。应用侧输入面板仍只
提供 Placidus/整宫制宫制选择器，高奎林扇区尚无应用视图或 LAP；第 21
域记为尚未接入。本轮沿用既有语义接入做法，只做高奎林 36 扇区视图及
只读 LAP 状态，不改变界面视觉；不新增宫制选择器或统计检验。

## 决定

1. 在应用视图模型新增 `WesternGauquelinViewModel`（`summary`、
   `bodies`、`bodies_text`、`sectors`、`sectors_text`），并在
   `WesternViewModel` 中追加可选 `gauquelin` 字段；其他盘种或失败时为
   空。
2. 新增 `make_western_gauquelin_view_model(chart)`：调用
   `gauquelin_sector_statistics(chart)`；`summary` 为
   `高奎林 36 扇区 · 正区 N · 中性区 M`（N/M 为星体数）；`bodies` 按
   `kBodyOrder` 保存每条 `太阳 扇区 28 正区 黄经 238.922°`（星体中文名、
   扇区 1..36、分区名与归一黄经三位小数）；`sectors` 保存 36 条
   扇区星体数文本，如 `扇区 16 2 颗`；`bodies_text` 与 `sectors_text`
   分别以 ` · ` 连接。计算失败时返回带 `gauquelin view` 上下文的错误。
3. 主程序在本命视图初始构建与每次输入重建后以本命盘调用上述函数并
   写入 `WesternViewModel::gauquelin`；不新增页面、扇区选择或选项 UI。
4. LAP 新增三个只读语义状态：`state.gauquelin`（`summary`）、
   `state.gauquelin_bodies`（`bodies_text`）与 `state.gauquelin_sectors`
   （`sectors_text`）；视图不可用时为空；只读，不改变页面、盘种、布局
   或绘制。

## 验证

- `app/tests/app_test.cpp` 以桩 provider 的本命盘独立调用
  `gauquelin_sector_statistics`，核对 `summary`、10 条星体文本、36 条
  扇区计数文本与两个连接字段；核对地点纬度 90° 时视图返回错误。
- 真实 LAP 读取 `state.gauquelin` 得
  `高奎林 36 扇区 · 正区 5 · 中性区 5`；`state.gauquelin_bodies` 得
  10 条（首条 `太阳 扇区 28 正区 黄经 238.922°`）；`state.gauquelin_sectors`
  得 36 条（非零如 `扇区 16 2 颗`）；真实星历下启动到读取完成约 3.3
  秒。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命高奎林 36 扇区边界归属、十曜扇区/分区与盘级
  正区/中性区计数；每次本命视图重建计算一次（只用 `Chart` 的
  `orientation` 与地点），只在视图重建时发生，不进入每帧绘制；真实
  星历下启动到读取完成约 3.3 秒。
- 页面、盘种、视觉与截图不变；统计检验/显著性、扇区环层、宫制选择器
  扩展与页面未接入；本视图不含扇区边界文本或解释文本。

## 来源与边界

- 高奎林 36 扇区边界、归属、分区与盘级统计沿用
  [ADR-0287](0287-western-gauquelin-sectors.md) 与
  [ADR-0298](0298-western-gauquelin-sector-classification-statistics.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
