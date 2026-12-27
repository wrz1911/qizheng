# ADR-0312：西洋主限 Placidian rapt parallel（Placidus 联合运动）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`include/qizheng/western.hpp` 新增
  `PrimaryDirectionRaptParallel`、`PrimaryDirectionRaptParallelSet` 与
  `primary_directions_rapt_parallels(chart, options)`；`src/western.cpp`
  按公开的半日弧联合运动公式实现直接/逆向弧；`tests/western_test.cpp` 与
  `tests/chart_jpl_test.cpp` 增加桩盘/真实 DE440s 核对；复用
  `PrimaryDirectionOptions`；不修改 `Chart`、既有主限 API、星历、盘种、
  界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0202](0202-western-primary-direction-arcs.md) 的四角点弧、
  [ADR-0255](0255-western-primary-direction-in-zodiaco.md) 的
  `InMundo`/`InZodiaco` 选项、
  [ADR-0264](0264-western-primary-direction-between-bodies.md) 的
  Placidus 比例半日弧、
  [ADR-0309](0309-western-primary-direction-zodiacal-parallels.md) 的黄道
  平行/反平行，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 24 域
  “世界平行/rapt parallel”缺口
- 决定：实现口径可从公开资料还原的 Placidian **rapt parallel**（两星
  同时被日周运动推动、按半天弧比例求第二距离）直接/逆向弧；世界平行
  （mundane parallel/contra-parallel）、Regiomontanus 等其他体系不作本轮
  范围

## 背景

主限领域已实现四角点弧、行星至行星 Placidus 比例半日弧、黄道平行族与
十曜至十二宫头；第 24 域仍记世界平行/rapt parallel 等未实现。公开资料
把 rapt parallel 与 mundane parallel 区分开：

- rapt parallel：两星同时被 Primum Mobile 的运动推动，当它们到子午圈的
  距离与各自半日弧成比例（即“同距”）时成相；不是固定一星而移动另一星
  的 mundane parallel。
- 计算规则（Alan Leo、Placidus 表与 Heaven Astrolabe 整理）：两星半日弧
  之和 : 应用星半日弧 = 两星赤经差 : 第二距离；应用星的主子午距与第二
  距离之差为弧。

本仓库已有半日弧/子午距基础设施，故可把这一明确分支做成独立 API；不把
mundane parallel 并入，避免与现有 `primary_directions_between_bodies`
的“比例半日弧、固定一星”口径混淆。

## 决定

1. 新增 `PrimaryDirectionRaptParallel`：
   - `promissor`（被推动/接近角点的星，即公开公式中 “planet applying to
     the angle”）、`significator`（固定参照星），两者互不相同；
   - `direct_arc_deg`、`converse_arc_deg`、`direct_years`、
     `converse_years`、`direct_jd_tdb`、`converse_jd_tdb`。
   新增 `PrimaryDirectionRaptParallelSet`：本命 TDB、`ramc_deg`、
   时间键参数、`frame` 与 `directions`。
2. `primary_directions_rapt_parallels(chart, options)` 复用
   `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`），
   返回 90 条（`promissor` 按 `kBodyOrder`、`significator` 按
   `kBodyOrder` 跳过同一星体）。
3. 每星先按 `options.frame`（`InMundo` 实际视黄纬、`InZodiaco` 黄纬视 0）
   求日期真赤道 RA/δ、`AD = asin(tan φ tan δ)`、`DSA = 90° + AD`、
   `NSA = 90° − AD`、`H = RAMC − RA`（归一到 `(-180°, 180°]`）；
   `|H| < DSA` 为地平线上：
   - 当前半天弧 `SA_primary` = 地平线上 `DSA` / 下方 `NSA`；
   - 相反半天弧 `SA_converse` = 地平线上 `NSA` / 下方 `DSA`；
   - 子午距 `MD` = 上方 `|H|` / 下方 `180° − |H|`；
   - 逆向子午距 `MD_converse = 180° − MD`。
