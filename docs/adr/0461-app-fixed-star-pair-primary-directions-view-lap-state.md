# ADR-0461：应用固定恒星之间主限语义视图及只读 LAP 状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternFixedStarPairDirectionsViewModel`（`summary`/`entries`/
  `entries_text`）与
  `make_western_fixed_star_pair_directions_view_model(provider, chart,
  options = {}, star_options = {})`；`WesternViewModel` 追加可选
  `fixed_star_pair_directions`；`app/src/western_view_model.cpp` 实现；
  `app/src/main.cpp` 在本命视图初始与每次重建后构建并写入该字段（失败
  打印 `固定恒星之间主限视图失败` 并留空），新增只读 LAP
  `state.fixed_star_pair_directions` 与
  `state.fixed_star_pair_directions_list`；`app/tests/app_test.cpp` 与
  真实 LAP 验证；不改既有固定恒星/主限视图与状态、页面、盘种、布局、
  绘制或截图
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、
  `README.md`、`AGENTS.md`；不新增领域算法、星历、数据文件、依赖或页面
- 承接：[ADR-0460](0460-western-primary-direction-between-fixed-stars.md)
  的固定恒星之间主限领域 API，以及
  [ADR-0459](0459-app-fixed-star-angle-primary-directions-view-lap-state.md)
  的固定恒星主限应用视图/只读 LAP 模式

## 背景

ADR-0460 已在 `qizheng_ephemeris` 提供
`primary_directions_between_fixed_stars(provider, chart, options,
star_options)`（最多 3540 条有序恒星对），但应用与 LAP 只有恒星至四角点
主限视图，没有恒星之间主限的语义视图。本轮按既有固定恒星视图模式接入，
默认在本命视图自动构建，不加开关，不改视觉。

## 决定

1. 新增 `make_western_fixed_star_pair_directions_view_model(provider,
   chart, options = {}, star_options = {})`：调用领域
   `primary_directions_between_fixed_stars`，按领域顺序（significator
   枚举序、promissor 枚举序、跳过同一恒星）生成每条
   `Achernar→Acubens 直接 39.159° 39.159 年 逆向 39.159° 39.159 年`
   （恒星英文名、正逆弧与按时间键换算的年数三位小数；逆向年数取非负）；
   `summary` 为 `60 颗固定恒星 · N 条主限弧`，`entries_text` 以 ` · `
   连接。失败时返回带 `fixed star pair direction view` 上下文的错误。
2. `WesternViewModel` 追加可选 `fixed_star_pair_directions`；主程序在本命
   视图初始与每次重建后以默认 `PrimaryDirectionOptions`（1°/年、365.2422
   天/年、`InMundo`）与默认 `FixedStarPositionOptions` 构建，失败打印
   `固定恒星之间主限视图失败` 并留空；仅本命图使用，其他盘种保持为空。
3. LAP 新增只读 `state.fixed_star_pair_directions`（摘要）与
   `state.fixed_star_pair_directions_list`（逐条文本）；视图不可用时均为空。
   既有 `state.fixed_star_angle_directions` 等固定恒星状态、主限状态、
   页面、盘种、布局或绘制不变。
4. 不改领域算法、`Chart`、既有时间键/选项，不新增页面。

## 理由

领域 API 的有序恒星对、正逆弧与时间键年数需要由应用视图回显；独立视图
字段/状态不改变既有固定恒星视图与 15 族主限汇总，保持兼容。

## 验证

- 应用测试（`qizheng.app` 8.23 秒）：以桩 provider 与领域
  `primary_directions_between_fixed_stars` 独立拼装核对每条
  `entries`、`entries_text` 与 `60 颗固定恒星 · N 条主限弧` 摘要；零速率
  选项返回错误；
- 真实 LAP：默认启动 7.97 秒，`state.fixed_star_pair_directions` 为
  `60 颗固定恒星 · 3540 条主限弧`，列表 3540 条 202671 字符，首条
  `Achernar→Acubens 直接 39.159° 39.159 年 逆向 39.159° 39.159 年`；
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接 0 缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 来源与边界

- 领域几何、恒星位置与时间键口径沿用 ADR-0460 与 ADR-0202；
- 应用视图与只读 LAP 模式沿用 ADR-0459 等固定恒星语义视图；
- 本轮不实现页面绘图/交互，也不新增十曜至恒星、恒星至四角点或其他
  方向点的视图。
