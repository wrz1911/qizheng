# ADR-0356：应用古典行星必然尊贵评分视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternDignityScoreViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternDignityScoreViewModel> dignity_scores`；新增
  `make_western_dignity_score_view_model(chart, options)`（默认
  `DignityOptions{}`）；`app/src/western_view_model.cpp` 调用
  `dignity_scores(chart, options)` 并经 `classical_ruler_name` 生成
  七古典行星总分、游走标志与最高分摘要；`app/src/main.cpp` 在本命视图
  初始构建与每次重建后填充该字段，并新增只读 LAP 状态
  `state.dignity_scores` 与 `state.dignity_scores_list`；不改变页面、
  盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0167](0167-western-dignity-scores-almuten.md) 的 Lilly
  必然尊贵评分领域 API（`dignity_scores(chart, options)`：庙 +5、旺 +4、
  三分 +3、界 +2、十度 +1、陷 -5、弱 -4；无尊贵也无陷/弱为游走并再计
  -5；`bodies` 顺序为日、月、水、金、火、木、土；不调用星历），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “尊贵评分与宫神星”节
  “尚未接入 `Chart`、现有相位表、盘面或 LAP”的现状

## 背景

Lilly 必然尊贵评分领域 API 已由 ADR-0167 提供：`dignity_scores(chart,
options)` 对七古典行星按各自本命位置的庙/旺/三分/界/十度与陷/弱求总分，
既无尊贵也无陷/弱时记游走并计 -5；昼夜与三分/界体系沿用
`DignityOptions`；不要求宫头，不调用星历。应用侧已有宫神星与喜乐宫等
古典参数语义视图，但必然尊贵评分仍无应用视图或 LAP；本轮沿用既有语义
接入做法，只做必然尊贵评分视图及只读 LAP 状态，不改变界面视觉。

## 决定

1. 在应用视图模型新增 `WesternDignityScoreViewModel`（`day_chart`、
   `summary`、`bodies`、`bodies_text`），并在 `WesternViewModel` 中追加
   可选 `dignity_scores`；新增
   `make_western_dignity_score_view_model(chart, options)`。
2. 计算口径：
   - 以 `options`（默认 `DignityOptions{}`：多罗修斯三分、埃及界、
     不把参与主星计入三分）调用 `dignity_scores(chart, options)`；
   - `bodies` 按日、月、水、金、火、木、土顺序保存每条
     `星体中文名 分数 分 游走/非游走`（如 `太阳 -5 分 游走`、`金星 -5
     分 非游走`）；
   - `summary` 为 `昼盘/夜盘 · 最高 行星 N 分`（并列取 `bodies` 顺序
     先者）；
   - `bodies_text` 以 ` · ` 连接；选项非法（如非法三分体系枚举）或
     七曜/太阳/地球定向/地点输入不满足领域要求时返回带
     `dignity score view` 上下文的错误。
3. `app/src/main.cpp` 在本命视图初始构建与每次重建后调用上述函数并
   填充 `WesternViewModel::dignity_scores`；LAP 新增只读
   `state.dignity_scores`（摘要）与 `state.dignity_scores_list`（七古典
   行星文本）；不改页面、盘种、布局、绘制或截图。
4. 真实 LAP 读取（默认测试盘）：`state.dignity_scores` 为
   `夜盘 · 最高 木星 6 分`；`state.dignity_scores_list` 为 7 条
   （`太阳 -5 分 游走 · 月亮 -5 分 游走 · 水星 -5 分 游走 · 金星 -5 分
   非游走 · 火星 -5 分 游走 · 木星 6 分 非游走 · 土星 -5 分 游走`）；
   启动到读取约 7.67 秒。
5. 验证：`app/tests/app_test.cpp` 在本命盘上独立调用
   `dignity_scores(chart)` 核对 `summary`、`day_chart`、7 条星体文本与
   `bodies_text`；非法三分体系枚举返回错误；三套构建零告警，
   CTest 19/19、20/20、20/20，文档相对链接扫描 0 缺失，
   `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命七古典行星的 Lilly 必然尊贵总分、游走标志与
  最高分行星；每次本命视图重建计算一次（只用七曜位置、太阳黄纬、
  地球定向与尊贵规则，不调用星历），不进入每帧绘制；真实星历下启动到
  读取完成约 7.67 秒。
- 页面、盘种、视觉与截图不变；本视图不含偶然尊贵、宫位/日主/时主、
  宫神星、互容加分、接纳、特殊度数或页面。

## 来源与边界

- 尊贵权重、游走定义、七古典行星顺序与昼夜/三分/界选项沿用
  [ADR-0167](0167-western-dignity-scores-almuten.md) 与
  [ADR-0163](0163-western-essential-dignities.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0355](0355-app-planetary-joy-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
