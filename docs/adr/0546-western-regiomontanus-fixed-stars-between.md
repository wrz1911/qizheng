# ADR-0546：西洋 Regiomontanus 极球法固定恒星之间主限

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western_stars.hpp` 新增
  `PrimaryDirectionRegiomontanusStarPair`、
  `PrimaryDirectionRegiomontanusStarPairSet` 与
  `primary_directions_between_fixed_stars_regiomontanus(provider, chart,
  options, star_options)`；`src/ephemeris/western_stars.cpp` 实现固定恒星
  之间有序对的位置圈极与斜升坐标计算，最多 3540 条；`tests/chart_jpl_test.cpp`
  新增真实 DE440s `InMundo`/`InZodiaco`、独立重算与跳过行为测试；同步
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不改既有 Placidus 固定恒星之间主限 API、`Chart`、应用或
  LAP
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据、页面或 LAP
- 关联：承接 [ADR-0460](0460-western-primary-direction-between-fixed-stars.md)
  的 Placidus 固定恒星之间与
  [ADR-0545](0545-western-regiomontanus-fixed-stars-to-midpoints.md) 的
  Regiomontanus 固定恒星主限；既有 Regiomontanus 星体间见
  [ADR-0522](0522-western-regiomontanus-primary-directions.md)

## 背景

ADR-0539 至 ADR-0545 已提供 Regiomontanus 极球法的十曜至固定恒星、固定
恒星至七赫尔墨斯点、四辅助点、十曜映点、宫头映点、月球虚点与本命中点；
固定恒星之间（有序对，最多 60 × 59 = 3540 条）仍是 Placidus 专属口径；
Regiomontanus 星体间已由 ADR-0522 提供。本轮在同一角色约定下补充固定
恒星之间的 Regiomontanus 版本：significator 与 promissor 均为固定恒星，
两者位置取 `fixed_star_position`，方向点视为黄纬 0（`InZodiaco`）或使用
视黄纬（`InMundo`）。

## 决定

1. 在 `western_stars.hpp` 新增公开结构
   `PrimaryDirectionRegiomontanusStarPair`（`significator`/`promissor`/
   正逆弧/年数/TDB）与
   `PrimaryDirectionRegiomontanusStarPairSet`（本命 TDB、`ramc_deg`、选项、
   `frame` 与 `directions`），以及独立函数
   `primary_directions_between_fixed_stars_regiomontanus`；不改既有
   `PrimaryDirectionStarPair` 返回结构。
2. 两星位置均取 `fixed_star_position(provider, star,
   chart.request.jd_tdb, star_options)`；`InMundo` 使用视黄经与视黄纬，
   `InZodiaco` 只用视黄经（黄纬视为 0）。
3. 两星各自先求位置圈的带符号极高度
   `P = asin(Q_z/|Q|)`（`Q = S × X`，`S` 为南地平点），再以
   `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))` 求弧。
4. 直接弧
   `normalize(W_{P_significator}(promissor) − W_{P_significator}(significator))`；
   逆向弧
   `normalize(W_{P_promissor}(significator) − W_{P_promissor}(promissor))`；
   两弧均在 `[0,360)`，1e-9° 内视为 0；与 Placidus 比例半日弧不同，两弧
   不必互补；`direct_years` 非负、`converse_years` 非正（精确时均为 0），
   日期按时间键映射。
5. 恒星的位置圈极或自身斜升坐标无定义时跳过该恒星；两星交叉斜升坐标无
   定义时跳过该星对。结果按 `FixedStar` 目录顺序先 significator 再
   promissor（跳过同一恒星）排列，最多 3540 条。
6. 先调用 `primary_directions(chart, options)`，再逐颗调用
   `fixed_star_position`；错误带
   `Regiomontanus primary directions between fixed stars` 上下文返回；
   不读取速度、`Chart::aspects` 或 GMST，不修改 `Chart`、既有主限 API、
   盘种或界面。
7. 验证：`tests/chart_jpl_test.cpp` 以真实 DE440s 北京本命逐条独立重算
   60 颗恒星有序对的位置圈极与斜升坐标（绝对极 + 东/西判定），核对每条
   正逆弧、年数与 TDB（1e-8°/1e-4 天）、表头、条数与顺序；`InZodiaco` 以
   十曜黄纬全 NaN 重算，`InMundo` 同图报错；本命实际 2884 条（最多 3540
   条，部分星对因交叉斜升坐标无定义跳过），首条 Achernar→Acubens
   128.425583831°/195.102055543°、末条 Zubeneschamali→Zosma
   276.679656883°/58.152511107°。
8. 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.27 秒、
   `qizheng.chart_jpl` 4.46 秒、`qizheng.app` 8.54 秒）；文档相对链接
   6688 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
9. 兼容性：只新增公开符号与函数，不改既有 Placidus 固定恒星之间主限
   API、`Chart`、应用或 LAP；非既有人调用路径的行为不变。

## 参考

- ADR-0460 的 Placidus 固定恒星之间角色约定与有序对定义。
- ADR-0522 的 Regiomontanus 星体间与 ADR-0539～ADR-0545 的固定恒星主限
  定义。
- Rumen Kolev 的 Under-the-Pole 公开说明与 moira 主限几何公开实现
  （仅用于数学口径与开发期对照，未复制其代码、数据或字符串）。