4. 直接弧：
   - 若 `promissor` 与 `significator` 分处地平线上下，先取
     `significator` 赤经的对宫（+180°）；
   - `ΔRA = smallest_angle(RA_prom−RA_sig调整后)`（最小角距）；
   - `secondary = ΔRA × SA_primary(prom) / (SA_primary(prom) +
     SA_primary(sig))`；
   - `direct_arc_deg = |MD_prom − secondary|`。
5. 逆向弧：
   - `ΔRA' = (RA_sig − RA_prom) mod 360`（顺行差，不做对宫调整）；
   - `secondary' = ΔRA' × SA_converse(prom) / (SA_converse(prom) +
     SA_primary(sig))`（`significator` 仍用当前半天弧）；
   - `converse_arc_deg = |MD_converse(prom) − secondary'|`。
6. 两条弧均在 `[0,180]`，1e-9° 内视为 0；`direct_years` 非负、
   `converse_years` 非正（精确时均为 0），日期按时间键映射。
7. 校验与错误：选项（速率、年长、`frame`）、本命时刻、GAST、
   真黄赤交角、地理位置、十曜坐标与升落条件、半日弧退化与
   `MD` 越界返回带 `primary directions rapt parallels` 上下文的错误；
   `InMundo` 要求黄纬有限且在 `[-90,90]`，`InZodiaco` 只用黄经。
   不读取宫头、上升/中天、速度、`Chart::aspects` 或 GMST，不调用星历、
   不修改 `Chart`、既有主限 API、盘种或界面。
8. 不包含：mundane parallel/contra-parallel（星体到另一星的子午/地平
   反射位置）、Regiomontanus/Campanus 等其他体系、其他方向点、其他时间键、
   解释文本、页面或 LAP；本方法是项目显式采用的一种公开窄口径，不声称
   是唯一的主限体系。

## 验证

- `tests/western_test.cpp`（桩盘，RAMC 130°、纬度 40°、黄赤交角
  23.4392911°）：
  - 表头、固定 90 条、星体顺序；
  - 独立按 RA/δ、半日弧、子午距、半球对宫调整、最小/顺行赤经差与
    比例公式重算全部条目，核对正逆弧、年数与 TDB；
  - `InZodiaco` 下十曜黄纬全 NaN 仍成功，取一对 (Sun→Moon) 独立重算
    核对；`InMundo` 对非有限黄纬报错；
  - 错误路径：零速率、缺曜。
- `tests/chart_jpl_test.cpp`（真实 DE440s）：90 条逐条独立重算与顺序核对，
  `InZodiaco` 十曜黄纬 NaN 时成功、`InMundo` 失败。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 第 24 域新增 rapt parallel 领域 API；mundane parallel、Regiomontanus
  等仍未实现；既有 40/90/120 条主限、黄道平行族与 `Chart` 不变。
- 不含页面或 LAP。

## 来源与边界

- rapt parallel 的两星同时运动、距离与半日弧成比例，以及
  “semi-arcs sum : semi-arc of the planet applying : difference of right
  ascensions : secondary distance” 的规则参考 Alan Leo《Primary
  Directions》、Placidus 表与
  [Heaven Astrolabe: Calculating rapt parallels, Placido method](https://heavenastrolabe.wordpress.com/2010/08/20/calculating-rapt-parallels-placido-method/)；
- 直接弧分处地平线上下时取 `significator` 赤经对宫、逆向弧使用
  `promissor` 的相反半天弧与 `180° − MD`、顺行赤经差，参考公开主限研究
  整理的 Placidian rapt-parallel 分支
  [Primary Directions Parallel Family Matrix](https://raw.githubusercontent.com/wiki/TheDaniel166/moira/primary_directions_parallel_family_matrix.md)
  及其列出的 Leo/Heaven Astrolabe 例子；这些边界处理是本仓库为固定窄
  口径而采用的显式规则。
- 本仓库只采用公开数学关系自行实现，不复制其代码、表格、示例数据或
  字符串。
