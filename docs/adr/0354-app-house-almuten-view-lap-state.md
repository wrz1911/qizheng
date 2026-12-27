# ADR-0354：应用十二宫宫头宫神星视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternHouseAlmutenViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternHouseAlmutenViewModel> house_almutens`；新增
  `make_western_house_almuten_view_model(chart, options)`（默认
  `DignityOptions{}`）；`app/src/western_view_model.cpp` 调用
  `house_almutens(chart, options)` 并经 `classical_ruler_name`、
  `zodiac_sign_name`/`zodiac_position` 生成十二宫头文本；
  `app/src/main.cpp` 在本命视图初始构建与每次重建后填充该字段，并新增
  只读 LAP 状态 `state.house_almutens` 与
  `state.house_almutens_list`；不改变页面、盘种、菜单、布局、绘制或
  截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0226](0226-western-degree-and-house-almutens.md) 的任意
  度数、中天与十二宫宫头宫神星领域 API（`house_almutens(chart,
  options)` 对 12 个宫头分别调用 `almuten_of_degree`，按必然尊贵权重
  求七古典行星分数与并列最高宫神星），以及
  [ADR-0167](0167-western-dignity-scores-almuten.md) 的尊贵评分口径，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “尊贵评分与宫神星”节
  “尚未接入 `Chart`、现有相位表、盘面或 LAP”的现状

## 背景

宫神星领域 API 已由 ADR-0167 与 ADR-0226 提供：`house_almutens(chart,
options)` 以 `Chart::houses.cusp_longitudes_deg` 的 12 个宫头分别调用
`almuten_of_degree`，按该黄经的必然尊贵权重求七古典行星总分与并列最高
者；昼夜沿用太阳几何高度判定（大于 0° 为昼）；不要求七曜完整，不调用
星历。应用侧已有其他古典参数语义视图，但宫神星（含十二宫头）仍无应用
视图或 LAP，缺口清单明确记为尚未接入；本轮沿用既有语义接入做法，只做
十二宫宫头宫神星视图及只读 LAP 状态，不改变界面视觉。

## 决定

1. 在应用视图模型新增 `WesternHouseAlmutenViewModel`（`day_chart`、
   `summary`、`houses`、`houses_text`），并在 `WesternViewModel` 中追加
   可选 `house_almutens`；新增
   `make_western_house_almuten_view_model(chart, options)`。
2. 计算口径：
   - 以 `options`（默认 `DignityOptions{}`：多罗修斯三分、埃及界、
     不把参与主星计入三分）调用 `house_almutens(chart, options)`；
   - `houses` 按第 1..12 宫头顺序保存每条 `第N宫 星座 度°分′ 宫神星`
     （宫头星座/度数同应用其他视图的 `sign_degree_text` 口径；并列
     宫神星用 `、` 连接，如 `第9宫 金牛 2°26′ 月亮、金星`）；
   - `summary` 为 `昼盘/夜盘 · 12 宫头 · 太阳 N · 月亮 N · 水星 N ·
     金星 N · 火星 N · 木星 N · 土星 N`（每颗行星作为宫神星出现在
     多少个宫头，并列时每颗都计入）；
   - `houses_text` 以 ` · ` 连接；选项非法（如非法三分体系枚举）或
     太阳/角度/宫头输入不满足领域要求时返回带 `house almuten view`
     上下文的错误。
3. `app/src/main.cpp` 在本命视图初始构建与每次重建后调用上述函数并
   填充 `WesternViewModel::house_almutens`；LAP 新增只读
   `state.house_almutens`（摘要）与 `state.house_almutens_list`（十二
   宫头文本）；不改页面、盘种、布局、绘制或截图。
4. 真实 LAP 读取（默认测试盘）：`state.house_almutens` 为
   `夜盘 · 12 宫头 · 太阳 1 · 月亮 3 · 水星 1 · 金星 1 · 火星 3 · 木星 1
   · 土星 3`；`state.house_almutens_list` 为 12 条（首条 `第1宫 狮子
   28°04′ 太阳`，第9宫并列 `第9宫 金牛 2°26′ 月亮、金星`）；启动到读取
   约 7.15 秒。
5. 验证：`app/tests/app_test.cpp` 在本命盘上独立调用
   `house_almutens(chart)` 核对 `summary`、12 条宫头文本与
   `houses_text`；非法三分体系枚举返回错误；三套构建零告警，
   CTest 19/19、20/20、20/20，文档相对链接扫描 0 缺失，
   `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命十二宫宫头的宫神星（星座/度数、并列宫神星与
  各行星出现次数摘要）；每次本命视图重建计算一次（只用太阳黄经/黄纬、
  地球定向、宫头与尊贵规则，不调用星历），不进入每帧绘制；真实星历下
  启动到读取完成约 7.15 秒。
- 页面、盘种、视觉与截图不变；本视图不含宫神星的五处敏感位置
  （`almuten_figuris` 需 provider）、中天宫神星（`midheaven_almuten`）、
  宫位/日主/时主加权、宫神星加重、偶然尊贵或页面。

## 来源与边界

- 宫神星的评分权重、昼夜判定与十二宫宫头口径沿用
  [ADR-0167](0167-western-dignity-scores-almuten.md) 与
  [ADR-0226](0226-western-degree-and-house-almutens.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0353](0353-app-void-of-course-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
