# ADR-0264：西洋主限行星至行星（Placidus 比例半日弧）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `PrimaryDirectionBetween`、
  `PrimaryDirectionBetweenSet` 与
  `primary_directions_between_bodies(chart, options)`；采用 Placidus
  比例半日弧法求十曜两两之间的正向/逆向主限弧（`options.frame` 支持
  `InMundo`/`InZodiaco`）；位于 `qizheng::western` 核心库；不修改
  `Chart`、既有 `primary_directions`、星历、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0202](0202-western-primary-direction-arcs.md) 与
  [ADR-0255](0255-western-primary-direction-in-zodiaco.md) 的后续说明；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0202](0202-western-primary-direction-arcs.md) 的十曜至
  四角点弧、[ADR-0255](0255-western-primary-direction-in-zodiaco.md) 的
  黄道投影选项，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 24 域
  “特殊盘型”的“行星至行星主限/半日弧”缺口
- 决定：以十曜两两之间的 Placidus 比例半日弧口径实现行星至行星主限，
  返回有序对的正向/逆向弧与时间键；不实现 Regiomontanus 极球法、
  平行/反平行或其他方向点

## 背景

[ADR-0202](0202-western-primary-direction-arcs.md) 与
[ADR-0255](0255-western-primary-direction-in-zodiaco.md) 只求十曜到
中天/天底/上升/下降的直接/逆向日周弧，明确不含行星至行星主限与半日弧
方法。公开资料对行星至行星主限给出 Placidus 比例半日弧规则：设推动星
（significator）的半天弧为 `SA_s`、它到所在半天子午线的赤道距离为
`MD_s`，受推星（promissor）的半天弧为 `SA_p`、子午距为 `MD_p`，则
`SA_s : MD_s = SA_p : second`，即 `second = SA_p × MD_s / SA_s`，弧为
`second` 与 `MD_p` 之差。反向方向交换两星。该规则与十曜至角点的
“日周弧互补”不同；本 ADR 采用它作为行星至行星主限的显式口径。

## 决定

1. 新增 `PrimaryDirectionBetween`：
   - `significator`、`promissor`：均为十曜且互不相同；
   - `direct_arc_deg`：Placidus 正向弧
     `|MD_p − SA_p × MD_s / SA_s|`；
   - `converse_arc_deg`：交换两星后的弧
     `|MD_s − SA_s × MD_p / SA_p|`，也等于 `promissor` 至
     `significator` 的正向弧；
   - `direct_years` 非负、`converse_years` 非正（精确时均为 0）；
   - `direct_jd_tdb`/`converse_jd_tdb` 以同一时间键映射，逆向日期可早于
     本命。
2. 每条弧均在 `[0, 180]` 度；除退化情形外 `direct + converse ≠ 180°`
   （与星体至角点的日周弧不同），1e-9° 内的弧视为 0（年与日期同样为 0）。
3. 每颗星的半日弧与子午距定义（`φ` 为本命地理纬度）：
   - 由黄经/黄纬（`InZodiaco` 时黄纬视为 0）与真黄赤交角求日期真赤道
     `RA`/`δ`；`AD = asin(tan φ tan δ)`；
   - 日半弧 `DSA = 90° + AD`、夜半弧 `NSA = 90° − AD`；
   - `H = RAMC − RA`（归一到 `(-180°, 180°]`）；`|H| < DSA` 为地平线上
     （取 `SA = DSA`、`MD = |H|`，即到上中天的赤道距离），否则地平线下
     （取 `SA = NSA`、`MD = 180° − |H|`，即到下中天的赤道距离）；
   - `|H| = DSA` 的地平点按“地平线下”处理，此时 `MD = SA`（比例位置
     为 1），与阈值两侧极限一致；
   - 半天弧须大于 1e-9°（退化弧返回错误），`MD` 须在 `[0, SA]` 内；
     浮点边界超出 1e-9° 时返回错误，否则收敛到边界。
4. `PrimaryDirectionBetweenSet` 保存本命 TDB、`ramc_deg`、采用的时间键、
   `frame` 回显与 `directions`；`directions` 按 `kBodyOrder` 排列
   significator、再按 `kBodyOrder` 排列 promissor 并跳过同一星体，固定
   90 条。
