# ADR-0349：应用辅助点视图及只读 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternAuxiliaryPointViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternAuxiliaryPointViewModel> auxiliary_points`；新增
  `make_western_auxiliary_point_view_model(chart)`；
  `app/src/western_view_model.cpp` 调用 `auxiliary_points(chart)` 并经
  `auxiliary_point_name`、`zodiac_position`、`zodiac_sign_name` 生成
  文本；`app/src/main.cpp` 在本命视图初始构建与每次重建后填充该字段，
  并新增只读 LAP 状态 `state.auxiliary_points` 与
  `state.auxiliary_points_list`；`app/tests/app_test.cpp` 增加桩
  provider 测试；不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0215](0215-western-auxiliary-points.md) 的辅助点领域 API
  （宿命点、反宿命点、东升点、西降点；由 GAST、真黄赤交角与地点求
  主垂圈与黄道交点/赤道上升点，落宫按本命宫头；不调用星历），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “星体与点”节“这些点
  尚未进入 Chart、相位或现有盘面”的现状

## 背景

辅助点领域 API 已由 ADR-0215 提供：`auxiliary_points(chart)` 以
`chart.orientation.gast_deg` 与地点求地方视恒星时，宿命点取主垂圈与
黄道在西侧的交点、反宿命点为其 180° 对点，东升点取同一恒星时与真黄赤
交角下赤道处的上升点、西降点为其 180° 对点；结果按本命宫头判定落宫，
并保存在实际采用的地方视恒星时、真黄赤交角与纬度。应用侧只把四辅助点
作为主限方向点（ADR-0315），没有直接的应用视图或 LAP；缺口清单记为
尚未进入 `Chart`、相位或现有盘面。本轮沿用既有语义接入做法，只做辅助
点视图及只读 LAP 状态，不改变界面视觉；这些点仍不进入 `Chart`、相位
或现有盘面。

## 决定

1. 在应用视图模型新增 `WesternAuxiliaryPointViewModel`（`summary`、
   `points`、`points_text`），并在 `WesternViewModel` 中追加可选
   `auxiliary_points` 字段；其他盘种或失败时为空。
2. 新增 `make_western_auxiliary_point_view_model(chart)`：调用
   `auxiliary_points(chart)`；每条文本为 `宿命点 白羊 0°00′ 7宫`
   （辅助点中文名、星座/度数与落宫）；`summary` 为
   `4 个辅助点 · 地方视恒星时 60.250° · 真黄赤交角 23.438° · 纬度 0.000°`
   （地方视恒星时、真黄赤交角与纬度三位小数）；`points_text` 以
   ` · ` 连接；计算失败时返回带 `auxiliary points view` 上下文的错误。
3. 主程序在本命视图初始构建与每次输入重建后以本命盘调用上述函数并
   写入 `WesternViewModel::auxiliary_points`；不新增页面、选项或 UI。
4. LAP 新增两个只读语义状态：`state.auxiliary_points`（`summary`）与
   `state.auxiliary_points_list`（`points_text`）；视图不可用时为空；
   只读，不改变页面、盘种、布局或绘制。

## 验证

- `app/tests/app_test.cpp` 以桩 provider 的本命盘独立调用
  `auxiliary_points`，核对 `summary`（地方视恒星时/真黄赤交角/纬度）、
  4 条辅助点文本（名称、星座/度数、落宫）与 `points_text`；核对地点
  纬度 90° 返回错误。
- 真实 LAP 读取 `state.auxiliary_points` 得
  `4 个辅助点 · 地方视恒星时 60.250° · 真黄赤交角 23.438° · 纬度 0.000°`；
  `state.auxiliary_points_list` 得 `宿命点 白羊 0°00′ 7宫 · 反宿命点
  天秤 0°00′ 1宫 · 东升点 狮子 28°04′ 1宫 · 西降点 水瓶 28°04′ 7宫`。
  真实星历下启动到读取完成约 3.27 秒。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命 4 个辅助点的黄经星座/度数与落宫，以及采用的
  地方视恒星时、真黄赤交角与纬度；每次本命视图重建计算一次（只用
  `Chart` 的 `orientation`、地点与宫头），不进入每帧绘制；真实星历下
  启动到读取完成约 3.27 秒。
- 页面、盘种、视觉与截图不变；这些点仍不进入 `Chart`、相位或现有
  盘面；本视图不含真莉莉丝、近地点、其他小行星、相位或页面。

## 来源与边界

- 辅助点的定义、西侧分支、落宫与前提校验沿用
  [ADR-0215](0215-western-auxiliary-points.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
