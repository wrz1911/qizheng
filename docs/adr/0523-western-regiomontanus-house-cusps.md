# ADR-0523：西洋 Regiomontanus 极球法宫头主限

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `PrimaryDirectionRegiomontanusCusp`、
  `PrimaryDirectionRegiomontanusCuspSet` 与
  `primary_directions_to_house_cusps_regiomontanus(chart, options)`；
  `src/western.cpp` 新增内部 `regiomontanus_point_deg`（黄道坐标到
  RA/δ/位置圈极），四角宫头复用 `primary_directions` 的角点结果，
  八个非角宫头按 Regiomontanus 极球法求正逆弧；`tests/western_test.cpp`
  新增北/南半球、`InZodiaco`、Naibod 时间键、锚点与错误路径测试；
  同步 `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不改既有 Placidus 宫头 API、`Chart`、应用或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据、页面或 LAP
- 关联：承接 [ADR-0522](0522-western-regiomontanus-primary-directions.md)
  的星体间 Regiomontanus 极球法；宫头角色与既有
  [ADR-0310](0310-western-primary-direction-house-cusps.md) 一致；
  Regiomontanus 定义参照 Rumen Kolev 的 Under-the-Pole 说明与公开
  几何实现（仅用于数学口径与开发期对照，未复制代码）

## 背景

ADR-0522 提供了十曜之间的 Regiomontanus 极球法主限（90 个有序对），
但缺口仍列有“十曜至十二宫头”。既有
`primary_directions_to_house_cusps` 只对非角宫头使用 Placidus 比例半日弧。
本轮在同一宫头口径上提供 Regiomontanus 极球法版本：四角宫头沿用角点
主限的通用 RA/OA/OD 结果，其余八个宫头用位置圈极与斜升坐标。

## 决定

1. 新增 `PrimaryDirectionRegiomontanusCusp` /
   `PrimaryDirectionRegiomontanusCuspSet` 与独立函数
   `primary_directions_to_house_cusps_regiomontanus`，复用
   `PrimaryDirectionOptions` 的时间键与 `InMundo`/`InZodiaco` 口径；
   不改既有 Placidus 宫头返回结构。
2. 四角宫头（1/4/7/10）直接取 `primary_directions` 的对应条目，
   不读取 `houses` 中这四个宫头的黄经；其余八个宫头读取
   `chart.houses.cusp_longitudes_deg[cusp-1]` 并视为黄纬 0。
3. 非角宫头的角色与既有宫头主限一致：星体为 significator、宫头为
   promissor。星体与宫头各自先按 `regiomontanus_point_deg` 求日期真
   赤道 RA/δ 与带符号位置圈极 `P = asin(Q_z/|Q|)`（`Q = S × X`，
   `S` 为南地平点），再求
   `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`。
4. 直接弧
   `normalize(W_{P_body}(cusp) − W_{P_body}(body))`；逆向弧
   `normalize(W_{P_cusp}(body) − W_{P_cusp}(cusp))`；两弧均在
   `[0,360)`，1e-9° 内视为 0；与 Placidus 不同，两弧不必互补；
   四角宫头的弧沿用 `primary_directions`，非零时正逆互补为 360°。
5. `direct_years` 非负、`converse_years` 非正（精确时均为 0）；
   `direct_jd_tdb`/`converse_jd_tdb` 按时间键选项映射。
6. 结果固定 120 条，按 `kBodyOrder` 排列星体、每个星体内按宫头编号
   1..12 排列。`InMundo` 需要星体黄纬有限且在 `[-90,90]`；`InZodiaco`
   只用黄经（黄纬视为 0，可为非有限值），宫头始终是黄道上的点。
7. 需要 `primary_directions` 的全部前提；非角宫头黄经须有限；星体与
   宫头的位置圈极及对相关星体/宫头的斜升坐标须有定义，否则返回带
   `Regiomontanus primary directions to house cusps` 上下文的错误。
   四角宫头黄经即使非有限也不读取。
8. 验证：桩盘（40°N/30°E、GAST 100°、RAMC 130°、30° 等宫宫头）四角
   条目与 `primary_directions` 一致；八个非角宫头以独立“绝对极 +
   东/西判定”公式逐对核对 120 条正逆弧、年数与 TDB（1e-6°）；锚点
   Sun→第 2 宫 109.699792845°/222.079576341°、Sun→第 11 宫
   23.807579151°/333.807173715°、Moon→第 3 宫
   321.964564090°/35.713080528°、Mercury→第 5 宫
   123.047799398°/235.439144312°、Mars→第 12 宫
   261.587800521°/104.560186473°、Jupiter→第 8 宫
   18.172370078°/341.748237636°、Saturn→第 6 宫
   225.598288903°/146.530207492°、Pluto→第 2 宫
   211.444734419°/111.780243747°；南纬 −35° 锚点与逐对核对；
   `InZodiaco` 逐对核对 Jupiter→第 8 宫
   21.058251512°/339.535213111° 并忽略非有限黄纬；Naibod 时间键
   核对年数/日期映射。
9. 错误路径：零速率、零年长、非法 `frame`、缺曜、非有限非角宫头、
   非有限星体黄纬、高纬 80°、南北地平点星体、天球极星体均返回错误；
   四角宫头黄经非有限时仍成功且不读取。
10. 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.18 秒、
    `qizheng.chart_jpl` 4.33 秒、`qizheng.app` 8.49 秒）；文档相对链接
    6558 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
11. 兼容性：只新增公开符号与函数，不改既有 Placidus 宫头 API、`Chart`、
    宫制、应用或 LAP；非既有人调用路径的行为不变。

## 参考

- Rumen Kolev, “What are the Primary Directions?”, Babylonian Astrology
  （公开说明：Regiomontanus 主限采用 Under the Pole，位置圈经过星体与
  地平南北点）。
- ADR-0522 的 Regiomontanus 星体间主限定义与本仓库内部极/斜升坐标公式。
- moira 开源主限几何实现（`moira/primary_directions/`）用于数学口径对照
  与开发期验证；未复制其代码、数据或字符串。