5. 新增 `primary_directions_between_bodies(chart, options)`，复用
   `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）：
   - `InMundo` 使用实际视黄纬；`InZodiaco` 只用视黄经（黄纬可为非有限值）；
   - 要求十曜齐全、本命时刻与地理经度有限、地理纬度在 `(-90, 90)`、
     GAST 有限、真黄赤交角在 `(0, 90)`；每颗星的
     `tan φ tan δ` 须在 `[-1, 1]`，天球极（`|δ| = 90`）、不能在本命
     纬度升落或半天弧退化的星体返回错误；
   - 选项、坐标、缺曜、极圈或时间键映射溢出返回带
     `primary directions between bodies` 上下文的错误；
   - 不读取宫头、本命上升/中天、宫位、速度、`Chart::aspects` 或 GMST，
     不调用星历、不修改 `Chart`。
6. 不包含星体至角点（既有 `primary_directions` 不变）、Regiomontanus
   极球法、其他半日弧体系、平行/反平行、恒星或虚点作为推动/受推星、
   其他时间键、解释文本、页面或 LAP。本方法是项目显式采用的一种公开
   口径，不声称是唯一的主限体系。

## 验证

- 桩盘（十曜中太阳在中天、月亮在天底、水星在上升、金星在下降，其余四
  曜带黄纬）：
  - 90 条有序对的星体顺序与 `kBodyOrder` 一致；
  - 逐对独立用 `RA/δ`、`AD = asin(tan φ tan δ)`、`DSA/NSA`、`H`、
    `SA`、`MD` 重算正逆弧，核对 `[0,180]`、`direct`/`converse` 数值、
    `direct_years ≥ 0`、`converse_years ≤ 0` 与日期映射；
  - 太阳（中天）—月亮（天底）与 水星（上升）—金星（下降）的精确弧为 0；
  - 太阳→水星的直接弧等于水星子午距、逆向弧等于太阳半日弧；
  - `converse(s,p) = direct(p,s)`、`direct(s,p) = converse(p,s)`；
  - 忽略角度、宫头、GMST 与速度；
  - `InZodiaco` 结果与 `InMundo` 不同（木星黄纬 5°）、黄纬非有限在
    `InZodiaco` 下被忽略、在 `InMundo` 下报错；
  - 错误：非法速率/年长/`frame`、缺曜、非有限黄经、非有限/越界黄纬、
    非有限 GAST、非法黄赤交角、非法地点、极圈纬度与天球极星体。
- 真实 DE440s：
  - 对默认 `InMundo` 的 90 条有序对逐条独立重算半日弧与子午距，核对
    正逆弧、时间键、顺序与交换恒等式；
  - 对 `InZodiaco` 同样逐条重算（黄纬视为 0），并把十曜黄纬全设为非
    有限后再次核对 `InZodiaco` 成功、`InMundo` 失败。
- 三套构建零警告、CTest（18/18、19/19、19/19）与 LAP 冒烟通过；
  Markdown 链接与 `git diff --check` 通过；应用界面与截图未改动。

## 后果

- 第 24 域仍为“部分”：新增行星至行星的 Placidus 比例半日弧主限；
  仍缺 Regiomontanus 极球法或其他半日弧体系、平行/反平行、其他方向点、
  矫正、12/13 分盘与盘面/LAP 接入；25 域总体计数不变；
- 既有 `primary_directions` 的 40 条星体至角点弧、默认结果与
  `Chart` 不变；新函数与 `PrimaryDirectionOptions` 兼容复用。

## 来源与边界

比例半日弧规则参考 Lilly/Zadkiel 系《An Introduction to Astrology》的
“As the semi-arc of the significator is to its distance from the meridian,
so is the semi-arc of the place of the aspect to its second distance”与
“second distance 与 first distance 之差为 arc of direction”公开说明，以及
Alan Leo《Primary Directions》的
“As the semi-arc of the preceding body or point is to its meridian
distance, so is the semi-arc of the succeeding body or point to its second
distance”和交换两星求逆向方向的规则；也参考
[Primary direction (astrology)](https://en.wikipedia.org/wiki/Primary_direction_%28astrology%29)。
半日弧取星体所在半球的日/夜半弧、子午距取到该半球子午线的赤道距离、
正向与逆向分别交换两星，以及地平点的取半边规则，是本仓库为消除资料
差异而采用的显式约定。本仓库按公开球面天文关系自行实现，不复制其
表格、示例、代码、数据或软件。
