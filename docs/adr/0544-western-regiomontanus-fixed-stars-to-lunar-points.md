# ADR-0544：西洋 Regiomontanus 极球法固定恒星至六月球虚点主限

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western_stars.hpp` 新增
  `PrimaryDirectionRegiomontanusStarLunarPoint`、
  `PrimaryDirectionRegiomontanusStarLunarPointSet` 与
  `primary_directions_from_fixed_stars_to_lunar_points_regiomontanus(
  provider, chart, node_model, options, star_options)`；
  `src/ephemeris/western_stars.cpp` 实现恒星为 significator、六月球虚点为
  promissor 的位置圈极与斜升坐标计算，最多 360 条；`tests/chart_jpl_test.cpp`
  新增真实 DE440s `InMundo`/`InZodiaco`、`TrueNode`/`MeanNode`、独立重算与
  跳过行为测试；同步 `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、
  `README.md`、`AGENTS.md`；不改既有 Placidus 固定恒星至月球虚点主限
  API、`Chart`、应用或 LAP
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据、页面或 LAP
- 关联：承接 [ADR-0478](0478-western-primary-direction-fixed-stars-to-lunar-points.md)
  的 Placidus 固定恒星至六月球虚点与
  [ADR-0543](0543-western-regiomontanus-fixed-stars-to-house-cusp-antiscia.md)
  的 Regiomontanus 固定恒星主限；既有 Regiomontanus 十曜至月球虚点见
  [ADR-0529](0529-western-regiomontanus-lunar-points.md)

## 背景

ADR-0539 至 ADR-0543 已提供 Regiomontanus 极球法的十曜至固定恒星、固定
恒星至七赫尔墨斯点、四辅助点、十曜映点与宫头映点；固定恒星至六月球虚点
（6 个方向点，最多 60 × 6 = 360 条）仍是 Placidus 专属方向点；
Regiomontanus 十曜至月球虚点已由 ADR-0529 提供。本轮在同一角色约定下
补充固定恒星至六月球虚点的 Regiomontanus 版本：恒星为 significator、
虚点为 promissor，方向点取 `lunar_point_positions(provider,
chart.request.jd_tdb, chart.houses, node_model)` 的六个黄经并视为黄纬 0。

## 决定

1. 在 `western_stars.hpp` 新增公开结构
   `PrimaryDirectionRegiomontanusStarLunarPoint`（`star`/`point`/正逆弧/
   年数/TDB）与 `PrimaryDirectionRegiomontanusStarLunarPointSet`（本命
   TDB、`ramc_deg`、选项、`frame`、`node_model` 与 `directions`），以及
   独立函数 `primary_directions_from_fixed_stars_to_lunar_points_regiomontanus`；
   不改既有 `PrimaryDirectionStarLunarPoint` 返回结构。
2. 恒星位置取 `fixed_star_position(provider, star, chart.request.jd_tdb,
   star_options)`；`InMundo` 使用恒星视黄经与视黄纬，`InZodiaco` 只用
   视黄经（黄纬视为 0）；方向点取 `lunar_point_positions` 的北交点、
   南交点、平莉莉丝、真莉莉丝、平近地点与真近地点六个黄经并视为黄纬 0；
   `node_model` 显式选择真/平交点。
3. 恒星与点各自先求位置圈的带符号极高度
   `P = asin(Q_z/|Q|)`（`Q = S × X`，`S` 为南地平点），再以
   `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))` 求弧。
4. 直接弧
   `normalize(W_{P_star}(point) − W_{P_star}(star))`；逆向弧
   `normalize(W_{P_point}(star) − W_{P_point}(point))`；两弧均在 `[0,360)`，
   1e-9° 内视为 0；与 Placidus 比例半日弧不同，两弧不必互补；
   `direct_years` 非负、`converse_years` 非正（精确时均为 0），日期按
   时间键映射。
5. 位置圈极与斜升坐标无定义时不产生条目：虚点自身的位置圈极或斜升坐标
   无定义时带点名报错；恒星的位置圈极或自身斜升坐标无定义时跳过该恒星；
   恒星与虚点的交叉斜升坐标无定义时跳过该星对。结果按 `star`
   （`FixedStar` 目录顺序）→`point`（`LunarPointKind` 顺序）排列，最多
   360 条。
6. 先调用 `primary_directions(chart, options)`，再调用
   `lunar_point_positions(provider, chart.request.jd_tdb, chart.houses,
   node_model)` 并逐颗调用 `fixed_star_position`；错误带
   `Regiomontanus primary directions from fixed stars to lunar points`
   上下文返回；不读取速度、`Chart::aspects` 或 GMST，不修改 `Chart`、
   既有主限 API、盘种或界面。
7. 验证：`tests/chart_jpl_test.cpp` 以真实 DE440s 北京本命逐条独立重算
   60 颗恒星与六月球虚点的 Regiomontanus 位置圈极与斜升坐标（绝对极 +
   东/西判定），核对每条正逆弧、年数与 TDB（1e-8°/1e-4 天）、表头、条数
   与顺序；`TrueNode` 与 `MeanNode` 各实测 314 条（最多 360 条，部分星对
   因交叉斜升坐标无定义跳过），首条 TrueNode Achernar→NorthNode
   336.721319838°/49.338919019°、MeanNode Achernar→NorthNode
   335.794954333°/51.060968287°、末条二者均为 Zubeneschamali→TruePerigee
   165.091855187°/147.547648073°；`InZodiaco`（MeanNode）十曜黄纬全 NaN
   按 0 重算，`InMundo` 同图报错。
8. 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.18 秒、
   `qizheng.chart_jpl` 4.33 秒、`qizheng.app` 8.50 秒）；文档相对链接
   6676 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
9. 兼容性：只新增公开符号与函数，不改既有 Placidus 固定恒星至月球虚点
   主限 API、`Chart`、应用或 LAP；非既有人调用路径的行为不变。

## 参考

- ADR-0478 的 Placidus 固定恒星至六月球虚点角色约定与虚点前提。
- ADR-0529 的 Regiomontanus 十曜至月球虚点与 ADR-0539～ADR-0543 的固定
  恒星主限定义。
- Rumen Kolev 的 Under-the-Pole 公开说明与 moira 主限几何公开实现
  （仅用于数学口径与开发期对照，未复制其代码、数据或字符串）。
