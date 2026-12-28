# ADR-0540：西洋 Regiomontanus 极球法固定恒星至七赫尔墨斯点主限

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western_stars.hpp` 新增
  `PrimaryDirectionRegiomontanusStarLot`、
  `PrimaryDirectionRegiomontanusStarLotSet` 与
  `primary_directions_from_fixed_stars_to_hermetic_lots_regiomontanus(
  provider, chart, options, star_options)`；`src/ephemeris/western_stars.cpp`
  实现恒星为 significator、七点为 promissor 的位置圈极与斜升坐标计算，
  最多 420 条；`tests/chart_jpl_test.cpp` 新增真实 DE440s
  `InMundo`/`InZodiaco`、独立重算与跳过行为测试；同步
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不改既有 Placidus 固定恒星至七点主限 API、`Chart`、
  应用或 LAP
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据、页面或 LAP
- 关联：承接 [ADR-0464](0464-western-primary-direction-fixed-stars-to-hermetic-lots.md)
  的 Placidus 固定恒星至七点与
  [ADR-0539](0539-western-regiomontanus-fixed-stars.md) 的 Regiomontanus
  固定恒星主限；既有 Regiomontanus 十曜至七点见
  [ADR-0525](0525-western-regiomontanus-hermetic-lots.md)

## 背景

ADR-0539 已提供 Regiomontanus 极球法的十曜至六十固定恒星；固定恒星至
七赫尔墨斯点（最多 420 条）仍是 Placidus 专属方向点；Regiomontanus 十曜
至七点已由 ADR-0525 提供。本轮在同一角色约定下补充固定恒星至七点的
Regiomontanus 版本：恒星为 significator、七点为 promissor，方向点取
`hermetic_lots(chart)` 的七个黄经并视为黄纬 0。

## 决定

1. 在 `western_stars.hpp` 新增公开结构
   `PrimaryDirectionRegiomontanusStarLot`（`star`/`lot`/正逆弧/年数/TDB）与
   `PrimaryDirectionRegiomontanusStarLotSet`（本命 TDB、`ramc_deg`、选项、
   `frame` 与 `directions`），以及独立函数
   `primary_directions_from_fixed_stars_to_hermetic_lots_regiomontanus`；
   不改既有 `PrimaryDirectionStarLot` 返回结构。
2. 恒星位置取 `fixed_star_position(provider, star, chart.request.jd_tdb,
   star_options)`；`InMundo` 使用恒星视黄经与视黄纬，`InZodiaco` 只用
   视黄经（黄纬视为 0）；方向点取 `hermetic_lots(chart)` 的七个黄经并
   视为黄纬 0。
3. 恒星与点各自先求位置圈的带符号极高度
   `P = asin(Q_z/|Q|)`（`Q = S × X`，`S` 为南地平点），再以
   `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))` 求弧。
4. 直接弧
   `normalize(W_{P_star}(lot) − W_{P_star}(star))`；逆向弧
   `normalize(W_{P_lot}(star) − W_{P_lot}(lot))`；两弧均在 `[0,360)`，
   1e-9° 内视为 0；与 Placidus 比例半日弧不同，两弧不必互补；
   `direct_years` 非负、`converse_years` 非正（精确时均为 0），日期按
   时间键映射。
5. 位置圈极与斜升坐标无定义时不产生条目：七点自身的位置圈极或斜升坐标
   无定义时带点名报错；恒星的位置圈极或自身斜升坐标无定义时跳过该恒星；
   恒星与七点的交叉斜升坐标无定义时跳过该星对。结果按 `star`
   （`FixedStar` 目录顺序）→`lot`（`LotKind` 顺序：福点、精神点、爱欲点、
   必然点、勇气点、胜利点、复仇点）排列，最多 420 条。
6. 先调用 `primary_directions(chart, options)`，再调用
   `hermetic_lots(chart)` 并逐颗调用 `fixed_star_position`；错误带
   `Regiomontanus primary directions from fixed stars to hermetic lots`
   上下文返回；恒星黄经/黄纬须有限且在 `[-90,90]`；不读取速度、
   `Chart::aspects` 或 GMST，不修改 `Chart`、既有主限 API、盘种或界面。
7. 验证：`tests/chart_jpl_test.cpp` 以真实 DE440s 北京本命逐条独立重算
   60 颗恒星与七点的 Regiomontanus 位置圈极与斜升坐标（绝对极 + 东/西
   判定），核对每条正逆弧、年数与 TDB（1e-8°/1e-4 天）、表头、条数与
   顺序；`InZodiaco` 以非太阳十曜黄纬全 NaN 重算（七点前提要求太阳黄纬
   有限），`InMundo` 同图报错；本命实际 361 条（最多 420 条，部分星对因
   交叉斜升坐标无定义跳过），首条 Achernar→Victory
   120.018980092°/191.904855823°、末条 Zubeneschamali→Nemesis
   266.839847010°/71.322923738°。
8. 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.17 秒、
   `qizheng.chart_jpl` 4.32 秒、`qizheng.app` 8.51 秒）；文档相对链接
   6651 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
9. 兼容性：只新增公开符号与函数，不改既有 Placidus 固定恒星至七点主限
   API、`Chart`、应用或 LAP；非既有人调用路径的行为不变。

## 参考

- ADR-0464 的 Placidus 固定恒星至七赫尔墨斯点角色约定与七点前提。
- ADR-0525 的 Regiomontanus 十曜至七点与 ADR-0539 的固定恒星主限定义。
- Rumen Kolev 的 Under-the-Pole 公开说明与 moira 主限几何公开实现
  （仅用于数学口径与开发期对照，未复制其代码、数据或字符串）。
