# ADR-0352：应用太阳附近状态视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternSolarProximityViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternSolarProximityViewModel> solar_proximity`；新增
  `make_western_solar_proximity_view_model(chart, options)`（默认
  `SolarProximityOptions{}`）；`app/src/western_view_model.cpp` 调用
  `solar_proximities(chart, options)` 并经 `solar_proximity_kind_name`
  生成太阳黄经、状态计数与九曜状态文本；`app/src/main.cpp` 在本命
  视图初始构建与每次重建后填充该字段，并新增只读 LAP 状态
  `state.solar_proximity` 与 `state.solar_proximity_bodies`；不改变页面、
  盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0217](0217-western-solar-proximity.md) 的太阳附近状态领域
  API（`solar_proximity_at`/`solar_proximities`，按星体与太阳最短黄经
  角距分类：日核 17′、焦伤 8°30′、光束下 17°、无；可覆盖阈值；
  `bodies` 顺序为 `kBodyOrder` 去掉太阳；位于 `qizheng_core`），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “古典尊贵”节“太阳附近
  状态已有独立领域 API（ADR-0217）”而未接入应用的现状

## 背景

太阳附近状态领域 API 已由 ADR-0217 提供：`solar_proximities(chart,
options)` 按太阳与九曜（月、水、金、火、木、土、天、海、冥）的最短
黄经角距分类（默认 17′/8°30′/17°，边界按从近到远包含），返回太阳
黄经、选项与每颗星体的状态、黄经与角距；不读取黄纬、速度、宫头、
角度、地点或地球定向，不调用星历。应用侧已有其他古典参数语义视图，
但太阳附近状态仍无应用视图或 LAP；本轮沿用既有语义接入做法，只做
该视图及只读 LAP 状态，不改变界面视觉。

## 决定

1. 在应用视图模型新增 `WesternSolarProximityViewModel`（`summary`、
   `bodies`、`bodies_text`），并在 `WesternViewModel` 中追加可选
   `solar_proximity`；新增
   `make_western_solar_proximity_view_model(chart, options)`。
2. 计算口径：
   - 以 `options`（默认 `SolarProximityOptions{}`：日核 17′、焦伤
     8°30′、光束下 17°）调用 `solar_proximities(chart, options)`；
   - `bodies` 按 `kBodyOrder` 去掉太阳顺序（月、水、金、火、木、土、
     天、海、冥）保存每条 `星体中文名 状态名 黄经 …° 距日 …°`（黄经与
     最短角距三位小数，状态名取自 `solar_proximity_kind_name`）；
     `bodies_text` 以 ` · ` 连接；
   - `summary` 为 `太阳 黄经 …° · 9 曜 · 日核 N · 焦伤 N · 光束下 N ·
     无 N`（太阳黄经三位小数，计数按 `SolarProximityKind` 枚举顺序）；
   - 选项非法（如阈值为负或非有限）或太阳/九曜缺失、黄经非有限时
     返回带 `solar proximity view` 上下文的错误。
3. `app/src/main.cpp` 在本命视图初始构建与每次重建后调用上述函数并
   填充 `WesternViewModel::solar_proximity`；LAP 新增只读
   `state.solar_proximity`（摘要）与 `state.solar_proximity_bodies`
   （九曜状态文本）；不改页面、盘种、布局、绘制或截图。
4. 真实 LAP 读取（默认测试盘）：`state.solar_proximity` 为
   `太阳 黄经 238.922° · 9 曜 · 日核 0 · 焦伤 2 · 光束下 2 · 无 5`；
   `state.solar_proximity_bodies` 为 9 条（首条 `月亮 焦伤 黄经
   246.701° 距日 7.779°`，另有 `水星 焦伤`、`金星/火星 光束下`、
   `木星/土星/天王星/海王星/冥王星 无`）；启动到读取约 7.85 秒。
5. 验证：`app/tests/app_test.cpp` 在本命盘上独立调用
   `solar_proximities(chart)` 核对 `summary`、9 条状态文本与
   `bodies_text`；负 `beams_orb_deg` 返回错误；三套构建零告警，
   CTest 19/19、20/20、20/20，文档相对链接扫描 0 缺失，
   `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命九曜相对太阳的状态（日核/焦伤/光束下/无）、
  黄经与最短角距；每次本命视图重建计算一次（只用黄经与阈值，不调用
  星历），不进入每帧绘制；真实星历下启动到读取完成约 7.85 秒。
- 页面、盘种、视觉与截图不变；本视图不含交点、莉莉丝或其他虚点、
  尊贵评分、oriental/occidental、月空亡或页面。

## 来源与边界

- 太阳附近状态的分类、默认阈值、边界包含与九曜顺序沿用
  [ADR-0217](0217-western-solar-proximity.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0351](0351-app-reception-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
