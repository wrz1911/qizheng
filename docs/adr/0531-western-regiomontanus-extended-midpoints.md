# ADR-0531：西洋 Regiomontanus 极球法十曜至扩展中点主限

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `PrimaryDirectionRegiomontanusExtendedMidpoint`、
  `PrimaryDirectionRegiomontanusExtendedMidpointSet` 与
  `primary_directions_to_extended_midpoints_regiomontanus(chart, options)`；
  `src/western.cpp` 复用内部 `regiomontanus_point_deg` 与
  `regiomontanus_w_deg`，以 `chart_midpoints_extended(chart)` 的 171 对
  中点（direct/opposite 共 342 个方向点）生成 3420 条正逆弧；
  `tests/western_test.cpp` 新增 40°N、南纬 −35°、`InZodiaco`、锚点与
  错误路径测试；同步 `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、
  `README.md`、`AGENTS.md`；不改既有 Placidus 扩展中点主限 API、`Chart`、
  应用或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据、页面或 LAP
- 关联：承接 [ADR-0522](0522-western-regiomontanus-primary-directions.md)
  的星体间 Regiomontanus 与
  [ADR-0530](0530-western-regiomontanus-midpoints.md) 的本命中点
  Regiomontanus；既有 Placidus 扩展中点主限见
  [ADR-0321](0321-western-primary-direction-extended-midpoints.md)

## 背景

Regiomontanus 极球法已覆盖星体间（90 条）、十二宫头（120 条）、
七赫尔墨斯点（70 条）、四辅助点（40 条）、十曜映点/对映点（200 条）、
十二宫头映点/对映点（240 条）、月球虚点（60 条）与本命中点（1320 条）；
十曜至扩展中点（19 锚点 171 对 × direct/opposite，10 星体，3420 条）
仍是 Placidus 专属方向点。本轮在同一角色约定下补充 Regiomontanus 版本：
星体为 significator、方向点为 promissor，方向点取
`chart_midpoints_extended(chart)` 的中点极点黄经并视为黄纬 0。

## 决定

1. 新增 `PrimaryDirectionRegiomontanusExtendedMidpoint` /
   `PrimaryDirectionRegiomontanusExtendedMidpointSet` 与独立函数
   `primary_directions_to_extended_midpoints_regiomontanus`，复用
   `PrimaryDirectionOptions` 的时间键与 `InMundo`/`InZodiaco` 口径；
   不改既有 `PrimaryDirectionExtendedMidpoint` 返回结构。
2. 方向点取 `chart_midpoints_extended(chart)` 的 171 对中点，每对取
   `direct_longitude_deg`（`opposite=false`）与
   `opposite_longitude_deg`（`opposite=true`），均视为黄纬 0；锚点为
   `ExtendedMidpointAnchor`（十曜、上升、中天与七赫尔墨斯点）；星体坐标
   按 `options.frame`（`InMundo` 用视黄纬，`InZodiaco` 黄纬视为 0）。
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
6. 结果固定 3420 条（10 × 171 × 2），按 `body`（`kBodyOrder`）、
   `chart_midpoints_extended` 的中点对顺序（`first < second`）、每对先
   `direct` 后 `opposite` 排列；
   `PrimaryDirectionRegiomontanusExtendedMidpointSet` 保存本命 TDB、
   `ramc_deg`、选项、`frame` 与 `directions`。
7. 先调用 `primary_directions(chart, options)`，再调用
   `chart_midpoints_extended(chart)`；342 个方向点黄经须有限，十曜与
   342 个点的位置圈极及对相关星体/点的斜升坐标须有定义，否则返回带
   `Regiomontanus primary directions to extended midpoints` 上下文的
   错误。
8. 验证：桩盘（40°N/30°E、GAST 100°、`Angles{100°,10°}`、30° 等宫
   宫头，十曜黄经 0°/45°/90°/135°/180°/225°/270°/315°/10°/100°，
   黄纬 0°/1°/−1°/2°/0°/−2°/1°/0°/3°/−3°）以独立“绝对极 + 东/西判定”
   公式逐对核对 3420 条正逆弧、年数与 TDB（1e-6°）；覆盖南纬 −35° 与
   `InZodiaco`；锚点：Sun→Sun/Moon 26.490093235°/331.927262155°
   （direct）、Sun→Sun/Fortune 32.427875616°/325.491622875°、
   Sun→Fortune/Spirit 116.761812135°/251.573090719°、
   Moon→Moon/Fortune 5.736382543°/354.277473452°、
   Pluto→Ascendant/Fortune 336.820612903°/22.437121128°；南纬 −35°
   Sun→Sun/Fortune 19.777494887°/341.464111500°、
   Sun→Fortune/Spirit 87.677412667°/270.220228599°、
   Pluto→Ascendant/Fortune 334.354607482°/26.406001202°；
   `InZodiaco` Moon→Moon/Fortune 6.297275594°/353.749253188°、
   Pluto→Ascendant/Fortune 335.459673715°/24.601714771°；`InZodiaco`
   （太阳黄纬须有限、其他星体黄纬为 NaN）按 0 重算不报错；非有限星体
   黄纬、非有限太阳黄纬（InZodiaco）、非有限上升/中天、非有限宫头、
   缺曜与零速率（含错误上下文）报错。
9. 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.27 秒、
   `qizheng.chart_jpl` 4.29 秒、`qizheng.app` 8.52 秒）；文档相对链接
   6611 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
10. 兼容性：只新增公开符号与函数，不改既有 Placidus 扩展中点主限 API、
    `Chart`、应用或 LAP；非既有人调用路径的行为不变。

## 参考

- ADR-0522/ADR-0525/ADR-0526/ADR-0527/ADR-0528/ADR-0529/ADR-0530 的
  Regiomontanus 极球法定义与内部极/斜升坐标公式。
- ADR-0321 的扩展中点主限角色与方向点前提。
- Rumen Kolev 的 Under-the-Pole 公开说明与 moira 主限几何公开实现
  （仅用于数学口径与开发期对照，未复制其代码、数据或字符串）。
