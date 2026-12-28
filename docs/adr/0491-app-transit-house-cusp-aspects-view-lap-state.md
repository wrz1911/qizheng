# ADR-0491：应用流年宫头相位语义视图及只读 LAP 状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternTransitHouseCuspAspectViewModel`（`summary`/`aspects`/
  `aspects_text`）与
  `make_western_transit_house_cusp_aspect_view_model(provider, natal,
  transit_body, start_jd_tdb, end_jd_tdb, options = {})`；
  `WesternViewModel` 追加可选 `transit_house_cusp_aspects`；
  `app/src/western_view_model.cpp` 实现；`app/src/main.cpp` 在本命视图初始
  与每次重建后以流年太阳、本命 `request.jd_tdb` 起 365.2422 天调用并写入
  该字段（失败打印 `流年宫头相位视图失败` 并留空），新增只读 LAP
  `state.transit_house_cusp_aspects` 与
  `state.transit_house_cusp_aspects_list`；`app/tests/app_test.cpp` 与真实
  LAP 验证；不改既有相位/格局/流年视图与状态、页面、盘种、布局、绘制或
  截图
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域算法、星历、数据文件、依赖或页面
- 承接：[ADR-0490](0490-western-transit-house-cusp-aspect-search.md) 的
  `find_transit_house_cusp_aspects`，以及
  [ADR-0488](0488-app-transit-angle-aspects-view-lap-state.md) 的流年相位
  应用视图/只读 LAP 模式

## 背景

ADR-0490 已在 `qizheng` 核心提供 `find_transit_house_cusp_aspects`（单个
流年星体对本命十二宫头的精确相位范围搜索），但应用与 LAP 没有对应语义
视图。本轮按既有流年相位视图模式接入，仅暴露只读 LAP 状态，不改变页面
或视觉，也不改动交互式流年搜索面板。

## 决定

1. 新增 `WesternTransitHouseCuspAspectViewModel`（`summary`、`aspects`、
   `aspects_text`）与
   `make_western_transit_house_cusp_aspect_view_model(provider, natal,
   transit_body, start_jd_tdb, end_jd_tdb, options = {})`；
   `WesternViewModel` 追加可选 `transit_house_cusp_aspects`。
2. 视图以默认 `TransitSearchOptions`（步长 0.5 天、事件上限 1024、五主
   相位，次相位字段显式启用）调用 `find_transit_house_cusp_aspects`，
   每条行为 `<UT1 民用时间> UT1 <流年体中文名> <相位中文名> 第N宫头
   分离 X.XXX° 容许 Y.YYY°`；`summary` 为
   `流年 太阳 · 十二宫头 · N 条黄经相位`；`aspects_text` 以 ` · ` 连接；
   失败返回带 `transit house cusp aspect view` 上下文的错误。不修改
   `Chart`，不改变既有视图与页面，不含流年星体对本命上升/中天（由
   `find_transit_angle_aspects` 视图提供）、流年自身角度/宫位、流年星体
   之间相位或按容许度筛选。
3. 主程序在本命视图初始构建与每次重建后以 `Body::Sun`、本命
   `request.jd_tdb` 到 `+365.2422` 天调用视图并写入
   `WesternViewModel::transit_house_cusp_aspects`（失败打印
   `流年宫头相位视图失败` 并留空）；其他盘种或失败时为空。
4. LAP 新增只读 `state.transit_house_cusp_aspects`（摘要）与
   `state.transit_house_cusp_aspects_list`（以 ` · ` 连接的事件行）；
   不改变页面、盘种、布局、绘制、截图或交互式流年搜索面板（后者仍只
   搜索流年星体→本命十曜）。
5. 测试以测试本命盘独立调用 `find_transit_house_cusp_aspects` 拼装期望
   并与视图核对；启用半六合后与领域一致；步长 > 1 天、负容许度、
   `Body::Earth`、倒置区间与非有限宫头返回错误；真实 LAP 读取摘要与
   列表。

## 边界

不调用 `build_transit_chart`，不生成或修改 `Chart`；视图每次调用
`find_transit_house_cusp_aspects` 时会调用 provider；事件时间统一由 TDB
换算 UT1 再转民用日期。不新增星历、数据、依赖、页面或领域 API。

## 验证

- `app/tests/app_test.cpp`：测试本命盘、流年太阳与本命起 400 天独立调用
  `find_transit_house_cusp_aspects`，按 UT1 民用时间、流年体中文名、相位
  中文名、`第N宫头` 与三位小数拼装期望，核对 `aspects`/`aspects_text`/
  `summary`；启用 `semi_sextile_deg = 2.0` 后与领域一致并出现半六合；
  步长 > 1 天、负容许度、`Body::Earth`、倒置区间与非有限宫头返回错误；
  `qizheng.app` 8.46 秒通过。
- 真实 LAP：启动 8.52 秒，`state.transit_house_cusp_aspects` 为
  `流年 太阳 · 十二宫头 · 96 条黄经相位`，
  `state.transit_house_cusp_aspects_list` 为 5613 字符（首条 `2025-11-22
  08:04:00 UT1 太阳 六合 第2宫头 分离 60.000° 容许 0.000°`，含十二宫头
  条目）。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
