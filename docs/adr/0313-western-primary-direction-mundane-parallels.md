# ADR-0313：西洋主限 Placidian mundane parallel（世界平行）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`include/qizheng/western.hpp` 新增
  `PrimaryDirectionMundaneParallel`、`PrimaryDirectionMundaneParallelSet`
  与 `primary_directions_mundane_parallels(chart, options)`；
  `src/western.cpp` 按比例半日弧与带符号归一化子午距实现直接/逆向弧；
  `tests/western_test.cpp` 与 `tests/chart_jpl_test.cpp` 增加桩盘/真实
  DE440s 独立重算；复用 `PrimaryDirectionOptions`；不修改 `Chart`、既有
  主限 API、星历、盘种、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0264](0264-western-primary-direction-between-bodies.md) 的
  Placidus 比例半日弧、[ADR-0309](0309-western-primary-direction-zodiacal-parallels.md)
  的黄道平行/反平行、[ADR-0310](0310-western-primary-direction-house-cusps.md)
  的十曜至十二宫头、[ADR-0312](0312-western-primary-direction-rapt-parallels.md)
  的 rapt parallel，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md)
  第 24 域“世界平行（Placidus mundane parallel）未做”
- 决定：实现 Placidian **mundane parallel** 的窄口径：一颗参照星固定在
  本命位置，另一颗被推动星沿日周运动到与参照星位于子午圈两侧、且两者
  “到子午圈的距离 / 各自半天弧”相等的第一个位置；给出直接（顺行）与
  逆向（逆行）各一条最小非负弧。世界反平行（mundane contra-parallel）、
  Regiomontanus 等体系、其他方向点与页面/LAP 不作本轮范围

## 背景

主限领域已有四角点弧、黄道投影、行星至行星比例半日弧、黄道平行族、
十曜至十二宫头与 rapt parallel；第 24 域仍记世界平行等未实现。公开
主限资料把世界平行与 rapt parallel 区分开：

- Alan Leo《Primary Directions》的 “Mundane Parallels and Rapt Parallels”
  一节把 mundane parallel 定义为两星到子午圈的距离与各自半日弧成比例；
  rapt parallel 则是两星同被日周运动推动的“同距”状态；
- Lilly《An Introduction to Astrology》关于 mundane parallels 的表述：
  两星半日弧相同时，位于子午圈两侧的等距离位置即世界平行；
- Heaven Astrolabe 对 rapt parallel 的计算文章明确区分：mundane parallel
  是一点固定在出生位置、另一点移动；rapt parallel 两点都被推动。

因此本轮把“一点固定、一点移动”的世界平行作为独立窄分支，与已有的
rapt parallel 与黄道平行族并列。本仓库采用公开数学关系自行实现与验证，
不复制第三方代码、表格、示例数据或字符串。

## 决定

1. 新增类型与函数：
   - `PrimaryDirectionMundaneParallel`：`promissor`、`significator`、
     `direct_arc_deg`、`converse_arc_deg`、`direct_years`、
     `converse_years`、`direct_jd_tdb`、`converse_jd_tdb`；
   - `PrimaryDirectionMundaneParallelSet`：`natal_jd_tdb`、`ramc_deg`、
     `arc_deg_per_year`、`year_days`、`frame`、`directions`；
   - `primary_directions_mundane_parallels(chart, options)`。
2. `promissor` 是被推动星，`significator` 是固定参照星，两者互不相同；
   结果按 `promissor`（`kBodyOrder`）→`significator`（`kBodyOrder`，跳过
   同星）排列，固定 90 条；复用 `PrimaryDirectionOptions`（默认 1°/年、
   365.2422 天/年、`InMundo`）。
3. 每颗星按 `options.frame`（`InMundo` 实际黄纬、`InZodiaco` 黄纬视为 0）
   求 RA/δ、`AD = asin(tan φ tan δ)`、`DSA = 90° + AD`、
   `NSA = 90° − AD`、`H = signed(RAMC − RA)`、地平线上/下、子午距
   `MD`（上方 `|H|`、下方 `180° − |H|`）与当前半天弧 `SA`。
4. 归一化带符号子午比例：
   `f = sign(H) × MD / SA`，地平线上 `MD = |H|`、`SA = DSA`，地平线下
   `MD = 180° − |H|`、`SA = NSA`。`f ∈ [-1,1]`，东侧为负、西侧为正，
   `0` 在子午圈（中天/天底），`±1` 在地平线（升/落）。
