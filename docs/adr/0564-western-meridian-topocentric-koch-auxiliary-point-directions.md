# ADR-0564：Meridian、Topocentric 与 Koch 十曜至四辅助点主限

- 状态：已接受（2027-01-02）
- 实现状态（2027-01-02）：`include/qizheng/western.hpp`/`src/western.cpp`（`qizheng_core`）新增 `PrimaryDirectionMeridianAuxiliaryPoint`/`Set`、`PrimaryDirectionTopocentricAuxiliaryPoint`/`Set`、`PrimaryDirectionKochAuxiliaryPoint`/`Set` 与 `primary_directions_to_auxiliary_points_meridian`/`_topocentric`/`_koch`（内部抽取共享 `compute_to_target_longitudes` 求值器供七赫尔墨斯点与四辅助点共用）；应用新增三组 `Western*AuxiliaryPointDirectionsViewModel` 与构建函数、`WesternViewModel` 三个可选字段、只读 LAP `state.meridian_auxiliary_point_directions`/`_list` 等 6 个状态；`tests/western_test.cpp`、`tests/chart_jpl_test.cpp` 与 `app/tests/app_test.cpp` 在原测试末尾 `if (failures != 0)` 检查之前新增断言；同步 `WESTERN.md`、`APP.md`、`LAP.md`、`THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改既有 API、`Chart`、页面或视觉。
- 范围：上述文件与文档；不新增星历调用、数据文件或第三方表。
- 关联：紧接 [ADR-0563](0563-western-meridian-topocentric-koch-lot-directions.md)，承接 ADR-0555（三体系宫头主限几何）与 ADR-0215（`auxiliary_points`）/ADR-0315（Placidus 四辅助点主限）；继续补 `docs/THIRD-PARTY-GAP.md` 第 8 节三体系“其余方向点”缺口。

## 背景与公开口径核对

四辅助点（宿命点 Vertex、反宿命点 AntiVertex、东升点 EastPoint、西降点 WestPoint）在 Placidus（ADR-0315）与 Regiomontanus（ADR-0527）体系中已有十曜至四辅助点主限，Meridian/Topocentric/Koch 三体系此前仅有星体间、十二宫头与七赫尔墨斯点。

本轮按规范做公开文献核对时发现并避开一个真实术语陷阱——**“East Point”有两种定义**：
- 来源：公开天文与占星文献对 East Point 的说明（[pyswisseph/swisseph 文档《Astrological House Systems》](https://github.com/astrorigin/pyswisseph/blob/778903d59bed84b8da020cee77f1995b0df5106b/docs/sidereal_time_ascendant_mc_houses_vertex/astrological_house_systems.rst)：“There is a lot of confusion about this... In celestial geometry, the expression 'East Point' means the point on the horizon which is in precise eastern direction... On the other hand, what some astrologers call the 'East Point' is the point on the ecliptic whose right ascension...”；以及公开的 [*A Compendium of Astrology* archive.org 全文](https://archive.org/stream/Book1964LouisMacNeiceAstrology/Book_1984_Rose%20Lineman%20%26%20Jan%20Popelka_Book_Compendium%20of%20astrology_djvu.txt)：“Locating the Vertex, Anti-Vertex and East Point... The Vertex marks the intersection of the ecliptic and the prime vertical... in the west”）。
- 一句话结论：“East Point”既可能指地平正东几何点（赤道穿过东西点，黄纬非 0），也可能指许多占星师所用的**赤道上升点（Equatorial Ascendant，黄纬为 0 的黄道点）**；Vertex 则是主垂圈（卯酉圈）与黄道西侧的交点。
- 对应本项目现象：本仓库 ADR-0215 的 `auxiliary_points` 已明确定义 `EastPoint` 为**赤道上升点**（同一地方视恒星时与真黄赤交角下地理纬度取 0° 的上升点），`WestPoint` 为其对点，`Vertex` 为主垂圈与黄道西侧交点。本轮主限直接调用 `auxiliary_points(chart)` 取这四个黄经作为方向点，黄纬一律为 0（与 Placidus 四辅助点主限 ADR-0315 完全一致），绝不另取“地平正东几何点”（那样黄纬不为 0 且与 `auxiliary_points` 含义错位）。其它几何规则沿用 ADR-0555/0563 已核对的 Makransky 位置圈与赤道弧口径。

## 决定

1. **领域类型与 API**（`western.hpp`/`western.cpp`，`qizheng_core`）：
   - `PrimaryDirectionMeridianAuxiliaryPoint` / `PrimaryDirectionTopocentricAuxiliaryPoint` / `PrimaryDirectionKochAuxiliaryPoint`（字段 `body`、`point`（`AuxiliaryPointKind`）及正逆弧/年数/TDB 共 8 个 `double`）与各自 `Set`（`natal_jd_tdb`、`ramc_deg`、`arc_deg_per_year`、`year_days`、`frame`、`directions`）；
   - 三个函数 `primary_directions_to_auxiliary_points_meridian`、`_topocentric`、`_koch`：固定 40 条（`kBodyOrder` 十曜外循环，`AuxiliaryPointKind` 宿命、反宿命、东升、西降内循环）。方向点黄经取 `auxiliary_points(chart)` 的四个黄经（黄纬恒 0，继承 `auxiliary_points` 全部前提，如 GAST/地点/宫头覆盖四点与主垂圈交点非天顶天底奇异）；Meridian 取赤经差，Topocentric/Koch 按位置圈极与 `W` 求正逆弧（**direct 与 converse 在不同极下求得，弧在 `[0,360)` 一般不必互补**，这与宫头版/七点版一致）；`converse_years ≤ 0`、`direct_years ≥ 0`；
   - 内部重构：把 ADR-0563 的内部 `compute_to_lot_variant` 抽取为通用 `compute_to_target_longitudes(chart, options, kind, feature, target_lons, target_label)`（对任意目标黄经数组统一做参数校验、`make_info` 极点计算、`W` 与正逆弧映射）；`compute_to_lot_variant` 改为薄包装（保证七赫点结果与上轮完全等价，回归测试验证），新增 `compute_to_aux_variant` 薄包装；新四辅助点函数错误前缀为 `Meridian/Topocentric/Koch primary directions to auxiliary points`（`auxiliary_points` 失败时包装在其后）。不调用星历、不修改 `Chart`。
2. **应用视图与只读 LAP（不改视觉）**：
   - `WesternMeridianAuxiliaryPointDirectionsViewModel` 等三个视图模型（`summary`/`entries`/`entries_text`）与 `make_western_meridian_auxiliary_point_directions_view_model` 等三个函数（失败前缀 `Meridian/Topocentric/Koch auxiliary point direction view: `）；条目格式 `太阳→宿命点 直接 …° … 年 逆向 …° … 年`（三位小数，逆向年数取绝对值显示），摘要 `十曜 · 4 辅助点 · N 条 <Meridian|Topocentric|Koch> 主限弧`；
   - `WesternViewModel` 新增 `meridian_auxiliary_point_directions`、`topocentric_auxiliary_point_directions`、`koch_auxiliary_point_directions` 三个可选字段；`main.cpp` 初始与重建时按 `--primary-direction-time-key` 构建（失败打印日志并留空）；
   - 只读 LAP 新增 6 个状态：`state.meridian_auxiliary_point_directions`（`Meridian 四辅助点主限`）/`_list`、`state.topocentric_auxiliary_point_directions`（`Topocentric 四辅助点主限`）/`_list`、`state.koch_auxiliary_point_directions`（`Koch 四辅助点主限`）/`_list`。

## 验证

1. `qizheng.western`：在 39.9°N 桩盘上用独立 `ra/dec/pole/W` 三角公式重算三体系全部 40 条正逆弧与顺序（误差 < 1e-6°）；零速率与 NaN 宫头（`auxiliary_points` 失败）报错且错误前缀精确匹配；同时 ADR-0563 的 70 条测试作为重构回归全部通过。
2. `qizheng.chart_jpl`（真实 DE440s）：三体系各 40 条、星体与 `AuxiliaryPointKind` 顺序正确、弧在 `[0,360)`。
3. `qizheng.app`：三组视图对照领域 API 逐条核对文本、` · ` 拼接、摘要与零速率报错。
4. 真实 LAP 0.3 冒烟（北京 `--latitude 39.9 --longitude 116.4`）：
   - `十曜 · 4 辅助点 · 40 条 Meridian 主限弧`（40 条 2093 字符，首条 `太阳→宿命点 直接 238.044° 238.044 年 逆向 121.956° 121.956 年`，末条 `冥王星→西降点 直接 141.786° 141.786 年 逆向 218.214° 218.214 年`）；
   - `十曜 · 4 辅助点 · 40 条 Topocentric 主限弧`（40 条 2091 字符，首条 `太阳→宿命点 直接 207.630° 207.630 年 逆向 101.313° 101.313 年`，末条 `冥王星→西降点 直接 122.372° 122.372 年 逆向 184.121° 184.121 年`）；
   - `十曜 · 4 辅助点 · 40 条 Koch 主限弧`（40 条 2079 字符，首条 `太阳→宿命点 直接 201.188° 201.188 年 逆向 85.099° 85.099 年`，末条 `冥王星→西降点 直接 99.308° 99.308 年 逆向 175.737° 175.737 年`）；
   - 三组列表互不相同（正逆弧不互补体现位置圈极差异）；`lap stop` 后无 `qizheng_app` 残留进程。
5. 三套构建、CTest、链接与差异检查：三套构建（`build`、`build-app`、`/home/wrz/jing/qizheng-build-app-warn` `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 严格串行 19/19、20/20、20/20（`qizheng.western` 2.19 秒、`qizheng.chart_jpl` 4.56 秒、`qizheng.app` 8.47 秒，warn 套 `qizheng.app` 8.59 秒）；文档相对链接 6847 个 0 缺失；`git diff --check` 通过。

## 边界与后续

- 三体系其余方向点（映点与对映点族、宫头映点、月球虚点、中点族、固定恒星）与世俗相位角、独立主限页面仍属后续缺口。

## 参考

- 本仓库 ADR-0215、ADR-0315、ADR-0527、ADR-0555、ADR-0563；
- [pyswisseph 文档](https://github.com/astrorigin/pyswisseph/blob/778903d59bed84b8da020cee77f1995b0df5106b/docs/sidereal_time_ascendant_mc_houses_vertex/astrological_house_systems.rst) 与 [*A Compendium of Astrology*](https://archive.org/stream/Book1964LouisMacNeiceAstrology/Book_1984_Rose%20Lineman%20%26%20Jan%20Popelka_Book_Compendium%20of%20astrology_djvu.txt)（East Point 术语分歧与 Vertex 几何定义）。
