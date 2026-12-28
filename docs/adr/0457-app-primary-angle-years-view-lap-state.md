# ADR-0457：应用主限四角方向年数与符号 TDB 日期视图

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 的
  `WesternPrimaryDirectionsViewModel` 新增 `angle_years` 字段；
  `app/src/western_view_model.cpp` 在既有四角方向 40 条循环中，按传入
  `PrimaryDirectionOptions` 的 `arc_deg_per_year`/`year_days` 生成每条
  `日→中天 直接 X.XXX 年（JD N.NNN） 逆向 Y.YYY 年（JD M.MMM）` 文本
  （逆向年数取非负绝对值，两处 TDB 为领域给出的符号日期）；
  `app/src/main.cpp` 新增只读 LAP `state.primary_angle_years`；
  `app/tests/app_test.cpp` 与真实 LAP 验证；不改既有
  `angle_directions`/`rows`/`state.primary_angle_directions`/
  `state.primary_directions`、页面、盘种、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/WESTERN.md`、`README.md`、`AGENTS.md`；不新增
  领域算法、星历、数据文件、依赖或页面
- 承接：[ADR-0202](0202-western-primary-direction-arcs.md) 的
  `direct_years`/`direct_jd_tdb`、[ADR-0455](0455-western-primary-direction-time-key.md)
  的具名时间键与选项回显、[ADR-0456](0456-western-primary-direction-cardan-time-key.md)
  的 Cardan 时间键

## 背景

ADR-0455/0456 已让主限选项可按 Ptolemy、Naibod、Cardan 选择并在
`state.primary_direction_options` 回显，但应用的 `angle_directions` 仍只
显示弧度（`直接 176.448° 逆向 183.552°`），所选时间键不影响任何主限
文本；时间键换算后的年数与符号 TDB 日期没有进入视图或 LAP。本轮新增
并行的年数字段与只读状态，让时间键选择可直接观察。

## 决定

1. 在 `make_western_primary_directions_view_model` 的既有 40 条四角
   方向循环中，用 `PrimaryDirection::direct_years`、`direct_jd_tdb`、
   `converse_years`（取绝对值）与 `converse_jd_tdb` 生成
   `angle_years`，格式与 `angle_directions` 同序、同成员：
   `日→中天 直接 176.448 年（JD 2525446.812） 逆向 183.552 年（JD
   2393959.620）`，多条以 ` · ` 连接；数值三位小数。
2. `state.primary_angle_years` 以该字段作为只读 LAP 语义状态；主限视图
   不可用时为空。既有 `state.primary_angle_directions` 仍只显示弧度。
3. 该字段随传入的 `PrimaryDirectionOptions` 变化：默认 Ptolemy 1°/年、
   Naibod `360/365.2422` ≈ 0.9856473°/年、Cardan `59′12″` ≈
   0.9866667°/年；`year_days` 仍默认 365.2422。不改变既有弧值、方向族
   汇总、选项回显、页面或任何领域 API。

## 理由

弧与年数是两组信息：弧是几何量，年数与 TDB 符号日期才是时间键的产物。
把后者作为与弧文本并行的新字段，不破坏既有视图/状态消费方，又能让
用户与测试直接看到时间键的实际换算结果。

## 验证

- 应用测试：默认视图首条与领域 `primary_directions` 的
  `direct_years`/`direct_jd_tdb`/`converse_years`/`converse_jd_tdb` 独立
  格式化一致，`→` 数 40；Naibod 与 Cardan 视图的 `angle_years` 非空且与
  默认文本不同（`qizheng.app` 8.49 秒）；
- 真实 LAP：默认、`naibod`、`cardan` 三次启动，`state.primary_angle_years`
  均 40 条、2569 字符；首条分别为 `日→中天 直接 176.448 年（JD
  2525446.812） 逆向 183.552 年（JD 2393959.620）`、`179.018 年` 与
  `178.833 年`；三者首条不同；既有 `state.primary_directions` 仍 494 字符；
  非法 `mars` 退出 2；
- 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.app` 约 8.5 秒）；
  文档相对链接 0 缺失；`git diff --check` 与 LAP 冒烟通过。

## 来源与边界

- 主限弧/年与 TDB 符号日期的定义沿用 ADR-0202 与 ADR-0455/0456 的
  时间键；本轮只做应用视图字段与 LAP 只读状态，不新增领域公式或数据。
- 不实现主限页面、可选方向族筛选、时间键以外的动态/符号键，也不改变
  `state.primary_directions` 的汇总格式或既有测试期望。
