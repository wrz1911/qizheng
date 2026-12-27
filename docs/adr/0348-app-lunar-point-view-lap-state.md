# ADR-0348：应用西洋交点与平/真莉莉丝视图及只读 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternLunarPointViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternLunarPointViewModel> lunar_points`；新增
  `make_western_lunar_point_view_model(provider, chart, node_model)`
  （默认 `NodeModel::TrueNode`）；`app/src/western_view_model.cpp` 调用
  `lunar_point_positions(provider, chart.request.jd_tdb, chart.houses,
  node_model)` 并经 `lunar_point_name`、`zodiac_position`、
  `zodiac_sign_name` 与速度格式化生成文本；`app/src/main.cpp` 在本命
  视图初始构建与每次重建后填充该字段，并新增只读 LAP 状态
  `state.lunar_points` 与 `state.lunar_points_list`；
  `app/tests/app_test.cpp` 增加桩 provider 测试；不改变页面、盘种、
  菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0158](0158-western-lunar-points.md) 的西洋交点与平莉莉丝
  领域 API 与 [ADR-0220](0220-western-true-lilith-and-perigee.md) 的
  真莉莉丝与平/真近地点扩展（`lunar_point_positions` 固定 6 点，速度
  由 TDB ±0.5 天中心差分，落宫按调用方提供的宫头），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “星体与点”节“这些点
  尚未进入 Chart、相位或现有盘面”的现状

## 背景

西洋交点与平/真莉莉丝领域 API 已由 ADR-0158 与 ADR-0220 提供：
`lunar_point_positions(provider, jd_tdb, houses, node_model)` 返回固定
顺序的 6 个虚点（北交点、南交点、平莉莉丝、真莉莉丝、平近地点、
真近地点），每个含黄经、±0.5 天中心差分速度、逆行标志、星座/度数与
落宫（按调用方提供的宫头判定）；南交点为所选北交点加 180°，近地点为
对应远地点加 180°。应用侧中文星盘与西洋盘面均未接入这些虚点，LAP
无法读取；缺口清单记为尚未进入 `Chart`、相位或现有盘面。本轮沿用
既有语义接入做法，只做交点与平/真莉莉丝视图及只读 LAP 状态，不改变
界面视觉；这些虚点仍不进入 `Chart`、相位或现有盘面。

## 决定

1. 在应用视图模型新增 `WesternLunarPointViewModel`（`summary`、
   `points`、`points_text`），并在 `WesternViewModel` 中追加可选
   `lunar_points` 字段；其他盘种或失败时为空。
2. 新增 `make_western_lunar_point_view_model(provider, chart, node_model)`
   （默认 `NodeModel::TrueNode`）：调用
   `lunar_point_positions(provider, chart.request.jd_tdb, chart.houses,
   node_model)`；每条文本为
   `北交点 双鱼 15°16′ 7宫 逆 0.24°/日`（虚点中文名、星座/度数、落宫、
   顺逆与速度两位小数）；`summary` 为 `6 个日月虚点 · 真交点`
   （`MeanNode` 时为 `平交点`）；`points_text` 以 ` · ` 连接；计算失败
   时返回带 `lunar points view` 上下文的错误，不静默跳过。
3. 主程序在本命视图初始构建与每次输入重建后以本命盘调用上述函数并
   写入 `WesternViewModel::lunar_points`；节点模型显式采用
   `NodeModel::TrueNode`（与应用主限方向汇总一致），不新增页内选择器。
4. LAP 新增两个只读语义状态：`state.lunar_points`（`summary`）与
   `state.lunar_points_list`（`points_text`）；视图不可用时为空；只读，
   不改变页面、盘种、布局或绘制。

## 验证

- `app/tests/app_test.cpp` 以桩 provider 独立调用
  `lunar_point_positions`，核对 `summary`、6 条虚点文本（名称、星座/
  度数、落宫、顺逆与速度）与 `points_text`；核对非有限 `jd_tdb` 返回
  错误。
- 真实 LAP 读取 `state.lunar_points` 得 `6 个日月虚点 · 真交点`；
  `state.lunar_points_list` 得 6 条：`北交点 双鱼 15°16′ 7宫 逆
  0.24°/日`、`南交点 处女 15°16′ 1宫 逆 0.24°/日`、`莉莉丝 天蝎
  26°39′ 3宫 顺 0.11°/日`、`真莉莉丝 天蝎 29°08′ 3宫 顺 3.33°/日`、
  `近地点 金牛 26°39′ 9宫 顺 0.11°/日`、`真近地点 金牛 29°08′ 9宫
  顺 3.33°/日`。真实星历下启动到读取完成约 3.3 秒。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命 6 个西洋虚点（北/南交点、平/真莉莉丝、平/真
  近地点）的星座/度数、落宫与速度；每次本命视图重建多调用一次
  `lunar_point_positions`（含 ±0.5 天中心差分），只在视图重建时发生，
  不进入每帧绘制；真实星历下启动到读取完成约 3.3 秒。
- 页面、盘种、视觉与截图不变；这些虚点仍不进入 `Chart`、相位或现有
  盘面；本视图不含相位、其他虚点或解释文本；节点模型固定为真交点，
  平交点或自定义节点模型可由领域 API 或后续 UI 显式调用。

## 来源与边界

- 西洋交点与平/真莉莉丝的定义、6 点顺序、速度与落宫口径沿用
  [ADR-0158](0158-western-lunar-points.md) 与
  [ADR-0220](0220-western-true-lilith-and-perigee.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
