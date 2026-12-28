# ADR-0539：西洋 Regiomontanus 极球法十曜至固定恒星主限

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western_stars.hpp` 新增
  `PrimaryDirectionRegiomontanusStar`、
  `PrimaryDirectionRegiomontanusStarSet` 与
  `primary_directions_to_fixed_stars_regiomontanus(provider, chart,
  options, star_options)`；`src/ephemeris/western_stars.cpp` 实现位置圈极
  与斜升坐标计算，最多 600 条；`tests/chart_jpl_test.cpp` 新增真实
  DE440s 桩图 `InMundo`/`InZodiaco`、独立重算与跳过行为测试；同步
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不改既有 Placidus 固定恒星主限 API、`Chart`、应用或 LAP
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据、页面或 LAP
- 关联：承接 [ADR-0317](0317-western-primary-direction-fixed-stars.md)
  的 Placidus 十曜至固定恒星与
  [ADR-0522](0522-western-regiomontanus-primary-directions.md) 的
  Regiomontanus 星体间定义；既有 Regiomontanus 方向点族见
  ADR-0522/ADR-0523/ADR-0525/ADR-0526/ADR-0527/ADR-0528/ADR-0529/
  ADR-0530/ADR-0531

## 背景

Regiomontanus 极球法已覆盖星体间、十二宫头、七赫尔墨斯点、四辅助点、
十曜映点/对映点、宫头映点/对映点、月球虚点、本命中点与扩展中点九族；
十曜至六十固定恒星（最多 600 条）仍是 Placidus 专属方向点。本轮在同一
角色约定下补充 Regiomontanus 版本：星体为 significator、方向点为
promissor，方向点取 `fixed_star_position(provider, star,
chart.request.jd_tdb, star_options)` 的日期视黄道/视赤道位置。

## 决定

1. 在 `western_stars.hpp` 新增公开结构
   `PrimaryDirectionRegiomontanusStar`（`body`/`star`/正逆弧/年数/TDB）与
   `PrimaryDirectionRegiomontanusStarSet`（本命 TDB、`ramc_deg`、选项、
   `frame` 与 `directions`），以及独立函数
   `primary_directions_to_fixed_stars_regiomontanus`，复用
   `PrimaryDirectionOptions` 与 `FixedStarPositionOptions`；不改既有
   `PrimaryDirectionStar` 返回结构。
2. 恒星位置取 `fixed_star_position`；`InMundo` 使用恒星视黄经与视黄纬，
   `InZodiaco` 只用视黄经（黄纬视为 0）；星体坐标按 `options.frame`
   （`InMundo` 视黄纬、`InZodiaco` 黄纬视为 0）。
3. 星体与方向点各自先求位置圈的带符号极高度
   `P = asin(Q_z/|Q|)`（`Q = S × X`，`S` 为南地平点），再以
   `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))` 求弧。
4. 直接弧
   `normalize(W_{P_body}(point) − W_{P_body}(body))`；逆向弧
   `normalize(W_{P_point}(body) − W_{P_point}(point))`；两弧均在
   `[0,360)`，1e-9° 内视为 0；与 Placidus 比例半日弧不同，两弧不必
   互补；`direct_years` 非负、`converse_years` 非正（精确时均为 0），
   日期按时间键映射。
5. 位置圈极与斜升坐标无定义时不产生条目：十曜的位置圈极或自身斜升坐标
   无定义时带星名报错；恒星的位置圈极或自身斜升坐标无定义时跳过该恒星；
   十曜与某恒星的交叉斜升坐标无定义时跳过该星对。结果按 `body`
   （`kBodyOrder`）→`star`（`FixedStar` 目录顺序）排列，最多 600 条
   （`kBodyCount × 可用恒星/星对数`）。
6. 先调用 `primary_directions(chart, options)`，再逐颗调用
   `fixed_star_position`；两类错误带
   `Regiomontanus primary directions to fixed stars` 上下文返回；恒星
   黄经/黄纬须有限且在 `[-90,90]`；不读取速度、`Chart::aspects` 或
   GMST，不修改 `Chart`、既有主限 API、盘种或界面。
7. 验证：`tests/chart_jpl_test.cpp` 以真实 DE440s 北京本命逐条独立重算
   60 颗恒星的 Regiomontanus 位置圈极与斜升坐标（绝对极 + 东/西判定），
   核对每条正逆弧、年数与 TDB（1e-8°/1e-4 天）、表头、条数与顺序；
   `InZodiaco` 以十曜黄纬全 NaN 重算（恒星只取黄经），`InMundo` 同图
   报错；本命实测最多 600 条，实际 529 条（部分恒星或星对因位置圈极或
   斜升坐标无定义跳过），首条 Sun→Acubens
   231.284418344°/85.753925685°、末条 Pluto→Zubeneschamali
   276.674555746°/86.653108308°。
8. 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.18 秒、
   `qizheng.chart_jpl` 4.31 秒、`qizheng.app` 8.52 秒）；文档相对链接
   6645 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
9. 兼容性：只新增公开符号与函数，不改既有 Placidus 固定恒星主限 API、
   `Chart`、应用或 LAP；非既有人调用路径的行为不变。

## 参考

- ADR-0317 的 Placidus 十曜至固定恒星角色约定与恒星位置前提。
- ADR-0522 的 Regiomontanus 极球法定义与内部极/斜升坐标公式。
- Rumen Kolev 的 Under-the-Pole 公开说明与 moira 主限几何公开实现
  （仅用于数学口径与开发期对照，未复制其代码、数据或字符串）。