5. 目标：`t = −f_significator`，即被推动星到达子午圈另一侧的等比例位置。
   一个日周内两个解：
   - `H_upper = t × DSA_promissor`（地平线上）；
   - `H_lower = signed(180° − t × NSA_promissor)`（地平线下）。
6. 弧：
   - 直接弧 = 沿 `H` 增加方向（日周顺行，星向西移动）到两个解的最小
     非负模 360° 弧；
   - 逆向弧 = 沿 `H` 减少方向（星向东移动）到两个解的最小非负模 360° 弧；
   - 两条弧各在 `[0,360)`，1e-9° 内视为 0；通常至多 180°；仅参照星恰在
     地平线（`|f_significator| = 1`）而两个解合一时，直接或逆向弧可接近
     360°；
   - `direct_years = direct_arc / arc_deg_per_year`（非负）、
     `converse_years = −converse_arc / arc_deg_per_year`（非正）；日期
     `natal_jd_tdb + years × year_days`。
7. 校验沿用 rapt parallel：十曜齐全；本命 TDB、GAST、地理经度有限；
   纬度在 `(-90,90)`；真黄赤交角在 `(0,90)`；`InMundo` 需要黄经/黄纬
   有限且黄纬在 `[-90,90]`（`InZodiaco` 忽略黄纬）；每颗星
   `tan φ tan δ` 须在 `[-1,1]`、`DSA/NSA > 1e-9`；选项非法、缺曜、
   非有限坐标或结果同样返回带 `primary directions mundane parallels`
   上下文的错误。不读取宫头、上升/中天、速度、`Chart::aspects` 或
   GMST，不调用星历、不修改 `Chart`、既有主限 API、盘种或界面。
8. 不包含：世界反平行（mundane contra-parallel）、rapt parallel（另有
   ADR-0312）、黄道平行/反平行（另有 ADR-0309）、以地平线为轴的
   平行、Regiomontanus 等其他半日弧体系、其他方向点（恒星、虚点、
   中点、阿拉伯点）、其他时间键、解释文本、页面或 LAP。

## 验证

- 桩盘（`tests/western_test.cpp`）：
  - 独立按 RA/δ、AD、DSA/NSA、H、归一化比例与两解重算全部 90 条直接/
    逆向弧、年数与 TDB，核对表头、顺序与计数；
  - `InZodiaco` 以黄纬 0 重算并忽略十曜黄纬 NaN，`InMundo` 对 NaN 报错；
  - 覆盖零速率与缺曜错误。
- 真实 DE440s（`tests/chart_jpl_test.cpp`）：逐条独立重算 90 条；核对
  两套 `frame`、`InMundo` 黄纬 NaN 报错与表头。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 领域层补齐 Placidus 世界平行（单动点）窄分支，与 rapt parallel、
  黄道平行族并列，均保持独立固定条数（90 或按类型）且不写入 `Chart`。
- 应用暂无对应页面、盘种、LAP 或截图；后续如接入由应用层单独 ADR 决定。

## 来源与边界

- Alan Leo,
  [*Primary Directions*](https://archive.org/download/alan-leo-primary-directions/Alan%20Leo%20Primary%20Directions.pdf)
  的 “Mundane Parallels and Rapt Parallels” 节：世界平行是到子午圈距离
  与各自半日弧成比例；rapt parallel 为两星同被推动；
- William Lilly,
  [*An Introduction to Astrology*](https://books.google.ee/books?id=5icSAAAAYAAJ&pg=PA410&output=html_text)
  关于 mundane parallels 的公开文本：同半日弧的两星位于子午圈两侧等距
  位置；
- [Heaven Astrolabe: Calculating rapt parallels, Placido method](https://heavenastrolabe.wordpress.com/2010/08/20/calculating-rapt-parallels-placido-method/)
  对 mundane parallel（一点固定、一点移动）与 rapt parallel（两点都移动）
  的区分；
- 公开主限研究整理
  [Primary Directions Parallel Family Matrix](https://raw.githubusercontent.com/wiki/TheDaniel166/moira/primary_directions_parallel_family_matrix.md)
  仅用于确认分支名称与边界（此为二手对照，不复制其代码、表格或示例）；
- 本仓库的带符号子午比例 `sign(H) × MD / SA`、两个方位解、直接/逆向
  最小非负弧与排除范围，是为固定窄口径而显式写出的本仓库规则；未采用
  mundane contra-parallel、地平线轴平行、其他宫制（Regiomontanus 等）
  或其他时间键。只采用公开数学关系自行实现与验证，不复制第三方代码、
  表格、示例或字符串。
