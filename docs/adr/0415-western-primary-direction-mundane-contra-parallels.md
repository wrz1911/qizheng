# ADR-0415：西洋主限 Placidian mundane contra-parallel（世界反平行）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `PrimaryDirectionMundaneContraParallel`、
  `PrimaryDirectionMundaneContraParallelSet` 与
  `primary_directions_mundane_contra_parallels(chart, options)`；
  `src/western.cpp` 复用 mundane parallel 的归一化带符号子午比例与
  半日弧，按“同一子午圈侧、相反地平线侧、相同 MD/SA 比例”求目标
  时角与直接/逆向弧；`tests/western_test.cpp` 与 `tests/chart_jpl_test.cpp`
  增加桩盘/真实 DE440s 独立重算；复用 `PrimaryDirectionOptions`；不修改
  `Chart`、既有主限 API、星历、盘种、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、数据
  文件、依赖或页面
- 承接：[ADR-0313](0313-western-primary-direction-mundane-parallels.md)
  的归一化带符号子午比例 `f` 与 90 条配对，
  [ADR-0264](0264-western-primary-direction-between-bodies.md) 的
  Placidus 比例半日弧、[ADR-0309](0309-western-primary-direction-zodiacal-parallels.md)
  的黄道平行/反平行，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 24 域“世界反平行未做”

## 背景

主限领域已有 mundane parallel（ADR-0313），但该函数明确不包含世界反
平行。公开 Placidus 主限资料（Makransky《Primary Directions》）把两者
区分开：

- mundane parallel：两点位于子午圈异侧、地平线同侧，且各自的
  `MD / SA` 比值相等；
- mundane contra-parallel：两点位于子午圈同侧、地平线异侧，且各自的
  `MD / SA` 比值相等。

本仓库已有 `f = sign(H) × MD / SA` 的归一化带符号子午比例。按上述
定义，世界反平行的目标比例与参照星相同（同号同绝对值），而目标必须
位于与参照星相反的地平线侧；这样每个参照星只有一个目标时角解。本轮
按公开定义自行实现该窄分支，不改写既有 mundane parallel 的口径。

## 决定

1. 新增类型与函数：
   - `PrimaryDirectionMundaneContraParallel`：`promissor`、`significator`、
     `direct_arc_deg`、`converse_arc_deg`、`direct_years`、
     `converse_years`、`direct_jd_tdb`、`converse_jd_tdb`；
   - `PrimaryDirectionMundaneContraParallelSet`：`natal_jd_tdb`、`ramc_deg`、
     `arc_deg_per_year`、`year_days`、`frame`、`directions`；
   - `primary_directions_mundane_contra_parallels(chart, options)`。
2. `promissor` 是被推动星，`significator` 是固定参照星，两者互不相同；
   结果按 `promissor`（`kBodyOrder`）→`significator`（`kBodyOrder`，跳过
   同星）排列，固定 90 条；复用 `PrimaryDirectionOptions`（默认 1°/年、
   365.2422 天/年、`InMundo`）。
3. 每颗星按 `options.frame`（`InMundo` 实际黄纬、`InZodiaco` 黄纬视为 0）
   求 RA/δ、`AD = asin(tan φ tan δ)`、`DSA = 90° + AD`、`NSA = 90° − AD`、
   `H = signed(RAMC − RA)`（`(-180, 180]`）、地平线上/下、`MD` 与当前
   半天弧 `SA`；归一化带符号子午比例
   `f = sign(H) × MD / SA`（上方 `MD = |H|`、`SA = DSA`；下方
   `MD = 180° − |H|`、`SA = NSA`；`f ∈ [-1, 1]`，东侧负、西侧正）。
4. 目标：
   - `f_promissor = f_significator`（相同 MD/SA 比例、同一子午圈侧）；
   - 参照星在上方（`|H_significator| < DSA_significator`）时，被推动星
     取下方解 `H_target = signed(180° − f_significator × NSA_promissor)`；
   - 参照星在下方时，被推动星取上方解
     `H_target = f_significator × DSA_promissor`；
   - 目标时角在每个方向只取一次，因而与参照星位于相反地平线侧。
5. 直接弧为沿 `H` 增加方向（日周顺行）到目标的最小非负模 360° 弧，逆向
   弧为沿 `H` 减少方向到目标的最小非负模 360° 弧；两条弧在 `[0, 360)`、
   1e-9° 内视为 0；`direct_years` 非负、`converse_years` 非正，日期按
   `natal + years × year_days` 映射。
6. 校验沿用
   `primary_directions_mundane_parallels`：十曜齐全、本命 TDB/GAST/地理
   经度有限、纬度在 `(-90,90)`、真黄赤交角在 `(0,90)`；`InMundo` 要求
   黄经/黄纬有限且黄纬在 `[-90,90]`（`InZodiaco` 忽略黄纬）；每颗星
   `tan φ tan δ` 须在 `[-1,1]`、`DSA/NSA > 1e-9`；非法选项、缺曜、非有限
   坐标或非有限结果返回带
   `primary directions mundane contra parallels` 上下文的错误。不读取
   宫头、上升/中天、速度、`Chart::aspects` 或 GMST，不调用星历、不修改
   `Chart`、既有主限 API、盘种或界面。
7. 不包含：mundane parallel（另有 ADR-0313）、rapt parallel（ADR-0312）、
   黄道平行/反平行（ADR-0309）、Regiomontanus 等其他半日弧体系、其他
   方向点（恒星、虚点、中点、阿拉伯点）、其他时间键、解释文本、页面或
   LAP。

## 验证

- 桩盘（`tests/western_test.cpp`）：
  - 固定 90 条与顺序；独立按 RA/δ、AD、DSA/NSA、H、f、参照星半球与
    唯一目标时角重算直接/逆向弧、年数与 TDB，逐条核对；
  - `InZodiaco` 对十曜黄纬 NaN 仍成功并返回 90 条，`InMundo` 对 NaN
    报错；零速率与缺曜返回错误。
- 真实 DE440s（`tests/chart_jpl_test.cpp`）：固定 90 条并逐条独立重算，
  核对 `InZodiaco` 与 `InMundo` NaN 边界。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 来源与边界

- [Makransky, *Primary Directions*](https://astro-zeus.ru/library/files/Makransky_Primary-Directions.pdf)：
  "In the Placidus system two points are considered to be in mundane parallel
  if they lie on opposite sides of the meridian but the same side of the
  horizon and have the same ratios of MD / SA. A mundane contraparallel
  occurs when the two points are on the same side of the meridian but
  opposite sides of the horizon and have the same ratios of MD / SA."
  本仓库只采用该公开几何定义，自行编码公式并独立验证；
- Alan Leo,
  [*Primary Directions*](https://archive.org/download/alan-leo-primary-directions/Alan%20Leo%20Primary%20Directions.pdf)：
  世界平行是到子午圈距离与各自半日弧成比例；用于区分 rapt parallel 与
  mundane parallel；
- [ADR-0313](0313-western-primary-direction-mundane-parallels.md)：既有
  mundane parallel 的 `f`、半日弧与 90 条配对口径；
- 不复制第三方代码、数据表或示例字符串；不含 mundane parallel 本身、
  rapt parallel、黄道平行/反平行、其他半日弧体系、其他方向点、其他
  时间键、解释文本、盘种、界面或 LAP。
