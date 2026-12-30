# ADR-0555：西洋 Meridian、Topocentric 与 Koch 十曜至十二宫头主限

- 状态：已接受（2026-12-31）
- 实现状态（2026-12-31）：`include/qizheng/western.hpp` 新增 `PrimaryDirectionMeridianCusp`/`Set`、`PrimaryDirectionTopocentricCusp`/`Set`、`PrimaryDirectionKochCusp`/`Set` 与 `primary_directions_to_house_cusps_meridian`、`_topocentric`、`_koch`；`src/western.cpp` 以共享内部 `compute_to_cusp_variant` 实现；应用新增三个宫头主限视图模型与三组只读 LAP 状态；`tests/western_test.cpp` 与 `app/tests/app_test.cpp` 新增测试；同步 `docs/WESTERN.md`、`docs/APP.md`、`docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改既有 API、`Chart`、页面或视觉
- 范围：上述文件与文档；不新增数据或 CMake 目标
- 关联：承接 [ADR-0551](0551-western-meridian-topocentric-koch-directions.md) 的星体间三体系与 [ADR-0310](0310-western-primary-direction-house-cusps.md)、[ADR-0523](0523-western-regiomontanus-house-cusps.md) 的宫头主限方向点约定

## 背景

ADR-0551 已为 Meridian、Topocentric 与 Koch 提供十曜星体间主限；公开对照中的宫头方向主限此前只有 Placidus（ADR-0310）与 Regiomontanus（ADR-0523）。本轮把已验证的三种主限几何扩展到十曜至十二宫头方向点，规则统一明确。

## 决定

1. 方向点与排序：significator 为十曜（按 `kBodyOrder` 外循环），promissor （方向点）为 `chart.houses.cusp_longitudes_deg[cusp-1]` 的 12 个宫头黄经（黄纬一律视为 0，cusp 1..12 内循环），固定 120 条；不设角宫特例（宫头本身是否角点不影响规则一致性），要求 12 个宫头黄经均有限。复用 `PrimaryDirectionOptions` 的 `InMundo`/`InZodiaco` 与 `year_days`；年数由非负弧/速率与符号映射得到（`direct_years ≥ 0`、`converse_years ≤ 0`）。
2. 公式：
   - Meridian：位置圈为时圈，`direct = normalize(RA_cusp − RA_s)`、`converse = normalize(RA_s − RA_cusp)`；宫头 RA 由宫头黄经与真黄赤交角（黄纬 0）求得，极区 80° 高纬亦可计算；
   - Topocentric：significator 极 `P_s` 与星体间相同（`tan P_s = sgn · tan φ · MD_s/SA_s`），宫头 `(RA_c, δ_c)` 在该极下求 `W`，`direct = normalize(W_{P_s}(cusp) − W_{P_s}(s))`；converse 在宫头方向点自身极 `P_c` （由宫头 `(RA_c, δ_c)` 的 `MD_c/SA_c` 求得）下取 `normalize(W_{P_c}(s) − W_{P_c}(cusp))`；
   - Koch：位置圈极按各点东西侧取 `±φ`（`sin(RA − RAMC) ≥ 0` 为东半侧取 `φ`，否则 `−φ`），`W` 即 `OA` 或 `OD`；direct 与 converse 规则同 Topocentric（converse 用宫头侧极 `P_c`）；
   - 两弧均在 `[0,360)`（1e-9° 内归零），不必互补；需要 `tan P · tan δ` 落在 `[-1,1]`，Topocentric 还需半日弧非退化。错误前缀分别为 `Meridian/Topocentric/Koch primary directions to house cusps`。
3. 应用视图与只读 LAP：三个视图模型 `WesternMeridianCuspDirectionsViewModel`、`WesternTopocentricCuspDirectionsViewModel`、`WesternKochCuspDirectionsViewModel` 及构建函数（错误前缀 `Meridian cusp direction view: ` 等）；条目为 `太阳→第1宫 直接 …° … 年 逆向 …° … 年`（中文星体名与 `第N宫`、三位小数，逆向年数取非负），摘要 `十曜 · 12 宫头 · 120 条 <Meridian|Topocentric|Koch> 主限弧`；`WesternViewModel` 新增 `meridian_cusp_directions`、`topocentric_cusp_directions`、`koch_cusp_directions`；主程序初始与重建时按 `--primary-direction-time-key` 构建（失败打印日志并留空）；只读 LAP 新增三组 `state.meridian_cusp_directions`、`state.topocentric_cusp_directions`、`state.koch_cusp_directions` 及 `_list`。
4. 验证：核心测试独立三角公式与显式 OA/OD 分支核对全部 120 条正逆弧与顺序、`InZodiaco` 忽略 NaN 黄纬、NaN 宫头报错、80° 高纬 Meridian 可算而 Topocentric 报错与上下文；app 测试核对三组文本/摘要/拼接；真实 LAP 以 `--latitude 39.9 --longitude 116.4` 读取三组各 120 条且列表互不相同：
   - Meridian：6279 字符，摘要 `十曜 · 12 宫头 · 120 条 Meridian 主限弧`，首条 `太阳→第1宫 直接 10.439° 10.439 年 逆向 349.561° 349.561 年`，末条 `冥王星→第12宫 直接 281.625° 281.625 年 逆向 78.375° 78.375 年`；
   - Topocentric：6263 字符，摘要 `十曜 · 12 宫头 · 120 条 Topocentric 主限弧`，首条 `太阳→第1宫 直接 11.970° 11.970 年 逆向 347.684° 347.684 年`，末条 `冥王星→第12宫 直接 278.936° 278.936 年 逆向 82.272° 82.272 年`；
   - Koch：6251 字符，摘要 `十曜 · 12 宫头 · 120 条 Koch 主限弧`，首条 `太阳→第1宫 直接 12.316° 12.316 年 逆向 347.684° 347.684 年`，末条 `冥王星→第12宫 直接 275.604° 275.604 年 逆向 84.396° 84.396 年`。无残留窗口进程。
5. 三套构建（含严格告警 `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 串行执行（避免 `qizheng.time` 固定临时 TZif 文件竞争），各 19/19、20/20、20/20（`qizheng.western` 2.17 秒、`qizheng.chart_jpl` 4.37 秒、`qizheng.app` 8.52 秒）；文档相对链接 6764 个 0 缺失；`git diff --check` 通过。
6. 兼容性：只新增公开符号、可选视图字段与只读 LAP；不含虚点/恒星等其余方向点、主限独立盘种页面或视觉调整。

## 参考

- Makransky《Primary Directions》第 VI、VIII 章 Meridian/Topocentric/Koch 公开几何（方向点取黄经点的处理与本仓库 ADR-0523 惯例一致）。
- ADR-0551、ADR-0310、ADR-0523。
