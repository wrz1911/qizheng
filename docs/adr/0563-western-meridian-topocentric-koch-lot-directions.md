# ADR-0563：Meridian、Topocentric 与 Koch 十曜至七赫尔墨斯点主限

- 状态：已接受（2027-01-02）
- 实现状态（2027-01-02）：`include/qizheng/western.hpp`/`src/western.cpp`（`qizheng_core`）新增 `PrimaryDirectionMeridianLot`/`Set`、`PrimaryDirectionTopocentricLot`/`Set`、`PrimaryDirectionKochLot`/`Set` 与 `primary_directions_to_hermetic_lots_meridian`/`_topocentric`/`_koch`（内部 `compute_to_lot_variant` 共享实现）；应用新增三组 `Western*LotDirectionsViewModel` 与 `make_western_*_lot_directions_view_model`、`WesternViewModel` 三个可选字段、只读 LAP `state.meridian_lot_directions`/`_list` 等 6 个状态；`tests/western_test.cpp`、`tests/chart_jpl_test.cpp` 与 `app/tests/app_test.cpp` 在原测试末尾 `if (failures != 0)` 检查之前新增断言；同步 `WESTERN.md`、`APP.md`、`LAP.md`、`THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改既有宫头/星体间 API、`Chart`、页面或视觉。
- 范围：上述文件与文档；不新增星历调用、数据文件或第三方表。
- 关联：承接 [ADR-0551](0551-western-meridian-topocentric-koch-directions.md)（三体系星体间主限）、[ADR-0555](0555-western-meridian-topocentric-koch-cusp-directions.md)（三体系十二宫头主限）与 [ADR-0314](0314-western-primary-direction-hermetic-lots.md)（Placidus 七赫尔墨斯点主限约定）；补 `docs/THIRD-PARTY-GAP.md` 第 8 节“Meridian/Topocentric/Koch 其余方向点”缺口。

## 背景与公开口径核对

`THIRD-PARTY-GAP.md` 第 8.1 表记录“主限 Meridian、Topocentric、Koch（星体间与十二宫头）……其余方向点、世俗相位角与独立主限盘面未做”。ADRs 0551 与 0555 已在 `qizheng_core` 建立了三种方法各自统一的几何定义；七赫尔墨斯点（`hermetic_lots`）作为一类常用的黄道推导方向点，在 Placidus（ADR-0314）与 Regiomontanus（ADR-0525）体系中已有对应主限 API，唯独三体系尚未覆盖。

按全局工作方法补充公开文献核对：
1. 来源：公开主限文献对“非行星/无黄纬黄道方向点”的处理一致指出，方向点到黄道点时取其**无黄纬的黄道位置**求位置圈坐标——如公开主限期刊 *Considerations* 的 Makransky 主限讨论（[archive.org 公开文本](http://archive.org/download/considerations-21-1/considerations-08-4_text.pdf#11)：“the planet's radical position with latitude is used to calculate the pole and OA/OD, but the planet is directed to a point without latitude”，即 significator 在 `InMundo` 下带黄纬求极与 OA/OD，而作为黄道方向点的目标点不带黄纬）；Makransky《Primary Directions》公开算例表（见 [ZET 公开摘录](https://ising.my1.ru/news/pervichnye_direkcii/2013-02-23-86#1)）以各点 `RA`、`MD`、`SA`、`MD/SA` 与位置圈极 `P` 统一求 `W` 坐标。
   - 一句话结论：三主限方法的位置圈/时圈几何对任意黄道方向点通用；当方向点为黄道推导点（lot/宫头）时其黄纬取 0，星体 significator 在 `InMundo` 保留视黄纬、在 `InZodiaco` 取黄纬 0，正逆弧分别按 significator 极与目标点自身极求 `W`（Meridian 直接用赤经差）。
   - 对应本项目现象：完全沿用 ADR-0555 的公式（Meridian `RA` 差；Topocentric/Koch `W` 差且 converse 在目标点自身极下反推）与 ADR-0314/0525 的“赫尔墨斯点方向点黄纬视为 0”约定，内部求值复用与 ADR-0555 相同的 `make_info`/`regiomontanus_w_deg` 逻辑，不引入新几何假设。不访问 Moonview Stars 接口或代码。

## 决定

1. **领域类型与 API**（`western.hpp`/`western.cpp`，`qizheng_core`）：
   - `PrimaryDirectionMeridianLot`/`PrimaryDirectionTopocentricLot`/`PrimaryDirectionKochLot`：字段为 `body`、`lot`（`LotKind`）与 `direct_arc_deg`、`converse_arc_deg`、`direct_years`、`converse_years`、`direct_jd_tdb`、`converse_jd_tdb`（字段含义与 `PrimaryDirectionLot`/`PrimaryDirectionMeridianCusp` 一致：`direct_years ≥ 0`、`converse_years ≤ 0`，弧在 `[0,360)` 不必互补，1e-9° 内归零）；
   - 三个 `Set`：含 `natal_jd_tdb`、`ramc_deg`、`arc_deg_per_year`、`year_days`、`frame` 与 `directions` 向量（固定 70 条，外循环 `kBodyOrder` 十曜、内循环 `LotKind` 福/精神/爱欲/必然/勇气/胜利/复仇顺序）；
   - 三个函数（均接收 `const PrimaryDirectionOptions&` 默认参数，复用 `arc_deg_per_year`/`year_days`/`InMundo` 或 `InZodiaco`）：
     - `primary_directions_to_hermetic_lots_meridian`：`direct = normalize(RA_lot − RA_s)`、`converse = normalize(RA_s − RA_lot)`，高纬 80° 亦可算（只要求十曜位置存在、黄经有限与基础时间/地点/交角合法）；
     - `primary_directions_to_hermetic_lots_topocentric`：significator 极 `P_s` 由星体（`InMundo` 带黄纬，`InZodiaco` 黄纬 0）的 `MD/SA` 与东西侧求得，`direct = normalize(W_{P_s}(lot) − W_{P_s}(s))`；converse 在点自身极 `P_lot`（由点 `(RA,δ)` 黄纬 0 的 `MD/SA` 求得）下为 `normalize(W_{P_lot}(s) − W_{P_lot}(lot))`；星体或点须可求极与 `tan P·tan δ ∈ [−1,1]`；
     - `primary_directions_to_hermetic_lots_koch`：星体与点的位置圈极按各自 `sin(RA − RAMC) >= 0` 取 `+φ`（东）、否则 `−φ`（西），对应 `W`（即 `OA`/`OD`）同规则求正逆弧。
   - 方向点黄经统一取自 `hermetic_lots(chart)->positions[l].longitude_deg`（黄纬 0），继承 `hermetic_lots` 前提（七古典行星与太阳黄纬、上升与宫头覆盖、地球定向与地点有效）；若 `hermetic_lots` 失败则包装为对应方法前缀错误返回。错误前缀分别为 `Meridian/Topocentric/Koch primary directions to hermetic lots`。不调用星历、不修改 `Chart`、与既有宫头函数相互独立。
2. **应用视图与只读 LAP（不改视觉）**：
   - `WesternMeridianLotDirectionsViewModel`/`Topocentric`/`Koch`（`summary`/`entries`/`entries_text`）与 `make_western_meridian_lot_directions_view_model`/`_topocentric_`/`_koch_`（失败前缀 `Meridian/Topocentric/Koch lot direction view: `）；条目格式 `太阳→福点 直接 18.778° 18.778 年 逆向 341.222° 341.222 年`（中文星体名与 `lot_name`、三位小数，逆向年数取绝对值显示，与宫头视图一致），摘要 `十曜 · 7 赫尔墨斯点 · N 条 <Meridian|Topocentric|Koch> 主限弧`；
   - `WesternViewModel` 新增 `meridian_lot_directions`、`topocentric_lot_directions`、`koch_lot_directions` 三个可选字段；`main.cpp` 在本命初始与输入重建时按 `--primary-direction-time-key`（`primary_direction_options_for_time_key(options.primary_direction_time_key)`）构建，失败打印日志并留空；
   - 只读 LAP 新增 6 个状态：`state.meridian_lot_directions`（`Meridian 赫尔墨斯点主限`）/`_list`、`state.topocentric_lot_directions`（`Topocentric 赫尔墨斯点主限`）/`_list`、`state.koch_lot_directions`（`Koch 赫尔墨斯点主限`）/`_list`。

## 验证

1. `qizheng.western`（原测试内、末尾 `failures` 检查之前）：在 39.9°N 桩盘上用测试内独立 `ra/dec/pole/W` 三角公式重算三体系全部 70 条正逆弧与年数（误差 < 1e-6°）及顺序、`frame` 与速率回显；三组方法列表互不相同；`InZodiaco` 忽略金星黄纬 NaN 而 `InMundo` 拒绝；零速率报错且三组错误前缀精确匹配。
2. `qizheng.chart_jpl`（真实 DE440s 盘）：三体系各 70 条、星体与点顺序正确、弧均在 `[0,360)`。
3. `qizheng.app`：三组视图对照领域 API 逐条核对文本（含 `→` 点名、三位小数与逆向绝对值年数）、` · ` 拼接、摘要与零速率报错。
4. 真实 LAP 0.3 冒烟（北京 `--latitude 39.9 --longitude 116.4`）：
   - 默认 Ptolemy 键：
     - `十曜 · 7 赫尔墨斯点 · 70 条 Meridian 主限弧`（70 条 3616 字符，首条 `太阳→福点 直接 18.778° 18.778 年 逆向 341.222° 341.222 年`，末条 `冥王星→复仇点 直接 207.490° 207.490 年 逆向 152.510° 152.510 年`）；
     - `十曜 · 7 赫尔墨斯点 · 70 条 Topocentric 主限弧`（70 条 3598 字符，首条 `太阳→福点 直接 21.146° 21.146 年 逆向 338.587° 338.587 年`，末条 `冥王星→复仇点 直接 193.283° 193.283 年 逆向 145.090° 145.090 年`）；
     - `十曜 · 7 赫尔墨斯点 · 70 条 Koch 主限弧`（70 条 3592 字符，首条 `太阳→福点 直接 21.685° 21.685 年 逆向 338.315° 338.315 年`，末条 `冥王星→复仇点 直接 176.544° 176.544 年 逆向 121.565° 121.565 年`）；
     - 三组列表互不相同。
   - `--primary-direction-time-key naibod`：弧不变而年数按 Naibod 速率换算（如 Meridian 首条变为 `18.778° 19.052 年`、末条 `207.490° 210.511 年`）；两轮 `lap stop` 后均无 `qizheng_app` 残留进程。
5. 三套构建、CTest、链接与差异检查：三套构建（`build`、`build-app`、`/home/wrz/jing/qizheng-build-app-warn` `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 严格串行 19/19、20/20、20/20（`qizheng.western` 2.16 秒、`qizheng.chart_jpl` 4.41 秒、`qizheng.app` 8.55 秒，warn 套 `qizheng.app` 8.52 秒）；文档相对链接 6839 个 0 缺失；`git diff --check` 通过。

## 边界与后续

- 本轮只扩展至七赫尔墨斯点；三体系的四辅助点、映点族、月球虚点、中点族、固定恒星方向点、世俗相位角（mundane aspects）与独立主限页面仍属后续缺口。

## 参考

- 本仓库 ADR-0551、ADR-0555、ADR-0314、ADR-0525；
- Makransky 主限公开讨论（*Considerations* archive.org 文本、ZET 公开算例摘录）；Martin Gansten / Bob Makransky 公开主限几何（位置圈 `W` 与赤经/斜升量度）。
