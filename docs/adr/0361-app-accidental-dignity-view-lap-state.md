# ADR-0361：应用古典行星偶然尊贵评分视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternAccidentalDignityViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternAccidentalDignityViewModel> accidental_dignities`；
  新增 `make_western_accidental_dignity_view_model(chart, options)`
  （默认 `AccidentalDignityOptions{}`）；`app/src/western_view_model.cpp`
  调用 `accidental_dignities(chart, options)` 并经
  `accidental_dignity_kind_name`、`classical_ruler_name` 生成七古典行星
  的分项/总分文本；`app/src/main.cpp` 在本命视图初始构建与每次重建后
  填充该字段，并新增只读 LAP 状态 `state.accidental_dignities` 与
  `state.accidental_dignities_list`；不改变页面、盘种、菜单、布局、绘制
  或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0223](0223-western-accidental-dignities.md) 的偶然尊贵基础
  评分领域 API（`accidental_dignities(chart, options)`：宫位、顺逆、
  快慢、太阳距离、月盈亏与东出/西入极性，按 Lilly 权重计分）与
  [ADR-0224](0224-western-accidental-aspects-besieging.md) 的部分相成相
  （默认 1° 容许度，附见证星）与火土夹宫扩展，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “古典尊贵”节偶然尊贵
  已有独立领域 API 而未接入应用的现状

## 背景

偶然尊贵领域 API 已由 ADR-0223 提供并由 ADR-0224 追加部分相成相与夹宫：
`accidental_dignities(chart, options)` 返回七古典行星（日、月、水、金、
火、木、土）各自按本命宫头判定的宫位、按 `AccidentalDignityKind` 顺序
排列的已命中分项（名、权重、可选的见证星）与总分；不读取 `Chart::aspects`、
不调用星历。应用侧已有必然尊贵评分、宫神星与喜乐宫等古典参数语义视图，
但偶然尊贵仍无应用视图或 LAP；本轮沿用既有语义接入做法，只做该视图及
只读 LAP 状态，不改变界面视觉。

## 决定

1. 在应用视图模型新增 `WesternAccidentalDignityViewModel`（`summary`、
   `bodies`、`bodies_text`），并在 `WesternViewModel` 中追加可选
   `accidental_dignities`；新增
   `make_western_accidental_dignity_view_model(chart, options)`。
2. 计算口径：
   - 以 `options`（默认 `AccidentalDignityOptions{}`：Lilly 日核/焦伤/
     光束下阈值、计入吉/凶星部分相成相与火土夹宫、1° partile 容许度、
     12° 夹宫容许度）调用 `accidental_dignities(chart, options)`；
   - `bodies` 按日、月、水、金、火、木、土顺序保存每条
     `星体 宫位 宫 总分 N 分 分项1、分项2…`；每个分项为
     `分项名 带符号权重`，部分相成相附 `（见证星）`（如 `吉星拱相
     +4（木星）`）；无分项时仅 `星体 N宫 总分 N 分`；
   - `summary` 为 `古典行星 · 最高 行星 N 分`（并列取 `bodies` 顺序
     先者）；`bodies_text` 以 ` · ` 连接；
   - 选项非法（如负 `partile_orb_deg`）或七曜/太阳等处输入不满足领域
     要求时返回带 `accidental dignity view` 上下文的错误。
3. `app/src/main.cpp` 在本命视图初始构建与每次重建后调用上述函数并
   填充 `WesternViewModel::accidental_dignities`；LAP 新增只读
   `state.accidental_dignities`（摘要）与
   `state.accidental_dignities_list`（七古典行星文本）；不改页面、盘种、
   布局、绘制或截图。
4. 真实 LAP 读取（默认测试盘）：`state.accidental_dignities` 为
   `古典行星 · 最高 火星 4 分`；`state.accidental_dignities_list` 为 7 条
   （首条 `太阳 3宫 总分 3 分 宫位 +1、快行 +2`，土星条含 `吉星拱相
   +4（木星）`，木星/火星/土星同以 4 分并列但按枚举序取火星）；启动到
   读取约 8.0 秒。
5. 验证：`app/tests/app_test.cpp` 在本命盘上独立调用
   `accidental_dignities(chart)` 核对 `summary`、7 条星体文本（分项与
   见证星）与 `bodies_text`；负 `partile_orb_deg` 返回错误；三套构建
   零告警，CTest 19/19、20/20、20/20，文档相对链接扫描 0 缺失，
   `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命七古典行星的偶然尊贵分项、权重、部分相成相
  见证星与总分；每次本命视图重建计算一次（只用七曜位置/速度、宫头、
  太阳黄纬与宫头，不调用星历），不进入每帧绘制；真实星历下启动到读取
  完成约 8.0 秒。
- 页面、盘种、视觉与截图不变；本视图不含宫位/日主/时主加权、宫神星、
  星历层节点/固定恒星合相扩展（ADR-0227）、尊贵合计（ADR-0225）或
  页面。

## 来源与边界

- 偶然尊贵的权重、分项、部分相成相、夹宫与排序沿用
  [ADR-0223](0223-western-accidental-dignities.md) 与
  [ADR-0224](0224-western-accidental-aspects-besieging.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0360](0360-app-planetary-phase-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
