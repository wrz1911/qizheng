# ADR-0344：应用固定恒星与上升/中天入相/出相视图及只读 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternFixedStarAnglePhasedAspectViewModel`，并在 `WesternViewModel`
  中追加 `std::optional<WesternFixedStarAnglePhasedAspectViewModel>
  fixed_star_angle_phased_aspects`；新增
  `make_western_fixed_star_angle_phased_aspect_view_model(provider, chart,
  options)`；`app/src/western_view_model.cpp` 调用
  `fixed_star_angle_phased_aspects(provider, chart, options)` 并经
  `fixed_star_name`/`aspect_name`/`chart_point_name`/
  `aspect_application_name` 生成文本；`app/src/main.cpp` 在本命视图
  初始构建与每次重建后填充该字段，并新增只读 LAP 状态
  `state.fixed_star_angle_phased_aspects` 与
  `state.fixed_star_angle_phased_aspects_list`；
  `app/tests/app_test.cpp` 增加桩 provider 测试；不改变页面、盘种、
  菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0289](0289-western-fixed-star-angle-phased-aspects.md) 的
  固定恒星与上升/中天入相/出相领域 API（恒星速度 ±0.5 天中心差分，
  角点速度由地球定向与 `angles` 重算，默认 `AspectOrbs` 五项主相位
  容许度，位于 `qizheng_ephemeris`），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 20 域“恒星与上升/
  中天入相/出相尚未接入应用”的现状

## 背景

固定恒星与上升/中天的入相/出相领域 API 已由 ADR-0289 提供：
`fixed_star_angle_phased_aspects(provider, chart, options)` 对 60 颗
BSC5 子集恒星与上升、中天两个角点取每对最佳黄经相位（默认
`AspectOrbs` 五项主相位容许度），恒星视黄经速度由 ±0.5 天中心差分，
角点速度由 `earth_orientation`、`local_apparent_sidereal_time_deg` 与
`angles` 在 `jd_ut1`/`jd_tt ± 0.001` 天重算，按与 `phased_aspects`
相同的判定给出入相/出相。应用侧已有固定恒星与十曜入相/出相视图
（ADR-0342），但上升/中天入相/出相仍无应用视图，LAP 无法读取；第 20
域记为尚未接入。本轮沿用既有语义接入做法，只做固定恒星与上升/中天
入相/出相视图及只读 LAP 状态，不改变界面视觉；宫头入相/出相（ADR-0292）
与恒星之间入相/出相（ADR-0294）仍由各自领域 API 提供。

## 决定

1. 在应用视图模型新增 `WesternFixedStarAnglePhasedAspectViewModel`，
   并在 `WesternViewModel` 中追加可选
   `fixed_star_angle_phased_aspects` 字段；其他盘种或失败时为空。
2. 新增 `make_western_fixed_star_angle_phased_aspect_view_model(provider,
   chart, options)`：调用 `fixed_star_angle_phased_aspects(provider,
   chart, options)`；`options` 默认 `FixedStarAnglePhasedAspectOptions`
   （默认 `AspectOrbs` 五项主相位容许度）；每条文本为
   `Alcyone 刑相 上升 入相 分离 87.719° 容许 2.281°`（恒星英文名、
   相位中文名、角点中文名、入相/出相/无、实际角距与容许度三位小数）。
3. `summary` 为 `60 颗固定恒星 · 2 角点 · N 条入相出相相位`；
   `aspects_text` 以 ` · ` 连接；计算失败时返回带
   `fixed star angle phased aspect view` 上下文的错误，不静默跳过。
4. 主程序在本命视图初始构建与每次输入重建后以本命盘调用上述函数并
   写入 `WesternViewModel::fixed_star_angle_phased_aspects`；不新增页面、
   相位选择或选项 UI。
5. LAP 新增两个只读语义状态：
   `state.fixed_star_angle_phased_aspects`（`summary`）与
   `state.fixed_star_angle_phased_aspects_list`（`aspects_text`）；视图
   不可用时为空；只读，不改变页面、盘种、布局或绘制。

## 验证

- `app/tests/app_test.cpp` 以桩 provider 独立调用
  `fixed_star_angle_phased_aspects`，核对 `summary`、逐条文本（恒星
  英文名、相位中文名、角点中文名、入相/出相/无、实际角距与容许度）与
  `aspects_text`；核对 `conjunction_deg = -1.0` 的非法选项返回错误。
- 真实 LAP 读取 `state.fixed_star_angle_phased_aspects` 得
  `60 颗固定恒星 · 2 角点 · 41 条入相出相相位`；
  `state.fixed_star_angle_phased_aspects_list` 得 41 条（首条 `Alcyone
  刑相 上升 入相 分离 87.719° 容许 2.281°`，随后 `Alcyone 合相 中天
  出相 分离 1.967° 容许 1.967°` 等）；真实星历下启动到读取完成约 3.3
  秒。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命 60 颗固定恒星与上升/中天的入相/出相相位、
  实际角距与容许度；每次本命视图重建多调用一次
  `fixed_star_angle_phased_aspects`（每颗恒星 ±0.5 天中心差分与角点
  速度重算），只在视图重建时发生，不进入每帧绘制；真实星历下启动到
  读取完成约 3.3 秒。
- 页面、盘种、视觉与截图不变；宫头入相/出相、恒星之间入相/出相、
  恒星环与页面未接入；本视图不含十曜锚点、黄纬、落宫或解释文本。

## 来源与边界

- 固定恒星与上升/中天入相/出相的定义、恒星与角点速度口径、
  `AspectOrbs` 容许度、最佳相位选取与排序、错误校验沿用
  [ADR-0289](0289-western-fixed-star-angle-phased-aspects.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
