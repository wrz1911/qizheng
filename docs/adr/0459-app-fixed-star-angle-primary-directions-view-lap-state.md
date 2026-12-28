# ADR-0459：应用固定恒星至四角点主限语义视图及只读 LAP 状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternFixedStarAngleDirectionsViewModel`（`summary`/`entries`/
  `entries_text`）与
  `make_western_fixed_star_angle_directions_view_model(provider, chart,
  options = {}, star_options = {})`；`WesternViewModel` 追加可选
  `fixed_star_angle_directions`；`app/src/western_view_model.cpp` 实现；
  `app/src/main.cpp` 在本命视图初始与每次重建后构建并写入该字段（失败
  打印 `固定恒星四角主限视图失败` 并留空），新增只读 LAP
  `state.fixed_star_angle_directions` 与
  `state.fixed_star_angle_directions_list`；`app/tests/app_test.cpp` 与
  真实 LAP 验证；不改既有固定恒星视图/状态、主限汇总、页面、盘种、
  布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、
  `README.md`、`AGENTS.md`；不新增领域算法、星历、数据文件、依赖或页面
- 承接：[ADR-0458](0458-western-primary-direction-from-fixed-stars.md) 的
  固定恒星至四角点领域 API，以及
  [ADR-0330](0330-app-fixed-star-position-view-lap-state.md) 等固定恒星语义视图的
  应用与只读 LAP 做法

## 背景

ADR-0458 已在 `qizheng_ephemeris` 提供
`primary_directions_from_fixed_stars(provider, chart, options,
star_options)`，但应用与 LAP 仍只有十曜至恒星（入相/出相、合相接触）
等固定恒星视图，没有固定恒星至四角点主限的语义视图。本轮按既有固定
恒星视图模式接入，默认在本命视图自动构建，不加开关，不改视觉。

## 决定

1. 新增 `make_western_fixed_star_angle_directions_view_model(provider,
   chart, options = {}, star_options = {})`：调用领域
   `primary_directions_from_fixed_stars`，按领域顺序（恒星枚举序、目标
   枚举序）生成每条 `Achernar→中天 直接 324.431° 324.431 年 逆向
   35.569° 35.569 年`（恒星英文名、目标名称、正逆弧与按时间键换算的
   年数三位小数；逆向年数取非负）；`summary` 为 `60 颗固定恒星 · 4 角点 ·
   N 条主限方向`，`entries_text` 以 ` · ` 连接。失败时返回带
   `fixed star angle direction view` 上下文的错误。
2. `WesternViewModel` 追加可选 `fixed_star_angle_directions`；主程序在
   本命视图初始与每次重建后以默认 `PrimaryDirectionOptions`（1°/年、
   365.2422 天/年、`InMundo`）与默认 `FixedStarPositionOptions` 构建，
   失败打印 `固定恒星四角主限视图失败` 并留空。仅本命图标使用；其他
   盘种由既有盘种处理保持为空。
3. LAP 新增只读 `state.fixed_star_angle_directions`（摘要）与
   `state.fixed_star_angle_directions_list`（逐条文本）；视图不可用时
   均为空。既有 `state.fixed_star_phased_aspects` 等固定恒星状态、主限
   状态、页面、盘种、布局或绘制不变。
4. 不改领域算法、`Chart`、既有时间键/选项，不新增页面。

## 理由

领域 API 的时间键选项与恒星视位置口径需要由应用视图回显，用户才能看到
每条恒星至四角点的弧与年数；独立的视图字段/状态不改变既有 15 族主限
汇总与固定恒星视图，保持兼容。

## 验证

- 应用测试（`qizheng.app` 8.29 秒）：以测试本命盘独立调用领域
  `primary_directions_from_fixed_stars(provider, chart)`，按
  `fixed_star_name`/`primary_direction_target_name` 与三位小数独立拼装
  每条文本、`entries_text` 与摘要，逐条核对 `entries`/`entries_text`/
  `summary`；默认选项的 `arc_deg_per_year=0` 返回错误；
- 真实 LAP：默认启动 7.78 秒，
  `state.fixed_star_angle_directions` 为 `60 颗固定恒星 · 4 角点 · 240 条
  主限方向`，列表 240 条 13409 字符，首条 `Achernar→中天 直接 324.431°
  324.431 年 逆向 35.569° 35.569 年`；语义视图/状态无异常；
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接 0 缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 来源与边界

- 领域几何、恒星位置与时间键口径沿用 ADR-0458 与 ADR-0202；
- 应用视图与只读 LAP 模式沿用既有固定恒星语义视图（ADR-0330 等）；
- 本轮不实现页面绘图或交互、不把该方向族并入 15 族 `state.primary_directions`
  汇总，也不新增十曜至恒星、恒星之间或其他方向点视图。
