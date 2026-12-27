# ADR-0363：应用古典行星夹宫与吉星围合视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternBesiegementViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternBesiegementViewModel> besiegements`；新增
  `make_western_besiegement_view_model(chart, options)`（默认
  `BesiegementOptions{}`）；`app/src/western_view_model.cpp` 调用
  `besiegements(chart, options)` 与 `benefic_besiegements(chart,
  options)`，生成目标、前后夹持星、角距与条数摘要；`app/src/main.cpp`
  在本命视图初始构建与每次重建后填充该字段，并新增只读 LAP 状态
  `state.besiegements`、`state.besiegements_list` 与
  `state.benefic_besiegements`；不改变页面、盘种、菜单、布局、绘制或
  截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0187](0187-western-besiegement.md) 的夹宫领域 API
  （`besiegements(chart, options)`：火星与土星为凶星，目标为其余五颗，
  目标位于两凶星黄经之间且各自间距不超过 `orb_deg` 默认 12°）与
  [ADR-0230](0230-western-benefic-besiegement.md) 的吉星围合领域 API
  （`benefic_besiegements(chart, options)`：金星与木星夹持，同口径），
  以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “古典参数”节夹宫
  已有独立领域 API 而未接入应用的现状

## 背景

夹宫与吉星围合领域 API 已由 ADR-0187 与 ADR-0230 提供：
`besiegements(chart, options)` 只以火星、土星为凶星，目标为其余五颗，
`benefic_besiegements(chart, options)` 以金星、木星夹持；两者只按黄经
判断目标是否位于两颗夹持星之间且各自间距不超过 `orb_deg`（默认 12°，
可覆盖），不要求同星座或最近邻，不调用星历。应用侧已有必然/偶然/合计
尊贵与宫神星等古典参数语义视图，但夹宫与吉星围合仍无应用视图或 LAP；
本轮沿用既有语义接入做法，只做该视图及只读 LAP 状态，不改变界面视觉。

## 决定

1. 在应用视图模型新增 `WesternBesiegementViewModel`（`summary`、
   `besiegements`、`besiegements_text`、`benefic_besiegements`、
   `benefic_besiegements_text`），并在 `WesternViewModel` 中追加可选
   `besiegements`；新增
   `make_western_besiegement_view_model(chart, options)`。
2. 计算口径：
   - 以 `options`（默认 `BesiegementOptions{}`：容许度 12°）调用
     `besiegements(chart, options)` 与 `benefic_besiegements(chart,
     options)`，任一失败返回带 `besiegement view` 上下文的错误；
   - `besiegements` 按领域顺序保存每条 `目标 夹宫 后 夹持星 角距° 前
     夹持星 角距°`（目标、`夹宫`、后/前夹持星与各自角距三位小数）；
     `benefic_besiegements` 以同样格式但用 `围合`；
   - `summary` 为 `凶星夹宫 N 条 · 吉星围合 M 条`；两个 `_text` 字段
     分别以 ` · ` 连接，空列表时为空文本；选项非法（如负 `orb_deg`）
     返回错误。
3. `app/src/main.cpp` 在本命视图初始构建与每次重建后调用上述函数并
   填充 `WesternViewModel::besiegements`；LAP 新增只读
   `state.besiegements`（摘要）、`state.besiegements_list`（凶星夹宫
   文本）与 `state.benefic_besiegements`（吉星围合文本）；不改页面、
   盘种、布局、绘制或截图。
4. 真实 LAP 读取（默认测试盘）：`state.besiegements` 为
   `凶星夹宫 0 条 · 吉星围合 0 条`；`state.besiegements_list` 与
   `state.benefic_besiegements` 均为空（默认盘无满足 12° 夹持条件的
   目标）；启动到读取约 7.88 秒。
5. 验证：`app/tests/app_test.cpp` 在本命盘上独立调用
   `besiegements`/`benefic_besiegements(chart)` 核对 `summary`、两组
   逐条文本与两个连接字段；负 `orb_deg` 返回错误；三套构建零告警，
   CTest 19/19、20/20、20/20，文档相对链接扫描 0 缺失，
   `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命夹宫与吉星围合的目标、前后夹持星与角距；每次
  本命视图重建计算一次（只用七古典行星黄经，不调用星历），不进入每帧
  绘制；真实星历下启动到读取完成约 7.88 秒。
- 页面、盘种、视觉与截图不变；本视图不含光线围攻（ADR-0191）、
  al-Biruni 围合/光线围困/围困干预/遏制/围攻虐待（ADR-0233–0237）、
  吉星解救、同星座/最近邻限制或页面。

## 来源与边界

- 夹宫与吉星围合的目标/夹持星集合、容许度与排序沿用
  [ADR-0187](0187-western-besiegement.md) 与
  [ADR-0230](0230-western-benefic-besiegement.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0362](0362-app-dignity-total-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
