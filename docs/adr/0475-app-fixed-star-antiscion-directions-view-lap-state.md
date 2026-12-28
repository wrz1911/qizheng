# ADR-0475：应用固定恒星至映点与对映点主限语义视图及只读 LAP 状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternFixedStarAntiscionDirectionsViewModel`（`summary`/`entries`/
  `entries_text`）与
  `make_western_fixed_star_antiscion_directions_view_model(provider,
  chart, options = {}, star_options = {})`；`WesternViewModel` 追加可选
  `fixed_star_antiscion_directions`；`app/src/western_view_model.cpp` 实现；
  `app/src/main.cpp` 在本命视图初始与每次重建后构建并写入该字段（失败
  打印 `固定恒星映点主限视图失败` 并留空），新增只读 LAP
  `state.fixed_star_antiscion_directions` 与
  `state.fixed_star_antiscion_directions_list`；`app/tests/app_test.cpp`
  与真实 LAP 验证；不改既有固定恒星/主限视图与状态、页面、盘种、布局、
  绘制或截图
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、
  `README.md`、`AGENTS.md`；不新增领域算法、星历、数据文件、依赖或页面
- 承接：[ADR-0474](0474-western-primary-direction-fixed-stars-to-antiscia.md)
  的固定恒星至映点与对映点领域 API，以及与
  [ADR-0472](0472-app-fixed-star-midpoint-directions-view-lap-state.md)
  相同的固定恒星主限应用视图/只读 LAP 模式

## 背景

ADR-0474 已在 `qizheng_ephemeris` 提供
`primary_directions_from_fixed_stars_to_antiscia(provider, chart,
options, star_options)`（60 颗恒星 × 10 来源星 × 映点/对映点，最多
1200 条），但应用与 LAP 没有对应语义视图。本轮按既有固定恒星主限语义
视图模式接入，仅暴露只读 LAP 状态，不改变页面或视觉。

## 决定

1. 新增 `WesternFixedStarAntiscionDirectionsViewModel`（`summary`、
   `entries`、`entries_text`）与
   `make_western_fixed_star_antiscion_directions_view_model(provider,
   chart, options = {}, star_options = {})`；`WesternViewModel` 追加
   可选 `fixed_star_antiscion_directions`。
2. 视图以默认 `PrimaryDirectionOptions`（1°/年、365.2422 天/年、
   `InMundo`）与默认 `FixedStarPositionOptions` 调用领域 API；每条按
   `Achernar→太阳 映点 直接 123.456° 123.456 年 逆向 45.678° 45.678 年`
   拼接（恒星英文名、来源星中文曜名、映点/对映点名称、正逆弧与年数
   三位小数，逆向年数取非负）；`summary` 为
   `60 颗固定恒星 · 20 映点 · N 条主限方向`（10 来源星 × 映点/对映点）；
   `entries_text` 以 ` · ` 连接；计算失败时返回带
   `fixed star antiscion direction view` 上下文的错误。
3. 主程序在本命视图初始构建与每次重建后写入该字段；失败打印
   `固定恒星映点主限视图失败` 并留空；其他盘种为空。
4. LAP 新增只读 `state.fixed_star_antiscion_directions`（摘要）与
   `state.fixed_star_antiscion_directions_list`（列表，以 ` · ` 连接）；
   既有状态不变。
5. 不改变页面、盘种、布局、绘制或截图；不新增领域算法、星历、依赖或
   页面；不含十曜至恒星/映点、恒星的其余方向点、上升/中天映点、解释
   文本或页面。

## 验证

- `app/tests/app_test.cpp` 以桩 provider 独立调用
  `primary_directions_from_fixed_stars_to_antiscia`，按恒星英文名、来源星
  中文曜名、映点/对映点名称与三位小数拼装期望，核对 `entries`、
  `entries_text` 与 `summary`；零速率选项返回错误；`qizheng.app`
  通过。
- 真实 LAP 默认启动 7.94 秒，`state.fixed_star_antiscion_directions` 为
  `60 颗固定恒星 · 20 映点 · 1200 条主限方向`，列表 1200 条 67273 字符
  （首条 `Achernar→太阳 映点 直接 27.483° 27.483 年 逆向 27.483°
  27.483 年`）。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
