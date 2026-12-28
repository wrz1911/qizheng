# ADR-0526：西洋 Regiomontanus 极球法四辅助点主限

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `PrimaryDirectionRegiomontanusAuxiliaryPoint`、
  `PrimaryDirectionRegiomontanusAuxiliaryPointSet` 与
  `primary_directions_to_auxiliary_points_regiomontanus(chart, options)`；
  `src/western.cpp` 复用内部 `regiomontanus_point_deg` 与
  `regiomontanus_w_deg`，以 `auxiliary_points(chart)` 的四个黄经为方向点
  生成 40 条正逆弧；`tests/western_test.cpp` 新增 40°N、南纬 −35°、
  `InZodiaco`、锚点与错误路径测试；同步 `docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改既有
  Placidus 四辅助点主限 API、`Chart`、应用或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据、页面或 LAP
- 关联：承接 [ADR-0522](0522-western-regiomontanus-primary-directions.md)
  的星体间 Regiomontanus 与
  [ADR-0525](0525-western-regiomontanus-hermetic-lots.md) 的七赫尔墨斯点
  Regiomontanus；既有 Placidus 四辅助点主限见
  [ADR-0315](0315-western-primary-direction-auxiliary-points.md)

## 背景

Regiomontanus 极球法已覆盖星体间（90 条）、十二宫头（120 条）与
七赫尔墨斯点（70 条），但宿命点、反宿命点、东升点与西降点仍是
Placidus 专属方向点。本轮在同一角色约定下补充 Regiomontanus 版本：
星体为 significator、方向点为 promissor，方向点取
`auxiliary_points(chart)` 的黄经并视为黄纬 0。

## 决定

1. 新增 `PrimaryDirectionRegiomontanusAuxiliaryPoint` /
   `PrimaryDirectionRegiomontanusAuxiliaryPointSet` 与独立函数
   `primary_directions_to_auxiliary_points_regiomontanus`，复用
   `PrimaryDirectionOptions` 的时间键与 `InMundo`/`InZodiaco` 口径；
   不改既有 `PrimaryDirectionAuxiliaryPoint` 返回结构。
2. 方向点取 `auxiliary_points(chart)` 的四个黄经（宿命点、反宿命点、
   东升点、西降点），视为黄纬 0；星体坐标按 `options.frame`
   （`InMundo` 用视黄纬、`InZodiaco` 黄纬视为 0）。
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
6. 结果固定 40 条，按 `kBodyOrder` 排列星体、每个星体内按
   `AuxiliaryPointKind` 顺序（宿命点、反宿命点、东升点、西降点）排列。
   `InMundo` 需要星体黄纬有限且在 `[-90,90]`；`InZodiaco` 只用黄经
   （黄纬视为 0，可为非有限值）。
7. 先调用 `primary_directions(chart, options)`，再调用
   `auxiliary_points(chart)`（GAST、真黄赤交角、地点与有限宫头；宿命点
   在主垂圈交点恰落天顶/天底时报错）；四点黄经须有限，十曜与四点的
   位置圈极及对相关星体/点的斜升坐标须有定义，否则返回带
   `Regiomontanus primary directions to auxiliary points` 上下文的错误。
8. 验证：桩盘（40°N/30°E、GAST 100°、RAMC 130°）以独立“绝对极 +
   东/西判定”公式逐对核对 40 条正逆弧、年数与 TDB（1e-6°）；锚点
   Sun→宿命点 83.856514882°/276.871253798°、Sun→反宿命点
   233.738039412°/96.871253798°、Sun→东升点
   209.680696768°/126.838318766°、Sun→西降点
   50.319303232°/306.838318766°、Jupiter→西降点
   246.727077091°/108.472415174°、Pluto→东升点
   304.920438126°/60.810281451°；南纬 −35° 与 `InZodiaco` 逐对核对；
   `InZodiaco` 锚点 Mercury→宿命点 12.542982109°/347.676054981°、
   Pluto→东升点 306.276584702°/57.585059944°；非有限星体黄纬、非有限
   宫头、缺曜与零速率报错。
9. 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.19 秒、
   `qizheng.chart_jpl` 4.03 秒、`qizheng.app` 8.23 秒）；文档相对链接
   6577 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
10. 兼容性：只新增公开符号与函数，不改既有 Placidus 四辅助点主限 API、
    `Chart`、应用或 LAP；非既有人调用路径的行为不变。

## 参考

- ADR-0522/ADR-0525 的 Regiomontanus 极球法定义与内部极/斜升坐标公式。
- ADR-0315 的四辅助点主限角色与方向点前提。
- Rumen Kolev 的 Under-the-Pole 公开说明与 moira 主限几何公开实现
  （仅用于数学口径与开发期对照，未复制其代码、数据或字符串）。
