# ADR-0369：应用围攻虐待（未受干预的身体围困）视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternUnmitigatedBesiegementViewModel`，并在 `WesternViewModel` 中
  追加 `std::optional<WesternUnmitigatedBesiegementViewModel>
  unmitigated_besiegements`；新增
  `make_western_unmitigated_besiegement_view_model(chart, options)`
  （默认 `UnmitigatedBesiegementOptions{}`：夹持星对为凶星火星/土星、
  身体围困容许度 12°、干预容许度 7°）；`app/src/western_view_model.cpp`
  调用 `unmitigated_besiegements(chart, options)`，生成目标、`夹宫`/
  `围合`、前后夹持星与各自角距文本；`app/src/main.cpp` 在本命视图初始
  构建与每次重建后填充该字段，并新增只读 LAP 状态
  `state.unmitigated_besiegements` 与
  `state.unmitigated_besiegements_list`；不改变页面、盘种、菜单、
  布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0237](0237-western-unmitigated-besiegements.md) 的围攻虐待
  领域 API（`unmitigated_besiegements(chart, options)`：按 `pair`
  调用 `besiegements`/`benefic_besiegements` 求身体围困，再以同一 `pair`
  与 `intervention_orb_deg` 调用 `enclosure_interventions`；目标在干预
  结果中出现则视为被缓解、不返回，其余围困原样返回；不限定干预星为
  吉星、不处理光线围困/遏制或其他救应、不评分、不调用星历），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “古典参数”节围攻虐待
  已有独立领域 API 而未接入应用的现状

## 背景

围攻虐待领域 API 已由 ADR-0237 提供：`unmitigated_besiegements(chart,
options)` 返回未被第三星光线干预的身体围困（`Besiegement` 结构含
`target`/`behind`/`ahead`/两侧间距）；只读取 `Chart::bodies` 中七古典
行星的归一化黄经，不读取 `Chart::aspects`、速度、宫头、角度、地点或
地球定向，不调用星历。应用侧已有夹宫、吉星围合与围困干预等语义视图，
但围攻虐待仍无应用视图或 LAP；本轮沿用既有语义接入做法，只做该视图
及只读 LAP 状态，不改变界面视觉。

## 决定

1. 在应用视图模型新增 `WesternUnmitigatedBesiegementViewModel`：
   `summary`、`entries`（按领域顺序的条目文本）与 `entries_text`
   （以 ` · ` 连接）；`WesternViewModel` 追加可选
   `unmitigated_besiegements`。
2. 新增 `make_western_unmitigated_besiegement_view_model(chart,
   options)`：以默认 `UnmitigatedBesiegementOptions{}` 调用
   `unmitigated_besiegements(chart, options)`，生成条目
   `太阳 夹宫 后 火星 12.345° 前 土星 11.000°`（凶星对）或
   `太阳 围合 后 金星 12.345° 前 木星 11.000°`（吉星对；目标、`夹宫`/
   `围合`、前后夹持星与各自角距三位小数）；摘要为
   `围攻虐待 N 条 · 凶星`（或 `· 吉星`）；失败时返回带
   `unmitigated besiegement view` 上下文的错误。不依赖星历 provider、
   不修改 `Chart`、不改变既有视图字段。
3. 主程序在本命视图初始构建与每次重建后写入
   `WesternViewModel::unmitigated_besiegements`（失败打印
   `围攻虐待视图失败: …`）；只供只读 LAP 语义状态与测试使用。
4. LAP 新增只读 `state.unmitigated_besiegements`（摘要）与
   `state.unmitigated_besiegements_list`（条目连接文本）；本命视图
   缺失或失败时为空。
5. 本视图不含光线围困、遏制、其他围攻口径、救应/解除、评分或页面；
   不改页面、盘种、布局、绘制或截图。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用
  `unmitigated_besiegements(chart)`，核对 `summary`、逐条条目文本与
  `entries_text`；负 `body_orb_deg` 返回错误。
- 真实 LAP 读取 `state.unmitigated_besiegements` =
  `围攻虐待 0 条 · 凶星` 与
  `state.unmitigated_besiegements_list` 空列表；启动到读取完成约
  7.92 秒。
- 应用测试专项 8.14 秒通过；三套构建、CTest 与文档校验按里程碑流程
  执行。

## 后果

- 应用可经 LAP 读取本命七古典行星未被第三星光线干预的身体围困目标、
  夹持星与角距；每次本命视图重建计算一次（只读黄经，不调用星历），
  不进入每帧绘制；真实星历下启动到读取完成约 7.92 秒。
- 页面、盘种、视觉与截图不变；本视图不含光线围困、遏制、其他围攻
  口径、救应/解除、评分或页面。

## 来源与边界

- 围攻虐待的围困口径、干预过滤、容许度与排序沿用
  [ADR-0237](0237-western-unmitigated-besiegements.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0368](0368-app-containment-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
