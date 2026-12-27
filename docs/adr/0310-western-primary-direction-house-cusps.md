# ADR-0310：西洋主限十曜至十二宫头

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`include/qizheng/western.hpp` 新增
  `PrimaryDirectionCusp`、`PrimaryDirectionCuspSet` 与
  `primary_directions_to_house_cusps(chart, options)`；
  `src/western.cpp` 复用 `primary_directions` 的四角结果，并按
  Placidus 比例半日弧求八个非角宫头；`tests/western_test.cpp` 与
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
  Placidus 比例半日弧，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 24 域“其他方向点”
  缺口
- 决定：把主限的目标点从四个角点扩展到十二宫头；四角宫头（上升、天底、
  下降、中天）沿用既有角点公式与结果，其余八个宫头按 Placidus 比例
  半日弧求正逆弧

## 背景

主限已有十曜至中天/天底/上升/下降的 RA/OA/OD 弧（ADR-0202、0255）与
十曜两两的 Placidus 比例半日弧（ADR-0264），以及黄道平行/反平行族
（ADR-0309）；第 24 域仍记“其他方向点未实现”。公开主限资料把非角点
（包括中间宫头）的弧按 Placidus 比例半日弧度量，而四个角点按
`RA`/`OA`/`OD` 度量；本仓库已有两类公式，正好可以统一成一个“十曜至
十二宫头”入口。

## 决定

1. 新增 `PrimaryDirectionCusp`：`body`（十曜之一）、`cusp`（1..12）、
   `direct_arc_deg`、`converse_arc_deg`、`direct_years`、
   `converse_years`、`direct_jd_tdb`、`converse_jd_tdb`；
   新增 `PrimaryDirectionCuspSet`：本命 TDB、`ramc_deg`、时间键参数、
   `frame` 回显与 `directions`。
2. `primary_directions_to_house_cusps(chart, options)` 复用
   `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`），
   返回固定 120 条（十曜按 `kBodyOrder`，每曜内按宫头编号 1..12）。
3. 四角宫头不读取 `chart.houses`：
   - 1（上升）、4（天底）、7（下降）、10（中天）直接取
     `primary_directions(chart, options)` 中该星体的对应条目，弧、
     年数与日期逐字段一致；
   - 即 1 按 `OA − (RAMC + 90°)`、4 按 `RA − (RAMC + 180°)`、
     7 按 `OD − (RAMC + 270°)`、10 按 `RA − RAMC`，角点为
     `[0,360)` 且非零时正逆互补。
4. 其余八个宫头（2、3、5、6、8、9、11、12）：
   - 黄经取 `chart.houses.cusp_longitudes_deg[cusp-1]`，黄纬视为 0；
   - 由该黄经与日期真黄赤交角求日期真赤道 `RA`/`δ`，按
     `AD = asin(tan φ tan δ)`、`DSA = 90° + AD`、`NSA = 90° − AD`、
     `H = RAMC − RA`（归一到 `(-180°,180°]`）求半天弧与子午距
     `MD`（上半 `|H|`、下半 `180° − |H|`）；
   - 星体（受推体）使用 `options.frame` 指定的坐标（`InMundo` 实际
     视黄纬、`InZodiaco` 黄纬视为 0），同样求半天弧与 `MD`；
   - `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
     `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`，均为
     `[0,180]`，1e-9° 内为 0；年数与 TDB 按同一时间键映射，
     `direct_years` 非负、`converse_years` 非正。
5. 校验与错误：
   - 先调用 `primary_directions`，其选项、本命时刻、GAST、真黄赤交角、
     地理位置、十曜坐标及升落条件等错误原样带
     `primary directions to house cusps` 上下文返回；
   - 八个非角宫头的黄经须有限，且其半天弧/子午距可计算；否则返回带
     宫头编号的错误；四角宫头对应的 `houses` 黄经即使非有限也不读取；
   - 结果非有限时返回错误。
6. 不包含行星至行星、平行/反平行、恒星/虚点/中点/阿拉伯点作为方向点、
   其他时间键、解释文本、页面或 LAP；不调用星历、不修改 `Chart` 与
   既有主限 API。四角与非角宫头使用不同子法则，是本仓库显式的公开口径
   选择。

## 验证

- `tests/western_test.cpp`（桩盘，RAMC 130°、纬度 40°、黄赤交角
  23.4392911°、等宫 30° 宫头）：
  - 固定 120 条、星体/宫头顺序、表头选项回显；
  - 四角宫头（1/4/7/10）与 `primary_directions` 对应条目逐字段一致；
  - 八个非角宫头按独立 RA/δ、半日弧、子午距与比例公式重算正逆弧并
    核对年数/符号；
  - 四角宫头在 `houses` 中置 NaN 仍成功；非角宫头 NaN 报错；
  - `InZodiaco` 下十曜黄纬全 NaN 仍成功，`InMundo` 报错；
  - 错误路径覆盖零速率与缺曜。
- `tests/chart_jpl_test.cpp`（真实 DE440s）：120 条逐条核对四角与
  `primary_directions` 一致、非角独立重算、顺序与两套 `frame`；四角
  宫头 NaN 忽略、非角宫头 NaN 报错；十曜黄纬 NaN 时 `InZodiaco`
  成功、`InMundo` 失败。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 第 24 域新增“十曜至十二宫头”领域 API；四角结果与既有角点 API
  保持完全一致，非角宫头按新的显式口径提供；既有 40 条、90 条、
  黄道平行族与 `Chart` 不变。
- 不含页面或 LAP。

## 来源与边界

- 角点弧（RA/OA/OD）与 Placidus 比例半日弧规则沿用
  [ADR-0202](0202-western-primary-direction-arcs.md)、
  [ADR-0255](0255-western-primary-direction-in-zodiaco.md)、
  [ADR-0264](0264-western-primary-direction-between-bodies.md) 中已记录的
  Alan Leo《Primary Directions》、Lilly/Zadkiel 系《An Introduction to
  Astrology》与公开主限条目的说明；
- “MC/IC 按 RA、ASC/DSC 按 OA/OD、非角点按比例半日弧”的子法则分类
  参考公开主限研究整理
  [Primary Directions Parallel Family Matrix](https://raw.githubusercontent.com/wiki/TheDaniel166/moira/primary_directions_parallel_family_matrix.md)
  与 Heaven Astrolabe 对 rapt parallel 的比例说明；本仓库只采用这一
  分类中关于“非角点按比例半日弧”的公开数学关系，将其应用到宫头黄经
  （黄纬 0），并自行实现与验证；不复制其代码、表格、示例数据或
  字符串。
