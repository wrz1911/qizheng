# ADR-0364：应用古典行星光线围攻（Sahl 口径）视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternRayBesiegementViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternRayBesiegementViewModel> ray_besiegements`；新增
  `make_western_ray_besiegement_view_model(chart, options)`（默认
  `RayBesiegementOptions{}`：合 8°、刑 7°、冲 8°）；
  `app/src/western_view_model.cpp` 调用 `ray_besiegements(chart,
  options)`，经 `aspect_name` 生成目标、分离/入相凶星、相位中文名与
  角距文本；`app/src/main.cpp` 在本命视图初始构建与每次重建后填充该
  字段，并新增只读 LAP 状态 `state.ray_besiegements` 与
  `state.ray_besiegements_list`；不改变页面、盘种、菜单、布局、绘制或
  截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0191](0191-western-ray-besiegement.md) 的光线围攻领域
  API（`ray_besiegements(chart, options)`：Sahl 口径，只以火星、土星
  为凶星，目标从一颗凶星以合/刑/冲分离并向另一颗以合/刑/冲入相，两边
  均须在容许度内，入相/出相由目标与凶星的视黄经速度判定），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “古典尊贵”节光线围攻
  已有独立领域 API 而未接入应用的现状

## 背景

光线围攻领域 API 已由 ADR-0191 提供：`ray_besiegements(chart, options)`
只以火星、土星为凶星，目标为其余五颗（日、月、水、金、木）；只读取
`Chart::bodies` 中七古典行星的黄经与视黄经速度，不读取 `Chart::aspects`、
宫头、角度、地点或地球定向，不调用星历。应用侧已有夹宫与吉星围合等
古典参数语义视图，但光线围攻仍无应用视图或 LAP；本轮沿用既有语义
接入做法，只做该视图及只读 LAP 状态，不改变界面视觉。

## 决定

1. 在应用视图模型新增 `WesternRayBesiegementViewModel`：`summary`、
   `ray_besiegements`（按领域顺序的条目文本）与
   `ray_besiegements_text`（以 ` · ` 连接）；`WesternViewModel` 追加
   可选 `ray_besiegements`。
2. 新增 `make_western_ray_besiegement_view_model(chart, options)`：以
   默认 `RayBesiegementOptions{}` 调用
   `ray_besiegements(chart, options)`，经 `aspect_name` 生成条目
   `太阳 光线围攻 离 火星 合相 5.221° 入 土星 刑相 3.456°`（目标、
   `光线围攻`、`离`/`入`、凶星、相位中文名与角距三位小数）；摘要为
   `凶星光线围攻 N 条`；失败时返回带 `ray besiegement view` 上下文的
   错误。不依赖星历 provider、不修改 `Chart`、不改变既有视图字段。
3. 主程序在本命视图初始构建与每次重建后写入
   `WesternViewModel::ray_besiegements`（失败打印
   `光线围攻视图失败: …`）；只供只读 LAP 语义状态与测试使用。
4. LAP 新增只读 `state.ray_besiegements`（摘要）与
   `state.ray_besiegements_list`（条目连接文本）；本命视图缺失或失败时
   为空。
5. 本视图不含身体围攻（另见 ADR-0363）、围攻虐待、吉星解救、六合/拱相、
   Bonatus/Porphyry 口径、未来/历史入相搜索、解释文本或页面；不改
   页面、盘种、布局、绘制或截图。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用 `ray_besiegements(chart)`，
  核对 `summary`、逐条条目文本与 `ray_besiegements_text`；负
  `conjunction_deg` 返回错误。
- 真实 LAP 读取 `state.ray_besiegements` = `凶星光线围攻 0 条` 与
  `state.ray_besiegements_list` 空列表；启动到读取完成约 7.89 秒。
- 应用测试专项 8.38 秒通过；三套构建、CTest 与文档校验按里程碑流程
  执行。

## 后果

- 应用可经 LAP 读取本命七古典行星的 Sahl 口径光线围攻目标、分离/入相
  凶星、相位与角距；每次本命视图重建计算一次（只读黄经与速度，不调用
  星历），不进入每帧绘制；真实星历下启动到读取完成约 7.89 秒。
- 页面、盘种、视觉与截图不变；本视图不含身体围攻、围攻虐待、吉星解救、
  其他口径或页面。

## 来源与边界

- 光线围攻的目标/凶星集合、相位种类、容许度、入相/出相判定与排序沿用
  [ADR-0191](0191-western-ray-besiegement.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0363](0363-app-besiegement-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
