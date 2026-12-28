# ADR-0529：西洋 Regiomontanus 极球法十曜至六月球虚点主限

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `PrimaryDirectionRegiomontanusLunarPoint`、
  `PrimaryDirectionRegiomontanusLunarPointSet` 与
  `primary_directions_to_lunar_points_regiomontanus(provider, chart,
  node_model, options)`；`src/western.cpp` 复用内部
  `regiomontanus_point_deg` 与 `regiomontanus_w_deg`，以
  `lunar_point_positions(...)` 的 6 个方向点生成 60 条正逆弧；
  `tests/western_test.cpp` 新增 40°N、南纬 −35°、`InZodiaco`、
  `NodeModel::TrueNode`/`MeanNode` 与错误路径测试；同步 `docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改既有 Placidus
  月球虚点主限 API、`Chart`、应用或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据、页面或 LAP
- 关联：承接 [ADR-0522](0522-western-regiomontanus-primary-directions.md)
  的星体间 Regiomontanus 与
  [ADR-0528](0528-western-regiomontanus-house-cusp-antiscia.md) 的宫头映点
  Regiomontanus；既有 Placidus 月球虚点主限见
  [ADR-0316](0316-western-primary-direction-lunar-points.md)

## 背景

Regiomontanus 极球法已覆盖星体间（90 条）、十二宫头（120 条）、
七赫尔墨斯点（70 条）、四辅助点（40 条）、十曜映点/对映点（200 条）与
十二宫头映点/对映点（240 条）；十曜至北交点、南交点、平莉莉丝、真莉莉丝、
平近地点与真近地点（6 个方向点，60 条）仍是 Placidus 专属方向点。本轮在
同一角色约定下补充 Regiomontanus 版本：星体为 significator、方向点为
promissor，方向点取 `lunar_point_positions(provider,
chart.request.jd_tdb, chart.houses, node_model)` 的六个黄经并视为黄纬 0。

## 决定

1. 新增 `PrimaryDirectionRegiomontanusLunarPoint` /
   `PrimaryDirectionRegiomontanusLunarPointSet` 与独立函数
   `primary_directions_to_lunar_points_regiomontanus(provider, chart,
   node_model, options)`，复用 `PrimaryDirectionOptions` 的时间键与
   `InMundo`/`InZodiaco` 口径；不改既有
   `PrimaryDirectionLunarPoint` 返回结构。
2. 方向点取 `lunar_point_positions` 的六点黄经（北交点、南交点、平莉莉丝、
   真莉莉丝、平近地点、真近地点），视为黄纬 0；星体坐标按
   `options.frame`（`InMundo` 用视黄纬，`InZodiaco` 黄纬视为 0）。
3. 星体与点各自先求位置圈的带符号极高度
   `P = asin(Q_z/|Q|)`（`Q = S × X`，`S` 为南地平点），再以
   `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))` 求弧。
4. 直接弧
   `normalize(W_{P_body}(point) − W_{P_body}(body))`；逆向弧
   `normalize(W_{P_point}(body) − W_{P_point}(point))`；两弧均在
   `[0,360)`，1e-9° 内视为 0；与 Placidus 比例半日弧不同，两弧不必
   互补。
5. `direct_years` 非负、`converse_years` 非正（精确时均为 0）；
   `direct_jd_tdb`/`converse_jd_tdb` 按时间键选项映射。
6. 结果固定 60 条，按 `body`（`kBodyOrder`）→`point`（`LunarPointKind`
   顺序：北交点、南交点、平莉莉丝、真莉莉丝、平近地点、真近地点）
   排列；`PrimaryDirectionRegiomontanusLunarPointSet` 保存本命 TDB、
   `ramc_deg`、选项、`frame`、`node_model` 与 `directions`。
7. 先调用 `primary_directions(chart, options)`，再调用
   `lunar_point_positions(provider, chart.request.jd_tdb, chart.houses,
   node_model)`；六点黄经须有限，十曜与六点的位置圈极及对相关星体/点的
   斜升坐标须有定义，否则返回带
   `Regiomontanus primary directions to lunar points` 上下文的错误。
8. 验证：桩盘（40°N/30°E、GAST 100°、RAMC 130°、30° 等宫宫头，十曜黄经
   12°/48°/77°/104°/151°/188°/219°/253°/291°/333°）以独立
   “绝对极 + 东/西判定”公式逐对核对 60 条正逆弧、年数与 TDB（1e-6°）；
   覆盖 `NodeModel::TrueNode`、`NodeModel::MeanNode`、南纬 −35° 与
   `InZodiaco`（MeanNode）；锚点：TrueNode 太阳→北交点
   327.375024027°/29.526424480°、月亮→平莉莉丝
   158.043661187°/142.060797085°、火星→真近地点 271.936934274°/77.258609398°、
   Pluto→南交点 196.617440471°/175.312471514°；MeanNode 太阳→北交点
   326.237552564°/30.428695711°、Pluto→南交点
   195.867869391°/176.158084877°；南纬 −35° 太阳→真莉莉丝
   254.034142997°/141.927823290°、Jupiter→北交点
   158.500880906°/199.751982713°；`InZodiaco`（MeanNode）太阳→真莉莉丝
   215.925686597°/105.362256689°、Jupiter→北交点
   160.413621226°/203.138312081°、Pluto→南交点
   195.813797250°/176.961515787°；`InZodiaco` 下十曜黄纬为 NaN 按 0
   重算不报错；provider 失败、非有限虚点黄经、零速率（含错误上下文）与
   缺曜报错。
9. 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.26 秒、
   `qizheng.chart_jpl` 4.30 秒、`qizheng.app` 8.50 秒）；文档相对链接
   6597 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
10. 兼容性：只新增公开符号与函数，不改既有 Placidus 月球虚点主限 API、
    `Chart`、应用或 LAP；非既有人调用路径的行为不变。

## 参考

- ADR-0522/ADR-0525/ADR-0526/ADR-0527/ADR-0528 的 Regiomontanus 极球法
  定义与内部极/斜升坐标公式。
- ADR-0316 的月球虚点主限角色与方向点前提。
- Rumen Kolev 的 Under-the-Pole 公开说明与 moira 主限几何公开实现
  （仅用于数学口径与开发期对照，未复制其代码、数据或字符串）。
