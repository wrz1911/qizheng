# ADR-0362：应用古典行星尊贵合计视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternDignityTotalViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternDignityTotalViewModel> dignity_totals`；新增
  `make_western_dignity_total_view_model(chart, options)`（默认
  `DignityTotalOptions{}`）；`app/src/western_view_model.cpp` 调用
  `dignity_totals(chart, options)` 并经 `classical_ruler_name` 生成
  必然/互容/偶然/合计四项分数与最高分摘要；`app/src/main.cpp` 在本命
  视图初始构建与每次重建后填充该字段，并新增只读 LAP 状态
  `state.dignity_totals` 与 `state.dignity_totals_list`；不改变页面、
  盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0225](0225-western-dignity-totals.md) 的尊贵合计领域 API
  （`dignity_totals(chart, options)`：必然分项取 `dignity_scores`、
  偶然分项取 `accidental_dignities`，互容只计入同类型双向互容——庙
  互容各 +5、旺互容各 +4；`DignityTotalOptions` 含 `essential`、
  `accidental` 与 `include_mutual_reception`；不调用星历），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “古典尊贵”节尊贵合计
  已有独立领域 API 而未接入应用的现状

## 背景

尊贵合计领域 API 已由 ADR-0225 提供：`dignity_totals(chart, options)`
同时满足 `dignity_scores` 与 `accidental_dignities` 的输入要求，返回
七古典行星（日、月、水、金、火、木、土）各自的必然、同类型庙/旺双向互容
与偶然分项及合计；不读取 `Chart::aspects`、不调用星历、不修改 `Chart`。
应用侧已有必然尊贵评分与偶然尊贵等语义视图，但尊贵合计仍无应用视图或
LAP；本轮沿用既有语义接入做法，只做该视图及只读 LAP 状态，不改变界面
视觉。

## 决定

1. 在应用视图模型新增 `WesternDignityTotalViewModel`（`summary`、
   `bodies`、`bodies_text`），并在 `WesternViewModel` 中追加可选
   `dignity_totals`；新增
   `make_western_dignity_total_view_model(chart, options)`。
2. 计算口径：
   - 以 `options`（默认 `DignityTotalOptions{}`：Lilly 必然尊贵、计入
     同类型双向互容与默认偶然尊贵选项）调用
     `dignity_totals(chart, options)`；
   - `bodies` 按日、月、水、金、火、木、土顺序保存每条
     `星体 必然 N · 互容 N · 偶然 N · 合计 N`（四项分数均带符号）；
   - `summary` 为 `7 古典行星 · 最高 行星 N 分`（并列取 `bodies` 顺序
     先者）；`bodies_text` 以 ` · ` 连接；
   - 选项非法（如负 `partile_orb_deg`）或七曜/太阳/宫头/地球定向等输入
     不满足领域要求时返回带 `dignity total view` 上下文的错误。
3. `app/src/main.cpp` 在本命视图初始构建与每次重建后调用上述函数并
   填充 `WesternViewModel::dignity_totals`；LAP 新增只读
   `state.dignity_totals`（摘要）与 `state.dignity_totals_list`（七古典
   行星文本）；不改页面、盘种、布局、绘制或截图。
4. 真实 LAP 读取（默认测试盘）：`state.dignity_totals` 为
   `7 古典行星 · 最高 木星 15 分`；`state.dignity_totals_list` 为 7 条
   （首条 `太阳 必然 -5 · 互容 0 · 偶然 3 · 合计 -2`，木星 `木星 必然
   6 · 互容 5 · 偶然 4 · 合计 15`，月亮互容 +5）；启动到读取约 7.93 秒。
5. 验证：`app/tests/app_test.cpp` 在本命盘上独立调用
   `dignity_totals(chart)` 核对 `summary`、7 条星体文本（四项分数）与
   `bodies_text`；`DignityTotalOptions::accidental.partile_orb_deg = -1`
   返回错误；三套构建零告警，CTest 19/19、20/20、20/20，文档相对链接
   扫描 0 缺失，`git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命七古典行星的必然/互容/偶然分项与尊贵合计；
  每次本命视图重建计算一次（只用七曜位置/速度、太阳黄纬、宫头与地球
  定向，不调用星历），不进入每帧绘制；真实星历下启动到读取完成约
  7.93 秒。
- 页面、盘种、视觉与截图不变；本视图不含宫位/日主/时主、宫神星、
  星历层节点/恒星合相扩展（ADR-0227/ADR-0229）、互容细节或页面。

## 来源与边界

- 尊贵合计的必然/互容/偶然口径、同类型互容权重与结果顺序沿用
  [ADR-0225](0225-western-dignity-totals.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0361](0361-app-accidental-dignity-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
