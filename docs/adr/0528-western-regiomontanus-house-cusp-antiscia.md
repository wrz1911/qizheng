# ADR-0528：西洋 Regiomontanus 极球法十二宫头映点与对映点主限

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `PrimaryDirectionRegiomontanusHouseCuspAntiscion`、
  `PrimaryDirectionRegiomontanusHouseCuspAntiscionSet` 与
  `primary_directions_to_house_cusp_antiscia_regiomontanus(chart, options)`；
  `src/western.cpp` 复用内部 `regiomontanus_point_deg` 与
  `regiomontanus_w_deg`，以 `house_cusp_antiscia(chart)` 的 24 个方向点
  生成 240 条正逆弧；`tests/western_test.cpp` 新增 40°N、南纬 −35°、
  `InZodiaco`、锚点与错误路径测试；同步 `docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改既有
  Placidus 宫头映点主限 API、`Chart`、应用或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据、页面或 LAP
- 关联：承接 [ADR-0522](0522-western-regiomontanus-primary-directions.md)
  的星体间 Regiomontanus 与
  [ADR-0527](0527-western-regiomontanus-antiscia.md) 的映点 Regiomontanus；
  既有 Placidus 宫头映点主限见
  [ADR-0433](0433-western-primary-direction-house-cusp-antiscia.md)

## 背景

Regiomontanus 极球法已覆盖星体间（90 条）、十二宫头（120 条）、
七赫尔墨斯点（70 条）、四辅助点（40 条）与十曜映点/对映点（200 条）；
十二宫头映点与对映点（12 宫头 × 2 类 × 10 星体 = 240 条）仍是
Placidus 专属方向点。本轮在同一角色约定下补充 Regiomontanus 版本：
星体为 significator、方向点为 promissor，方向点取
`house_cusp_antiscia(chart)` 的 24 个方向点黄经并视为黄纬 0。

## 决定

1. 新增 `PrimaryDirectionRegiomontanusHouseCuspAntiscion` /
   `PrimaryDirectionRegiomontanusHouseCuspAntiscionSet` 与独立函数
   `primary_directions_to_house_cusp_antiscia_regiomontanus`，复用
   `PrimaryDirectionOptions` 的时间键与 `InMundo`/`InZodiaco` 口径；
   不改既有 `PrimaryDirectionHouseCuspAntiscion` 返回结构。
2. 方向点取 `house_cusp_antiscia(chart)` 的十二宫头（1..12）映点与
   对映点黄经（共 24 个），视为黄纬 0；星体坐标按 `options.frame`。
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
6. 结果固定 240 条，按 `body`（`kBodyOrder`）→`house`（1..12）→`kind`
   （映点、对映点）排列；`InMundo` 需要星体黄纬有限且在 `[-90,90]`，
   `InZodiaco` 只用黄经（黄纬视为 0，可为非有限值）。
7. 先调用 `primary_directions(chart, options)`，再调用
   `house_cusp_antiscia(chart)`（十二宫头有限并覆盖全部映点/对映点）；
   24 个方向点黄经须有限，十曜与 24 个点的位置圈极及对相关星体/点的
   斜升坐标须有定义，否则返回带
   `Regiomontanus primary directions to house cusp antiscia` 上下文的错误。
8. 验证：桩盘（40°N/30°E、GAST 100°、RAMC 130°、30° 等宫宫头）以独立
   “绝对极 + 东/西判定”公式逐对核对 240 条正逆弧、年数与 TDB
   （1e-6°）；锚点 Sun→第1宫映点 180°/180°、Sun→第1宫对映点 0°/0°、
   Moon→第2宫映点 124.178900424°/235.821099576°、Mars→第5宫对映点
   111.455924500°/212.567713189°、Pluto→第1宫映点
   258.511631746°/108.640680050°、Jupiter→第8宫对映点 0°/0°、
   Mercury→第3宫映点 63.193570158°/295.376718644°、Pluto→第12宫映点
   291.084638050°/76.932774706°；南纬 −35° 与 `InZodiaco` 逐对核对；
   `InZodiaco` 锚点 Mars→第5宫对映点 111.960770390°/214.368603781°、
   Pluto→第12宫映点 292.377387594°/73.608216305°；非有限星体黄纬、
   非有限宫头、缺曜与零速率报错。
9. 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.17 秒、
   `qizheng.chart_jpl` 4.54 秒、`qizheng.app` 8.53 秒）；文档相对链接
   6590 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
10. 兼容性：只新增公开符号与函数，不改既有 Placidus 宫头映点主限 API、
    `Chart`、应用或 LAP；非既有人调用路径的行为不变。

## 参考

- ADR-0522/ADR-0527 的 Regiomontanus 极球法定义与内部极/斜升坐标公式。
- ADR-0433 的宫头映点/对映点主限角色与方向点前提。
- Rumen Kolev 的 Under-the-Pole 公开说明与 moira 主限几何公开实现
  （仅用于数学口径与开发期对照，未复制其代码、数据或字符串）。
