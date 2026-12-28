# ADR-0547：西洋 Regiomontanus 极球法固定恒星至十二宫头主限

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western_stars.hpp` 新增
  `PrimaryDirectionRegiomontanusStarCusp`、
  `PrimaryDirectionRegiomontanusStarCuspSet` 与
  `primary_directions_from_fixed_stars_to_house_cusps_regiomontanus(
  provider, chart, options, star_options)`；`src/ephemeris/western_stars.cpp`
  实现角宫头沿用角点弧、非角宫头按 Regiomontanus 极球法求弧，最多 720 条；
  `tests/chart_jpl_test.cpp` 新增真实 DE440s `InMundo`/`InZodiaco`、独立
  重算与跳过行为测试；同步 `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、
  `README.md`、`AGENTS.md`；不改既有 Placidus 固定恒星至十二宫头主限
  API、`Chart`、应用或 LAP
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据、页面或 LAP
- 关联：承接 [ADR-0462](0462-western-primary-direction-fixed-stars-to-house-cusps.md)
  的 Placidus 固定恒星至十二宫头与
  [ADR-0546](0546-western-regiomontanus-fixed-stars-between.md) 的
  Regiomontanus 固定恒星主限；既有 Regiomontanus 十曜至十二宫头见
  [ADR-0523](0523-western-regiomontanus-house-cusps.md)

## 背景

ADR-0539 至 ADR-0546 已提供 Regiomontanus 极球法的十曜至固定恒星、固定
恒星至七赫尔墨斯点、四辅助点、十曜映点、宫头映点、月球虚点、本命中点
与固定恒星之间；固定恒星至十二宫头（最多 60 × 12 = 720 条）在非角宫头
仍使用 Placidus 比例半日弧；Regiomontanus 十曜至十二宫头已由 ADR-0523
提供（角宫头沿用角点法、非角宫头按 Regiomontanus 极球法）。本轮在同一
角色约定下补充固定恒星至十二宫头的 Regiomontanus 版本：角宫头（1 上升、
4 天底、7 下降、10 中天）沿用与固定恒星至四角点相同的角点弧，其余八个
宫头取本命宫头黄经并按 Regiomontanus 极球法求弧；恒星为 significator、
宫头为 promissor。

## 决定

1. 在 `western_stars.hpp` 新增公开结构
   `PrimaryDirectionRegiomontanusStarCusp`（`star`/`house`/正逆弧/年数/TDB）
   与 `PrimaryDirectionRegiomontanusStarCuspSet`（本命 TDB、`ramc_deg`、
   选项、`frame` 与 `directions`），以及独立函数
   `primary_directions_from_fixed_stars_to_house_cusps_regiomontanus`；不改
   既有 `PrimaryDirectionStarCusp` 返回结构。
2. 恒星位置取 `fixed_star_position(provider, star, chart.request.jd_tdb,
   star_options)`；`InMundo` 使用恒星视黄经与视黄纬，`InZodiaco` 只用
   视黄经（黄纬视为 0），再按本命真黄赤交角换算 RA/δ。
3. 角宫头 1/4/7/10 沿用固定恒星至四角点公式：
   `AD = asin(tan φ tan δ)`、`OA = RA − AD`、`OD = RA + AD`，上升
   `OA − (RAMC + 90°)`、天底 `RA − (RAMC + 180°)`、下降
   `OD − (RAMC + 270°)`、中天 `RA − RAMC`，归一到 `[0,360)`，直接/逆向
   非精确时互补 360°。
4. 其余八个宫头取 `chart.houses.cusp_longitudes_deg[house-1]` 的黄经并视为
   黄纬 0；恒星与宫头各自先求位置圈的带符号极高度
   `P = asin(Q_z/|Q|)`（`Q = S × X`，`S` 为南地平点），再以
   `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))` 求弧；直接弧
   `normalize(W_{P_star}(cusp) − W_{P_star}(star))`、逆向弧
   `normalize(W_{P_cusp}(star) − W_{P_cusp}(cusp))`，两弧在 `[0,360)` 且
   不必互补；1e-9° 内视为 0。
5. 恒星的位置圈极、自身斜升坐标或 AD 无定义时跳过该恒星；非角宫头的
   位置圈极或自身斜升坐标无定义时带宫头号报错；非角宫头与恒星的交叉斜升
   坐标无定义时跳过该宫头。结果按 `star`（`FixedStar` 目录顺序）→`house`
   （1..12，跳过不产生条目的宫头）排列，最多 720 条。
6. 先调用 `primary_directions(chart, options)`，再逐颗调用
   `fixed_star_position` 并预计算非角宫头数据；错误带
   `Regiomontanus primary directions from fixed stars to house cusps`
   上下文返回；不读取速度、`Chart::aspects` 或 GMST，不修改 `Chart`、
   既有主限 API、盘种或界面。
7. 验证：`tests/chart_jpl_test.cpp` 以真实 DE440s 北京本命逐条独立重算
   60 颗恒星至十二宫头的 Regiomontanus 位置圈极与斜升坐标（角宫头用角点
   弧，非角宫头用绝对极 + 东/西判定），核对每条正逆弧、年数与 TDB
   （1e-8°/1e-4 天）、表头、条数与顺序；`InZodiaco` 以十曜黄纬全 NaN 重算，
   `InMundo` 同图报错；本命实际 588 条（最多 720 条，部分恒星/宫头因无定义
   跳过），首条 Acubens→第1宫 218.585434289°/141.414565711°、末条
   Zubeneschamali→第12宫 2.827840749°/356.975535783°。
8. 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.19 秒、
   `qizheng.chart_jpl` 4.34 秒、`qizheng.app` 8.66 秒）；文档相对链接
   6694 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
9. 兼容性：只新增公开符号与函数，不改既有 Placidus 固定恒星至十二宫头
   主限 API、`Chart`、应用或 LAP；非既有人调用路径的行为不变。

## 参考

- ADR-0462 的 Placidus 固定恒星至十二宫头角色约定与角宫头弧。
- ADR-0523 的 Regiomontanus 十曜至十二宫头与 ADR-0539～ADR-0546 的固定
  恒星主限定义。
- Rumen Kolev 的 Under-the-Pole 公开说明与 moira 主限几何公开实现
  （仅用于数学口径与开发期对照，未复制其代码、数据或字符串）。
