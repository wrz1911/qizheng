# ADR-0351：应用古典行星接纳视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternReceptionViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternReceptionViewModel> receptions`；新增
  `make_western_reception_view_model(chart, options)`（默认
  `ReceptionOptions{}`）；`app/src/western_view_model.cpp` 调用
  `receptions(chart, options)` 并经 `classical_ruler_name`、
  `reception_dignity_name` 生成有向接纳与互惠接纳文本；
  `app/src/main.cpp` 在本命视图初始构建与每次重建后填充该字段，并新增
  只读 LAP 状态 `state.receptions`、`state.receptions_list` 与
  `state.mutual_receptions`；`app/tests/app_test.cpp` 增加测试；不改变
  页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0166](0166-western-receptions.md) 的接纳领域 API（七古典
  行星之间按庙、旺、三分、界、十度判断有向接纳与互惠接纳；默认不要求
  成相，`require_aspect` 可开启；由 `receptions(chart, options)` 返回，
  按接收者、被接收者、尊贵类别排序；位于 `qizheng_core`），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “接纳”节“尚未接入
  Chart、现有相位表、盘面或 LAP”的现状

## 背景

接纳领域 API 已由 ADR-0166 提供：`receptions(chart, options)` 依次以
庙、旺、三分、界、十度判断接收者，排除行星接纳自身，返回有向接纳
（接收者、被接收者、尊贵类别、匹配到的相位）与互惠接纳对
（`first < second`）；默认不要求成相，`require_aspect` 为真时两星须
按 `options.aspect_orbs` 匹配到相位。该函数只使用七曜位置与公开尊贵
规则，不要求宫头，不调用星历。应用侧已有其他古典参数语义视图，但接纳
仍无应用视图或 LAP，缺口清单明确记为尚未接入；本轮沿用既有语义接入
做法，只做接纳视图及只读 LAP 状态，不改变界面视觉。

## 决定

1. 在应用视图模型新增 `WesternReceptionViewModel`（`day_chart`、
   `summary`、`receptions`、`receptions_text`、`mutual`、
   `mutual_text`），并在 `WesternViewModel` 中追加可选 `receptions`；
   新增 `make_western_reception_view_model(chart, options)`。
2. 计算口径：
   - 以 `options`（默认 `ReceptionOptions{}`：`DignityOptions{}`、
     `require_aspect=false`、默认 `AspectOrbs{}`）调用
     `receptions(chart, options)`；
   - `receptions` 每条为 `接收者 接纳 被接收者 尊贵类别`（中文名取自
     `classical_ruler_name`/`reception_dignity_name`，如 `太阳 接纳
     金星 十度`），按领域顺序；`mutual` 每条为 `first ↔ second`
     （如 `太阳 ↔ 金星`）；各自以 ` · ` 连接；
   - `summary` 为 `昼盘/夜盘 · 接纳 N 条 · 互惠 M 对`（昼夜取
     `ReceptionSet::day_chart`）；
   - 选项非法（如 `AspectOrbs` 为负）或 `classical_dignities` 失败时
     返回带 `reception view` 上下文的错误。
3. `app/src/main.cpp` 在本命视图初始构建与每次重建后调用上述函数并
   填充 `WesternViewModel::receptions`；LAP 新增只读 `state.receptions`
   （摘要）、`state.receptions_list`（有向接纳文本）与
   `state.mutual_receptions`（互惠接纳文本）；不改页面、盘种、布局、
   绘制或截图。
4. 真实 LAP 读取（默认测试盘，夜盘）：`state.receptions` 为
   `夜盘 · 接纳 28 条 · 互惠 4 对`；`state.receptions_list` 为 28 条
   （首条 `太阳 接纳 金星 十度`，含 `月亮 接纳 木星 庙`、`火星 接纳
   太阳 庙` 等）；`state.mutual_receptions` 为 `太阳 ↔ 金星 · 月亮 ↔
   木星 · 水星 ↔ 金星 · 火星 ↔ 木星`；启动到读取约 7.56 秒。
5. 验证：`app/tests/app_test.cpp` 在本命盘上独立调用 `receptions(chart)`
   核对 `day_chart`、每条接纳文本、互惠对文本、`summary` 与两个连接
   字段；负 `opposition_deg` 返回错误；三套构建零告警，CTest 19/19、
   20/20、20/20，文档相对链接扫描 0 缺失，`git diff --check` 与 LAP
   冒烟通过。

## 后果

- 应用可经 LAP 读取本命七古典行星间的有向接纳与互惠接纳（接收者、
  被接收者、尊贵类别、昼夜）；每次本命视图重建计算一次（只用七曜位置
  与公开尊贵规则，不调用星历），不进入每帧绘制；真实星历下启动到读取
  完成约 7.56 秒。
- 页面、盘种、视觉与截图不变；本视图不含外行星、交点、上升/中天
  接纳、接纳强弱评分、入相/出相、光线传递、既有 `Chart::aspects`
  读取或页面。

## 来源与边界

- 接纳的定义、默认口径、`require_aspect` 与排序沿用
  [ADR-0166](0166-western-receptions.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0350](0350-app-heliacal-event-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
