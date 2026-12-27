# ADR-0309：西洋主限黄道平行族（等赤纬黄道点）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`include/qizheng/western.hpp` 新增
  `PrimaryDirectionParallelKind`（`Parallel`/`ContraParallel`）、
  `primary_direction_parallel_kind_name`、`PrimaryDirectionParallel`、
  `PrimaryDirectionParallelSet` 与
  `primary_directions_zodiacal_parallels(chart, options)`；
  `src/western.cpp` 实现等赤纬黄道点求解与 Placidus 比例半日弧计算；
  `tests/western_test.cpp` 与 `tests/chart_jpl_test.cpp` 增加桩盘/真实
  DE440s 核对；复用 `PrimaryDirectionOptions`；不修改 `Chart`、既有
  主限 API、星历、盘种、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0202](0202-western-primary-direction-arcs.md) 的十曜至
  四角点主限弧、[ADR-0255](0255-western-primary-direction-in-zodiaco.md)
  的 `InMundo`/`InZodiaco` 坐标选项、
  [ADR-0264](0264-western-primary-direction-between-bodies.md) 的
  Placidus 比例半日弧，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 24 域“平行/反平行”
  缺口
- 决定：只实现可查得明确书面口径的 Ptolemaic 黄道平行/反平行族
  （declination-equivalent），以“源星赤纬 → 等赤纬黄道度数 → 比例
  半日弧”三步求弧；世界平行（Placidian mundane parallel）、rapt
  parallel、Regiomontanus 等其他体系不在本轮范围

## 背景

主限领域已有十曜至四角点（in-mundo 日周弧与 in-zodiaco 黄道投影）
以及十曜两两的 Placidus 比例半日弧（ADR-0202、0255、0264），但
第 24 域仍记“平行/反平行未实现”。公开资料把“平行”分成不同关系族：

- Zodiacal parallel：公开说明为“把一颗星体引导到与另一颗星体具有相同
  赤纬的黄道度数所在之处”（如 DirectionalAstrology 的 “Zodiacal and
  Mundane Parallels” 节）；等赤纬黄道度数按
  `sin δ = sin ε · sin λ` 求解。
- Mundane parallel：公开说明为两星体到子午圈/地平圈的距离与各自
  半日弧成比例，或位于该圈两侧等距；Alan Leo《Primary Directions》
  另有 “Rapt Parallels” 等分支。不同来源的归一化公式与分支命名并不
  完全一致。

本轮先固化前者的明确公式，后者不强行套用；ADR-0264 已声明的
“不实现平行/反平行”在此被部分推进：黄道平行族已实现，世界平行与
rapt/其他极球体系仍未实现。

## 决定

1. 类型与名称：
   - `PrimaryDirectionParallelKind { Parallel, ContraParallel }`；
   - `primary_direction_parallel_kind_name` 返回“平行”“反平行”，
     未知枚举值为空；
   - `PrimaryDirectionParallel` 保存 `significator`、`promissor`、
     `kind`、等效黄道度数 `target_longitude_deg`、该点赤纬
     `target_declination_deg` 以及 `direct_arc_deg`/`converse_arc_deg`、
     对应年数与 TDB；
   - `PrimaryDirectionParallelSet` 保存本命 TDB、RAMC、时间键参数、
     `frame` 回显与 `directions`。
2. 等赤纬黄道点：
   - 源星（promissor）的赤纬 `δ_源` 由 `frame` 决定：`InMundo` 用视
     黄经与视黄纬求得的日期真赤道赤纬；`InZodiaco` 用视黄经、黄纬视为 0
     求得的赤纬。
   - `Parallel` 取目标赤纬 `δ_目标 = +δ_源`，`ContraParallel` 取
     `δ_目标 = −δ_源`。
   - 目标黄道度数（黄纬 0）满足 `sin δ_目标 = sin ε · sin λ`，ε 为本命
     日期真黄赤交角；`|sin δ_目标| ≤ sin ε` 时给出
     `λ = asin(sin δ_目标 / sin ε)` 与 `180° − λ` 两个解（归一到
     `[0, 360)`），在至点 `|δ_目标| = ε` 处两解合并；解按黄经升序。
   - `|δ_源|` 大于黄赤交角时不存在等赤纬黄道度数，该有序对的该类型
     不输出条目。
