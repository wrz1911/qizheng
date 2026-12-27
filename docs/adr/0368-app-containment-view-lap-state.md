# ADR-0368：应用遏制（containment，perischesis）视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternContainmentViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternContainmentViewModel> containments`；新增
  `make_western_containment_view_model(chart)`；
  `app/src/western_view_model.cpp` 调用 `containments(chart)`，经
  `zodiac_sign_name`、`aspect_name` 生成目标、包围星、目标星座、后/前
  相邻星座与对应相位文本；`app/src/main.cpp` 在本命视图初始构建与每次
  重建后填充该字段，并新增只读 LAP 状态 `state.containments` 与
  `state.containments_list`；不改变页面、盘种、菜单、布局、绘制或
  截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0236](0236-western-containment.md) 的遏制领域 API
  （`containments(chart)`：按 Porphyry/Antiochus 传统与 Demetra George
  转述，整宫（星座）层面单星两侧包围——包围星的光线落点为所在星座
  加 ±2（六合）、±3（刑）、±4（拱）与 6（冲），不含合相；目标星座的
  前一与后一星座都落在这些落点上时报告，记录目标、包围星、目标星座、
  两侧星座与对应相位；不检查第三星是否介入、不评分、不调用星历），
  以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “古典参数”节遏制
  已有独立领域 API 而未接入应用的现状

## 背景

遏制领域 API 已由 ADR-0236 提供：`containments(chart)` 对每对（目标，
包围星）判定整宫相位光线是否同时落在目标星座的前后相邻星座；只读取
`Chart::bodies` 中七古典行星的归一化黄经，不读取 `Chart::aspects`、
速度、宫头、角度、地点或地球定向，不调用星历。应用侧已有围困干预
（第三星光线）等语义视图，但遏制仍无应用视图或 LAP；本轮沿用既有
语义接入做法，只做该视图及只读 LAP 状态，不改变界面视觉。

## 决定

1. 在应用视图模型新增 `WesternContainmentViewModel`：`summary`、
   `entries`（按领域顺序的条目文本）与 `entries_text`（以 ` · `
   连接）；`WesternViewModel` 追加可选 `containments`。
2. 新增 `make_western_containment_view_model(chart)`：调用
   `containments(chart)`，生成条目
   `月亮 被 木星 遏制 目标 射手 后 天蝎 拱相 前 摩羯 冲相`（目标、
   包围星、`遏制`、目标星座、后/前相邻星座及对应相位中文名）；摘要为
   `遏制 N 条`；失败时返回带 `containment view` 上下文的错误。不依赖
   星历 provider、不修改 `Chart`、不改变既有视图字段。
3. 主程序在本命视图初始构建与每次重建后写入
   `WesternViewModel::containments`（失败打印 `遏制视图失败: …`）；
   只供只读 LAP 语义状态与测试使用。
4. LAP 新增只读 `state.containments`（摘要）与
   `state.containments_list`（条目连接文本）；本命视图缺失或失败时为
   空。
5. 本视图不含围困干预（另见 ADR-0367）、其他围攻口径、入相/出相、
   评分或页面；不改页面、盘种、布局、绘制或截图。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用 `containments(chart)`，
  核对 `summary`、逐条条目文本与 `entries_text`；太阳黄经为 NaN 的
  本命盘副本返回错误。
- 真实 LAP 读取 `state.containments` = `遏制 8 条`（首条
  `月亮 被 木星 遏制 目标 射手 后 天蝎 拱相 前 摩羯 冲相`）与
  `state.containments_list` 8 条；启动到读取完成约 7.99 秒。
- 应用测试专项 8.28 秒通过；三套构建、CTest 与文档校验按里程碑流程
  执行。

## 后果

- 应用可经 LAP 读取本命七古典行星的整宫遏制目标、包围星、目标星座、
  两侧星座与对应相位；每次本命视图重建计算一次（只读黄经，不调用
  星历），不进入每帧绘制；真实星历下启动到读取完成约 7.99 秒。
- 页面、盘种、视觉与截图不变；本视图不含围困干预、其他围攻口径、
  入相/出相、评分或页面。

## 来源与边界

- 遏制的目标/包围星集合、整宫光线落点、两侧星座判定与排序沿用
  [ADR-0236](0236-western-containment.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0367](0367-app-enclosure-intervention-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
