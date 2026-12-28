# ADR-0525：西洋 Regiomontanus 极球法七赫尔墨斯点主限

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `PrimaryDirectionRegiomontanusLot`、
  `PrimaryDirectionRegiomontanusLotSet` 与
  `primary_directions_to_hermetic_lots_regiomontanus(chart, options)`；
  `src/western.cpp` 复用内部 `regiomontanus_point_deg` 与
  `regiomontanus_w_deg`，以 `hermetic_lots(chart)` 的七点黄经为方向点
  生成 70 条正逆弧；`tests/western_test.cpp` 新增 40°N、南纬 −35°、
  `InZodiaco`、锚点与错误路径测试；同步 `docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改既有
  Placidus 七点主限 API、`Chart`、应用或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据、页面或 LAP
- 关联：承接 [ADR-0522](0522-western-regiomontanus-primary-directions.md)
  的星体间 Regiomontanus 与
  [ADR-0523](0523-western-regiomontanus-house-cusps.md) 的宫头
  Regiomontanus；既有 Placidus 七点主限见
  [ADR-0314](0314-western-primary-direction-hermetic-lots.md)

## 背景

Regiomontanus 极球法已覆盖星体间（90 条）与十二宫头（120 条），但
七赫尔墨斯点（福、精神、爱欲、必然、勇气、胜利、复仇）仍是 Placidus
专属方向点。本轮在同一角色约定下补充 Regiomontanus 版本：星体为
significator、方向点为 promissor，方向点取 `hermetic_lots(chart)` 的
黄经并视为黄纬 0。

## 决定

1. 新增 `PrimaryDirectionRegiomontanusLot` /
   `PrimaryDirectionRegiomontanusLotSet` 与独立函数
   `primary_directions_to_hermetic_lots_regiomontanus`，复用
   `PrimaryDirectionOptions` 的时间键与 `InMundo`/`InZodiaco` 口径；
   不改既有 `PrimaryDirectionLot` 返回结构。
2. 方向点取 `hermetic_lots(chart)` 的七个黄经，视为黄纬 0；星体坐标
   按 `options.frame`（`InMundo` 用视黄纬、`InZodiaco` 黄纬视为 0）。
3. 星体与点各自先求位置圈的带符号极高度
   `P = asin(Q_z/|Q|)`（`Q = S × X`，`S` 为南地平点），再以
   `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))` 求弧。
4. 直接弧
   `normalize(W_{P_body}(lot) − W_{P_body}(body))`；逆向弧
   `normalize(W_{P_lot}(body) − W_{P_lot}(lot))`；两弧均在 `[0,360)`，
   1e-9° 内视为 0；与 Placidus 比例半日弧不同，两弧不必互补。
5. `direct_years` 非负、`converse_years` 非正（精确时均为 0）；
   `direct_jd_tdb`/`converse_jd_tdb` 按时间键选项映射。
6. 结果固定 70 条，按 `kBodyOrder` 排列星体、每个星体内按 `LotKind`
   顺序排列。`InMundo` 需要星体黄纬有限且在 `[-90,90]`；`InZodiaco`
   只用黄经（黄纬视为 0，可为非有限值）。
7. 先调用 `primary_directions(chart, options)`，再调用
   `hermetic_lots(chart)`；七点黄经须有限，十曜与七点的位置圈极及对
   相关星体/点的斜升坐标须有定义，否则返回带
   `Regiomontanus primary directions to hermetic lots` 上下文的错误。
8. 验证：桩盘（赤道地点改为 40°N、已知七点黄经）以独立“绝对极 +
   东/西判定”公式逐对核对 70 条正逆弧、年数与 TDB（1e-6°）；锚点
   Sun→福点 189.189513686°/171.313245649°、Sun→复仇点
   237.818740834°/134.800812775°、Moon→精神点
   296.050847007°/78.163561520°、Mercury→爱欲点
   100.024226769°/273.975664391°、Mars→必然点
   265.269395574°/137.310160875°、Jupiter→胜利点
   97.324036106°/261.944175394°、Saturn→勇气点
   233.802821483°/180.197829139°、Pluto→福点
   131.173298493°/253.527480695°；南纬 −35° 锚点与逐对核对；
   `InZodiaco` 逐对核对并忽略非太阳星体黄纬 NaN；
   非有限星体黄纬、非有限上升点、缺曜与零速率报错。
9. 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.20 秒、
   `qizheng.chart_jpl` 4.32 秒、`qizheng.app` 8.50 秒）；文档相对链接
   6570 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
10. 兼容性：只新增公开符号与函数，不改既有 Placidus 七点主限 API、
    `Chart`、应用或 LAP；非既有人调用路径的行为不变。

## 参考

- ADR-0522/ADR-0523 的 Regiomontanus 极球法定义与内部极/斜升坐标公式。
- ADR-0314 的七赫尔墨斯点主限角色与方向点前提。
- Rumen Kolev 的 Under-the-Pole 公开说明与 moira 主限几何公开实现
  （仅用于数学口径与开发期对照，未复制其代码、数据或字符串）。