3. 弧的度量：
   - 被推动星（significator）与等效黄道点各自求日期真赤道 `RA`/`δ`、
     `AD = asin(tan φ tan δ)`（φ 本命地理纬度）、日半弧
     `DSA = 90° + AD`、夜半弧 `NSA = 90° − AD`；
   - `H = RAMC − RA` 归一到 `(−180°, 180°]`；`|H| < DSA` 取地平线上
     半天 `SA = DSA`、`MD = |H|`，否则取 `SA = NSA`、
     `MD = 180° − |H|`；
   - `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`；
     `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；两条弧均在
     `[0,180]`，1e-9° 内的弧视为 0；`direct_years` 非负、
     `converse_years` 非正，`jd_tdb` 按
     `options.arc_deg_per_year` 与 `options.year_days` 映射（默认
     1°/年、365.2422 天/年）。
   - 某等效黄道点在本命纬度不能升落（`|tan φ tan δ| > 1`）、半天弧
     退化或子午距越界时，该解跳过；星体自身作为被推动星候选的同类
     几何失败仍按原 API 语义返回错误。
4. 结果顺序与数量：
   - `directions` 按 `kBodyOrder` 排列 `significator`，再按
     `kBodyOrder` 排列 `promissor` 并跳过同一星体，再按
     `Parallel`、`ContraParallel` 顺序，最后按 `target_longitude_deg`
     升序；每个有序对与类型最多两条。
   - `PrimaryDirectionParallelSet` 的 `frame` 回显 `options.frame`；
     `ramc_deg` 为地方视恒星时。
5. 选项与错误：
   - 复用 `PrimaryDirectionOptions`；速率与年长须有限正数、`frame`
     须为两个合法枚举值；本命 TDB、GAST、地理经度须有限，地理纬度在
     `(−90,90)`，真黄赤交角在 `(0,90)`；`InMundo` 要求十曜黄经与黄纬
     有限且黄纬在 `[−90,90]`，`InZodiaco` 只用黄经（黄纬可非有限）。
   - 缺少十曜、必要黄经/黄纬非法、任一颗星体作为被推动星候选时半日弧
     无法计算、结果非有限，均返回带
     `primary directions zodiacal parallels` 上下文的错误。
6. 不在本轮范围：
   - 世界平行（按子午距/半日弧比例等口径）、rapt parallel、converse
     rapt parallel、Regiomontanus/Campanus/Topocentric/Morinus 等平行族；
   - 恒星或虚点作为源星/被推动星、其他时间键、其他主限体系、解释文本、
     页面或 LAP。
7. 不修改 `primary_directions`、`primary_directions_between_bodies`、
   `PrimaryDirectionOptions`、`Chart`、星历、应用界面或 LAP。

## 验证

- `tests/western_test.cpp`（桩盘，RAMC 130°、地理纬度 40°、黄赤交角
  23.4392911°）：
  - 名称“平行”“反平行”与未知枚举空串；
  - 独立用 `RA/δ`、半日弧、子午距与 `sin δ = sin ε sin λ` 生成期望
    条目，并逐条核对显著性/源星/类型顺序、`target_longitude_deg`
    （≤1e-8°）、`target_declination_deg`、正逆弧与年数/TDB；
  - `InZodiaco` 忽略黄纬（十曜黄纬全 NaN 仍得到相同结果），`InMundo`
    对非有限黄纬报错；
  - 错误路径：速率 0、年长 0、非法 `frame`、缺曜、非有限黄经、
    高纬度极圈。
- `tests/chart_jpl_test.cpp`（真实 DE440s）：
  - 独立重算每个条目的源星赤纬、等赤纬黄道点、目标赤纬（含
    `sin δ = sin ε sin λ` 关系）、正逆弧、年数与 TDB，核对排序与
    无自身对；
  - `InMundo` 与 `InZodiaco` 两套结果分别校验；十曜黄纬全置 NaN 时
    `InZodiaco` 仍通过、`InMundo` 报错。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 第 24 域从“无平行/反平行”变为“已实现 Ptolemaic 黄道平行/反平行，
  世界平行与 rapt/其他体系仍缺”；既有主限 40 条、90 条与
  `PrimaryDirectionOptions` 不变。
- 新增领域 API 只在核心库，不改变盘面、页面、LAP 或截图。

## 来源与边界

- “Zodiacal parallel is formed by directing a body to the place held by
  a zodiacal degree which has the same declination as that held by a
  planet to which direction is made”与 “Mundane parallel … at the same
  distance on one side of the meridian or horizon … on the other side”
  参考
  [Directional Astrology](https://ia801408.us.archive.org/32/items/DirectionalAstrology/DirectionalAstrology.pdf)
  的 “Zodiacal and Mundane Parallels” 节；
- “Any two heavenly bodies are in mundane parallel when they are at
  distances from the meridian that are proportional to their
  semi-arcs” 与 rapt parallels 的说明参考
  [Alan Leo, Primary Directions](https://archive.org/download/alan-leo-primary-directions/Alan%20Leo%20Primary%20Directions.pdf)；
- Ptolemaic 黄道平行族的“保留/反射赤纬 → 求等赤纬黄道点 → 按比例
  半日弧等子法则度量”表述参考公开研究整理
  [Primary Directions Parallel Family Matrix](https://raw.githubusercontent.com/wiki/TheDaniel166/moira/primary_directions_parallel_family_matrix.md)；
  该资料同时把 Placidus mundane parallel 记为尚待固定公式，本仓库据此
  只实现黄道平行族。
- 本仓库只采用上述公开数学关系自行实现检测、求解与验证，不复制其
  代码、表格、示例数据或字符串。
