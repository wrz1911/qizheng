# ADR-0527：西洋 Regiomontanus 极球法十曜映点与对映点主限

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `PrimaryDirectionRegiomontanusAntiscionPoint`、
  `PrimaryDirectionRegiomontanusAntiscionPointSet` 与
  `primary_directions_to_antiscia_regiomontanus(chart, options)`；
  `src/western.cpp` 复用内部 `regiomontanus_point_deg` 与
  `regiomontanus_w_deg`，以 `antiscion_positions(chart)` 的 20 个方向点
  生成 200 条正逆弧；`tests/western_test.cpp` 新增 40°N、南纬 −35°、
  `InZodiaco`、锚点与错误路径测试；同步 `docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改既有
  Placidus 映点主限 API、`Chart`、应用或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据、页面或 LAP
- 关联：承接 [ADR-0522](0522-western-regiomontanus-primary-directions.md)
  的星体间 Regiomontanus；既有 Placidus 映点主限见
  [ADR-0426](0426-western-primary-direction-antiscia.md)

## 背景

Regiomontanus 极球法已覆盖星体间（90 条）、十二宫头（120 条）、
七赫尔墨斯点（70 条）与四辅助点（40 条）；十曜映点/对映点仍是
Placidus 专属方向点。本轮在同一角色约定下补充 Regiomontanus 版本：
星体为 significator、方向点为 promissor，方向点取
`antiscion_positions(chart)` 中十曜来源的映点与对映点黄经并视为黄纬 0。

## 决定

1. 新增 `PrimaryDirectionRegiomontanusAntiscionPoint` /
   `PrimaryDirectionRegiomontanusAntiscionPointSet` 与独立函数
   `primary_directions_to_antiscia_regiomontanus`，复用
   `PrimaryDirectionOptions` 的时间键与 `InMundo`/`InZodiaco` 口径；
   不改既有 `PrimaryDirectionAntiscionPoint` 返回结构。
2. 方向点取 `antiscion_positions(chart)` 的十曜映点与对映点黄经（共
   20 个），视为黄纬 0；星体坐标按 `options.frame`。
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
6. 结果固定 200 条（含星体到自身映点与对映点），按 `body`
   （`kBodyOrder`）、`source`（`kBodyOrder`）、`kind`（映点、对映点）
   排列；`InMundo` 需要星体黄纬有限且在 `[-90,90]`，`InZodiaco` 只用
   黄经（黄纬视为 0，可为非有限值）。
7. 先调用 `primary_directions(chart, options)`，再调用
   `antiscion_positions(chart)`；20 个方向点黄经须有限，十曜与 20 个点
   的位置圈极及对相关星体/点的斜升坐标须有定义，否则返回带
   `Regiomontanus primary directions to antiscia` 上下文的错误。
8. 验证：桩盘（40°N/30°E、GAST 100°、RAMC 130°）以独立“绝对极 +
   东/西判定”公式逐对核对 200 条正逆弧、年数与 TDB（1e-6°）；锚点
   Sun→Sun 映点 180°/180°、Sun→Sun 对映点 0°/0°、Moon→Mercury 映点
   102.392084635°/264.907536087°、Mars→Jupiter 对映点
   82.269697446°/244.230744913°、Pluto→Sun 映点
   258.511631746°/108.640680050°、Jupiter→Saturn 对映点
   31.076382474°/324.593898787°、Mercury→Venus 映点
   33.783447546°/326.699831489°；南纬 −35° 与 `InZodiaco` 逐对核对；
   `InZodiaco` 锚点 Mars→Jupiter 对映点 82.874333878°/246.555900337°、
   Pluto→Sun 映点 259.636405883°/106.181590029°；非有限星体黄纬、
   非有限宫头、缺曜与零速率报错。
9. 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.18 秒、
   `qizheng.chart_jpl` 4.26 秒、`qizheng.app` 8.55 秒）；文档相对链接
   6583 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
10. 兼容性：只新增公开符号与函数，不改既有 Placidus 映点主限 API、
    `Chart`、应用或 LAP；非既有人调用路径的行为不变。

## 参考

- ADR-0522/ADR-0525 的 Regiomontanus 极球法定义与内部极/斜升坐标公式。
- ADR-0426 的映点/对映点主限角色与方向点前提。
- Rumen Kolev 的 Under-the-Pole 公开说明与 moira 主限几何公开实现
  （仅用于数学口径与开发期对照，未复制其代码、数据或字符串）。
