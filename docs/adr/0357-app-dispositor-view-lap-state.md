# ADR-0357：应用古典行星定位星链视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternDispositorViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternDispositorViewModel> dispositors`；新增
  `make_western_dispositor_view_model(chart)`；
  `app/src/western_view_model.cpp` 调用 `dispositor_chains(chart)` 并经
  `classical_ruler_name` 生成七古典行星定位星链与终点/闭环摘要；
  `app/src/main.cpp` 在本命视图初始构建与每次重建后填充该字段，并新增
  只读 LAP 状态 `state.dispositors` 与 `state.dispositors_list`；不改变
  页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0183](0183-western-dispositor-chains.md) 的定位星链领域
  API（`dispositor_chains(chart)`：七古典行星沿所在星座的传统庙主反复
  查询成链，`chains` 按 `ClassicalRuler` 枚举序逐星给出，链终止于自庙
  星或闭环；只读七古典黄经，不调用星历），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “尊贵评分与宫神星”/定位
  星链条目“尚未接入盘面或 LAP”的现状

## 背景

定位星链领域 API 已由 ADR-0183 提供：`dispositor_chains(chart)` 只用
传统庙主（白羊/天蝎→火星、金牛/天秤→金星、双子/处女→水星、巨蟹→月亮、
狮子→太阳、射手/双鱼→木星、摩羯/水瓶→土星）沿“所在星座庙主”成链，
终止于自庙星或闭环；返回每颗星的链、终止类型、环成员与自庙标志，以及
最终定位星与闭环集合；不读取外行星、宫头、相位或地球定向，不调用星历。
应用侧已有宫神星与必然尊贵评分等古典参数语义视图，但定位星链仍无应用
视图或 LAP；本轮沿用既有语义接入做法，只做定位星链视图及只读 LAP
状态，不改变界面视觉。

## 决定

1. 在应用视图模型新增 `WesternDispositorViewModel`（`summary`、
   `chains`、`chains_text`），并在 `WesternViewModel` 中追加可选
   `dispositors`；新增 `make_western_dispositor_view_model(chart)`。
2. 计算口径：
   - 调用 `dispositor_chains(chart)`；
   - `chains` 按 `ClassicalRuler` 枚举序（日、月、水、金、火、木、土）
     保存每条：自庙星为 `星体 自庙`，其余按 `chain` 次序以 ` → ` 连接
     （如 `太阳 → 火星 → 木星 → 月亮`），终止为 `TerminalCycle` 时追加
     ` 闭环`；
   - `summary` 为 `7 古典行星 · 终点 星体1、星体2 · 闭环 N`（最终定位星
     按领域顺序用 `、` 连接，空时为 `无`；N 为闭环数）；
   - `chains_text` 以 ` · ` 连接；缺七古典行星黄经或黄经非有限时返回
     带 `dispositor view` 上下文的错误。
3. `app/src/main.cpp` 在本命视图初始构建与每次重建后调用上述函数并
   填充 `WesternViewModel::dispositors`；LAP 新增只读
   `state.dispositors`（摘要）与 `state.dispositors_list`（七古典行星
   链文本）；不改页面、盘种、布局、绘制或截图。
4. 真实 LAP 读取（默认测试盘）：`state.dispositors` 为
   `7 古典行星 · 终点 无 · 闭环 1`；`state.dispositors_list` 为 7 条
   （首条 `太阳 → 火星 → 木星 → 月亮 闭环`，其余均进入同一闭环，土星
   链为 `土星 → 木星 → 月亮 闭环`）；启动到读取约 7.84 秒。
5. 验证：`app/tests/app_test.cpp` 在本命盘上独立调用
   `dispositor_chains(chart)` 核对 `summary`、7 条链文本与
   `chains_text`；太阳黄经置 NaN 返回错误（测试初版误用
   `std::erase_if` 于 `std::array` 编译失败，已改为置 NaN）；三套构建
   零告警，CTest 19/19、20/20、20/20，文档相对链接扫描 0 缺失，
   `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命七古典行星的定位星链、最终定位星与闭环；每次
  本命视图重建计算一次（只用七古典黄经与传统庙主，不调用星历），不进入
  每帧绘制；真实星历下启动到读取完成约 7.84 秒。
- 页面、盘种、视觉与截图不变；本视图不含外行星、旺/三分/界/十度/
  宫位或现代守护定位、解释文本或页面。

## 来源与边界

- 定位星链的庙主表、终止类型、闭环与排序沿用
  [ADR-0183](0183-western-dispositor-chains.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0356](0356-app-dignity-score-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
