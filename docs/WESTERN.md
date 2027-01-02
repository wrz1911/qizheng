# 西洋占星领域

`qizheng::western` 是 [ADR-0016](adr/0016-western-astrology-and-chart-menu.md)
确定加入的第二个盘种领域。当前已完成共享天文/输入基础、本命盘领域、
应用盘种菜单、西洋本命盘单页与应用内时间/地点输入。
返照时刻查找与 TDB→UT1 换算已进入领域；太阳/太阴返照盘已由应用接入。
流年叠盘（transit）领域已实现：流年十曜、本命落宫与流年→本命相位；
应用流年双轮页与共享目标时刻输入已接入，并显示流年自身上升/中天、
本命/流年两套十二宫宫头、流年十曜自身宫位与流年星体间相位；流年相位
范围搜索领域（`find_transit_aspects`）已实现，应用层日期范围搜索面板已由
[ADR-0054](adr/0054-app-transit-range-search.md) 接入。
次限推运的时间键与应用推运双轮页已接入（应用支持逆向次限推运及推运→本命
相位，见 [ADR-0049](adr/0049-app-progression-double-wheel.md)）；
次限推运相位范围搜索领域（`find_progression_aspects`）已实现，应用层
推运搜索面板已由 [ADR-0069](adr/0069-app-progression-range-search.md) 接入；
三限推运 T I 与 T II/minor 时间键、T I/T II 相位范围搜索已有独立领域 API（ADR-0175、ADR-0189、ADR-0203、ADR-0204），尚未接入盘面或 LAP；
次限、三限与 T II/minor 推运盘的领域构建已有独立 API（ADR-0193、ADR-0203，位于 `qizheng_ephemeris`），尚未接入盘面或 LAP；
太阳弧角方向领域（`build_solar_arc_chart`）与双轮页面已接入应用；
太阳弧相位范围搜索领域（`find_solar_arc_aspects`）已实现，应用层
太阳弧搜索面板已由 [ADR-0071](adr/0071-app-solar-arc-range-search.md) 接入；
共享目标时刻与“[ADR-0048](adr/0048-app-western-solar-arc-chart.md)”
决定页面布局与不可用边界。
关系盘（合盘）领域与应用双轮关系盘页已接入：两张已建本命盘之间的
互落宫位与 base→partner 跨盘相位；第二盘由启动参数或“第二盘”面板
输入，未覆盖字段沿用第一盘；关系盘跨盘相位表与圆盘连线可由
[ADR-0095](adr/0095-app-relationship-aspect-filter.md) 接入的相位分组/
单星体筛选收窄，互落宫位与两盘宫头/升中不筛选。
比较盘应用页面已接入：两张本命盘各自独立计算并在同一页左右并列，
显示各自轮盘、宫位、盘内相位线、盘内相位文本表与十曜；不新增独立的
比较盘领域算法（见 [ADR-0076](adr/0076-app-western-comparison-chart.md)
与 [ADR-0143](adr/0143-western-comparison-aspect-table.md)）。
组合中点盘（composite）领域与单轮组合盘页已接入应用：两盘星体/宫头
取中点并计算合成盘内相位；第二盘可由启动参数或应用内“第二盘”面板
输入，未覆盖字段沿用第一盘；合成中天重算宫头（参考地点宫头法）领域由
[ADR-0040](adr/0040-western-composite-reference-place.md) 实现，应用可由
顶部“参考地点”面板切换中点/参考地点宫头法并填写第三地点（ADR-0041）。
戴维森时空盘（Davison）领域 API 已实现（ADR-0177）：以两侧显式 UT1 的
时间中点、纬度算术平均与较短弧经度中点重建真实星盘；尚未接入应用页面。
马盘（Marks chart）领域 API 已实现（ADR-0181）：以一方本命与戴维森
关系盘再做一次戴维森中点，两方各得一张；尚未接入应用页面。
古典尊贵、特殊度数、接纳、定位星链、光线传递/收集、夹宫、吉星围合、
光线围攻、al-Biruni 围合与光线围困、围困干预、遏制、围攻虐待、
尊贵评分/宫神星等古典参数已有独立领域 API，尚未接入盘面或 LAP；
详见下文各节。
固定恒星目录、视位置（含太阳引力偏折）、黄经相位（盘点与恒星之间）、合相接触、赤纬平行/反平行（盘点与恒星之间）与每日升落/中天领域 API 已实现（ADR-0192、ADR-0206、ADR-0207、ADR-0208、ADR-0269、ADR-0270，位于
`qizheng_ephemeris`，60 颗 BSC5 子集），尚未接入盘面、恒星环或 LAP。
本地真太阳时（ADR-0273）、平太阳时/均时差（ADR-0274）、显式时区/
夏令时规则（ADR-0277，`qizheng/local_time.hpp`；实现位于 tyme4cpp 1.4.0
的 `tyme::time`）与 IANA TZif 时区数据适配（ADR-0295，
`qizheng/iana_time.hpp`；解析位于 tyme4cpp 1.5.0 的 `tyme::time`）领域
API 已实现，尚未接入界面或 LAP。
龙首盘（draconic）与泛音盘（harmonic）领域构建已实现（ADR-0194），
尚未接入盘面或 LAP。

## 已实现

### 地理坐标与时间

- `qizheng::GeoLocation`：经度东经为正、纬度北纬为正，单位度。
- `qizheng::tt_jd_from_tdb(jd_tdb)`：TDB 儒略日到 TT 的反演；按
  `tdb_minus_tt_seconds` 迭代四次，用于把星历 TDB 输入转成恒星时所需的 TT。
- `qizheng::tt_jd_from_ut1(jd_ut1)`：由 UT1 求 TT，按 UT1 历日年份处的
  GoodStar ΔT 年表计算并用 TT 年份再迭代一次；年份须在 1..3000 内，
  非有限、越界或结果非有限返回错误；是离线模型，不是 IERS EOP/DUT1。
- `qizheng::tdb_jd_from_ut1(jd_ut1)`：先由 UT1 求 TT，再加 TDB−TT 级数；
  用于由 UT1 时间中点构造自洽的 `ChartRequest`。
- `qizheng::ut1_jd_from_tdb(jd_tdb)`：先求 TT，再在 UT1 历日年份处用
  GoodStar ΔT 年表迭代求 `TT − ΔT`；是离线 ΔT 模型，不是 IERS
  EOP/DUT1。供返照时刻等只有 TDB 的结果换算 UT1 使用。
- `qizheng::civil_from_ut1_jd(jd_ut1)`：把 UT1 儒略日转为秒取整的 UT1
  民用时，供返照信息块显示；它不做 UTC 转换或闰秒处理。
- 时区、夏令时、本地民用时和地点库仍由后续输入层处理，领域层只接收
  显式 UT1/TT 或可换算成二者的时间；真太阳时另由下文“真太阳时”章节的
  `western::apparent_solar_time` 提供；显式时区/夏令时规则由下面的
  `local_time_to_utc` / `utc_to_local_time` 提供（不含内置时区数据库、
  历史变更与闰秒），城市库仍由输入层处理。

### 本地时区与夏令时规则（Civil Time Rules）

`qizheng::local_time_to_utc` 与 `qizheng::utc_to_local_time`
（`qizheng/local_time.hpp`，ADR-0277）以调用方给出的显式规则换算本地
民用时与 UTC 民用时，不内置 IANA 时区数据库（实现位于 tyme4cpp 1.4.0
的 `tyme::time`，见 `tyme/time/local_time.h`；本仓库只保留公共头与转换
适配层）：

- `MonthWeekday` 描述每年重复的切换点：`month`（1..12）、`week`
  （1..4 为该月第 N 个，5 为该月最后一个）、`weekday`（0=周日..6=周六）、
  `minute_of_day`（0..1439，秒固定 0）；
- `LocalTimeRule`：`standard_offset_minutes` 与
  `daylight_offset_minutes` 为本地相对 UTC 的分钟偏移（UTC + 偏移 = 本地
  钟点，东区为正，范围 [-720, 840]）；开启 `daylight_saving` 时要求
  夏令时偏移大于标准偏移，`daylight_start` 按标准时解释、
  `daylight_end` 按夏令时解释；开始与结束不得相同；允许跨年（南半球）；
- `local_time_to_utc(local, rule, options)`：对标准时与夏令时偏移各求
  一个 UTC 候选，再按该 UTC 瞬时是否处于夏令时判断有效性；两个候选
  都有效（夏令时结束造成重复）按 `options.ambiguity`（Reject/Earlier/
  Later）处理；都无效（夏令时开始造成缺失）按 `options.gap`
  （Reject/ShiftForward；后者返回顺延夏令时差值后的有效本地时与对应
  UTC）；唯一有效时返回该解；
- `utc_to_local_time(utc, rule)`：求 UTC 瞬时采用的偏移与夏令时状态，
  再加到 UTC 得到本地民用时；`LocalTimeConversion` 返回 `local`、`utc`、
  `offset_minutes` 与 `daylight_saving`；
- 输入 `CivilDateTime` 年份 1..3000、日期按既有历法校验（1582-10-15 起
  格里历、此前儒略历，1582-10-05..14 不存在）、秒有限且 [0,60)；输出
  年份须在 1..3000；
- 不处理闰秒（秒 60 输入拒绝）、不内置时区数据库/历史政治变更/城市库/
  海拔，不计算真/平太阳时或均时差，不调用星历或系统时钟，不修改输入；
  应用仍以显式 UTC/UT1 输入，四柱仍不做时区/真太阳时换算。

### IANA TZif 时区数据（IANA Time Zones）

`qizheng::IanaTimeZone`（`qizheng/iana_time.hpp`，ADR-0295）按调用方
提供的 IANA TZif 文件（如 `/usr/share/zoneinfo/Asia/Shanghai`）换算
本地与 UTC 民用时，不内置时区数据库（解析位于 tyme4cpp 1.5.0 的
`tyme::time`，见 `tyme/time/tzif.h`）：

- `IanaTimeZone::load(path)`：读取并解析 TZif v1–v4 文件（转换表、
  类型/缩写表与 v2+ 尾部 POSIX TZ 规则）；每次调用重新读取、不缓存；
  文件不存在或格式不支持返回错误（原样透传 `tzif` 上下文）；
- `utc_to_local(utc)` / `local_to_utc(local, options)`：换算结果
  `IanaTimeConversion` 含 `local`、`utc`、`offset_seconds`（秒，保留历史
  LMT 秒级偏移）与 `daylight_saving`；重复本地时（Reject/Earlier/Later）
  与缺失（Reject/ShiftForward）沿用 `LocalTimeOptions`；
- 输入 `CivilDateTime` 校验与输出年份 1..3000 同 ADR-0277；不处理闰秒，
  不访问网络或系统时区环境变量；不修改 `Chart`、`local_time` API、界面
  或 LAP；见 [ADR-0295](adr/0295-qizheng-iana-tzif-time-zone-adapter.md)。

### 真太阳时（Apparent Solar Time）

`qizheng::western::apparent_solar_time` 有两个入口：

- `apparent_solar_time(sun_longitude_deg, sun_latitude_deg,
  true_obliquity_deg, gast_deg, longitude_deg)`：先由视太阳黄经/黄纬与
  真黄赤交角求日期真赤道赤经
  `α=atan2(cos β sin λ cos ε − sin β sin ε, cos β cos λ)`；地方时角
  `H=normalize(GAST+东经−α)`；真太阳时 `hours=(12+H/15) mod 24`。
  `ApparentSolarTime` 返回 `hour_angle_deg`（[0,360)）与 `hours`
  （[0,24)）。黄纬须在 [-90,90]、真黄赤交角须在 (0,90)，所有输入须有限；
- `apparent_solar_time(chart)`：读取本命太阳视黄经/黄纬、地球定向的
  GAST 与真黄赤交角、请求地点东经并调用标量入口；恒星黄道盘
  （`ChartOptions::sidereal.enabled`）返回错误；缺太阳或非有限输入也
  返回错误。不调用星历、不修改 `Chart`、不写入相位或界面。

本入口本身不含均时差或平太阳时（见下一节）；不含时区、夏令时、民用
日期、城市库或页面/LAP；应用仍以 UTC/UT1 输入，四柱不做真太阳时换算。

### 平太阳时与均时差（Mean Solar Time and Equation of Time）

`qizheng::western::mean_solar_time` 与
`qizheng::western::equation_of_time`：

- `mean_solar_time(jd_ut1, longitude_deg)`：UT1 视作格林尼治平太阳时，
  `ut1_hours = frac(jd_ut1 + 0.5) * 24`、
  `hours = (ut1_hours + 东经/15) mod 24`；`MeanSolarTime` 返回
  `hours`（[0,24)）；`jd_ut1` 与东经须有限；
- `mean_solar_time(chart)`：读取 `ChartRequest::jd_ut1` 与请求地点东经；
  不调用星历、不修改 `Chart`；
- `equation_of_time(mean_hours, apparent_hours)`：均时差 = 真太阳时 −
  平太阳时；差值按 24 小时取主值并归一到 (−12,12]（恰为 −12 取 +12）；
  `EquationOfTime` 返回 `hours`、`degrees = hours*15`、
  `minutes = hours*60`；两输入须有限；
- `equation_of_time(chart)`：分别调用 `apparent_solar_time(chart)` 与
  `mean_solar_time(chart)` 再求差；恒星黄道盘或太阳/GAST/交角/经度非法
  时返回错误。

不包含时区、夏令时、民用日期、城市库、均时差的其他符号约定或页面/
LAP；应用仍以 UTC/UT1 输入。

### 地球定向与恒星时

`qizheng::earth_orientation(jd_ut1, jd_tt)` 返回
`qizheng::EarthOrientation`：

- `gmst_deg`：格林尼治平恒星时；
- `gast_deg`：格林尼治视恒星时；
- `true_obliquity_deg`：真黄赤交角。

实现采用：

- Earth Rotation Angle 与 IERS Conventions (2010) 第 5 章的 ERA 型 GMST
  多项式，时间参数为 TT，UT1 只进入 ERA；
- 与星历相同的 tyme4cpp IAU 2000B 章动；
- 视恒星时加入 `Δψ cos ε` 以及 Ω、2Ω 主导补充项；其余很小的
  分点差补充项在注释中说明省略范围。

`qizheng::local_apparent_sidereal_time_deg(gast, location)` 返回
`wrap360(gast + 东经)`。东经为正时地方恒星时比格林尼治大。

### 上升与中天

`qizheng::western::angles(last, true_obliquity, latitude)` 由地方视恒星时
（`last`）、真黄赤交角与北纬为正的地理纬度计算真黄道/真春分点下的：

- 中天：`atan2(sin θ, cos θ cos ε)`，保持原公式；
- 上升：先取 `atan2(cos θ, -(sin θ cos ε + tan φ sin ε))`；在极区
  （`|φ| + ε > 90°`）若该交点位于西方地平线（时角 `(0°, 180°)`）则加
  180° 取上升点；黄道与地平线在子午圈上相切的退化情形（`|φ| = 90° − ε`
  且交点位于子午圈）取东点 `θ + 90°`；接近 0°/360° 的极小值归零；
- 均归一到 `[0, 360)`。

### 宫位制

`qizheng::western::house_cusps(system, last, true_obliquity, latitude)`
目前支持二十四种宫制：

- **Placidus**：按每个宫头黄道点的半日弧三等分。
  记 `θ` 为地方视恒星时、`ε` 为真黄赤交角、`φ` 为纬度，
  `δ(λ)=asin(sin ε sin λ)`，`SD(λ)=acos(-tan φ tan δ(λ))`。对 11、12、
  2、3 宫分别解
  `α(λ)=θ + f·SD(λ)+offset`，其中 `f`/`offset` 为
  `1/3,0`、`2/3,0`、`2/3,60°`、`1/3,120°`；黄经到赤经的换算为
  `α(λ)=atan2(cos ε sin λ, cos λ)`，其余宫头由对宫加 180° 得到。
  迭代不收敛或遇到极圈附近未定义的半日弧时返回错误，不静默改用其他宫制。
- **Whole Sign（整宫制）**：第一宫宫头是上升所在星座的 `0°`，后续宫头
  每 30° 一个，与上升的精确度数无关；精确上升/中天仍由 `angles` 单独返回。
- **Porphyry**：令 `A` 为上升、`M` 为中天、`I=M+180°`（天底）、
  `D=A+180°`（下降）；四个黄道象限 `A→I`、`I→D`、`D→M`、`M→A`
  各三等分。1/4/7/10 宫头分别为 `A/I/D/M`，2/3、5/6、8/9、11/12
  宫头为对应象限的前两分点。
- **Equal**：第一宫头取精确上升 `A`，其余宫头依次为
  `A+30°(n−1)`；中天不一定与第 10 宫头重合。
- **Alcabitius**：以黄经到赤经公式求上升点的赤经 `α_A`，把上升点的
  半日弧 `α_A − RAMC` 三等分，得到 11/12 宫头的赤经；再把
  `RAMC+180°` 到 `α_A` 的弧三等分，得到 2/3 宫头。赤经投影回黄道用
  `λ=atan2(sin α, cos α cos ε)`。4/7/10 宫头分别取天底、下降与中天。
- **Campanus**：把卯酉圈按 30° 分段；每个分点与地平圈南北点确定一个
  位置圈，其与黄道的前向交点即宫头。12/11 宫头分别取地平线上方
  `+30°/+60°` 的卯酉圈分点，2/3 宫头取下方 `−30°/−60°`；5/6 与
  11/12、8/9 与 2/3 互为 180° 对宫。
- **Regiomontanus**：把天赤道按 30° 分段；每个分点与地平圈南北点
  确定的位置圈与黄道相交得到宫头。11/12 宫头分别取
  `RAMC+30°/+60°` 的赤道分点，2/3 宫头取 `RAMC+120°/+150°`；
  5/6/8/9 为 11/12/2/3 的 180° 对宫。
- **Koch**：先求中天点赤纬 `δ_MC=asin(sin MC·sin ε)` 的半日弧
  `SA=acos(−tan φ·tan δ_MC)`；11/12/2/3 宫头分别取
  `Asc(θ−2SA/3)`、`Asc(θ−SA/3)`、`Asc(θ+SA/3)`、`Asc(θ+2SA/3)`，
  其中 `θ` 为地方视恒星时；1/4/7/10 宫头取上升、天底、下降与中天，
  5/6/8/9 取对应宫头的 180° 对宫。`|φ| ≥ 90°−ε`、半日弧无定义或
  `SA` 余弦自变量越界时返回错误，不静默改用其他宫制。
- **Equal(MC)**：第 10 宫头取精确中天 `MC`，第 n 宫头为
  `MC + (n−10)·30°`（模 360°）；第 1 宫头是 `MC+90°`，不保证与上升
  重合。
- **Morinus**：把天赤道按 `θ+(n−10)·30°` 的赤经分为十二等段，将各
  赤道点投影到黄道：`λ=atan2(sin α·cos ε, cos α)`；宫头不依赖地理
  纬度，第 10 宫头一般不等于精确中天。
- **Topocentric**：对 11/12/2/3 宫头分别取 `H=30°/60°/120°/150°` 和
  极因子 `1/3、2/3、2/3、1/3`，令 `tan P=tan φ·factor`，
  `R=θ+H−90°`，宫头为
  `λ=atan2(cos R, −(sin R·cos ε + tan P·sin ε))`；1/4/7/10 宫头取
  上升、天底、下降与中天，5/6/8/9 取对应宫头的 180° 对宫。
- **Vehlow**：等宫变体；上升点落在第一宫中间，第 1 宫头为 `A − 15°`，
  第 n 宫头为 `A − 15° + 30°(n−1)`（模 360°）；每宫 30°，第 10 宫头
  一般不等于精确中天。
- **Meridian（Axial Rotation）**：把天赤道按赤经等分十二段并以时圈投影到
  黄道；第 1..12 宫头取 `α = θ + 90° + 30°(n−1)`（模 360°），
  `λ = atan2(sin α, cos α cos ε)`。第 10 宫头为精确中天（`α=θ`），
  第 1 宫头是赤道上升点，不保证与真上升重合；不依赖地理纬度。
- **Pullen SD（Sinusoidal Delta）**：在上升/中天的黄道象限内按正弦等差
  宫宽律分配三宫。记两互补象限中较小者为 `q`，`n = (90°−q)/4`、
  `x = (q−30°)/2`；压缩象限宽 `x+n, x, x+n`，扩张象限宽
  `x+3n, x+4n, x+3n`；`q<30°` 时压缩象限改用 `q/2, 0, q/2`。
  宫头 1/4/7/10 仍取上升、天底、下降与中天。
- **Pullen SR（Sinusoidal Ratio）**：令 `x = q/(2r+1)`，数值解
  `q·r³(2+r)/(2r+1) = 180°−q` 的 `r ≥ 1`；压缩象限宽 `rx, x, rx`，
  扩张象限宽 `xr³, xr⁴, xr³`；`q→0°` 时以 `(0,0,0)` 与 `(0,180°,0)`
  为极限。宫头 1/4/7/10 仍取上升、天底、下降与中天。
- **Sripati**：以 Porphyry 宫头 `P_1..P_12` 为基准（`P_1` 上升、
  `P_10` 中天），令 `P_0 = P_12`；Sripati 宫头
  `S_i = P_{i-1} + ((P_i − P_{i-1}) mod 360°)/2`（沿顺行黄道弧取相邻
  Porphyry 宫头的中点，模 360°）。上升与中天分别落在第 1、10 宫内部，
  宫头 1/10 不等于上升/中天；四角点不满足有序黄道象限
  （`normalize(I−A) + normalize(D−I) ≠ 180°`，1e-9° 容差）时返回错误
  `Sripati house cusps require ordered ecliptic quadrants`。
- **Krusinski（Krusinski-Pisa）**：过上升点 `A` 与天顶 `Z` 的大圆（垂直
  圈）自 `A` 起每 30° 分十二段，朝北天顶为正、90° 为 `Z`；各分点沿时圈
  （保持赤经）投到黄道。设上升点赤道向量
  `a=(cos A, sin A cos ε, sin A sin ε)`、天顶向量
  `z=(cos φ cos θ, cos φ sin θ, sin φ)`、`u=normalize(z−(z·a)a)`，则
  分点 `p(t)=cos t·a+sin t·u`、黄经
  `λ(t)=normalize(atan2(p_y, p_x cos ε))`。宫头 1 = 上升 `A`、
  12/11 = `λ(+30°)/λ(+60°)`、10 = 中天 `M`、2/3 = `λ(−30°)/λ(−60°)`，
  4/5/6/7/8/9 为 10/11/12/1/2/3 的对宫加 180°；`θ` 为地方视恒星时。
  四角点不满足有序黄道象限（1e-9° 容差）时返回错误
  `Krusinski house cusps require ordered ecliptic quadrants`；上升方向与
  天顶方向重合或分点落在天球极时也返回错误。
- **Savard-A**：卯酉圈自东点（赤纬 0）到天顶（赤纬 = 纬度），赤纬为
  纬度 1/3、2/3 的两条赤纬圈与卯酉圈交点为锚点；过锚点与地平圈南北点
  的位置圈与黄道相交得宫头 11/12（东侧）与 3/2（西侧镜像），其余对宫
  加 180°，宫头 1/4/7/10 取上升/天底/下降/中天。设东点
  `E=(−sin θ, cos θ, 0)`、天顶 `Z=(cos φ cos θ, cos φ sin θ, sin φ)`、
  北点 `N=Z×E`；卯酉圈上自东点起弧长 `t` 的锚点
  `a±=±cos t·E + sin t·Z`，其中 `sin t = sin(kφ/3)/sin φ`（`k=1,2`；
  `|sin φ| ≤ 1e-12` 时取赤道极限 `sin t = k/3`）。位置圈法向
  `m=N×a` 与黄道 `v(λ)=(cos λ, sin λ cos ε, sin λ sin ε)` 的交点满足
  `P cos λ + Q sin λ = 0`（`P=m_x`，`Q=m_y cos ε + m_z sin ε`），
  `λ0=atan2(−P, Q)`，按 `v·a` 正负在 `λ0` 与 `λ0+180°` 间选取锚点
  所在半圆（东侧）或其对半（西侧镜像）。四角点不满足有序黄道象限
  （1e-9° 容差）时返回错误
  `Savard-A house cusps require ordered ecliptic quadrants`；位置圈与
  黄道重合（`|P|+|Q| ≤ 1e-15`）时也返回错误。
- **Carter Poli-Equatorial**：以上升点赤经为起点，在天赤道按赤经每 30° 分
  十二宫头，再沿时圈投影到黄道：`RA_A=atan2(sin A cos ε, cos A)`、
  `RA_i=normalize(RA_A+30°(i−1))`、`λ_i=normalize(atan2(sin RA_i,
  cos RA_i cos ε))`。宫头 1 直接取上升 `A`（数学上等于 `RA_A` 的投影，
  直接取上升使上升点恰落在宫头 1 时稳定判为第 1 宫）、宫头 7 为其对宫
  +180°，宫头 10 不一定与中天重合；不依赖半日弧或迭代。
- **APC（Ascendant Parallel Circle）**：按公开 APC sector 闭式由纬度 φ、
  真黄赤交角 ε 与 LAST θ 计算 12 宫头：上升差
  `κ = atan(tan φ tan ε cos θ / (1 + tan φ tan ε sin θ))`，上升赤纬
  `δ_A = atan(sin κ / tan φ)`（赤道与极点按极限处理）；第 1/2/3/5/6 宫为
  地平下侧（`k = n − 1`）、第 8/9/11/12 宫为地平上侧（`k = n − 13`），取
  平行圈赤经锚点 `a = κ + θ + 90° + k(90° ∓ κ)/3`，再由
  `λ = atan2(tan δ_A tan φ sin θ + sin a, cos ε (tan δ_A tan φ cos θ + cos a)
  + sin ε tan φ sin(θ − a))` 投影到黄道；宫头 4/10 取天底/中天；极区
  （`|φ| ≥ 90° − ε`）且原始 `AC − MC` 为负时 12 宫头整体加 180°。与
  Swiss Ephemeris 2.10.03 的 12 宫头一致；输入校验同其他宫制，不静默回退。

- **Natural Gradient（自然梯度）**：宫头固定为白羊 0° 起每 30° 一宫
  `cusp[i] = 30° × i`，不依赖 LAST、真黄赤交角或纬度；等价于以春分点为
  起点的等宫制，不随上升/中天转动；仍经过公共输入校验。

- **Horizontal（Azimuthal）**：把地平圈从东点起分成十二个 30° 方向。
  由 `θ`（LAST）、`ε` 与 `φ` 构造 `zenith`/`east`/`north`；第 1..6 宫头取
  方位角 `A_h = 90° − 30°(h−1)`（`φ ≥ 0`）或 `90° + 30°(h−1)`（`φ < 0`）
  的过天顶垂直圈与黄道的交点中方位角等于 `A_h` 的那一个；第 4 宫头显式
  取天底（中天+180°），第 7..12 宫头为第 1..6 宫头加 180°；赤道按北半球
  方向，首宫头为东点（不是上升点）。黄道经过天顶/天底或垂直圈与黄道
  重合时返回错误。低南纬与部分恒星时下 Swiss Ephemeris 的 H 输出相对
  该公开定义可能相差 180°，本库按定义取东点。

- **Sunshine（Treindl）**：以太阳视赤纬 `δ⊙` 与纬度求升差
  `AD = asin(tan δ⊙ tan φ)`（`|tan δ⊙ tan φ| ≥ 1` 时取 `±(90° − 1e-10)`），
  昼/夜半日弧为 `90° + AD` / `90° − AD`，各三等分后按球面三角投影到黄道；
  宫头 1/10 取上升/中天，4/7 为其对宫。若 `normalize(上升 − 中天)` 落在
  `[180°, 360°)`（上升位于中天之前一侧的差为负），先把上升与中天各加
  180°；若中天在地平线下（`|φ − δ_MC| > 90°`，`δ_MC = atan(sin LAST tan ε)`），
  再为第 2/3/5/6/8/9/11/12 宫头各加 180°。领域 `house_cusps` 只能经
  五参重载 `house_cusps(system, last, true_obliquity, latitude,
  sun_declination_deg)` 计算该宫制；四参重载对它返回错误，不静默回退；
  `build_chart` 会自动以 provider 求太阳视赤纬并调用五参重载（ADR-0515）。
  太阳赤纬须有限且位于 `(-90, 90)`；球面三角的 `c < 1e-6°` 退化时返回错误。
  Swiss Ephemeris 2.10.03 的 I 在同一组输入下（含高纬轴交换与中天翻转）
  与本实现一致。

- **Sunshine（Makransky）**：与 Treindl 同一公开 Sunshine 定义的替代解
  （Swiss Ephemeris 2.10.03 的 'i'）。以太阳视赤纬求升差
  `AD = asin(tan δ⊙ tan φ)`；若 `|tan δ⊙ tan φ| ≥ 1` 返回错误（太阳在
  该纬度不升/不落）。昼/夜半日弧 `90° ± AD` 各三等分，偏移绝对值与南纬
  `rah = 180° + rah` 后，经球面三角求 `a`/`b`/`c`/`f`/`zd`/`pole`/`q`/`w`，
  再按 Makransky 的 `w` 分支（含 90°/270°/180° 与 `z > 90°` 边界）投影到
  黄道。`normalize(上升 − 中天)` 为负时只翻转上升，中天不变；1/4/7/10
  宫头取上升、中天+180°、上升+180°、中天；南半球宫头按该解的宫头
  `+180°` 规则处理。该宫制同样只能经五参 `house_cusps` 计算，四参重载
  返回错误；`build_chart`、`house_cusp_phased_aspects` 的 provider 重载与
  `fixed_star_cusp_phased_aspects` 自动按 provider 求太阳视赤纬。

Placidus 在约 66.56° 以上可能因黄道点变成拱极而不可定义；测试覆盖
65°N 成功与 70°N 返回错误的边界。Koch 以 `|φ| ≥ 90°−ε` 为极圈边界，
测试覆盖 66°N 成功与 67°N 返回错误；Porphyry、Equal、Alcabitius、
Campanus、Regiomontanus、Koch、Topocentric 在参考用例中覆盖 65°N 与
南纬 33.9°；Campanus/Regiomontanus 的候选根无法落入对应半弧时返回
错误。Vehlow 与 Meridian 在同一组六个参考地点核对，另核对 Vehlow 的
30° 等分与上升点位于第一宫 15°、Meridian 与纬度无关且第 10/4 宫头等于
中天/天底，以及两者在 89°N 的可计算性。PullenSD 与 PullenSR 以等宫
退化（`q=90°`）、宽度不变量（宫宽和、对宫相等、象限和、SD 差值与
`q<30°` 零宽修正、SR 比值与定义方程）及 89°N 可计算性核对；极区上升点
修正（ADR-0519）后，70°N、LAST 240° 的四角顺序成立，两套宫制的 12 宫头
与 Swiss 2.10.03 参考一致。Sripati 在六个参考地点与 0°/65°N/89°N 核对
相邻 Porphyry 宫头中点、宫宽和为 360° 及上升/中天分别落入第 1/10 宫；
70°N、LAST 240° 的 12 宫头与 Swiss 一致。Krusinski 在六个参考地点与
0°/60°N/89°N 以独立向量公式核对宫头 2/3/11/12、宫宽和 360°、1/4/7/10
宫头与对宫；70°N、LAST 240° 的 12 宫头与 Swiss 一致。Savard-A 在六个
参考地点与 0°/60°N/89°N 以独立向量公式核对宫头、宫宽和 360°、
1/4/7/10 宫头与对宫；70°N、LAST 240° 的 12 宫头与 Swiss 一致（含极区
4/10 宫头对调）。Carter 在六个参考地点
与 0°/60°N/89°N/240°/70°N 以独立赤经投影公式核对宫头、宫宽和 360°、
宫头 1 等于上升、对宫 +180°。所有宫制共用 LAST、真黄赤交角与纬度的输入
校验；不静默改用其他宫制。

极区（`|φ| ≥ 90° − ε`）且原始 `AC − MC` 为负时：Campanus、Regiomontanus、
Topocentric 保持 1/7 宫头为已校正的上升/下降，其余宫头各加 180°；APC 以
闭式计算并把 12 宫头整体加 180°（ADR-0520、ADR-0521，全网格与 Swiss
2.10.03 一致）；Placidus 在该极圈内显式返回错误。

Horizontal（ADR-0505）由独立向量算法实现：以 LAST {123.456, 280.457} ×
ε {23.4, 15} × 纬度 {0, ±10, ±40, ±60, ±89} 网格核对宫头 1/2/3/5/6 的
方位角、对宫与天底/中天；与 Swiss Ephemeris 2.10.03 H 在 lat 40/−30 的
参考值差 < 1e-6°；赤道首宫头取东点；黄道过天顶/天底或垂直圈与黄道重合
时返回错误。

Sunshine（Treindl）（ADR-0514）需要太阳视赤纬，由五参重载计算：以 9 组
Swiss Ephemeris 2.10.03 I 参考样本（LAST 0/90/123.456/200/270/280.457，
ε 23.4/23.44，纬度 −30/0/40/67/80/89，太阳视赤纬 −20..20）逐项核对
12 宫头，差 < 1e-6°；80°N 轴交换样本核对宫头 1/10 同时 +180°、4/7 为
对宫；`200°/70°N` 的 ±20° 太阳赤纬退化输入（`c < 1e-6°`）返回错误；
四参调用 Sunshine、太阳赤纬 NaN/±90°/越界与 LAST/交角/纬度非法均报错；
五参对 Placidus/整宫制/Porphyry/Horizontal 与四参一致；开发期 5040 组
网格与 Swiss 2.10.03 I（除 96 组双方退化外）一致（最大差 4.3e-8°）。

Sunshine（Makransky）（ADR-0517）为同一 Sunshine 定义的替代解：9 组
Swiss 2.10.03 'i' 参考样本（含 89°S 与 80°N 轴翻转、58.5°N 的 md=90、
89°N、−30° 南纬、赤道）核对 12 宫头（差 < 1e-6°）与 1/10/4/7 宫头关系
（轴翻转时只上升 +180°、中天不变）；四参调用、太阳赤纬 NaN/±90°、
|tan δ⊙ tan φ| ≥ 1 报错；开发期 5040 组网格与 pyswisseph 2.10.03 'i'
一致（除 1344 组双方极区错误外，最大差 1.0e-10°）。其 build_chart 与
provider 宫头相位路径同 Treindl（ADR-0515/0516）。

领域 `HouseSystem` 枚举已包含以上二十四种值；应用输入面板的宫制选择器
仍只提供 Placidus 与整宫制，但启动参数 `--house-system` 已接受全部 24 种
规范名（大小写与连字符/下划线/空格/括号变体，如 `sunshine-treindl`、
`sunshine-makransky`、`natural-gradient`、`equal-mc`；默认 `placidus`），
LAP `state.house_system`/`state.input_house_system` 返回规范 id；应用宫头
相位视图改用带 provider 的重载，Sunshine 两解可用（ADR-0518）。界面
选择器扩展与页面中的宫制显示仍留待 UI 阶段。

新增 Koch、Equal(MC)、Morinus、Topocentric 的决定与验证见
[ADR-0157](adr/0157-western-house-systems-completion.md)。

新增 Vehlow 与 Meridian 的决定与验证见
[ADR-0241](adr/0241-western-vehlow-meridian-house-systems.md)。

新增 Pullen SD/SR 的决定与验证见
[ADR-0242](adr/0242-western-pullen-sinusoidal-house-systems.md)。

新增 Sripati 的决定与验证见
[ADR-0265](adr/0265-western-sripati-house-system.md)。

新增 Krusinski 的决定与验证见
[ADR-0266](adr/0266-western-krusinski-house-system.md)。

新增 Savard-A 的决定与验证见
[ADR-0267](adr/0267-western-savard-a-house-system.md)。

新增 Carter Poli-Equatorial 的决定与验证见
[ADR-0268](adr/0268-western-carter-poli-equatorial-house-system.md)。

新增 APC 的决定与验证见
[ADR-0280](adr/0280-western-apc-house-system.md)。

新增 Natural Gradient 的决定与验证见
[ADR-0281](adr/0281-western-natural-gradient-house-system.md)。

新增 Horizontal 的决定与验证见
[ADR-0505](adr/0505-western-horizontal-house-system.md)。

新增 Sunshine（Treindl）的决定与验证见
[ADR-0514](adr/0514-western-sunshine-treindl-house-system.md)。
Sunshine 建盘接入见 [ADR-0515](adr/0515-western-sunshine-chart-integration.md)；
宫头入相/出相 provider 重载与固定恒星宫头相位见
[ADR-0516](adr/0516-western-sunshine-cusp-phased-aspects.md)。
Sunshine（Makransky）变体见
[ADR-0517](adr/0517-western-sunshine-makransky-house-system.md)。

### 高奎林扇区（Gauquelin sectors）

`qizheng/western.hpp`（`qizheng_core`）提供高奎林 36 扇区的边界与归属
查询，不改变上面的二十四种宫制：

- `GauquelinSectorSet { cusp_longitudes_deg[36] }` 按扇区 1..36 的起点
  顺序给出边界黄经（[0,360)）：扇区 1 起于上升点、扇区 10 起于中天、
  扇区 19 起于下降点、扇区 28 起于天底；
- `gauquelin_sectors(LAST, true_obliquity, latitude)` 按 Placidus 比例
  半日弧九等分构造每象限 9 个扇区：从 MC 到 ASC 取半日弧 k/9
  （k=1..8）、从 ASC 到 IC 取夜半弧方向的九分（`1−k/9` 与偏移 `20k°`），
  与 Placidus 宫头共用 `placidus_cusp`（扇区 4/7/13/16/22/25/31/34
  分别对应 Placidus 12/11/9/8/6/5/3/2 宫）；输入 LAST 有限、交角
  `(0,90)`、纬度 `(-90,90)`，高于 Placidus 可定义纬圈或相邻边界重合
  时返回错误，不静默退化为等分口径；
- `gauquelin_sector_of(sectors, longitude_deg)` 返回 1..36 的扇区号：
  扇区 s 覆盖从 `cusp[s-1]` 沿黄经递减方向（图表顺时针、日周运动）到
  `cusp[s % 36]` 的弧，起点属于该扇区、终点属于下一扇区；边界全部有限
  且未覆盖时返回错误；
- `GauquelinZone`（`Neutral`/`Plus`）、`gauquelin_zone_name`（“中性区”
  “正区”）与 `gauquelin_sector_zone(sector)`：扇区 1–3、10–12、19–21、
  28–30 为正区（各角点起的三个扇区，公开 Gauquelin 标准），其余 24 个
  为中性区；扇区不在 1..36 报错；
- `GauquelinBodySector` 与 `GauquelinSectorStatistics`、`gauquelin_sector_statistics(chart)`：
  由本命盘 `orientation.gast_deg` 与地点求地方视恒星时、`gauquelin_sectors`
  求边界，十曜按 `chart.bodies[0..9]`（`kBodyOrder`）读取黄经并归入
  1..36 扇区，返回每曜的归一化黄经/扇区/区域、扇区星体计数
  （索引 0 = 扇区 1）、正区与中性区计数（合计 10）；需要 GAST 有限、
  真黄赤交角 (0,90)、地点经度有限且纬度 (-90,90)、Placidus 在该纬度
  可定义、十曜黄经有限；不读 `Chart::aspects`/宫头/速度，不调用星历、
  不修改 `Chart`；不包含统计检验/显著性判断、其他扇区数、解释文本、
  应用界面或 LAP；见
  [ADR-0298](adr/0298-western-gauquelin-sector-classification-statistics.md)。

### 恒星黄道与 ayanamsa

`qizheng::ayanamsa_deg(jd_tt, system, kind)` 求恒星黄道与热带黄道的
差值：

- `AyanamsaSystem`：`FaganBradley`、`Lahiri`、`Krishnamurti`、`Raman`、
  `Yukteshwar`、`UshaShashi`、`DeLuce`、`Hipparchos`、`Sassanian`、
  `BabylonianBritton`、`VettiusValens`、`Suryasiddhanta`、
  `SuryasiddhantaMeanSun`、`Aryabhata`、`AryabhataMeanSun`、`SSRevati`、
  `SSCitra`、`BabylonianKugler1`、`BabylonianKugler2`、`BabylonianKugler3`、
  `BabylonianHuber`、`BabylonianEtaPiscium`、`BabylonianAldebaran`、
  `J2000`、`J1900`、`B1950`、`Aryabhata522`、`Lahiri1940`、`LahiriVP285`、
  `KrishnamurtiVP291`、`LahiriICRC`、`SkydramMardyks`、
  `GalacticEquatorFiorenza`、`DjwhalKhul` 与 `JNBhasin`；
  `ayanamsa_system_name` 返回
  “Fagan/Bradley”“Lahiri”“Krishnamurti”“Raman”“Yukteshwar”“Usha/Shashi”
  “De Luce”“Hipparchos”“Sassanian”“Babylonian/Britton”
  “Vettius Valens”“Suryasiddhanta”“Suryasiddhanta, mean Sun”“Aryabhata”
  “Aryabhata, mean Sun”“SS Revati”“SS Citra”“Babylonian/Kugler 1”
  “Babylonian/Kugler 2”“Babylonian/Kugler 3”“Babylonian/Huber”
  “Babylonian/Eta Piscium”“Babylonian/Aldebaran = 15 Tau”“J2000”“J1900”
  “B1950”“Aryabhata 522”“Lahiri 1940”“Lahiri VP285”
  “Krishnamurti-Senthilathiban”“Lahiri ICRC”“Skydram (Mardyks)”
  “Galactic Equator (Fiorenza)”“Djwhal Khul”“J.N. Bhasin”；
- `AyanamsaKind`：`Mean` 为平春分点、`True` 为真春分点（加 IAU 2000B
  黄经章动 Δψ）；`ayanamsa_kind_name` 返回“平”“真”；
- Fagan/Bradley 取 B1950.0 的 SVP `335°57′28″.64`（等价 ayanamsa
  24°02′31″.36`）的字面 1950 年定义；Lahiri 取 J2000.0 的官方值
  `23°51′25″.53`；Krishnamurti（KP）取 J1900.0（JD 2415020.0 TT）的
  公开锚点 `22°21′50″`，按 P03 传播（不使用 KP 文献的 Newcomb 线性年率，
  与部分 KP 软件在 2000 年附近可能有约 20″ 差异）；Raman 取 J1912.0
  （JD 2419403.0 TT）的公开锚点 `21°11′29″`，按 P03 传播（不使用 Raman
  的自身线性年率，部分软件在 2000 年附近可能有约 0.3′ 差异）；Yukteshwar
  取 1894 年春分（JD 2412908.124575 TT）的公开锚点 `20°54′36″`（《The Holy
  Science》；部分版本记 1893 年），按 P03 传播（不使用其 54″/年线性岁差）；
  Usha/Shashi 取 J1900.0（JD 2415020.0 TT）的公开锚点 `18°39′39″.46`
  （Usha & Shashi《Hindu Astrological Calculations》1978，经 Swiss
  Ephemeris 公开文档转述），按 P03 传播；De Luce 取 1 Jan 1 BCE（儒略历，
  天文年 0；JD 1721057.5 TT）的零 ayanamsa 锚点（0°；Robert DeLuce
  《Constellational Astrology》1963 p.5，Swiss Ephemeris 公开文档说明其
  2.09 版按该历元零值 + 标准岁差校正），按 P03 传播；Hipparchos 取
  JD 1674484.0 TT 的公开锚点 `−9°20′`（−9.33333°；Swiss Ephemeris 公开
  ayanamsa 表的 `Hipparchos` 行），按 P03 传播，负值经归一化后锚点 Mean
  为 `350°40′00″`；Sassanian 取 JD 1927135.8747793 TT（约公元 564 年
  3 月 18 日）的零 ayanamsa 锚点（0°；Swiss Ephemeris 公开 ayanamsa 表的
  `Sassanian` 行），按 P03 传播；Babylonian/Britton 取 1 Jan 1 BCE（儒略历，
  天文年 0；JD 1721057.5 TT）的公开锚点 −3.2°（John P. Britton,
  "Studies in Babylonian lunar theory: part III. The introduction of the
  uniform zodiac", Arch. Hist. Exact Sci. (2010) 64:617–663, p.630；
  Swiss Ephemeris 公开 ayanamsa 表的 `Babylonian/Britton` 行），按 P03
  传播，负值经归一化后锚点 Mean 为 `356°48′`；Vettius Valens 取 1 Jan 150 CE
  （儒略历；JD 1775845.5 TT）的公开锚点 −2.9422°（Swiss Ephemeris 公开
  ayanamsa 表的 `Vettius Valens` 行，注明由 Holden 1995 p.12 的 Valens
  历元导出，取月交点口径），按 P03 传播，负值经归一化后锚点 Mean 为
  `357°03′28″`；Suryasiddhanta 取 JD 1903396.8128654 TT（21 Mar 499 CE，
  mean equinox of date，Ujjain 近正午）的零锚点（0°；Swiss Ephemeris 公开
  ayanamsa 表的 `Suryasiddhanta` 行），按 P03 传播；Suryasiddhanta,
  mean Sun 取同历元的 −0.21463395°（Swiss 表 `Suryasiddhanta, mean Sun`
  行），按 P03 传播，负值归一化后锚点 Mean 为 `359°47′12″`；Aryabhata 取
  JD 1903396.7895321 TT（21 Mar 499 CE，UT 6:56:55.57）的零锚点
  （0°；Swiss 表 `Aryabhata` 行），按 P03 传播；Aryabhata, mean Sun 取同
  历元的 −0.23763238°（Swiss 表 `Aryabhata, mean Sun` 行），按 P03 传播，
  负值归一化后锚点 Mean 为 `359°45′44″`；SS Revati 取 JD 1903396.8128654
  TT 的 −0.79167046°（Revati/ζ Psc 极黄经 359°50′；Swiss 表
  `SS Revati` 行），按 P03 传播，负值归一化后锚点 Mean 为 `359°12′30″`；
  SS Citra 取 JD 1903396.8128654 TT 的 2.11070444°（Citra/Spica 极黄经
  180°；Swiss 表 `SS Citra` 行），按 P03 传播；Babylonian/Kugler 1 取
  JD 1684532.5 TT 的 −5.66667°（Swiss 表 `Babylonian/Kugler 1` 行），
  按 P03 传播，负值归一化后锚点 Mean 为 `354°20′00″`；Babylonian/Kugler 2
  取同历元的 −4.26667°（`Babylonian/Kugler 2` 行），归一化为
  `355°44′00″`；Babylonian/Kugler 3 取同历元的 −3.41667°（`Kugler 3`
  行），归一化为 `356°35′00″`；Babylonian/Huber 取同历元的 −4.46667°
  （P. Huber, "Über den Nullpunkt der babylonischen Ekliptik", Centaurus 5
  (1958) p.192–208；`Babylonian/Huber` 行），归一化为 `355°32′00″`；
  Babylonian/Eta Piscium 取 JD 1673941 TT 的 −5.079167°（η Psc 上中天时
  为黄道零点；`Babylonian/Eta Piscium` 行），归一化为 `354°55′15″`；
  Babylonian/Aldebaran 取 JD 1684532.5 TT 的 −4.44138598°（公元前 100 年
  Aldebaran 位于金牛 15°；`Babylonian/Aldebaran = 15 Tau` 行），归一化为
  `355°33′31″`；J2000 取 J2000.0（JD 2451545.0 TT）的零锚点（0°；Swiss
  表 `J2000` 行），按 P03 传播；J1900 取 J1900.0（JD 2415020.0 TT）的零
  锚点（0°；`J1900` 行）；B1950 取 B1950.0（JD 2433282.42345905 TT）的零
  锚点（0°；`B1950` 行）；Aryabhata 522 取 JD 1911797.740782065 TT（Kali
  3623 = 522 CE，Ujjain）的零锚点（0°；`Aryabhata 522` 行）；Lahiri 1940
  取 J1900.0 的 22.44597222°（《Panchanga Darpan》；`Lahiri 1940` 行），
  按 P03 传播而不使用其 Newcomb 多项式；Lahiri VP285 取
  JD 1825235.2458513028 TT（285 CE mean sun 入白羊）的零锚点（0°；
  `Lahiri VP285` 行）；Krishnamurti-Senthilathiban 取
  JD 1827424.752255678 TT（mean equinox 291；D. Senthilathiban 2019）的
  零锚点（0°；`Krishnamurti-Senthilathiban` 行）；Lahiri ICRC 取
  JD 2435553.5 TT 的 23.25° − 0.00464207°（`Lahiri ICRC` 行），按 P03
  传播而不使用其 Newcomb 多项式；Skydram (Mardyks) 取 JD 2451079.734892
  TT 的 30°（秋分与银道赤道/极对齐；`Skydram (Mardyks)` 行）；Galactic
  Equator (Fiorenza) 取 JD 2451544.5 TT 的 25°（`Galactic Equator
  (Fiorenza)` 行）；Djwhal Khul 取 J1900.0（JD 2415020.0 TT）的
  360° − 333.0369024° = `26.9630976°`（Graham Dawson 的 Djwhal Khool
  口径：宝瓶座岁差进入 2117-07-01；Swiss 表 `Djwhal Khul` 行）；J.N.
  Bhasin 取 J1900.0 的 360° − 338.634444° = `21.365556°`（Swiss 表
  `J.N. Bhasin` 行）；三十五个体系都用 IAU 2006/P03 总进动黄经从锚点
  传播；
- `sidereal_longitude_deg(tropical, jd_tt, system, kind)` 与
  `tropical_longitude_deg(sidereal, jd_tt, system, kind)` 做双向换算，
  结果归一到 `[0, 360)`；`kind` 必须与输入黄经的春分点一致；
- 要求 TT 儒略日与黄经有限、体系与种类为已定义枚举值；不调用星历、
  不依赖 UT1/ΔT。用户自定义锚点由 ADR-0430 的
  `AyanamsaAnchor{jd_tt, ayanamsa_deg}` 与三个锚点重载提供：
  `ayanamsa_deg(jd_tt, anchor, kind)`、`sidereal_longitude_deg(...,
  anchor, kind)`、`tropical_longitude_deg(..., anchor, kind)`；锚点值视为
  参考时刻的平 ayanamsa，按
  `normalize(anchor.ayanamsa_deg + P03(jd_tt) − P03(anchor.jd_tt) +
  (True 时 Δψ(jd_tt)))` 传播，`True` 只在目标日期加章动；要求锚点两项
  有限、`kind` 已定义，错误带 `ayanamsa` 上下文。仍不包含其他 ayanamsa
  体系、动态星位 ayanamsa 或恒星宫头算法。见
  [ADR-0216](adr/0216-ayanamsa-sidereal-zodiac.md)、
  [ADR-0430](adr/0430-ayanamsa-custom-anchor.md)、
  [ADR-0467](adr/0467-western-ayanamsa-krishnamurti.md) 与
  [ADR-0470](adr/0470-western-ayanamsa-raman.md)。

`qizheng::western::spica_ayanamsa_deg(provider, jd_tdb)` 在星历层按角宿一
（Spica）定义动态 ayanamsa：`normalize(Spica 视黄经 − 180°)`，使 Spica 的
恒星黄经恒为 180°（天秤 0°）；视黄经由本库固定恒星表（ADR-0192）的 Spica
视位置给出（自行、太阳引力偏折、周年光行差、岁差与章动）。
`qizheng::western::spica_sidereal_chart(provider, chart)` 返回
`SpicaSiderealChart`（`chart`、`ayanamsa_deg`、`ayanamsa_speed_deg_per_day`），
按 `sidereal_chart` 相同规则换算十曜黄经/星座/速度、上升/中天与十二宫
宫头，黄纬/落宫/相位保留；ayanamsa 速度取 TDB ±0.5 天中心差分。输入须
未标记恒星黄道；结果的 `request.options.sidereal` 保持关闭（Spica 模式不
以 `SiderealOptions` 记录）；仅 `qizheng_ephemeris` 目标可用，不改变
`AyanamsaSystem`、核心 `ayanamsa` 函数、应用或 LAP；见
[ADR-0442](adr/0442-western-spica-defined-ayanamsa.md)。

`qizheng::western::star_ayanamsa_deg(provider, star, sidereal_longitude_deg,
jd_tdb)` 把星位定义推广到任意固定恒星：`normalize(star 视黄经 − 指定恒星
黄经)`，使该星在目标时刻的恒星黄经恒为指定值；`star` 须在 `FixedStar`
目录内。`qizheng::western::star_sidereal_chart(provider, star,
sidereal_longitude_deg, chart)` 返回 `StarDefinedSiderealChart`（`chart`、
`star`、`sidereal_longitude_deg`、`ayanamsa_deg`、
`ayanamsa_speed_deg_per_day`），按 `sidereal_chart` 相同规则换算整盘，并
回显定义；输入须未标记恒星黄道；结果 `request.options.sidereal` 保持关闭；
仅 `qizheng_ephemeris` 目标可用；不修改 Spica 特例、`AyanamsaSystem`、
`SiderealOptions`、应用或 LAP。`star = Spica`、`sidereal_longitude_deg =
180` 与既有 Spica 定义等价。见
[ADR-0448](adr/0448-western-star-defined-ayanamsa.md)。

按公开命名口径提供两个命名动态 ayanamsa 入口：
`qizheng::western::true_citra_ayanamsa_deg(provider, jd_tdb)` 等价于
Spica 视黄经恒为 180°（`spica_ayanamsa_deg`）；`qizheng::western::
true_mula_ayanamsa_deg(provider, jd_tdb)`（K. Chandra Hari）取 Shaula
（λ Sco）视黄经恒为 240°（射手 0°），即 `normalize(Shaula 视黄经 − 240°)`，
与 `star_ayanamsa_deg(provider, FixedStar::Shaula, 240.0, jd_tdb)` 等价；
两者随固定恒星自行与视位置（视位置链含自行、太阳引力偏折、周年光行差、
岁差与章动）逐日变化，要求 `jd_tdb` 有限且 `fixed_star_position` 成功，
错误分别带 `true citra ayanamsa` / `true mula ayanamsa` 上下文；
不修改 `Chart`、`AyanamsaSystem`；整盘用通用
`star_sidereal_chart(provider, FixedStar::Spica, 180.0, chart)` /
`star_sidereal_chart(provider, FixedStar::Shaula, 240.0, chart)`，应用沿用
`--star-defined-ayanamsa Spica:180` / `Shaula:240` 与既有只读 LAP 状态。
`qizheng::western::true_revati_ayanamsa_deg(provider, jd_tdb)`（ζ Psc
视黄经恒为 359°50′＝双鱼 29°50′）与
`qizheng::western::true_pushya_ayanamsa_deg(provider, jd_tdb)`（δ Cnc
视黄经恒为 106°＝巨蟹 16°；PVRN Rao）为另两个命名动态入口：ζ Psc 与
δ Cnc 使用本库内部 BSC5 记录（HR 361：01h13m43.9s +07°34′31″、
pm +0.144/−0.056 角秒/年；HR 3461：08h44m41.1s +18°09′15″、
pm −0.018/−0.228 角秒/年），不进入公开的 60 颗固定恒星目录，故固定恒星
视图/LAP 计数不变；错误分别带 `true revati ayanamsa` /
`true pushya ayanamsa` 上下文；不修改 `AyanamsaSystem` 与 `Chart`，
`--star-defined-ayanamsa` 不能表达这两个体系（按公开目录解析），未接入
LAP。见 [ADR-0507](adr/0507-western-named-true-ayanamsas.md) 与
[ADR-0508](adr/0508-western-true-revati-pushya-ayanamsas.md)。

银心口径的四个命名动态入口（Swiss 公开文档第 17/40/30/36 号）：
`galactic_center_0_sagittarius_ayanamsa_deg`（Sgr A* 视黄经 − 240°）、
`galactic_center_0_capricorn_ayanamsa_deg`（− 270°）、
`galactic_center_gil_brand_ayanamsa_deg`（− (210° + 90° × 0.3819660113)，
天蝎 0°与水瓶 0°之间黄金分割点）与
`dhruva_galactic_center_ayanamsa_deg`（沿日期真赤道时圈极投影到黄道后
− 246.6667°，Mula 中段 = 射手 6°40′；Wilhelm）。银心 Sgr A* 使用公开
ICRS 坐标（RA 266.4168371°、Dec −29.0078106°）与 0 自行，视位置链含
自行、太阳引力偏折、周年光行差、岁差与 IAU 2000B 章动（故 ayanamsa 随
周年光行差在一年内有约 ±20″ 起伏）；`RecordedStarPosition` 增加
`polar_longitude_deg` 供极投影使用。错误带 `galactic center ayanamsa`
上下文；不改 `AyanamsaSystem`、`Chart`，未接入应用或 LAP。J2000 结果
约 26.8422°/356.8422°/22.4653°/20.0352°；Swiss 2.10.03 同名模式为平
春分点口径（置 `SEFLG_NONUT`）且取其 sefstars 的 Sgr A* 记录，与本库
相差约 0.004°（≈14″）。银道面/银极口径（IAU 1958、2010 银极、Ardra
等）尚未实现。见
[ADR-0509](adr/0509-western-galactic-center-ayanamsas.md)。

银道面/银极口径的三个动态入口（Swiss 公开文档第 31/32/33 号，只依赖
TT 儒略日，不调用星历）：
`galactic_equator_iau1958_ayanamsa_deg`（银极 IAU 1958，黄经 − 150°，
节点在射手 0°）、`galactic_equator_ayanamsa_deg`（2010 现代银极，
− 150°）与 `galactic_equator_mula_ayanamsa_deg`（现代银极 − 150° − 6°40′，
Ardra，银道面割黄道于 Mula 中段）。银极坐标取公开 ICRS 值：IAU 1958
（Hipparcos）RA 192.85948°、Dec +27.12825°；2010 现代（Liu/Zhu/Zhang，
A&A 2011）RA 192.9029799°、Dec 27.1031092°；换算只做 ICRS→日期真赤道
（岁差、章动与框架偏差）再转日期真黄道，不含周年光行差与太阳引力偏折；
内部 `reduction.hpp` 公开 `true_obliquity_rad`。错误带
`galactic equator ayanamsa` 上下文；不改 `AyanamsaSystem`、`Chart`，
未接入应用或 LAP。J2000 结果约 30.019355°/30.072222°/23.405555°，
Swiss 2.10.03 为 30.02317°/30.07609°/23.40943°（差约 0.0038°≈14″，
为章动口径差）；银极不在黄道上，其黄经百年变化约 1.4094°，略大于纯
黄道点的 1.3972°。见
[ADR-0510](adr/0510-western-galactic-equator-ayanamsas.md)。

`qizheng::western::true_sheoran_ayanamsa_deg(provider, jd_tdb)`（True
Sheoran，Sunil Sheoran 2017）为第五个命名真星动态入口：
`normalize(δ Cnc 视黄经 − 103.49264221625°)`，δ Cnc 复用 True Pushya 的
内部 BSC5 记录（HR 3461），与 True Pushya 之差恒为
`2.50735778375°`；错误带 `true sheoran ayanamsa` 上下文；不改
`AyanamsaSystem`、`Chart`，未接入应用或 LAP。至此 Swiss 公开表 0–46 号
的 47 个预定义体系在本库都有领域入口：35 个静态 `AyanamsaSystem` 体系与
12 个动态命名函数（True Citra/Mula/Revati/Pushya/Sheoran、银心 4 个、
银道面 3 个）。见
[ADR-0511](adr/0511-western-ayanamsa-final-three.md)。

动态命名体系的统一入口：`NamedDynamicAyanamsa` 枚举 12 个口径（True
Citra/Revati/Pushya/Mula/Sheoran、银心 0 Sag/0 Cap/Gil Brand/Dhruva、
银道面 IAU 1958/2010 银极/mid-Mula），`named_dynamic_ayanamsa_name`
返回显示名，`named_dynamic_ayanamsa_deg(provider, ayanamsa, jd_tdb)`
转发到对应独立函数（保留其错误上下文；未知枚举返回
`named dynamic ayanamsa: invalid ayanamsa`）；`named_dynamic_sidereal_chart
(provider, chart, ayanamsa)` 以 `chart.request.jd_tdb` 求 ayanamsa 与 TDB
±0.5 天速度，按既有恒星黄道规则换算十曜黄经/星座/度数/视黄经速度/逆行、
上升/中天与十二宫宫头（`request.options.sidereal` 保持关闭，黄纬/落宫/
orientation/aspects 不变），返回 `NamedDynamicSiderealChart`；错误带
`named dynamic sidereal chart` 上下文。内部 `convert_sidereal_chart` 同时
供 Spica 与通用星定义整盘换算使用（行为与错误文本不变）；不改
`AyanamsaSystem`、`Chart`；应用启动选项 `--dynamic-ayanamsa NAME`、语义
视图 `WesternNamedDynamicSiderealChartViewModel` 与只读 LAP 状态
`state.named_dynamic_sidereal_chart`/`_list` 由
[ADR-0513](adr/0513-app-named-dynamic-ayanamsa-view-lap-state.md) 接入
（不改变视觉）。见
[ADR-0512](adr/0512-western-named-dynamic-ayanamsa-entry.md)。

`qizheng::western::sidereal_chart(chart, system, kind)` 将热带 `Chart`
转换为恒星黄道盘，结果 `SiderealChart` 保存转换后的 `chart`、实际
`system`/`kind`、`ayanamsa_deg` 与 ayanamsa 在 TT ±0.5 天的中心差分
速率 `ayanamsa_speed_deg_per_day`：

- 以 `chart.request.jd_tt` 求 ayanamsa；`True` 适用于真黄道/真春分点
  （`build_chart` 输出），`Mean` 适用于平黄道输入；
- 十曜视黄经、星座/度数、上升/中天与十二宫宫头换算为
  `normalize(tropical - ayanamsa)`；星体视黄经速度减去 ayanamsa 速率
  并按新速度重算 `retrograde`；黄纬与落宫保留；
- `Chart::request` 除 `options.sidereal` 记录转换外不变、
  `Chart::orientation` 与 `Chart::aspects` 不变（相位角距不随整体平移
  改变）；成功结果标记 `request.options.sidereal`，已标记输入会被拒绝
  以避免重复转换；传入的 `Chart` 不被修改；
- 需要 `jd_tt`、十曜黄经/速度、上升/中天与十二宫宫头有限，`system`/
  `kind` 已定义；不调用星历、不重新对 provider 做中心差分；不包含
  其他 ayanamsa 体系、自定义锚点（锚点重载见下与 ADR-0451）或界面/LAP
  开关。见 [ADR-0231](adr/0231-western-sidereal-chart.md)。

`qizheng::western::sidereal_chart(chart, anchor, kind)` 锚点重载返回
`AnchoredSiderealChart`（`chart`、`anchor`、`kind`、`ayanamsa_deg`、
`ayanamsa_speed_deg_per_day`）：以 `ayanamsa_deg(jd_tt, anchor, kind)`
求偏移，按同一规则换算十曜/角度/宫头；结果
`chart.request.options.sidereal` 置 `enabled=true`、`kind`、`anchor`
（`system` 保留输入值，anchor 优先）。`SiderealOptions` 追加
`std::optional<AyanamsaAnchor> anchor`：`enabled=true` 且 anchor 有值时
`build_chart` 优先调用锚点重载；`enabled=false` 时忽略 anchor；默认空，
既有 system/kind 行为不变。见
[ADR-0451](adr/0451-western-sidereal-anchor-chart-options.md)。

`ChartOptions::sidereal`（`SiderealOptions`）显式开启恒星黄道输出：
`enabled=false` 默认热带，`system`/`kind` 选择体系与平/真；可选
`anchor`（`AyanamsaAnchor`）有值时优先于 `system`（`enabled=false` 时忽略）。
`build_chart` 在启用时先建热带盘，再调用 `sidereal_chart`；输出
`request.options.sidereal` 记录实际体系/平真。重置、戴维森、马盘与
推运等把 `ChartOptions` 透传给 `build_chart` 的路径会遵循该选项；应用
界面与 LAP 仍不提供恒星开关。见
[ADR-0232](adr/0232-western-chart-options-sidereal-mode.md)。

### 本命盘领域

`kBodyOrder` 固定十曜顺序：日、月、水、金、火、木、土、天王、海王、冥王；
地球不纳入。`BodyPosition` 包含：

- 视地心黄道位置；
- 热带星座与星座内度数（`zodiac_position`）；
- 视黄经速度与逆行标志；
- 所在宫位（1..12）。

速度由 `apparent_geocentric_ecliptic` 在 `jd_tdb ± 0.5` 天求中心差分得到；
`retrograde` 仅在视黄经速度为负时为真。该方法是本项目的显式近似，不是
provider 的解析速度。

星座由 `ZodiacSign`、`zodiac_sign_id` 与 `zodiac_sign_name` 表示；黄经
按 `[0, 360)` 归一到 30° 热带星座。宫位由
`house_of_longitude(houses, longitude)` 判断：宫头本身属于以它为起点的
宫位，宫位取相邻宫头之间的前向黄道弧。

相位：

- 主相位始终启用：合相 0°、六合 60°、刑相 90°、拱相 120°、冲相 180°；
  `AspectOrbs` 默认值合 8°、六合 6°、刑 7°、拱 7°、冲 8°，可在
  `ChartOptions` 等显式选项中覆盖；
- 次相位默认不启用：半六合 30°、半刑 45°、五分相 72°、补八分相 135°、
  补五分相 144°、梅花相 150°。`AspectOrbs` 为每项提供
  `std::optional<double>` 字段（`semi_sextile_deg`、`semi_square_deg`、
  `quintile_deg`、`sesquiquadrate_deg`、`biquintile_deg`、
  `quincunx_deg`），默认空；赋值有限且非负后参与匹配与相位搜索；
  `aspect_name` 返回上列中文名，未知枚举值为空；
- 对每对星曜取角距误差最小且落在对应容许度内的已启用相位；`Aspect`
  保存双方、类型、精确角、实际角距与误差。

相位扩展与搜索选项的完整决定见
[ADR-0156](adr/0156-western-secondary-aspects.md)。

`ChartRequest` 显式保存 TDB、UT1、TT、地理坐标、宫制与相位容许度；
TT 可由 [time.hpp](../include/qizheng/time.hpp) 的 `tt_jd_from_tdb` 从
TDB 反演。`ChartOptions` 默认采用 Placidus 宫制（与 Java 版默认一致）。
`western::build_chart(provider, request)` 生成 `Chart`：包含请求、地球定向、
上升/中天、宫头、十曜位置与相位列表。位置或速度错误按星体名返回；
相位容许度为负或非有限、地点非法时在调用 provider 前报错。

`ChartOptions::house_system` 为 `SunshineTreindl` 或 `SunshineMakransky`
时，`build_chart` 另以 provider 的太阳视黄经/黄纬（`jd_tdb`）与真黄赤交角
换算太阳视赤纬，再调用
五参 `house_cusps`；provider 失败或太阳黄经/黄纬非有限时返回
`houses: sun declination:` 错误。其他宫制仍只调用四参 `house_cusps`，
不增加星历调用。`house_cusp_phased_aspects` 的无 provider 重载与组合盘
参考地点等仍以四参 `house_cusps` 重算宫头，遇到 Sunshine 返回明确错误，
不静默回退；`fixed_star_cusp_phased_aspects` 与
`house_cusp_phased_aspects` 的 provider 重载在 `jd_tdb ± 0.001` 天以
provider 太阳视位置与该时刻真黄赤交角求太阳视赤纬、走五参重载（宫头
速度包含太阳视赤纬随时间的变化）。

### 星体容许度与入相/出相（Aspect Application and Body Orbs）

`western::phased_aspects(chart, options)` 按星体容许度独立求主要相位的
入相/出相；它不读取 `Chart::aspects`，也不写回 `Chart`：

- `PhasedAspectOptions::body_orb_deg` 按 `kBodyOrder` 排列，默认
  `{15, 12, 7, 7, 8, 9, 9, 0, 0, 0}`：七古典使用 Lilly 容许度，三王
  默认 0 表示不参与，可显式赋正值；任一方不大于 0 时该星不参与；
- `OrbCombination::Moiety`（默认）取双方容许度之和的一半，
  `OrbCombination::Sum` 取双方之和；容许度须有限，求和溢出时报错；
- 只检查合、六合、刑、拱、冲五个主相位；对每对 `first < second` 的
  星体按统一最佳匹配规则取最近主相位，结果保存相位类型、精确角、
  黄道间隔、偏差、容许度上限与入相/出相状态，按 `first < second` 排列；
- `AspectApplication` 为 `Applying`/`Separating`/`Neither`，由双方当前
  视黄经速度与角距误差方向判定；精确相位、速度相同或方向无法判定时为
  `Neither`；`aspect_application_name` 返回“入相”“出相”“无”；
- 需要十颗星体齐全、黄经与视黄经速度有限；不要求宫头、黄纬、上升/
  中天、地点或地球定向，不调用星历、不修改 `Chart`，不写入既有相位表、
  盘种、界面或 LAP；错误带 `phased aspects` 上下文；
- 不包含次相位、按相位分层的容许度、orb 等级、三王默认容许度、解释
  文本或 `Chart::aspects` 字段。见
  [ADR-0200](adr/0200-western-phased-aspects-body-orbs.md)。

`western::house_cusp_phased_aspects(chart, orbs = {})` 求十二宫头彼此之间
的入相/出相相位：

- 对每对 `first < second`（1..12）宫头，以 `orbs`（默认 `AspectOrbs` 五
  主相位，容许度逐项覆盖）调用 `match_aspect` 取最佳相位；每对至多一条；
  结果按 `first`、`second` 升序排列；每项为 `HouseCuspPhasedAspect`
  （`first`/`second`/`kind`/`exact_angle_deg`/`separation_deg`/`orb_deg`/
  `application`）；
- 宫头黄经取 `chart.houses.cusp_longitudes_deg[0..11]`；宫头速度以
  `chart.request.jd_ut1 ± 0.001`、`jd_tt ± 0.001` 天调用
  `earth_orientation`、地方视恒星时与 `house_cusps`（本命 `house_system`、
  地点、真黄赤交角）重算并中心差分；若 `options.sidereal.enabled`，再减
  所用 ayanamsa 的 ±0.001 天速率（`anchor` 有值时用锚点，否则
  `system`/`kind`）；
- `HouseSystem::SunshineTreindl`/`SunshineMakransky` 需要太阳视赤纬：无 provider 重载不调用
  星历、只用四参 `house_cusps`，遇到该宫制返回错误（带
  `house cusp phased aspects` 上下文，不静默回退）；带 provider 重载
  `house_cusp_phased_aspects(provider, chart, orbs = {})` 在
  `jd_tdb ± 0.001` 天以太阳视黄经/黄纬与该时刻真黄赤交角求太阳视赤纬后
  走五参重载（宫头速度含太阳视赤纬随时间的变化），其他宫制不调用
  provider、结果与无 provider 重载一致；
- 以 `aspect_core::aspect_application` 按两宫头黄经与速度判定
  `Applying`/`Separating`/`Neither`；需要 UT1/TT 有限、地点经度有限且
  纬度在 `(-90, 90)`、十二宫头有限、宫制与容许度合法；不读取
  `Chart::aspects`、不调用星历、不修改 `Chart`；错误带
  `house cusp phased aspects` 上下文；不包含星体/恒星与宫头、次相位、
  其他时间键、盘面或 LAP。见
  [ADR-0453](adr/0453-western-house-cusp-phased-aspects.md)。

### 角度参与黄经相位（Chart Point Aspects）

`western::chart_point_aspects(chart, orbs = {})` 求十曜、上升与中天 12 个
`ChartPoint` 之间的黄经相位：

- 对每对 `first < second`（`ChartPoint` 枚举序：十曜、上升、中天）以
  `orbs`（默认 `AspectOrbs` 五主相位，容许度逐项覆盖，次相位字段显式启用
  后参与）调用 `match_aspect` 取最佳相位；每对至多一条，按 `first`、
  `second` 升序排列；每项为 `ChartPointAspect`（`first`/`second`/`kind`/
  `exact_angle_deg`/`separation_deg`/`orb_deg`），`ChartPointAspectSet`
  回显 `aspect_orbs`；
- 锚点为十曜（`kBodyOrder`）黄经、上升 `chart.angles.ascendant_deg` 与中天
  `chart.angles.midheaven_deg`；只按黄经最短角距匹配，不判断入相/出相；
- 需要 `orbs` 各项有限且非负、十曜黄经及上升/中天黄经有限；不读取
  `Chart::aspects`、星体黄纬或速度、不调用星历、不修改 `Chart`；错误带
  `chart point aspects` 上下文；
- 不含十二宫头（上升/中天之外的其余宫头）、恒星、月球虚点、中点、
  七赫尔墨斯点、入相/出相、其他时间键、页面或 LAP。见
  [ADR-0482](adr/0482-western-chart-point-aspects.md)。

### 宫头参与黄经相位（House Cusp Aspects）

`western::house_cusp_aspects(chart, orbs = {})` 求十曜与十二宫头 22 个
`AspectPatternHouseMember` 锚点之间的黄经相位：

- 锚点为十曜（`kBodyOrder`）与十二宫头（`chart.houses.cusp_longitudes_deg`
  第 1..12 宫），共 22 点；对每对 `first < second`（
  `AspectPatternHouseMember` 枚举序）以 `orbs`（默认 `AspectOrbs` 五主相位，
  容许度逐项覆盖，次相位字段显式启用后参与）调用 `match_aspect` 取最佳
  相位；每对至多一条，按 `first`、`second` 升序排列；每项为
  `HouseCuspAspect`（`first`/`second`/`kind`/`exact_angle_deg`/
  `separation_deg`/`orb_deg`），`HouseCuspAspectSet` 回显 `aspect_orbs`；
- 不额外加入 `Chart::angles` 的上升/中天（通常与第 1/10 宫头相同，但整宫
  制等宫制可能不同）；只按黄经最短角距匹配，不判断入相/出相；
- 需要 `orbs` 各项有限且非负、十曜黄经与十二宫头有限；不读取
  `Chart::aspects`、星体黄纬或速度、不调用星历、不修改 `Chart`；错误带
  `house cusp aspects` 上下文；
- 不含 `Chart::angles` 的上升/中天、恒星、月球虚点、中点、七赫尔墨斯点、
  入相/出相、其他时间键、页面或 LAP。见
  [ADR-0484](adr/0484-western-house-cusp-aspects.md)。

### 月球虚点参与黄经相位（Lunar Point Aspects）

`western::lunar_point_aspects(provider, chart, node_model, orbs = {})` 求
十曜与六月球虚点 16 个 `AspectPatternMember` 锚点之间的黄经相位：

- 锚点为十曜（`chart.bodies[0..9]`，`kBodyOrder`）与六个月球虚点
  （`lunar_point_positions(provider, chart.request.jd_tdb, chart.houses,
  node_model)`，顺序同 `LunarPointKind`：北交点、南交点、平莉莉丝、
  真莉莉丝、平近地点、真近地点），共 16 点；对每对 `first < second` 以
  `orbs`（默认五主相位，次相位字段显式启用、可逐项覆盖）调用
  `match_aspect` 取最佳相位；每对至多一条，按 `AspectPatternMember`
  枚举序排列；每项为 `LunarPointAspect`（`first`/`second`/`kind`/
  `exact_angle_deg`/`separation_deg`/`orb_deg`），`LunarPointAspectSet`
  回显 `aspect_orbs` 与 `node_model`；
- 只按黄经最短角距匹配最佳相位，不判断入相/出相；不额外加入上升/中天、
  十二宫头、恒星、中点或七赫尔墨斯点；
- 需要十曜与六虚点黄经有限、容许度合法、`node_model` 合法、
  `chart.request.jd_tdb` 与十二宫头满足 `lunar_point_positions` 的前提且
  provider 成功；错误带 `lunar point aspects` 上下文；不读取
  `Chart::aspects` 或速度、不调用 `build_chart`、不修改 `Chart`；不含应用
  视图或 LAP。见 [ADR-0495](adr/0495-western-lunar-point-aspects.md)。

### 七赫尔墨斯点参与黄经相位（Hermetic Lot Aspects）

`western::hermetic_lot_aspects(chart, orbs = {})` 求十曜与七赫尔墨斯点
17 个 `AspectPatternLotMember` 锚点之间的黄经相位：

- 锚点为十曜（`chart.bodies[0..9]`，`kBodyOrder`）与 `hermetic_lots(chart)`
  的七个点（福点、精神点、爱欲点、必然点、勇气点、胜利点、复仇点），共
  17 点；对每对 `first < second` 以 `orbs`（默认五主相位，次相位字段显式
  启用、可逐项覆盖）调用 `match_aspect` 取最佳相位；每对至多一条，按
  `AspectPatternLotMember` 枚举序排列；每项为 `HermeticLotAspect`
  （`first`/`second`/`kind`/`exact_angle_deg`/`separation_deg`/`orb_deg`），
  `HermeticLotAspectSet` 回显 `aspect_orbs` 与 `day_chart`；
- 只按黄经最短角距匹配最佳相位，不判断入相/出相；不额外加入上升/中天、
  十二宫头、月球虚点、恒星或中点；
- 需要容许度合法并满足 `hermetic_lots` 的全部前提（七古典行星、上升、
  宫头覆盖七点、地球定向、真黄赤交角与地点等）；`hermetic_lots` 的错误
  以 `hermetic lot aspects` 上下文传播；不读取 `Chart::aspects` 或速度、
  不调用星历、不修改 `Chart`；不含应用视图或 LAP。见
  [ADR-0497](adr/0497-western-hermetic-lot-aspects.md)。

### 四辅助点参与黄经相位（Auxiliary Point Aspects）

`western::auxiliary_point_aspects(chart, orbs = {})` 求十曜与四辅助点
14 个 `AspectPatternAuxiliaryPointMember` 锚点之间的黄经相位：

- 锚点为十曜（`chart.bodies[0..9]`，`kBodyOrder`）与
  `auxiliary_points(chart)` 的宿命点、反宿命点、东升点、西降点，共 14 点；
  对每对 `first < second` 以 `orbs`（默认五主相位，次相位字段显式启用、
  可逐项覆盖）调用 `match_aspect` 取最佳相位；每对至多一条，按
  `AspectPatternAuxiliaryPointMember` 枚举序排列；每项为
  `AuxiliaryPointAspect`（`first`/`second`/`kind`/`exact_angle_deg`/
  `separation_deg`/`orb_deg`），`AuxiliaryPointAspectSet` 回显
  `aspect_orbs`、`local_sidereal_deg`、`true_obliquity_deg` 与
  `latitude_deg`；
- 只按黄经最短角距匹配最佳相位，不判断入相/出相；不额外加入上升/中天、
  十二宫头、月球虚点、七赫尔墨斯点、恒星或中点；
- 需要容许度合法并满足 `auxiliary_points` 的全部前提（GAST 有限、真黄赤
  交角在 `(0, 90)`、地点纬度在 `(-90, 90)`、经度有限、宫头覆盖四点等）；
  `auxiliary_points` 的错误以 `auxiliary point aspects` 上下文传播；不读取
  `Chart::aspects` 或速度、不调用星历、不修改 `Chart`；不含应用视图或
  LAP。见 [ADR-0499](adr/0499-western-auxiliary-point-aspects.md)。

### 重置盘（relocation chart）

`western::build_relocation_chart(provider, natal, new_location)` 由已建本命
盘构建换地点盘：

- 复制 `natal.request` 的 `jd_tdb`、`jd_ut1`、`jd_tt` 与 `ChartOptions`
  （宫制与全部相位容许度），仅替换 `location` 为 `new_location`，再调用
  `build_chart`；
- 结果的 `request.location` 为新地点；上升、中天、十二宫头与每颗星的
  落宫按新地点重算；星体黄经/黄纬、速度/逆行与相位由同一 provider 在
  同一时刻重建，应与本命一致；不修改输入 `natal`；
- 新地点经度须有限、纬度须位于 `(-90, 90)`；provider 失败、时间非法或
  新地点下排盘失败（如极区 Placidus）时返回错误，错误带
  `relocation chart:` 前缀（地点校验错误除外）。不静默改用其他宫制或
  其他地点；
- 不处理时区/DST/真太阳时、城市库、迁移地点的流年/推运/三限/返照或
  解释文本，不新增盘种、界面或 LAP。调用方若需要其他宫制，须先在
  `ChartRequest` 中显式选择并重建本命，再调用本函数。见
  [ADR-0176](adr/0176-western-relocation-chart.md)。

### 福点（Part of Fortune）

`western::part_of_fortune(chart)` 从已建 `Chart` 求福点黄经（`[0, 360)`）：

- 查找太阳、月亮位置，要求太阳视黄经/黄纬与月亮视黄经、真黄赤交角
  `(0, 90)`、GAST、合法地点与上升点均为有限值；缺少日月或输入非法时
  返回错误；
- 由太阳视黄经、黄纬与真黄赤交角换算赤经/赤纬，再用地方视恒星时求
  太阳几何高度；高度 `> 0°` 判为日生，否则为夜生；
- 日生：`ascendant + moon - sun`；夜生：`ascendant + sun - moon`，
  结果归一到 `[0, 360)`；不计算视差、大气折射或太阳上缘；
- 不修改 `Chart`，也不参与相位、宫位、速度或任何规则判断。

该函数的日夜边界是几何地平线，与 Java 采用日出/日落时刻的口径在近
地平线处可能有小差异；见 [ADR-0064](adr/0064-western-part-of-fortune.md)。

### 七赫尔墨斯点（Arabic lots）

`western::hermetic_lots(chart)` 从已建西洋盘计算七个赫尔墨斯点：
福点、精神点、爱欲点、必然点、勇气点、胜利点、复仇点。结果
`LotSet` 保存 `day_chart` 与固定顺序的 `positions`；每个
`LotPosition` 保存点类型、黄经、星座/度数与按本命宫头判定的宫位。
点没有独立速度或逆行标志。

令 `Asc` 为上升，各行星取本命盘视黄经；每个点均按
`Asc + 昼生加项 − 昼生减项` 计算，夜生交换加/减项后归一到
`[0, 360)`：

| 点 | 昼生 | 夜生 |
|---|---|---|
| 福点 | `Asc + Moon − Sun` | `Asc + Sun − Moon` |
| 精神点 | `Asc + Sun − Moon` | `Asc + Moon − Sun` |
| 爱欲点 | `Asc + Venus − Spirit` | `Asc + Spirit − Venus` |
| 必然点 | `Asc + Fortune − Mercury` | `Asc + Mercury − Fortune` |
| 勇气点 | `Asc + Fortune − Mars` | `Asc + Mars − Fortune` |
| 胜利点 | `Asc + Jupiter − Spirit` | `Asc + Spirit − Jupiter` |
| 复仇点 | `Asc + Fortune − Saturn` | `Asc + Saturn − Fortune` |

- 昼夜与 `part_of_fortune` 使用同一太阳几何高度判定：位置由真黄赤
  交角、GAST、地点与太阳视黄经/黄纬换算，高度 `> 0°` 为昼生，否则
  夜生；福点结果与 `part_of_fortune` 一致；
- 要求日、月、水、金、火、木、土七个古典星曜存在且黄经有限、太阳
  黄纬有限，真黄赤交角在 `(0, 90)`、地点合法、上升点与十二宫头有限；
  十二宫头还必须覆盖七个点，否则返回错误；
- `lot_name` 返回“福点”“精神点”“爱欲点”“必然点”“勇气点”
  “胜利点”“复仇点”，未知枚举值为空；
- 七点是独立领域 API：不写入 `Chart`、不参与相位、现有宫位表、盘种
  视图、LAP 或界面；不等同于 177 项阿拉伯点全表；其他传统变体的固定表
  未提供，自定义公式由下方 API 提供。见
  [ADR-0159](adr/0159-western-hermetic-lots.md)。

### 自定义阿拉伯点（Custom lots）

`western::custom_lot(chart, formula)` 按调用方给出的三项公式求一个
阿拉伯点（Lot/Part），无需复制固定表：

- `LotOperandKind` 选择操作数类别：`ChartPoint` 使用 `ChartPoint`（即
  `MidpointAnchor`）的十曜/上升/中天，`Lot` 使用 `LotKind` 的七赫尔墨斯
  点（按需调用 `hermetic_lots` 并继承其前提）；`LotOperand` 的 `kind`
  决定 `point` 或 `lot` 字段生效；
- `CustomLotFormula` 含 `first`、`second`、`third` 与 `sect_flip`（默认
  true）：日生 `first + second − third`；`sect_flip=true` 且夜生（太阳
  几何高度 ≤ 0°）改为 `first + third − second`；`sect_flip=false` 昼夜
  同用日生公式；结果归一到 `[0, 360)`；
- `CustomLotResult` 保存 `day_chart`、`longitude_deg`、`zodiac` 与按本命
  宫头判定的 `house`；
- 昼夜判定始终需要太阳视黄经/黄纬有限、真黄赤交角在 `(0, 90)`、GAST
  有限与地点合法，使用与 `part_of_fortune` 相同的太阳几何高度判据（即使
  `sect_flip=false` 也需要，以保证 `day_chart` 可信）；每个 `ChartPoint`
  操作数要求该星曜存在且黄经有限，或上升/中天有限；`Lot` 操作数继承
  `hermetic_lots` 全部前提（七古典行星、宫头、地球定向、真黄赤交角与
  地点）；结果落宫另需十二宫头有限并覆盖结果黄经；错误带 `custom lot`
  上下文；
- 不调用星历、不修改 `Chart`、不写入相位/盘种/界面/LAP；不提供固定
  177 项表、名称列表或解释文本；调用方可组合三项公式与昼夜翻转表达其他
  传统变体。见 [ADR-0437](adr/0437-western-custom-lot-formula.md)。

### 固定传统阿拉伯点表（Al-Biruni §476 精选 28 项）

`western::traditional_lots(chart)` 按比鲁尼《Book of Instruction》§476（转引
Abū Maʿshar）的公开昼夜公式给出 28 个**无条件固定三元式**传统阿拉伯点
（`TraditionalLotKind` 顺序固定）：

- 每项返回 `TraditionalLotPosition`（`kind`、`longitude_deg`、`zodiac`、
  按本命宫头的 `house`）；`TraditionalLotSet` 含共享的 `day_chart`（与
  `part_of_fortune`/`custom_lot` 同一太阳几何高度判据，高度 > 0 为昼）与
  固定 28 项 `positions` 数组；
- 元数据查询：`traditional_lot_specs()` 返回 28 条 `TraditionalLotSpec`
  （含稳定英文 `id`、中文 `name`、`source_ref` 及已展开且 `sect_flip=false`
  的 `day_formula`/`night_formula`）；`traditional_lot_name`/`_id` 对无效
  枚举返回空串；`traditional_lot_formula(kind, day_chart)` 返回可直接传给
  `custom_lot` 的单点公式（非法 `kind` 报 `traditional lot` 错误）；
- 求值直接复用 `custom_lot`：需要福点或精神点（成就点、厄运点、诡诈点、
  愿求实现点）的条目继承 `hermetic_lots` 前提；所有条目均要求结果落宫
  可求（十二宫头有限且覆盖）；不调用星历、不修改 `Chart`，错误带
  `traditional lot` 前缀；
- 本批只含纯 `LotOperand`（行星/上升 + 福点/精神点）无条件公式，不含 §477–§481
  光线替换、宫主星、宫头、交点或固定星座度条目；完整 28 项昼夜公式对照表与出处见
  [ADR-0562](adr/0562-western-traditional-lots-biruni.md)。

### 独立中点表（Midpoints）

`western::chart_midpoints(chart)` 从已建西洋盘求独立中点表：

- `MidpointAnchor` 共 12 个锚点，顺序为十曜（按 `kBodyOrder`）再加
  上升与中天；`MidpointSet::positions` 按 `first < second` 枚举全部
  两两组合，共 66 对；
- 每对 `MidpointPosition` 给出 `direct_longitude_deg`（较短弧中点）与
  `opposite_longitude_deg`（对点），以及两个极点的星座/度数与按本命
  宫头判定的落宫；中点没有独立速度或逆行；
- 较短弧中点与组合中点盘共用同一规则：双方黄经归一化后取算术平均；
  若 `|a − b| > 180°` 则减 180°，再归一到 `[0, 360)`；恰为 180° 时
  保留归一化算术平均。对点恒为 `direct + 180°` 后归一化；
- 只使用 `Chart` 已有的十曜黄经、上升/中天与十二宫头，不调用星历；
  要求十曜齐全且黄经有限、上升/中天有限、宫头有限并覆盖全部中点，
  否则返回错误；
- `midpoint_anchor_name` 返回“太阳”“月亮”“水星”“金星”“火星”
  “木星”“土星”“天王星”“海王星”“冥王星”“上升”“中天”，未知
  枚举为空；
- 中点表是独立领域 API：不写入 `Chart`、不参与相位、现有宫位表、盘种
  视图、LAP 或界面；本函数本身不计算中点相位，相位由
  `midpoint_aspects` 单独提供；不改写组合中点盘。见
  [ADR-0160](adr/0160-western-chart-midpoints.md)。

`western::chart_midpoints_extended(chart)` 在独立中点表基础上加入七赫尔墨斯点：

- `ExtendedMidpointAnchor` 共 19 个锚点：前 12 项与 `MidpointAnchor` 同序
  （十曜、上升、中天），随后为福点、精神点、爱欲点、必然点、勇气点、
  胜利点与复仇点；`ExtendedMidpointPosition` 字段与 `MidpointPosition`
  相同；`ExtendedMidpointSet::positions` 按 `first < second` 枚举序覆盖
  171 对；
- 较短弧中点规则与 `chart_midpoints` 相同；前 12 个锚点之间的 66 对与
  `chart_midpoints` 一致，与七点的 105 对按 first 优先嵌套序和基础对
  交错；
- 需要十曜、上升/中天与宫头有限，并满足 `hermetic_lots` 的全部要求
  （七古典行星、宫头、地球定向、真黄赤交角与地点）；`hermetic_lots` 的
  错误原样传播，宫头不覆盖中点时返回错误；
- `extended_midpoint_anchor_name` 前 12 项复用中点锚点名称、后 7 项复用
  点名称，未知枚举为空；
- 不写入 `Chart`、不计算中点相位、不修改既有 `chart_midpoints`、
  `MidpointAnchor`/`ChartPoint`、`hermetic_lots`、组合中点盘、盘种、
  界面或 LAP。见
  [ADR-0245](adr/0245-western-extended-midpoints-with-hermetic-lots.md)。

### 中点相位（Midpoint Aspects）

`western::midpoint_aspects(chart, options)` 求第三锚点对 66 个独立
中点的相位：

- 组成中点必须是按枚举顺序排列的 `first < second`；触发锚点
  `trigger` 是除组成锚点外的第三个 12 锚点之一，不会把组成中点本身
  作为触发点；
- 默认只以 `chart_midpoints` 相同的较短弧中点（`direct`）为被相位点；
  第三锚点落在对点附近时会在 `direct` 上表现为冲相，不重复输出对点
  合相。`MidpointAspectOptions::include_opposite=true` 时，对同一触发
  锚点另行检查 180° 对点，并以 `MidpointPole::Opposite` 独立记录；
- `MidpointAspectOptions::orb_deg` 默认 1.5°，`include_opposite` 默认
  false；`MidpointAspectSet::include_opposite` 记录本次采用值；
- 只计算五个主相位（合 0°、六合 60°、刑 90°、拱 120°、冲 180°），
  五个主相位共用 `MidpointAspectOptions::orb_deg`，默认 1.5°（本项目
  中点入口默认值，可由调用方覆盖）。次相位不参与；每一对中点/触发点
  最多返回误差最小的一个相位；
- 结果 `MidpointAspectSet` 按中点对顺序、再按触发点顺序、同一触发点
  下 direct 在 opposite 之前排列；`MidpointAspect` 保存组成锚点、触发点、
  相位类型、实际被相位极点黄经、精确角、角距、`orb_deg` 偏差与
  `MidpointPole` 极向。`MidpointAspectSet::allowed_orb_deg` 保存本次采用
  的容许度；
- 需要十曜、上升与中天黄经有限；不调用星历、不需要宫头、GAST、地点或
  星体黄纬，也不修改 `Chart`。不包含对点次相位、按极向分别设置容许度、
  中点与中点相位（另由 ADR-0250 与 ADR-0252 的独立 API 提供）、宫头
  触发、次相位、按星体分别设置容许度、入相/出相、
  相位搜索或盘面显示；90°盘与中点树由下方 `dial90` 单独提供，45°/
  22.5°盘由 `midpoint_dial` 单独提供。见
  [ADR-0165](adr/0165-western-midpoint-aspects.md) 与
  [ADR-0211](adr/0211-western-midpoint-opposite-aspects.md)。

### 扩展中点相位（Extended Midpoint Aspects）

`western::midpoint_aspects_extended(chart, options)` 求 19 个扩展锚点
的 171 个独立中点对第三锚点的五个主相位：

- 锚点为十曜、上升、中天与 `hermetic_lots` 的七个赫尔墨斯点；
  `first < second` 按 `ExtendedMidpointAnchor` 枚举序枚举 171 个中点，
  触发点为除组成锚点外的 17 个扩展锚点；direct 沿用与
  `chart_midpoints_extended` 相同的较短弧中点规则，对点恒为
  `direct + 180°`；
- 复用 `MidpointAspectOptions`（`orb_deg` 默认 1.5°、可覆盖；
  `include_opposite` 默认 false）与 `MidpointPole`；只匹配合/六合/刑/
  拱/冲五个主相位，五个主相位共用同一容许度；每个中点/触发锚点对
  至多返回误差最小的一条；
- 结果 `ExtendedMidpointAspectSet` 中 `aspects` 按中点锚点对、触发
  锚点枚举序、direct 后 opposite 排列；`ExtendedMidpointAspect` 记录
  扩展锚点、相位类型、实际被相位极点黄经、精确角、角距、`orb_deg` 与
  `pole`；
- 需十曜、上升与中天黄经有限，并满足 `hermetic_lots` 的全部输入要求
  （七古典行星、上升、宫头覆盖七点、地球定向、真黄赤交角与地点；太阳
  黄纬有限），`hermetic_lots` 的错误原样传播；不要求速度、其他星体
  黄纬、相位表或宫头覆盖全部 171 个中点；
- 不调用星历、不写入 `Chart`、不修改 `midpoint_aspects`、
  `chart_midpoints_extended`、`hermetic_lots` 或组合中点盘。不包含
  中点与中点之间的相位（另由 ADR-0252 的独立 API 提供）、宫头触发、
  次相位、按极向分别设置容许度、按星体容许度、入相/出相、相位搜索
  或盘面显示。见
  [ADR-0246](adr/0246-western-extended-midpoint-aspects.md)。

### 中点与中点相位（Midpoint-to-Midpoint Aspects）

`western::midpoint_to_midpoint_aspects(chart, options)` 求 12 锚点所成
66 个独立中点之间两两的五主相位：

- `MidpointToMidpointAspectOptions`：`orb_deg` 默认 1.5°，五主相位共用；
  `exclude_shared_anchors` 默认 false（保留共享锚点）；设为 true 时仅
  保留四个组成锚点互不相同的两个中点；`include_opposite` 默认 false；
- `MidpointToMidpointAspect` 保存第一中点对 `first`/`second`、第二中点
  对 `third`/`fourth`（各按枚举序 `first < second`、`third < fourth`），
  以及 `kind`、两 direct 中点黄经、精确角、黄道间隔与偏差与 `pole`
  （`Direct`/`Opposite`）；默认只表达 direct 对 direct 的五主相位，
  `include_opposite=true` 时另检查第一中点 direct 对第二中点 opposite
  的独立相位；两个中点轴的 180° 对点关系由显式 `pole` 区分，不把相反
  组合重复列出；
- 结果 `MidpointToMidpointAspectSet` 的 `aspects` 按第一个中点对顺序、
  再按第二个中点对顺序排列（中点对顺序同 `chart_midpoints`）；默认每
  对中点至多一条结果，`include_opposite=true` 时同一对中点至多 direct
  与 opposite 各一条（direct 先行）；集合保存 `include_opposite`；
- 只读取十曜、上升与中天黄经；不要求宫头、速度、黄纬、地点或地球
  定向，不调用星历、不写入 `Chart`；
- 不包含 19 锚点扩展中点对（另由 ADR-0252 的独立 API 提供）、其他锚点
  （交点/莉莉丝/宫头等）、次相位、宫头触发、按极向/星体分别设置容许度、
  入相/出相、相位搜索或页面/LAP；默认不检查 opposite 极点，需用
  `include_opposite=true` 显式启用（ADR-0254）。见
  [ADR-0250](adr/0250-western-midpoint-to-midpoint-aspects.md) 与
  [ADR-0254](adr/0254-western-midpoint-to-midpoint-opposite-pole.md)。

### 扩展中点与中点相位（Extended Midpoint-to-Midpoint Aspects）

`western::midpoint_to_midpoint_aspects_extended(chart, options)` 把
中点对中点相位扩展到 19 个扩展锚点（十曜、上升、中天与七赫尔墨斯点）：

- 复用 `MidpointToMidpointAspectOptions`（`orb_deg` 默认 1.5°，
  `exclude_shared_anchors` 默认 false，`include_opposite` 默认 false）；
  锚点按 `ExtendedMidpointAnchor` 枚举序取 171 个独立较短弧 direct 中点，
  按 `chart_midpoints_extended` 的中点对顺序两两比较五主相位；默认每对
  中点至多一条结果，`include_opposite=true` 时同一对中点至多 direct 与
  opposite 各一条（direct 先行）；
- 结果 `ExtendedMidpointToMidpointAspect` 保存两组组成锚点
  `first`/`second` 与 `third`/`fourth`、相位 `kind`、两 direct 中点黄经、
  精确角、黄道间隔与偏差与 `pole`；`include_opposite=true` 时另检查第一
  中点 direct 对第二中点 opposite 的独立相位，集合保存
  `include_opposite`；
- 需要十曜、上升/中天黄经有限，并满足 `hermetic_lots` 的全部输入要求
  （七古典行星、宫头、地球定向、真黄赤交角与地点，太阳黄纬有限），
  `hermetic_lots` 的错误原样传播；不要求速度、相位表或宫头覆盖全部
  171 个中点；
- 不调用星历、不写入 `Chart`、不修改 12 锚点中点间相位、扩展中点表、
  中点相位或扩展中点相位；不包含次相位、宫头/虚点/交点锚点、入相/出相
  或页面/LAP；默认不检查 opposite 极点，需用 `include_opposite=true`
  显式启用（ADR-0254）。见
  [ADR-0252](adr/0252-western-extended-midpoint-to-midpoint-aspects.md) 与
  [ADR-0254](adr/0254-western-midpoint-to-midpoint-opposite-pole.md)。

### 90°盘与中点树（90° Dial and Midpoint Tree）

`western::dial90(chart, options)` 求十二锚点的 90°盘位置、硬相位接触与
中点树：

- `Dial90Position` 保存归一化黄经与 `dial_position_deg = normalize(longitude)
  mod 90`；距 90°不足 `1e-9°` 时归零；顺序与 `ChartPoint` 枚举一致；
- 90°盘把黄道折成四份，黄道合/刑/冲在盘上落到同一位置；本函数只在
  合（0°）、刑（90°）、冲（180°）中取最近者，不对 45°/135°做盘上合并，
  45°/22.5°盘由下方 `midpoint_dial` 单独提供；
- `Dial90Contact` 对 `first < second` 的锚点对记录硬相位接触：保存相位
  类型、精确角、黄道间隔（0..180）与偏差；误差超过 `orb_deg` 的不列入；
- `Dial90Set::midpoint_tree` 按焦点保存中点图像；对每个焦点检查不含该
  焦点的两两锚点对，以较短弧中点为被合相点，若焦点与中点在合/刑/冲
  之一的误差不超过 `orb_deg`，生成 `Dial90MidpointPicture`；焦点不会
  出现在生成中点的两个锚点中；同一焦点/锚点对至多一条图像；
- 图像保存中点黄经、盘面位置、焦点与中点的黄道间隔、相位类型与偏差；
  `Dial90Options::orb_deg` 默认 1.0°，`Dial90Set::allowed_orb_deg` 保存
  本次采用值；接触按 `first < second`，树按焦点顺序、图像按 `first <
  second` 排列；
- 只读取十曜、上升、中天的黄经；不要求宫头、黄纬、GAST、地点或速度，
  不调用星历、不修改 `Chart`，不写入相位表、盘种、界面或 LAP；无效
  容许度、缺曜或非有限黄经时返回错误，错误带 `dial 90` 上下文；
- 不包含 45°/135°半刑/补八分相的独立处理、对点独立相位、中点与中点
  相位、宫头/虚点/中点参与、按星体容许度、相位搜索或页面/LAP。见
  [ADR-0199](adr/0199-western-dial90-midpoint-tree.md)。

### 扩展 90°盘与中点树（Extended 90° Dial and Midpoint Tree）

`western::dial90_extended(chart, options)` 把 90°盘与中点树扩展到 19 个
扩展锚点：

- 锚点为十曜、上升、中天与 `hermetic_lots` 的七个赫尔墨斯点；
  `ExtendedDial90Set::points` 按 `ExtendedMidpointAnchor` 顺序固定 19 项，
  保存归一化黄经与对 90° 取模的盘面位置（距 90° 不足 1e-9° 时归零）；
- `ExtendedDial90Set::contacts` 对 `first < second` 的锚点对记录合/刑/冲
  硬相位接触，保存相位类型、精确角、黄道间隔（0..180）与偏差；不纳入
  45°/135°等非硬相位；
- `ExtendedDial90Set::midpoint_tree` 按焦点固定 19 个条目；每个焦点检查
  不含该焦点的两两锚点对，以较短弧中点为被合相点，按合/刑/冲之一生成
  `ExtendedDial90MidpointPicture`，保存焦点、组成锚点、相位类型、精确角、
  中点黄经/盘面位置、黄道间隔与偏差；焦点不参与生成中点；
- 复用 `Dial90Options`（`orb_deg` 默认 1.0°）；
  `ExtendedDial90Set::allowed_orb_deg` 保存本次采用值；接触按
  `first < second`，树按焦点顺序、图像按 `first < second` 排列；
- 需要十曜、上升/中天黄经有限，并满足 `hermetic_lots` 的全部输入要求
  （七古典行星、上升、宫头覆盖七点、地球定向、真黄赤交角与地点；太阳
  黄纬有限），`hermetic_lots` 的错误原样传播；不要求速度、其他星体
  黄纬、相位表或宫头覆盖全部扩展中点；
- 不调用星历、不写入 `Chart`、不修改既有 `dial90`、
  `chart_midpoints_extended`、`midpoint_aspects_extended`、
  `hermetic_lots` 或盘种/界面/LAP；不包含 45°/22.5° 折叠盘、对点独立
  相位、中点与中点之间的相位、宫头触发或解释文本。见
  [ADR-0247](adr/0247-western-extended-dial90-midpoint-tree.md)。

### 45°/22.5° 折叠中点盘（45°/22.5° Midpoint Dials）

`western::midpoint_dial(chart, dial, options)` 求十二锚点在 45° 或
22.5° 折叠盘上的位置、接触与中点树：

- `MidpointDialKind::FortyFive` / `TwentyTwoPointFive` 分别使用 45°/
  22.5° 模数；`MidpointDialPosition::dial_position_deg` 为归一化黄经对
  模数取模，距模数不足 `1e-9°` 时归零；默认容许度
  `MidpointDialOptions::orb_deg = 1.0°`；
- `MidpointDialContact` 对 `first < second` 的锚点对取黄道间隔最近的
  盘面倍数作为精确角，同差偏好较小精确角；误差不超过容许度时列入。
  45°盘对应 0/45/90/135/180，22.5°盘对应 0/22.5/45/…/180；
  因为 22.5° 的倍数不全是既有 `AspectKind`，结果只保存数值精确角、
  黄道间隔与偏差，不使用相位类型枚举；
- `MidpointDialSet::midpoint_tree` 复用 90°盘的中点树规则：对每个焦点
  检查不含该焦点的两两锚点对，以较短弧中点为被合相点，用同一盘面倍数
  匹配焦点与中点；焦点不参与生成中点，图像按焦点、`first < second`
  顺序排列；
- 只读取十曜、上升、中天黄经；不要求宫头、黄纬、GAST、地点或速度，
  不调用星历、不修改 `Chart`；缺曜、黄经非有限、非法盘种或容许度返回
  错误，错误带 `midpoint dial` 上下文；
- 不包含 360°/其他模数、`AspectKind` 映射、对点独立相位、中点与中点
  相位、更多锚点、宫头/虚点或页面/LAP；既有 `dial90` 的 90°盘与中点树
  保持不变。见
  [ADR-0210](adr/0210-western-midpoint-dials-45-225.md)。

### 扩展 45°/22.5° 折叠盘（Extended 45°/22.5° Midpoint Dials）

`western::midpoint_dial_extended(chart, dial, options)` 把 45°/22.5° 折叠盘
扩展到 19 个扩展锚点：

- 锚点为十曜、上升、中天与 `hermetic_lots` 的七个赫尔墨斯点；
  `ExtendedMidpointDialSet::points` 按 `ExtendedMidpointAnchor` 顺序固定
  19 项，保存归一化黄经与对 45° 或 22.5° 取模的盘面位置（距模数不足
  1e-9° 时归零）；
- 盘种复用 `MidpointDialKind`（`FortyFive`/`TwentyTwoPointFive`）；
  `contacts` 对 `first < second` 的锚点对取黄道间隔最近的盘面倍数，
  同差偏好较小精确角，偏差不超过 `orb_deg` 时记录数值
  `exact_angle_deg`（不携带 `AspectKind`）、`separation_deg` 与
  `orb_deg`；
- `midpoint_tree` 按焦点固定 19 个条目；每个焦点检查不含该焦点的两两
  锚点对，以较短弧中点为被合相点，用同一盘面倍数规则生成
  `ExtendedMidpointDialPicture`，保存焦点、组成锚点、精确角、中点黄经
  与盘面位置、间隔与偏差；焦点不参与生成中点；
- 复用 `MidpointDialOptions`（`orb_deg` 默认 1.0°）；
  `ExtendedMidpointDialSet::allowed_orb_deg` 保存本次采用值；接触按
  `first < second`，树按焦点顺序、图像按 `first < second` 排列；
- 需要十曜、上升/中天黄经有限，并满足 `hermetic_lots` 的全部输入要求
  （七古典行星、上升、宫头覆盖七点、地球定向、真黄赤交角与地点；太阳
  黄纬有限），`hermetic_lots` 的错误原样传播；不要求速度、其他星体
  黄纬、相位表或宫头覆盖全部扩展中点；
- 不调用星历、不写入 `Chart`、不修改既有 `midpoint_dial`、
  `dial90_extended`、`chart_midpoints_extended`、
  `midpoint_aspects_extended`、`hermetic_lots` 或盘种/界面/LAP；不包含
  360°/其他模数、对点独立相位、中点与中点之间的相位、宫头触发或解释
  文本。见
  [ADR-0248](adr/0248-western-extended-folded-midpoint-dials.md)。

### 相位格局（Aspect Patterns）

`western::aspect_patterns(chart, options)` 由本命十曜黄经检测闭合格局：

- 大三角：三曜两两拱相；T 三角：两曜对冲、第三曜与二者皆刑；大十字：
  两组对冲且四边皆刑；Yod：两曜六合、第三曜与二者皆梅花相；风筝：
  大三角加一曜，该曜与一个顶点对冲并与另两顶点六合；神秘矩形：两组
  对冲、两侧为两拱两六合；星群：同一星座内不少于
  `min_stellium_bodies` 曜；摇篮：四曜含 1 个对冲、2 个拱相与 3 个
  六合（四点约每 60° 沿半圆排列）；大六合：六曜按黄经排序后相邻
  （含首尾回绕）间隔约 60°，构成闭合六条六合；六合链：四曜形成
  端→中→中→端的三条连续六合且两端成冲（不要求两条对角线拱相）；
- 小三角：两曜拱相、第三曜与二者皆六合；楔形：两曜对冲、第三曜与一曜
  拱相并与另一曜六合；回旋镖 Yod：标准 Yod 再加第四曜冲其顶点；雷神
  之锤：两曜刑相、第三曜与二者皆补八分相；大五分相（`GrandQuintile`，
  可选）：五曜按黄经排序后相邻差（含首尾回绕 360°）都在
  `72° ± quintile_orb_deg` 内，构成闭合五条五分相；五分相三角
  （`QuintileTriangle`，可选）：两曜在 `quintile_orb_deg` 内成五分相
  72°，顶点在 `biquintile_orb_deg` 内与二者皆补五分相 144°；七分相
  三角（`SeptileTriangle`，可选）：三曜两两角距分别为 1/7、2/7、3/7 周
  （约 51.43°、102.86°、154.29°），各在 `septile_orb_deg` 内；
- Huber 格局族（`include_huber_patterns=true`，默认关闭）：
  `Eye`（三曜两两 30/30/60）、`IrritationTriangle`（30/150/180）、
  `HardWedge`（45/135/180）、`DominantTriangle`（90/120/150）、
  `SmallLearningTriangle`（30/60/90）、`MediumLearningTriangle`
  （30/90/120）、`LargeLearningTriangle`（60/90/150）、`SearchTriangle`
  （30/120/150）、`IrritationRectangle`（四曜六对为两条 30/150/180）、
  `Trapeze`（四曜六对为 60/90/90/120/150/150）；按两两最小角距多重集
  匹配，30° 用 `semisextile_orb_deg`、45° 用 `semisquare_orb_deg`，
  其余用既有容许度；
- 只读取 `Chart::bodies` 的十曜黄经，不读取 `Chart::aspects`、宫头、
  角度、虚点、阿拉伯点或中点，不需要地球定向或纬度，也不调用星历；
  各相位容许度独立并可在选项中覆盖：默认六合 5°、刑 6°、拱 6°、冲
  6°、梅花 3°、补八分相 2°；另有 `quintile_orb_deg` 默认空（不检测
  大五分相）、`biquintile_orb_deg`、`septile_orb_deg` 默认空（不检测
  五分相三角、七分相三角），赋非负有限值后启用；`include_huber_patterns`
  默认为 false（不检测 Huber 格局族），置 true 后启用；`semisextile_orb_deg`
  与 `semisquare_orb_deg` 默认 2°，须有限非负；判定为最小角距与
  精确角之差不超过对应容许度；
- 星群按归一化黄经每 30° 一宫的同一星座分组，默认至少 3 曜，阈值只
  接受 3..10；它是同星座口径，不是全盘合相角宽度；
- 所有可行子格局都会列出（例如大十字中的每个 T 三角，风筝也会同时
  报告其大三角）；成员顺序固定：大三角与星群按 `Body` 枚举序，T 三角
  与 Yod 先列基础两曜再列顶点，大十字与神秘矩形按组内枚举序、组间按
  首曜枚举序，风筝先列第四曜（尾）再列被冲顶点与两翼，摇篮先列对冲
  轴两曜（枚举序）再列两支撑（枚举序），大六合按 `Body` 枚举序，
  六合链先列对冲两端（枚举较小端在前）再按链序列出两个中间星曜，
  小三角、楔形与雷神之锤先列基础两曜（枚举序）再列顶点，回旋镖 Yod
  先列六合两曜（枚举序）再列梅花顶点与冲顶点的第四曜，大五分相与
  七分相三角按 `Body` 枚举序，五分相三角先列五分相两曜（枚举序）
  再列顶点；Huber 格局族（Eye、Irritation Triangle、Hard Wedge、
  Dominant Triangle、三种 Learning Triangle、Search Triangle、
  Irritation Rectangle、Trapeze）均按 `Body` 枚举序（均不填 `sign`）；
  结果按类型枚举序排列；
- 黄经非有限、任一容许度非有限或为负、`min_stellium_bodies` 越界时
  返回错误；不修改 `Chart`、既有相位表、盘种、界面或 LAP；不包含
  Group、其他未列出的次相位/谐波格局（大五分相由 ADR-0288、五分相
  三角与七分相三角由 ADR-0303、Huber 格局族由 ADR-0307 作为显式可选项
  提供）、与角点/虚点/中点相关的格局或解释文本。六合链与摇篮可同时
  成立；Huber Trapeze 为独立 `Trapeze` 枚举（60/90/90/120/150/150），
  与六合链/摇篮不同。见
  [ADR-0171](adr/0171-western-aspect-patterns.md)、
  [ADR-0182](adr/0182-western-aspect-pattern-variants.md) 与
  [ADR-0184](adr/0184-western-aspect-sextile-chain.md)、
  [ADR-0186](adr/0186-western-aspect-pattern-supplement.md)、
  [ADR-0288](adr/0288-western-grand-quintile-pattern.md)、
  [ADR-0303](adr/0303-western-quintile-septile-triangles.md) 与
  [ADR-0307](adr/0307-western-huber-aspect-patterns.md)。

`western::aspect_patterns_with_angles(chart, options)` 把上升与中天作为
额外两个点加入十曜，做 12 点（十曜 + Ascendant + Midheaven，`ChartPoint`
标识）的“角点参与”格局：

- 几何、`AspectPatternOptions` 与 `aspect_patterns` 相同（各相位容许度
  独立；`quintile_orb_deg`、`biquintile_orb_deg`、`septile_orb_deg`
  默认空，不检测对应的大五分相、五分相三角与七分相三角；
  `include_huber_patterns` 默认 false，Huber 格局族不检测）；成员使用
  `ChartPoint`（十曜沿用 `Body` 顺序，随后 `Ascendant`、`Midheaven`），
  成员顺序沿用既有格局语义、角点排在十曜之后；仍报告所有可行子格局、
  同组成员去重，结果按类型枚举序、星群按星座、其余按 `points` 字典序；
- 星群在全部 12 点上按归一化黄经每 30° 分组；`min_stellium_bodies`
  对本入口允许 3..12（默认 3），`point_count = 12`；
- 十曜单独可成的格局结果与 `aspect_patterns` 一致（成员映射为对应
  `ChartPoint`）；不读取 `Chart::aspects`、宫头、虚点、阿拉伯点、中点
  或恒星，不调用星历、不修改 `Chart`；不包含虚点/中点/宫头/恒星参与，
  也不包含 Group、其他次相位/谐波格局或解释文本；见
  [ADR-0293](adr/0293-western-aspect-patterns-with-angles.md)。

`western::aspect_patterns_with_lunar_points(provider, chart, node_model,
options)` 把六个月球虚点加入十曜，做 16 点（十曜 + 六虚点，
`AspectPatternMember` 标识）的虚点参与格局：

- 点位 = 十曜（`chart.bodies[0..9]`）+ `lunar_point_positions(provider,
  chart.request.jd_tdb, chart.houses, node_model)` 的北交点、南交点、
  平莉莉丝、真莉莉丝、平近地点、真近地点（顺序同 `LunarPointKind`）；
  成员用 `AspectPatternMember`（前十项 = `kBodyOrder`，后六项 =
  `LunarPointKind` 顺序）；
- 几何、`AspectPatternOptions` 与 `aspect_patterns` 相同
  （`quintile_orb_deg`、`biquintile_orb_deg`、`septile_orb_deg` 默认
  空，不检测对应的大五分相、五分相三角与七分相三角；
  `include_huber_patterns` 默认 false，Huber 格局族不检测）；
  `min_stellium_bodies`
  允许 3..16（默认 3），星群在全部 16 点上按归一化黄经每 30° 分组；
  结果去重并按类型枚举序、星群按星座、其余按 `points` 升序；仍报告
  所有可行子格局；十曜单独可成的格局与 `aspect_patterns` 一致；
- 实现用 47 个 10 点子集的覆盖设计（全部 C(16,5)=4368 个 5 点子集均被
  覆盖，非星群格局至多 5 个成员）复用 `aspect_patterns` 后映射成员并
  去重，星群在 16 点上单独计算；
- 需要十曜黄经有限、容许度有限且非负、`min_stellium_bodies` 3..16；
  虚点位置沿用 `lunar_point_positions` 的校验（本命 TDB 有限、十二宫头
  有限覆盖六虚点、`node_model` 合法、provider 在 `jd_tdb ± 0.5` 天返回
  有限黄经）；不读取 `Chart::aspects`、角点、中点、阿拉伯点、宫头或
  恒星参与，不修改 `Chart`；错误带 `aspect patterns with lunar points`
  上下文；见
  [ADR-0297](adr/0297-western-aspect-patterns-with-lunar-points.md)。

`western::aspect_patterns_with_house_cusps(chart, options)` 把十二宫头加入
十曜，做 22 点（十曜 + 第 1..12 宫头，`AspectPatternHouseMember` 标识）
的“宫头参与”格局：

- 点位 = 十曜（`chart.bodies[0..9]`）+ `chart.houses.cusp_longitudes_deg[0..11]`
  （第 1..12 宫，顺序同 `HouseCusps`）；成员用 `AspectPatternHouseMember`
  （前十项 = `kBodyOrder`，后十二项 = 第 1..12 宫）；通常第 1/10 宫头分别
  是上升/中天，但本入口不读取 `Chart::angles`，与
  `aspect_patterns_with_angles` 的角点来源独立、结果不要求一致；
- 几何、`AspectPatternOptions` 与 `aspect_patterns` 相同（可选大五分相/
  五分相三角/七分相三角与 Huber 族规则同类）；`min_stellium_bodies` 允许
  3..22（默认 3），星群在全部 22 点上按归一化黄经每 30° 分组；
- 实现用 307 个 10 点子集的覆盖设计（全部 C(22,5)=26334 个 5 点子集均被
  覆盖，非星群格局至多 5 个成员）复用 `aspect_patterns` 后映射成员并去重，
  星群在 22 点上单独计算；结果按类型枚举序、星群按星座、其余按 `points`
  字典序；
- 需要十曜与十二宫头黄经有限、容许度有限且非负、`min_stellium_bodies`
  3..22；不读取 `Chart::aspects`、角点、虚点、阿拉伯点、中点或恒星，不
  调用星历、不修改 `Chart`；不包含宫头与上升/中天的额外关系、其他点集
  或解释文本；错误带 `aspect patterns with house cusps` 上下文；见
  [ADR-0435](adr/0435-western-aspect-patterns-with-house-cusps.md)。

`western::aspect_patterns_with_hermetic_lots(chart, options)` 把七赫尔墨斯
点加入十曜，做 17 点（十曜 + 福点、精神点、爱欲点、必然点、勇气点、
胜利点、复仇点，`AspectPatternLotMember` 标识）的“七赫尔墨斯点参与”
格局：

- 点位 = 十曜（`chart.bodies[0..9]`）+ `hermetic_lots(chart)` 的七个点
  （`LotKind` 顺序：福点、精神点、爱欲点、必然点、勇气点、胜利点、复仇点）；
  成员用 `AspectPatternLotMember`（前十项 = `kBodyOrder`，后七项 = 上述
  七点）；继承 `hermetic_lots` 全部前提（七古典行星、上升/宫头、地球
  定向、真黄赤交角与地点）；`day_chart` 回显七点昼夜；
- 几何、`AspectPatternOptions` 与 `aspect_patterns` 相同（可选大五分相/
  五分相三角/七分相三角与 Huber 族规则同类）；`min_stellium_bodies` 允许
  3..17（默认 3），星群在全部 17 点上按归一化黄经每 30° 分组；
- 实现用 66 个 10 点子集的覆盖设计（全部 C(17,5)=6188 个 5 点子集均被
  覆盖，非星群格局至多 5 个成员）复用 `aspect_patterns` 后映射成员并去重，
  星群在 17 点上单独计算；结果按类型枚举序、星群按星座、其余按 `points`
  字典序；
- 需要十曜黄经有限、`hermetic_lots` 的全部输入、容许度有限且非负、
  `min_stellium_bodies` 3..17；不读取 `Chart::aspects`、角点、虚点、中点
  或恒星，不调用星历、不修改 `Chart`；不包含其他阿拉伯点、宫头/辅助点/
  恒星/中点参与或解释文本；错误带 `aspect patterns with hermetic lots`
  上下文；见 [ADR-0444](adr/0444-western-aspect-patterns-with-hermetic-lots.md)。

`western::aspect_patterns_with_auxiliary_points(chart, options)` 把四辅助点
加入十曜，做 14 点（十曜 + 宿命点、反宿命点、东升点、西降点，
`AspectPatternAuxiliaryPointMember` 标识）的“辅助点参与”格局：

- 点位 = 十曜（`chart.bodies[0..9]`）+ `auxiliary_points(chart)` 的四个点
  （`AuxiliaryPointKind` 顺序：宿命点、反宿命点、东升点、西降点）；成员用
  `AspectPatternAuxiliaryPointMember`（前十项 = `kBodyOrder`，后四项 =
  四辅助点）；继承 `auxiliary_points` 的全部前提（GAST、真黄赤交角、地点
  与十二宫头有限）；结果回显 `local_sidereal_deg`/`true_obliquity_deg`/
  `latitude_deg`；
- 几何、`AspectPatternOptions` 与 `aspect_patterns` 相同（可选大五分相/
  五分相三角/七分相三角与 Huber 族规则同类）；`min_stellium_bodies` 允许
  3..14（默认 3），星群在全部 14 点上按归一化黄经每 30° 分组；
- 实现用 22 个 10 点子集的覆盖设计（全部 C(14,5)=2002 个 5 点子集均被
  覆盖，非星群格局至多 5 个成员）复用 `aspect_patterns` 后映射成员并去重，
  星群在 14 点上单独计算；结果按类型枚举序、星群按星座、其余按 `points`
  字典序；
- 需要十曜黄经有限、`auxiliary_points` 的全部输入、容许度有限且非负、
  `min_stellium_bodies` 3..14；不读取 `Chart::aspects`、角点、虚点、阿拉伯
  点、中点或恒星，不调用星历、不修改 `Chart`；不包含其他点集、宫头参与
  或解释文本；错误带 `aspect patterns with auxiliary points` 上下文；见
  [ADR-0446](adr/0446-western-aspect-patterns-with-auxiliary-points.md)。

### 月球交点、莉莉丝与近地点（虚点）

`western::lunar_point_positions(provider, jd_tdb, houses, node_model)`
在指定 TDB 时刻求北交点、南交点、平/真莉莉丝与平/真近地点：

- `NodeModel` 由调用方显式选择：`TrueNode` 取 provider 的
  `true_node_deg`（由月球瞬时轨道求出的升交点），`MeanNode` 取
  `mean_node_deg`（平升交点）；不设默认偏好；
- `LunarPointKind` 为 `NorthNode`、`SouthNode`、`MeanLilith`、
  `TrueLilith`、`MeanPerigee`、`TruePerigee`，结果 `positions` 固定按
  该顺序排列；南交点为所选北交点加 180°；平莉莉丝取
  `mean_apogee_deg`，真莉莉丝取 provider 的 `true_apogee_deg`（由地心
  月球状态求密切远地点并投影真黄道/真春分点）；平/真近地点为对应
  远地点加 180°；
- 每个 `LunarPointPosition` 保存黄经、速度、逆行、星座/度数与宫位；
  速度由 provider 在 `jd_tdb ± 0.5` 天求同一虚点黄经后中心差分，
  黄经跨越 360° 时用 `remainder` 处理；速度小于 0 为逆行；宫位由传入
  的 `HouseCusps` 判定；
- 函数会分别调用 provider 的中心、前、后三次 `lunar_points`；时间非
  有限、交点取法非法、宫头非有限、任一 provider 调用失败、所选虚点
  黄经非有限、宫头不覆盖六点时返回错误；不静默把虚点放入某宫；
- `lunar_point_name` 返回“北交点”“南交点”“莉莉丝”“真莉莉丝”
  “近地点”“真近地点”，未知枚举为空。

虚点目前是独立领域 API：可计算自身落宫，但不写入 `Chart`、不参与相位
或现有盘种视图、LAP 与界面；见
[ADR-0158](adr/0158-western-lunar-points.md)。

### 辅助点（宿命点、反宿命点、东升点与西降点）

`western::auxiliary_points(chart)` 求四个辅助点：

- `AuxiliaryPointKind` 顺序为 `Vertex`、`AntiVertex`、`EastPoint`、
  `WestPoint`；`auxiliary_point_name` 返回“宿命点”“反宿命点”“东升点”
  “西降点”，未知枚举为空；
- 地方视恒星时由 `gast_deg` 与地点经度求；东升点取同一恒星时、真黄赤
  交角与纬度 0° 的 `angles(...).ascendant_deg`，西降点为其加 180°；
- 宿命点取主垂圈与黄道在西侧的交点，反宿命点为其加 180°；实现用赤道
  直角坐标叉积 `K × N` 求交并选 `R·E < 0` 分支，避免赤道处正切奇异；
  若交点恰在天顶/天底（`|R·E| ≤ 1e-12`）返回错误；
- 每个点保存黄经、星座/度数与按本命宫头判定的落宫；结果另存实际采用
  的地方视恒星时、真黄赤交角与纬度；
- 要求 GAST 有限、真黄赤交角在 `(0, 90)`、纬度严格在 `(-90, 90)`、
  经度有限、宫头有限且覆盖四个点；不要求行星、上升/中天、速度或 GMST，
  不调用星历、不修改 `Chart`；本函数不包含真莉莉丝/近地点（另见虚点
  API）、凯龙、小行星、相位、盘面或 LAP。见
  [ADR-0215](adr/0215-western-auxiliary-points.md)。

### 法达（Firdaria）

`western::firdaria_periods(chart, options)` 求本命盘的法达周期表，
`western::firdaria_at(chart, target_jd_tdb, options)` 求目标 TDB 所在的
主/子周期：

- `FirdariaRuler` 包含七古典行星与北/南交点；`firdaria_ruler_name`
  返回“太阳”“月亮”“水星”“金星”“火星”“木星”“土星”“北交点”
  “南交点”，未知枚举值为空；
- 昼夜沿用 `part_of_fortune` 的太阳几何高度判定（高度 `> 0°` 为昼生，
  否则夜生）；只要求太阳位置、真黄赤交角、GAST 与地点有效；
- 昼生从太阳开始、夜生从月亮开始，按迦勒底顺序循环；主周期长度为
  太阳 10、金星 8、水星 13、月亮 9、土星 11、木星 12、火星 7 年；
  `FirdariaOptions::include_nodes` 为真时追加北交点 3 年与南交点 2 年，
  否则只保留七曜；默认 `FirdariaOptions::subperiod_method` 为
  `FirdariaSubperiodMethod::Equal`，每颗行星主周期分为七个等长行星
  子周期，从该主周期统治者起沿同一迦勒底顺序循环；节点主周期默认
  没有子周期；`FirdariaOptions::include_node_subperiods` 为真时，节点
  主周期也分成七个等长行星子周期，但统治者顺序从火星起沿同一迦勒底
  顺序循环（火星、太阳、金星、水星、月亮、土星、木星），北交点每段
  3/7 年、南交点每段 2/7 年；
- 设 `subperiod_method=FirdariaSubperiodMethod::AbProportional` 时启用
  现代 AB 比例法：必须 `include_nodes=true`，行星主周期取本命主序列
  （七曜加南北交点，已由昼夜与 `node_placement` 排定）从主周期统治者
  处循环出九位参与者，每位时长为主周期年数乘该参与者自身法达年数再
  除以 75；节点主周期在 `include_node_subperiods=false` 时仍不细分，
  开启时按同一九位规则分成九个子周期，从该节点主星起沿本命九位主
  序列循环（每位时长 = 节点主周期年数 × 参与者法达年数 / 75，九项
  之和等于节点主周期年数）。公开资料未唯一规定节点在九位子周期中
  的轮转位置，本实现明确沿用本命主序列的节点位置；这是项目约定，
  不声称是所有 AB 资料的唯一版本；
- `FirdariaOptions::max_level` 接受 1..6：1 只返回主周期（不生成 L2）、
  2（默认）生成 L2 子周期、3 为每个 L2 再生成第三层 `children`、4 为
  每个 L3 再生成第四层 `children`、5 为每个 L4 再生成第五层、6 为每个
  L5 再生成第六层。每一层沿用父层规则：`Equal` 从父
  周期主星起沿迦勒底顺序分成七个等长段；`AbProportional` 从父周期主星
  起沿本命九位主序列循环、以各参与者法达年数 / 75 的比例分成九段；首段
  起点对齐父周期起点、末段终点对齐父周期终点，年龄与 TDB 同式；
  `firdaria_at` 在 `max_level = 3` 时同时返回 `subsubperiod`，在
  `max_level = 4` 时同时返回 `subsubsubperiod`，在 `max_level = 5/6`
  时把第五、六层匹配子周期依次压入 `deeper_subperiods`；
- `FirdariaNodePlacement` 显式选择夜生节点位置：`AfterAllPlanets`
  表示南北交点在全部七曜之后（70–75 岁，默认），`AfterMars` 表示夜生
  在火星之后（39–44 岁）；昼生两种排法结果相同；
- 从 `chart.request.jd_tdb` 起算，`year_days` 默认 365.2422 天且可覆盖；
  `cycle_count` 只接受 1 或 2，超过一轮后按同一顺序重复一轮；
- `FirdariaSet` 保存昼夜、选项、`majors` 与 `max_level`；每个主周期保存
  统治者、起止年龄与起止 TDB，行星主周期的 `subperiods` 在 `Equal` 下
  为七项、在 `AbProportional` 下为九位；节点主周期在 `Equal` 且开启节点
  细分时为七项、在 `AbProportional` 且开启时为九位；`max_level >= 3` 时
  每个 L2 的 `children` 按上述规则为七项或九项，`max_level = 4` 时每个
  L3 的 `children` 同样为七项或九项，`max_level = 5/6` 时每个 L4/L5 的
  `children` 同样为七项或九项（达到 `max_level` 的层为空）；
  `FirdariaSet::subperiod_method`
  记录本次采用的方法，`FirdariaSet::include_node_subperiods` 记录节点
  细分选项；
  `firdaria_at` 按左闭右开返回当前主/子周期，节点主周期的 `subperiod`
  默认（`include_node_subperiods=false`）为空，开启后返回对应节点
  子周期；`max_level = 3` 时还返回命中的 `subsubperiod`，`max_level = 4`
  时还返回命中的 `subsubsubperiod`，`max_level = 5/6` 时还依次在
  `deeper_subperiods` 返回命中的第五、六层子周期（未到层级时为空）；
- 要求选项与太阳/地球定向/地点输入合法，缺少太阳、非有限输入或目标
  早于本命/超出周期表时返回错误；不调用星历、不修改 `Chart`、不写入
  相位、盘种、LAP 或界面；AB 与无节点组合、非法子周期方法、非法
  `max_level` 返回错误；`max_level = 1` 时只返回主周期，`max_level = 2`
  的既有结果不变；不包含第七层及以上细分、其他序列/权重或年长规则。见
  [ADR-0161](adr/0161-western-firdaria.md)、
  [ADR-0212](adr/0212-western-firdaria-ab-subperiods.md)、
  [ADR-0251](adr/0251-western-firdaria-node-subperiods.md)、
  [ADR-0258](adr/0258-western-firdaria-ab-node-subperiods.md) 与
  [ADR-0260](adr/0260-western-firdaria-third-level.md)；
  第四层见 [ADR-0320](adr/0320-western-firdaria-fourth-level.md)；
  第五、六层见 [ADR-0428](adr/0428-western-firdaria-deeper-levels.md)。

### 小限（Profections）

`western::profection_at(chart, target_jd_tdb, options)` 求目标时刻的
年度、月度、日度与时度小限；它与七政四余的“小限”是两套独立体系，不能混算：

- 以 `chart.request.jd_tdb` 为本命时刻，按
  `age_years = (target - natal) / year_days` 求年龄；年龄 0 为出生至
  第一年末，之后每完成一年前进一个星座；年界为
  `natal + n * year_days`，`year_days` 默认 365.2422 且可覆盖；
- 按整宫计数，不使用 `chart.houses` 的分宫宫头；起点默认为本命上升点，
  也可由 `ProfectionOptions::origin_longitude_deg` 显式传入任意黄经，
  结果中归一到 `[0, 360)`；起点所在星座为第一宫；
- `ProfectionDirection` 显式选择顺/逆计数：`Direct` 为公开传统通例，
  `Converse` 为显式研究选项；`house` 始终是从起点沿所选方向数的 1..12；
- 月/日等分口径由 `ProfectionOptions::division` 选择：默认
  `ProfectionDivision::TwelveEqual`（每年十二等分月、每月十二等分日，
  保持既有行为）；`ThirteenEqual` 为每年十三等分月、每月十三等分日；
  两者都使用固定回归年等分模型，不使用太阳返照或固定 28 天月；
- 默认十二等分：一年等分十二个月，`month_index` 为 0..11；月份从当年
  小限星座起每月前进一个星座；每个月再等分十二个日度小限，
  `day_index` 为 0..11，每份长度为 `year_days / 144`；日度从该月小限
  星座起每份前进一个星座；年、月、日结果均含星座、传统守护星、宫序与
  起止 TDB，月界处日度归零；
- 十三等分：一年等分十三个月，`month_index` 为 0..12，第十三个月重复
  年主星座；每个月再等分十三个日度小限，`day_index` 为 0..12，每份
  长度为 `year_days / 169`，第十三个日度段重复月主星座；重复段的
  `house` 仍按整宫序数回到 1，月界处日度同样归零；`ProfectionResult`
  的 `division` 记录本次采用的口径；
- 时度（第四层等分）：每个日度再按 `division` 等分为 12 或 13 个时度
  小限，`hour_index` 为 0..11 或 0..12，每份长度为
  `year_days / (月数 × 日数 × 时数)`（十二等分 `year_days / 1728`、
  十三等分 `year_days / 2197`）；时度从该日度小限星座起每份前进一个
  星座，十三等分口径的第十三个时度段重复当日小限星座；`hour` 给出
  星座、传统守护星、整宫宫序与起止 TDB，`hour.house` 与日度同按整宫
  序数；`ProfectionResult::division` 同时记录本次月/日/时口径；
- 传统守护星：白羊/天蝎火星、金牛/天秤金星、双子/处女水星、巨蟹月亮、
  狮子太阳、射手/双鱼木星、摩羯/水瓶土星；`profection_ruler_name`
  返回“太阳”“月亮”“水星”“金星”“火星”“木星”“土星”，未知为空；
- 目标早于本命、非有限时间/选项、非法方向、非有限起点、年龄达到
  `2^53` 年或缺少有限上升点时返回错误；不调用星历、不修改 `Chart`，
  不写入相位、宫位表、
  盘种、LAP 或界面；本函数不包含一日一宫等其他历史日度法、太阳返照
  年界/月界（另由下方 `solar_profection_at` 提供）、其他月度口径或
  外行星守护；固定月长（28 天）月另由下方 `fixed_month_profection_at`
  提供（本仓库连续固定月长口径，见 ADR-0278）；十三等分口径是本仓库
  固定回归年的算术变体，不等同于历史固定 28 天月或太阳返照；中世纪
  连续度数小限由下方 `medieval_profection_at` 提供。见
  [ADR-0162](adr/0162-western-profections.md) 与
  [ADR-0168](adr/0168-western-profections-daily.md)，十三等分变体见
  [ADR-0205](adr/0205-western-profections-thirteen-divisions.md)，时度见
  [ADR-0302](adr/0302-western-hourly-profections.md)。

#### 固定月长（28 天）小限（fixed month profections）

`western::fixed_month_profection_at(chart, target_jd_tdb, options)`
与既有年等分月/太阳月并列，不改变 `profection_at`：

- `FixedMonthProfectionOptions`：`days_per_month`（默认 28，须正有限）、
  `origin_longitude_deg`（默认本命上升，只取所在星座）与 `direction`；
- 自本命起每 `days_per_month` 天为一月，`completed_months` 为完整
  月数，`month_index = completed_months % 12`，`month.house =
  month_index + 1`；区间为
  `[natal + n*days_per_month, natal + (n+1)*days_per_month)`；
- 月主星座从起点星座按顺/逆整宫每过一月推进一宫，月主为传统守护星
  （同 `profection_at`）；
- 不使用年度小限年界；不调用星历、不修改 `Chart`；错误前缀
  `fixed month profection`；
- 不包含时度（等分时度另见 `profection_at`）、一日一宫（另由
  `fixed_day_profection_at` 提供）、其他
  月制、年界绑定变体、页面或 LAP；本口径为连续固定月长，不等同于把
  固定月与年界绑定的历史变体。见
  [ADR-0278](adr/0278-western-fixed-month-profections.md)。

#### 固定日长（一日一宫）小限（fixed day profections）

`western::fixed_day_profection_at(chart, target_jd_tdb, options)` 与
年等分日/月内日度并列，不改变 `profection_at`：

- `FixedDayProfectionOptions`：`days_per_house`（默认 1，须正有限）、
  `origin_longitude_deg`（默认本命上升，只取所在星座）与 `direction`；
- 自本命起每 `days_per_house` 天推进一宫（默认一日一宫）：`completed_days`
  为完整步数，`day_index = completed_days % 12`，`day.house =
  day_index + 1`，区间为
  `[natal + n*days_per_house, natal + (n+1)*days_per_house)`；
- 日主星座从起点星座按顺/逆整宫每步推进一宫，日主为传统守护星
  （同 `profection_at`）；
- 不使用年度小限年界；不调用星历、不修改 `Chart`；错误前缀
  `fixed day profection`；
- 不包含时度（等分时度另见 `profection_at`）、其他历史日度法、其他
  年/月制、页面或 LAP；本口径为连续
  一日一宫（日长可覆写），不等同于年等分月/月内日度。见
  [ADR-0282](adr/0282-western-fixed-day-profections.md)。

#### 太阳返照年/月小限（solar return profections）

`western::solar_profection_at(provider, chart, target_jd_tdb, options)`
位于核心库，使用 provider 的太阳视黄经与既有 `find_return`；它与
`profection_at` 的固定回归年模型并列，不改变后者：

- 年 0 为 `[本命, 第一次太阳返照)`；年 n（n≥1）为
  `[第 n 次太阳返照, 第 n+1 次太阳返照)`。太阳返照以
  `natal + n × 365.2422` 天为估计、±3 天窗口查找，再按实际返照时刻
  校正年序；不使用民用生日或固定年界；
- 月制由 `SolarProfectionOptions::month_division` 选择（默认
  `SunAdvance`）：月 0 从年开始，月 m>0 为太阳相对本命太阳顺行推进
  30°×m 的起点，月 11 止于下一年开始，`month_index` 为 0..11，月界
  同样由 `find_return` 求太阳到达 30° 弧的时刻；`TwelveEqual` 将实际
  太阳返照年 `[年起点, 年终点)` 等分 12 月（`month_index` 0..11）、
  `ThirteenEqual` 等分 13 月（`month_index` 0..12，第十三个月重复年主
  星座，月宫序与年宫序相同）；等分月的月界只由年起点、年终点与等份
  长度决定，先取 `floor((目标 − 年起点) / 月长)` 并夹紧，再按相邻月界
  校正，不引入 1e-9 类容差，使恰落月界者归后一月、其前一点归前一月；
  `sun_advance_deg` 始终为目标太阳相对本命太阳的顺行推进角 `[0,360)`；
- `SolarProfectionOptions` 提供可选起点、顺/逆方向与月制
  `month_division`；年/月沿用整宫计数、七古典守护星与
  `ProfectionPeriod`，`year.house = n mod 12 + 1`，
  `month.house = (n + month_index) mod 12 + 1`；`SolarProfectionResult`
  保存本命/目标 TDB、本命/目标太阳视黄经、推进角、完成年数、月份、
  年/月周期、起点信息与所用月制回显；
- 只读取本命 TDB、本命太阳黄经、可选本命上升点与 provider 的太阳视
  黄经；不读取宫头、黄纬、速度或相位，不修改 `Chart`；目标早于本命、
  非有限时间/太阳黄经/起点、非法方向、非法月制、缺太阳或上升点、
  太阳返照查找失败、年龄过大或年/月界非法时返回错误；
- 不包含日度、时度（另见 `profection_at`）、固定 28 天月、夜间月亮
  月份、其他年界/月制（等分月制之外的历史变体）、中世纪小限、页面或
  LAP；见 [ADR-0209](adr/0209-western-solar-profections.md) 与
  [ADR-0308](adr/0308-western-solar-profection-equal-month-division.md)。

#### 中世纪小限（连续度数小限）

`western::medieval_profection_at(chart, target_jd_tdb, options)` 求
连续度数小限；它与整宫小限并列，不改变 `profection_at`：

- `age_years = (target - natal) / year_days`，`year_days` 默认 365.2422；
  起点默认本命上升，`MedievalProfectionOptions::origin` 可选
  `Ascendant`/`Midheaven`/`Fortune`/`Spirit`/`Sun`/`Moon`（名称函数
  `medieval_profection_origin_name` 返回“上升点/中天/福点/精神点/太阳/
  月亮”），也可由 `origin_longitude_deg` 给出任意黄经（此时 `origin`
  须仍为默认 `Ascendant`，否则冲突报错）；`Fortune`/`Spirit` 调用
  `hermetic_lots` 取福点/精神点黄经，继承其全部前提；`Midheaven`/
  `Sun`/`Moon` 分别需要有限的中天/太阳/月亮；与整宫小限不同，这里使用
  起点的完整度数；
- 起点每年连续推进 30°；`shift_deg = 30 × age_years`，`Converse` 时为负，
  不取模；`progressed_longitude_deg` 为起点加位移后归一到 `[0, 360)`，
  距 0° 不足 `1e-9°` 时按 0° 处理，以吸收儒略日基点带来的浮点边界误差；
- `completed_years` 按 `natal + n * year_days` 的年界计算；`year_sign`
  是起点星座按完成年数前进（或逆行）得到的整宫星座，`year_ruler` 是其
  传统守护星；连续推进在年内进入下一星座时年主保持不变；
- 公开传统通例为顺行，`Converse` 为显式研究选项；不返回整宫 house、
  月/日小限或太阳返照边界；
- 目标早于本命、非有限时间/选项、非法方向、非有限起点、起点冲突、
  年龄达到 `2^53` 年或缺少对应上升/中天/太阳/月亮/福点前提时返回错误，
  错误带 `medieval profection` 上下文；不调用星历、不修改 `Chart`，
  不写入相位、宫位表、盘种、LAP 或界面；不包含精确推进相位搜索、整盘
  旋转点列表或六种之外的起点体系。见
  [ADR-0198](adr/0198-western-medieval-profections.md) 与
  [ADR-0432](adr/0432-western-medieval-profection-origins.md)。

`western::medieval_profection_aspects(chart, options)` 在上述连续度数
推进口径上解析求与本命七古典行星的精确相位：

- 选项 `MedievalProfectionAspectOptions`：`year_days` 默认 365.2422
  （须有限正）、`max_age_years` 默认 100（须有限正且不超过 10000）、
  `origin_longitude_deg` 可选（默认本命上升）、`direction`
  （`Direct`/`Converse`）；
- 对每颗本命七古典行星与合、六合、刑、拱、冲五主相位（除合/冲外取
  正反双向），解析解 `origin ± 30 × age ≡ planet ± exact (mod 360)`；
  返回 `[0, max_age_years]` 内全部事件，按 `age_years` 升序、再按
  `body`/`aspect` 枚举序；
- `MedievalProfectionAspect` 保存 `body`、`aspect`、`age_years`、
  `jd_tdb = natal + age_years × year_days` 与 `progressed_longitude_deg`；
- 需要七古典黄经有限齐全；未给起点时需要有限上升；不要求宫头、中天、
  速度、相位表、地点或地球定向，不调用星历、不修改 `Chart`；不包含
  整宫年/月/日序号、上升/中天或虚点相位、其他时间键或容许度非零的
  相位搜索。见
  [ADR-0238](adr/0238-western-medieval-profection-aspects.md)。

`western::medieval_profection_points(chart, target_jd_tdb, options)` 把
同一连续度数位移应用到整盘锚点：

- 先调用 `medieval_profection_at` 求该时刻的 `shift_deg`，失败时原样
  返回其错误；再把本命十曜（含天王、海王、冥王）、上升点与中天的黄经
  统一加 `shift_deg` 并归一到 `[0, 360)`；
- `MedievalProfectionPoint` 含 `point`、`natal_longitude_deg` 与
  `progressed_longitude_deg`；结果按 `ChartPoint` 枚举序排列（前 10 项
  与 `kBodyOrder` 同序，随后上升、中天），共 12 项；
- 十曜须齐全且本命黄经有限、上升与中天须有限，否则返回
  `medieval profection points` 上下文错误；显式 `origin_longitude_deg`
  不绕过上升/中天有限的要求；
- 不旋转十二宫头，也不旋转福点、交点、莉莉丝、近地点、宿命点、中点或
  其他虚点；不读取宫头、速度、黄纬、相位、地点或地球定向，不调用星历、
  不修改 `Chart`；不包含整宫序号、其他起点体系、其他时间键或盘面/LAP。
  见 [ADR-0239](adr/0239-western-medieval-profection-points.md)。

`western::medieval_profection_angle_aspects(chart, options)` 把同一解析
口径的目标从七古典行星扩展到本命上升与中天：

- 复用 `MedievalProfectionAspectOptions`（`year_days` 默认 365.2422、
  `max_age_years` 默认 100、可选起点、`Direct`/`Converse`）；
- 对先上升后中天两个目标与合、六合、刑、拱、冲五主相位（除合/冲外取
  正反双向），解析解 `origin ± 30 × age ≡ angle ± exact (mod 360)`；
  返回 `[0, max_age_years]` 内全部事件，按 `age_years` 升序、再按
  `point`、`aspect` 枚举序；
- `MedievalProfectionAngleAspect` 含 `point`（`Ascendant`/`Midheaven`）、
  `aspect`、`age_years`、`jd_tdb` 与 `progressed_longitude_deg`；
- 上升与中天都要有限（两处都是目标，显式起点不豁免）；不要求七古典
  行星、宫头、速度、黄纬、相位表、地点或地球定向，不调用星历、不修改
  `Chart`；不包含星体目标、其他虚点/中点、其他时间键或盘面/LAP。见
  [ADR-0240](adr/0240-western-medieval-profection-angle-aspects.md)。

`western::medieval_profection_lot_aspects(chart, options)` 把同一解析
口径的目标扩展为本命福点与精神点：

- 复用 `MedievalProfectionAspectOptions`；福点由 `part_of_fortune` 的
  昼夜公式求得，精神点取镜像 `2 × 上升 − 福点`；因此需要太阳/月亮、
  上升、地球定向、真黄赤交角与地点有效（不要求其他行星或宫头）；
- 对福点、精神点与合、六合、刑、拱、冲五主相位（除合/冲外取正反双向），
  解析解 `origin ± 30 × age ≡ lot ± exact (mod 360)`；返回
  `[0, max_age_years]` 内全部事件，按 `age_years`、`lot`、`aspect`
  枚举序；
- `MedievalProfectionLotAspect` 含 `lot`（`Fortune`/`Spirit`）、
  `aspect`、`age_years`、`jd_tdb` 与 `progressed_longitude_deg`；
- 不包含其他赫尔墨斯点、其他目标、其他时间键或盘面/LAP。见
  [ADR-0243](adr/0243-western-medieval-profection-lot-aspects.md)。

`western::medieval_profection_hermetic_lot_aspects(chart, options)` 把
目标扩展到全部七个赫尔墨斯点：

- 目标取 `hermetic_lots(chart)` 的福点、精神点、爱欲点、必然点、勇气点、
  胜利点与复仇点；需要七古典行星、上升、宫头、地球定向、真黄赤交角与
  地点有效（沿用 `hermetic_lots` 的校验）；
- 复用 `MedievalProfectionAspectOptions` 与 `MedievalProfectionLotAspect`
  事件结构；对七个目标与合、六合、刑、拱、冲五主相位（除合/冲外取
  正反双向）解析解 `origin ± 30 × age ≡ lot ± exact (mod 360)`；返回
  `[0, max_age_years]` 内全部事件，按年龄、`lot`、`aspect` 排序；
- 不包含其他阿拉伯点、其他星体/角度/虚点目标、其他时间键或盘面/LAP。
  见 [ADR-0244](adr/0244-western-medieval-profection-hermetic-lot-aspects.md)。

### 黄道释放（Zodiacal Releasing）

`western::zodiacal_releasing(start_jd_tdb, start_longitude_deg,
span_years, options)` 从显式起运时刻与黄经求 L1..L4 周期：

- 星座小年依次为白羊 15、金牛 8、双子 20、巨蟹 25、狮子 19、处女 20、
  天秤 8、天蝎 15、射手 12、摩羯 27、水瓶 30、双鱼 12，合计 211；
  起运黄经归一后只决定起始星座，不按度数缩短首段；L1 从该星座起按
  黄道顺序，经过双鱼后继续白羊，L1 不触发 LB；
- L1 每段为 `小年 × year_days`；`year_days` 默认 360 天（古典年），
  可显式覆写；`span_years` 为分析跨度，`end_jd_tdb = start_jd_tdb +
  span_years × year_days`，最后一个 L1 及其中子周期截断到终点；
- 更深层子周期在各自父周期内从父星座起按黄道顺序，L2/L3/L4 单位
  依次为 `year_days / 12`、`year_days / 144`、`year_days / 1728`；
  每段为该星座小年数乘该层单位。父周期若超过 211 个该层子单位，
  十二星座走完后按 `options.loosing_bond` 跳到父星座的对宫（默认，
  `Opposite`，+6 星座）或本仓库自定的三角宫位（`Trine`，父星座起第四
  宫，+4 星座）并继续，跳转后的第一个子周期
  `is_loosing_of_the_bond=true`；短父周期的最后一个子周期截断到
  父周期终点；L1 不产生 LB；`zodiacal_releasing_loosing_bond_name`
  返回“对宫”“三角宫位”，`ZodiacalReleasingSet::loosing_bond` 回显
  本次口径；
- `ZodiacalReleasingOptions::max_level` 支持 1..4，默认 2；
  `loosing_bond` 默认 `Opposite`，`Trine` 为向三角宫位变体；非法枚举
  返回错误；结果
  `ZodiacalReleasingSet` 以 L1 为根，`children` 逐层保存 L2/L3/L4；
  周期保存层号、星座、守护星、起止 TDB 与 LB 标记；`max_level=4`
  时 L4 为叶子；
- 只使用显式时间、黄经与选项，不调用星历、不读取 `Chart`、不修改
  既有相位表、盘种、界面或 LAP；本函数不接收福点、不标记峰值/角宫
  （字段保持 false），也不包含任意点自动起运、同宫前移、其他小年表、解释文本、盘面
  显示或搜索。见 [ADR-0169](adr/0169-western-zodiacal-releasing.md)
  与 [ADR-0178](adr/0178-western-zodiacal-releasing-deeper-levels.md)，
  LB 跳转目标变体见
  [ADR-0304](adr/0304-western-zodiacal-releasing-trine-loosing-bond.md)。

`western::zodiacal_releasing_from_chart(chart, lot, span_years, options)`
由本命盘自动起运黄道释放：

- `lot` 只接受 `LotKind::Fortune` 或 `LotKind::Spirit`；起运时刻取
  `chart.request.jd_tdb`；福点复用 `part_of_fortune`，精神点取福点关于
  上升点的镜像（`2 × 上升 − 福点`，与昼生/夜生公式等价）；
- 福点与精神点同星座且从精神点起运时，生效起点前移 30°（下一星座、
  保留度数）；福点不动；结果 `start_zodiac` 即生效起点；
- 其余周期规则、选项与错误边界同 `zodiacal_releasing`；非法 lot、
  缺太阳/月亮/上升点、非法地球定向/地点/本命时间、跨度/年长/层级非法
  或终点溢出时返回错误，错误带 `zodiacal releasing from chart` 上下文；
- 每个周期（L1..L4）以福点为锚点：`is_angular` 表示位于福点起
  1/4/7/10 四角；`is_peak` 表示位于福点起第十宫；`is_major` 表示第 1
  或第 10 宫（major peak），`is_moderate` 表示第 7 宫，`is_minor` 表示
  第 4 宫；福点是固定锚点，不随起运 lot 改变，精神点同宫前移时仍相对
  原始福点判断；部分资料把四角统称峰值，本库用 `is_angular` 与各细分
  字段区分，`is_peak` 只表示第十宫，不等同于 `is_major`；
- 不包含其他同宫变体、其他小年表、解释文本、盘面或 LAP。见
  [ADR-0179](adr/0179-western-zodiacal-releasing-lot-start.md)、
  [ADR-0180](adr/0180-western-zodiacal-releasing-peak-flags.md) 与
  [ADR-0188](adr/0188-western-zodiacal-releasing-grades-and-explicit-start.md)。

`western::zodiacal_releasing_from_chart_longitude(chart, start_longitude_deg, span_years, options)`
由本命盘按显式起运黄经求黄道释放（任意 lot 或点）：

- 起运时刻取 `chart.request.jd_tdb`，起运黄经由调用方给定，不应用
  Fortune/Spirit 同宫前移规则；周期、LB、年长、跨度与错误边界同
  `zodiacal_releasing`；
- 每个周期（L1..L4）的 `is_angular`、`is_peak`、`is_major`、
  `is_moderate`、`is_minor` 均以本命福点（`part_of_fortune`）为锚点
  标记；不枚举 lot、不判断起运点的来历；
- 起运黄经非有限、缺福点所需日/月/上升/定向/地点、本命时间/跨度/
  年长/层级非法或终点溢出时返回错误，错误带
  `zodiacal releasing from chart longitude` 上下文；
- 不实现 lot 自动枚举、其他同宫变体、解释文本、盘面或 LAP。见
  [ADR-0188](adr/0188-western-zodiacal-releasing-grades-and-explicit-start.md)。

### 希腊十年（Decennials）

`western::decennials(chart, span_years, options)` 由本命盘求 L1..L4 周期（按 `max_level`）：

- 只取日、月、水、金、火、木、土七古典行星；昼夜沿用太阳几何高度判定
  （`> 0°` 为昼生），与法达、福点相同；默认昼生从太阳起、夜生从月亮
  起；`DecennialsOptions::start_rule` 可选 `SectLight`（默认）、
  `OtherLight`（另一光体，不判断宗派光体受克）、
  `PlanetAfterAscendant`（上升度之后第一颗七古典行星，严格正弧、并列或
  没有则报错）、`AscendantRuler`（上升星座庙主，等价整宫首年小限主星）、
  `ExplicitFirstRuler`（配合 `first_ruler`）或
  `SectLightOrOtherIfAfflicted`（按 `options.affliction` 判定宗派光体
  受克后改用另一光体，见下）；`first_ruler` 显式给出时
  有效规则为 `ExplicitFirstRuler`，与推导规则同时使用返回错误；其余六曜
  按本命黄经从起算主星起的顺行黄道弧升序排列，绕白羊 0° 继续；起算主星
  始终第一；两颗行星同黄经（含与起算主星同黄经）时返回错误；
- `SectLightOrOtherIfAfflicted` 的受克判据由 `DecennialsAfflictionOptions`
  显式配置（本仓库自定口径，非所有 Traditional 的统一规则）：
  - `malefic_aspects`（默认开启）+ `malefic_aspect_orb_deg`（默认 3°，
    须有限、非负且 <45°）：宗派光体与火星或土星成合（0°）、刑（90°）或
    冲（180°），最小黄经角距与精确角之差不超过该值即受克；六合/拱不计数；
  - `besieged`（默认开启）+ `besieged_orb_deg`（默认 12°，须有限、非负
    且 <180°）：宗派光体被火星与土星两侧夹持且两侧黄经间距都不超过该值
    即受克，沿用 `besiegements` 的黄经几何（不要求同星座；与某凶星同经
    不计）；
  - `solar_beams`（默认开启）+ `solar_beams_orb_deg`（默认 17°，须有限、
    非负且 <180°）：仅夜生宗派光体（月亮）与太阳最小黄经角距不超过该值
    即受克；
  - 任一条件成立即受克，结果 `DecennialsSet::sect_light_afflicted` 回显
    （其他起算规则恒 false）；受克时 `first_ruler` 取另一光体，否则取
    宗派光体；`start_rule` 仍回显 `SectLightOrOtherIfAfflicted`；
  - 选项校验始终进行；`first_ruler` 不能与该规则同时使用；不读宫头、
    黄纬、速度、相位表、地点或外行星，不调用星历；
- 每个 L1 主周期固定 129 个月（`DayCycleFromL1` 时为 129 天）；
  `year_days` 默认 360 天分配年且可覆写，一月为 `year_days / 12`
  （默认 30 天），故一段为 `10.75 × year_days`；七主周期共 903 个月，
  按七项 `sequence` 轮流，超过一轮后重复；
- L2 在每个 L1 内从该主星起按同一 `sequence` 循环，长度取各曜小年月数：
  太阳 19、月亮 25、水星 20、金星 8、火星 15、木星 12、土星 30，合计
  129 个月；最后一个 L1 与其子周期截断到
  `end = start + span_years × year_days`；
- `max_level` 为 3 或 4 时继续递归细分：默认 `subdivision =
  DecennialsSubdivision::Proportional`（按小年比例）：每个 L2/L3 从父周期
  主星起按同一 `sequence` 循环七个子周期，标称长度 = 父周期标称长度 ×
  该曜小年 / 129（七份之和等于父标称长度）；L2 的标称长度仍为各曜小年
  月数；实际子周期截断到父周期实际终点与分析终点中较早者；
- 日周期族各枚举值均使用“小年天数”（太阳 19、月亮 25、水星 20、金星
  8、火星 15、木星 12、土星 30，合计 129 天），从父周期主星起按同一
  `sequence` 循环到父周期终点，末项截断，子周期数可超过 7（上限保护
  1000）：
  - `DayCycle`：L1/L2 不变，L3/L4 为日周期；L4 通常为单个等于 L3 区间
    的子周期；
  - `DayCycleFromL2`：L1 仍为 129 个月，L2/L3/L4 为日周期；
  - `DayCycleFromL1`：每个 L1 为 129 天，L2/L3/L4 为日周期；
  非法 `subdivision` 返回错误；`decennials_subdivision_name` 返回
  “按小年比例”“129 天周期”“129 天周期（自 L2）”“129 天周期
  （自 L1）”，未知枚举为空；结果 `DecennialsSet::subdivision` 回显本次
  采用的方式；
- `DecennialsOptions::max_level` 接受 1..4（1 只 L1；2 加 L2，默认；3/4
  再加 L3/L4）；`first_ruler` 为 `std::optional<ClassicalRuler>`，默认
  `std::nullopt` 按 `start_rule` 推导，给出时以该七古典主星为序列第一位
  （非法枚举值报错）；`start_rule` 非法或与 `first_ruler` 冲突、
  `PlanetAfterAscendant`/`AscendantRuler` 需要的上升度非有限或没有严格
  位于上升度之后的行星时报错；`day_chart` 仍按太阳高度判定并回显。结果
  `DecennialsSet` 保存 `day_chart`、`first_ruler`、`start_rule` 回显、
  七项 `sequence` 与以 `DecennialsPeriod` 为根的 L1，`children` 保存下一层；
  相邻周期左闭右开；`DecennialsSet` 还回显 `affliction` 相关结果与
  `subdivision`；
- 预计主周期数超过 10000 时返回错误，避免极大但有限的跨度导致无界循环；
  缺曜、黄经未定、并列、地点或地球定向无效也显式报错；
- 不调用星历、不修改 `Chart`、既有相位表、盘种、界面或 LAP；不包含
  其他起算规则、其他受克定义（凶宫落位、落陷/失势、逆行、焦伤以外的
  条件等）与“另一光体也受克再取上升之后行星”的连锁、其他固定序列、
  超出上述三种日周期范围的变体、民用历月或太阳年换算、其他月制或小年表、
  解释
  文本、盘面显示或搜索。见
  [ADR-0170](adr/0170-western-decennials.md)、
  [ADR-0256](adr/0256-western-decennials-l3-l4.md)、
  [ADR-0259](adr/0259-western-decennials-explicit-start-ruler.md)、
  [ADR-0262](adr/0262-western-decennials-start-rules.md)、
  [ADR-0296](adr/0296-western-decennials-sect-light-affliction.md) 与
  [ADR-0300](adr/0300-western-decennials-day-cycle-subdivision.md) 与
  [ADR-0431](adr/0431-western-decennials-day-cycle-l1-l2.md)。

### 古典尊贵（Essential Dignities）

`western::classical_dignities(chart, options)` 求七古典行星的庙、旺、
三分、界、十度与陷、弱；结果 `ClassicalDignitySet` 的 `bodies` 固定按
日、月、水、金、火、木、土排列：

- `ClassicalRuler` 只含七古典行星；`classical_ruler_name` 返回对应
  中文名，未知枚举值为空；
- 庙、旺、陷、弱按星座判定：庙为星座守护星，旺为星座的传统旺主星，
  陷为对宫守护星，弱为对宫旺主星；旺与弱不是每个星座都有主星，
  `exaltation_ruler`/`fall_ruler` 用 `optional` 表示，且不按旺的精确
  度数加权；对应布尔标志表示该行星是否持有该尊贵或失势；
- `DignityOptions::triplicity_system` 可选 `Dorothean`（默认，昼/夜/
  参与三位主星）或 `Ptolemaic`（两层主星，水象三分昼/夜均为火星）；
  `triplicity_rulers` 始终返回该体系全部主星，`triplicity` 标志只按
  当前昼夜与所选体系判断；`count_participating_triplicity` 默认假，
  只在多罗修斯体系下把参与主星另行计入；
- `DignityOptions::term_system` 可选 `Egyptian`（默认）或 `Ptolemaic`；
  每星座分五段，`term_start_deg`/`term_end_deg` 为星座内度数，区间按
  左闭右开；段上给出界主星与行星的 `term` 标志；
- 十度采用迦勒底秩序（白羊第一段为火星），`face_index` 为 1..3，
  `face_ruler` 与 `face` 标志按星座内度数求得；不采用三分十度变体；
- 昼夜沿用 `part_of_fortune` 的太阳几何高度判定（高度大于 0° 为昼生）。
  需要七曜位置齐全且黄经有限、太阳黄纬有限、地球定向与真黄赤交角合法、
  地点合法；不一定需要上升点或宫头。非法选项、缺星曜、非有限位置、
  无效定向或地点时返回错误；
- 不调用星历、不修改 `Chart`、不写入相位/宫位/盘种或 LAP；本函数不
  包含尊贵评分、宫神星、接纳、映点、赤纬、特殊度、夹宫、光线围攻/
  传递或相位格局（评分、宫神星与接纳由后续独立 API 提供；特殊度数见
  下方“特殊度数”一节与 ADR-0190）。见
  [ADR-0163](adr/0163-western-essential-dignities.md)。

### 太阳附近状态（Solar Proximity）

`western::solar_proximities(chart, options)` 求九曜相对太阳的状态：

- `SolarProximityKind` 为 `Cazimi`（日核）、`Combust`（焦伤）、
  `UnderBeams`（光束下）、`Free`（无）；`solar_proximity_kind_name`
  返回“日核”“焦伤”“光束下”“无”，未知枚举为空；
- 只按星体黄经与太阳黄经的最短角距（[0, 180]）分类，默认阈值取
  Lilly 口径：日核 17′、焦伤 8°30′、光束下 17°；`SolarProximityOptions`
  可覆盖，须满足 `0 <= cazimi <= combust <= beams < 180`；
- 边界按从近到远的包含优先级：`d <= cazimi` 为日核，否则
  `d <= combust` 为焦伤，否则 `d <= beams` 为光束下，其余为无；不要求
  同星座，不读取黄纬、速度、宫头、角度、地点或地球定向；
- `SolarProximity` 保存星体、分类、归一化黄经与最短角距；
  `SolarProximitySet` 保存太阳黄经、实际选项与九个非太阳星体的结果，
  顺序为月、水、金、火、木、土、天、海、冥；
- 纯函数 `solar_proximity_at` 拒绝太阳、地球与未知 `Body`；盘函数要求
  太阳与九曜齐全且黄经有限；不调用星历、不修改 `Chart`，不包含交点、
  莉莉丝、偶然尊贵评分、空亡/游走、解释文本或页面/LAP；
  oriental/occidental 另见下。见
  [ADR-0217](adr/0217-western-solar-proximity.md)。

### 行星黄经相位（Oriental / Occidental）

`western::planetary_phases(chart)` 求五颗古典可见行星相对太阳的黄经
相位（东出/西入，晨星/昏星）：

- `PlanetaryPhaseKind` 为 `Oriental`（东出，行星先于太阳）、
  `Occidental`（西入，行星后于太阳）、`Undetermined`（恰在合或冲，
  无法按黄经序判定）；`planetary_phase_kind_name` 返回“东出”“西入”
  “未定”，未知枚举为空；
- 判据为从行星黄经顺行到太阳黄经的角距：`(0°, 180°)` 为东出，
  `(180°, 360°)` 为西入；0° 与 180° 边界在 1e-12° 容差内为未定；
  只按黄经，不按升落时刻、赤纬或纬度判定，不区分优等/劣等行星的
  吉凶极性或加减分；
- `PlanetaryPhase` 保存星体、分类、归一化行星黄经与顺行角距；
  `PlanetaryPhaseSet` 保存归一化太阳黄经与 `bodies`（顺序为水、金、火、
  木、土）；
- 纯函数 `planetary_phase_at` 只接受水星、金星、火星、木星、土星，
  拒绝太阳、月亮、地球、外行星与未知 `Body`；盘函数要求太阳与五曜
  齐全且黄经有限；
- 不读取速度、黄纬、宫头、角度、地点、相位、地球定向或
  `Chart::aspects`，不调用星历、不修改 `Chart`；不包含太阳、月亮
  （盈亏月相另论）、外行星、虚点、出入相、升落时刻、偶然尊贵评分、
  水星有效宗派或页面/LAP。见
  [ADR-0222](adr/0222-western-planetary-phases.md)。

### 偶然尊贵评分（Accidental Dignities）

`western::accidental_dignities(chart, options)` 求七古典行星的偶然尊贵
分项与总分：

- `AccidentalDignityKind` 顺序为 `House`、`DirectMotion`、
  `RetrogradeMotion`、`SwiftMotion`、`SlowMotion`、`Cazimi`、`Combust`、
  `UnderBeams`、`FreeFromSun`、`MoonWaxing`、`MoonWaning`、
  `SuperiorOriental`、`SuperiorOccidental`、`InferiorOriental`、
  `InferiorOccidental`、`BeneficConjunction`、`BeneficTrine`、
  `BeneficSextile`、`MaleficConjunction`、`MaleficOpposition`、
  `MaleficSquare`、`Besieged`；`accidental_dignity_kind_name` 返回对应
  中文名；
- 宫位：1/10 宫 +5、4/7/11 宫 +4、2/5 宫 +3、9 宫 +2、3 宫 +1、
  6/8 宫 -2、12 宫 -5；宫位由黄经经 `house_of_longitude` 判定；
- 顺行 +4、逆行 -5（仅在非日月的速度不为 0 时计）；快于平均日行 +2、
  慢于平均日行 -2（七曜均计，平均日行取 Lilly 表：日/水/金 59′8″、
  月 13°10′36″、火 31′27″、木 4′59″、土 2′1″；恰等不计）；
- 太阳不取太阳附近项；其余六曜按 `solar_proximity_at` 与默认阈值
  17′/8°30′/17°（可用 `options.solar_proximity` 覆盖）计日核 +5、焦伤
  -5、光束下 -4、远离太阳 +5；
- 月亮按 `normalize(moon - sun)` 的顺行角距在 (0°,180°) 计月盈 +2、
  (180°,360°) 计月亏 -2，朔/望 1e-12° 内不计；
- 水星、金星西入 +2、东出 -2；火星、木星、土星东出 +2、西入 -2；
  合/冲边界不计；
- 吉/凶星部分相成相（`include_aspects` 默认开）：与金星、木星的黄经
  最短角距与合 0°、拱 120°、六合 60° 的残差严格小于
  `partile_orb_deg`（默认 1°）时分别 +5/+4/+3；与火星、土星的合 0°、
  冲 180°、刑 90° 残差严格小于该阈值时分别 -5/-4/-3；排除目标自身，
  每颗见证星每个角度组至多一项，阈值须有限、非负且小于 30°；
- 火土夹宫（`include_besiegement` 默认开）：目标位于火星与土星之间、
  两侧间距各不超过 `besiegement_orb_deg`（默认 12°）时计 -5，沿用
  `besiegements` 的目标与同经规则；阈值须有限、非负且小于 180°；
- `AccidentalDignityComponent` 保存 `kind`、`weight` 与成相时的
  `witness`（金星、木星、火星或土星，其余分项为空）；
  `AccidentalDignity` 保存 `ruler`、`house`、`components` 与
  `total_score`；`AccidentalDignitySet` 保存选项与 `bodies`（日、月、水、
  金、火、木、土）；
- 需要七曜位置齐全、黄经与视黄经速度有限、宫头有限且覆盖七曜、选项
  合法；不读取黄纬、角度、地点、地球定向、`Chart::aspects`、上升/中天
  或缓存宫位，不调用星历、不修改 `Chart`；不包含互容、光线围攻、
  喜乐/宗派、宫位/日主/时主、解释文本、页面或 LAP；南北交点与固定
  恒星合相由下面的星历扩展提供。结果仍不是完整 Lilly 偶然尊贵总分；
  关闭两个新开关时恢复 ADR-0223 的 15 项基础评分。见
  [ADR-0223](adr/0223-western-accidental-dignities.md) 与
  [ADR-0224](adr/0224-western-accidental-aspects-besieging.md)。

### 偶然尊贵的星历扩展（节点与固定恒星合相）

`western::accidental_dignities_with_ephemeris(provider, chart, node_model, options)`
位于 `qizheng_ephemeris`，在 `accidental_dignities` 的基础结果上追加
月球交点与固定恒星合相项：

- `AccidentalDignityKind` 在 `Besieged` 之后追加
  `NorthNodeConjunction`（北交点合相）、`SouthNodeConjunction`（南交点
  合相）、`RegulusConjunction`（轩辕十四合相）、`SpicaConjunction`
  （角宿一合相）与 `AlgolConjunction`（大陵五合相），名称函数同步；
- `EphemerisAccidentalDignityOptions` 保存 `accidental`（基础偶然尊贵
  选项）、`node_orb_deg`（默认 1°，与北/南交点合相按严格小于判断）、
  `regulus_orb_deg`（默认 6°）、`spica_orb_deg`（默认 5°）与
  `algol_orb_deg`（默认 5°），三颗恒星的容许度按不超过（含等号）判断；
  四个阈值须有限、非负且小于 180°；
- `node_model` 为函数参数、无默认值（真/平交点由调用方显式选择）；
  北交点取 `provider.lunar_points(chart.request.jd_tdb)` 的对应黄经，
  南交点为北交点加 180° 并归一；三颗恒星的日期真黄道/真春分点视黄经
  由 `fixed_star_position` 在本命 TDB 求取；行星与北/南交点严格小于
  阈值时分别计 +4/-4，与 Regulus、Spica、Algol 不超过阈值时计
  +6/+5/-5；
- 命中项按 `AccidentalDignityKind` 枚举顺序追加到对应行星的
  `components`，`witness` 为空，`total_score` 在基础分上累加；
  `EphemerisAccidentalDignitySet` 保存选项、实际节点取法、南北交点与
  三颗恒星的归一黄经及七曜结果；
- 需要 `accidental_dignities` 的输入要求、本命 TDB 有限、provider 的
  月球交点与恒星位置计算成功；不判断黄纬、入相/出相、恒星之间相位、
  其他固定恒星、日主/时主/宫位加权或宫神星加重；不修改 `Chart`、
  既有 `accidental_dignities` 或其他星历 API。仅链接 `Qizheng::Core`
  时不可用。见
  [ADR-0227](adr/0227-western-ephemeris-accidental-dignities.md)。

### 星历层尊贵合计（Ephemeris Dignity Totals）

`western::dignity_totals_with_ephemeris(provider, chart, node_model, options)`
位于 `qizheng_ephemeris`，把必然、互容与含节点/固定恒星的偶然分合成：

- `EphemerisDignityTotalOptions` 保存 `total`（既有 `DignityTotalOptions`
  的 `essential`、`accidental` 与 `include_mutual_reception`）、
  `node_orb_deg`（默认 1°）、`regulus_orb_deg`（默认 6°）、
  `spica_orb_deg`（默认 5°）与 `algol_orb_deg`（默认 5°）；
- 先取 `dignity_totals(chart, options.total)` 的必然与互容分（其核心
  偶然分被替换），再取
  `accidental_dignities_with_ephemeris(provider, chart, node_model, ...)`
  的偶然总分（基础选项为 `options.total.accidental`）；`node_model`
  无默认值；
- `EphemerisDignityTotalSet` 保存选项、`node_model`、`bodies`（七古典
  行星的 `DignityTotal`，`accidental_score` 含交点/恒星项，
  `total_score` 为三项之和）与 `accidental`（完整星历偶然明细，含
  节点/恒星黄经与分项）；
- 需要核心合计与星历偶然扩展的输入要求；不读取 `Chart::aspects`、
  不调用星历之外的数据、不修改 `Chart`、既有合计或星历偶然 API；
  不包含宫位/日主/时主、宫神星加重、中天宫神星、光线围攻或其他 Lilly
  项，结果不是完整 Lilly 总分。见
  [ADR-0229](adr/0229-western-ephemeris-dignity-totals.md)。

### 月空亡（Void of Course Moon）

`western::void_of_course_moon(chart, options)` 判断月亮是否空亡：

- `VoidOfCourseScope`：`Traditional` 只含七古典行星（太阳、水、金、
  火、木、土，不含月亮自身），`Modern` 追加天王、海王、冥王；范围由
  `VoidOfCourseOptions` 显式选择，`void_of_course_scope_name` 返回
  “传统”“现代”；
- `VoidOfCourseModel`：`Perfection`（默认）只按月亮离开当前星座前完成
  的精确托勒密相位（合/六合/刑/拱/冲）判断；`LillyOrb` 在星座后
  12°（星座内度数 ≥18°）时，若月亮在 `moon_applying_orb_deg`（默认
  12.5°）应用容许度内对另一星座首十度（星座内度数 <10°）的参与星体
  有应用相位，则即使精确相位发生在离开星座之后也判非空亡；前 18°
  仍按精确成相；`LillySeparating` 在 `LillyOrb` 基础上另以
  `moon_separating_orb_deg`（默认 8.5°）判断月亮是否仍在上一相位的
  分离容许度内，若在则记录 `previous_aspect` 并判非空亡；`LillyMoiety`
  使用 Lilly 七政容许度的共同半容许度 `(moon_orb + body_orb) / 2`
  判断分离与入相：若月亮仍在上一相位的共同半容许度内，或在下一次
  相位进入共同容许度时仍在当前星座内（精确可在离开星座后），即判
  非空亡；该模型不使用后 12° 首十度规则，也不使用两个月亮容许度
  选项。`LillyMoiety` 的星体容许度默认取 Lilly 表，可由
  `VoidOfCourseOptions::lilly_body_orbs_deg` 逐星覆写（默认日 15、月 12、
  水 7、金 7、火 8、木 9、土 9、三王 0；每项须有限、非负且 <180°），
  月亮或某星为 0 时该星不参与 moiety 匹配；只影响 `LillyMoiety`。
  `void_of_course_model_name` 返回“精确成相”“Lilly 容许度”
  “Lilly 分离容许度”“Lilly 半容许度”；
- 只使用 `Chart` 中月亮与参与星体的黄经和当前黄经速度，按恒定速度
  线性推算；`VoidOfCourseResult` 保存范围、口径、是否空亡、月亮黄经
  与速度、到下一星座边界的线性天数 `sign_exit_days`、可选
  `next_aspect`、可选 `previous_aspect`、`next_aspect_after_sign_exit`
  与 `sign_mitigation`；`VoidOfCourseAspect` 保存星体、相位种类、精确时
  的有向黄经差 `(body − Moon) mod 360` 与从星盘时刻起的天数；当前恰在
  精确相位上时不把已完美相位当入相，相对速度近零的星体不产生未来
  相位；`previous_aspect` 只在 `LillySeparating`/`LillyMoiety` 中记录
  最近一次尚未离开的已过相位，`days_from_chart` 为负的已过天数；这两个
  模型的空亡等于既无 `next_aspect` 也无 `previous_aspect`，旧模型仍
  等于 `!next_aspect`；
- `sign_mitigation` 只标记月亮位于金牛、巨蟹、射手或双鱼，不改变空亡
  判定；`next_aspect_after_sign_exit` 在 `LillyOrb`/`LillySeparating`
  的后 12° 口径或 `LillyMoiety` 的入相口径下可能为真；
- 要求月亮与所选范围星体齐全、黄经与速度有限，月亮速度严格大于 0；
  `moon_applying_orb_deg` 与 `moon_separating_orb_deg` 须有限、非负且
  小于 180°；`lilly_body_orbs_deg` 每项也须有限、非负且小于 180°；
  不读取上升/中天、宫头、角度、地点、`Chart::aspects`、
  黄纬或地球定向，不调用星历、不修改 `Chart`；
- 8.5° 分离与共同半容许度由 `LillySeparating`/`LillyMoiety` 提供；
  `LillyMoiety` 的星体容许度默认为 Lilly 表，可由
  `lilly_body_orbs_deg` 逐星覆写（默认值不变，只影响 `LillyMoiety`）。
  不包含四星座改变空亡判定、次相位、交点/莉莉丝、解释文本或页面/
  LAP；Lilly 容许度变体是公开解释之一，不是唯一口径。见
  [ADR-0218](adr/0218-western-void-of-course-moon.md)、
  [ADR-0228](adr/0228-western-void-of-course-lilly-orb.md)、
  [ADR-0249](adr/0249-western-void-of-course-moiety.md) 与
  [ADR-0305](adr/0305-western-void-of-course-lilly-body-orb-override.md)。

### 喜乐宫与昼夜宗派（Planetary Joys and Sect）

`western::planetary_joys(chart)` 求七古典行星的传统喜乐宫与实际落宫：

- 喜乐表为太阳第 9、月亮第 3、水星第 1、金星第 5、火星第 6、木星
  第 11、土星第 12；`planetary_joy_house` 返回对应宫号，未知枚举或
  非古典行星返回 0；
- `PlanetaryJoy` 保存 `ruler`、`joy_house`、`actual_house` 与
  `in_joy`；`PlanetaryJoySet` 按日、月、水、金、火、木、土排列；
- 实际宫位用 `house_of_longitude(chart.houses, longitude)` 重新判定，
  不直接信任 `BodyPosition::house`；需要七古典行星齐全且黄经有限、
  宫头有限且覆盖七曜；不读取速度、黄纬、角度、地点、地球定向或相位，
  不调用星历、不修改 `Chart`；外行星、交点与虚点不参与；不并入其他
  喜乐表变体或尊贵加权。

`western::planetary_sects(chart)` 求本命昼夜宗派与七曜宗派状态：

- `ChartSect` 为昼/夜，按太阳几何高度（大于 0° 为昼）判定；
  `SectMembership` 为昼生（日、木、土）、夜生（月、金、火）、共（水）；
  `SectStatus` 为入宗、出宗、共；`SectSet` 的 `bodies` 按日、月、水、
  金、火、木、土排列；
- 同宗派为入宗，异宗派为出宗，水星始终为共，不按 oriental/occidental
  细分；需要太阳位置与黄纬有限、地球定向/真黄赤交角有效、地点有效；
  不要求宫头、角度、其他行星、速度或相位，不调用星历、不修改
  `Chart`；
- `chart_sect_name` 返回“昼”“夜”，`sect_membership_name` 返回“昼生”
  “夜生”“共”，`sect_status_name` 返回“入宗”“出宗”“共”；
- 不包含 oriental/occidental、宗派吉凶星、偶然尊贵总分、交点/虚点
  参与、解释文本或页面/LAP；宗派半球与 hayz 另见下。见
  [ADR-0219](adr/0219-western-planetary-joys-and-sect.md)。

### 宗派半球与 Hayz（Halb and Hayz）

`western::planetary_hayz(chart)` 求七古典行星的 halb 与 hayz 状态：

- 采用 al-Biruni 常见口径：昼生行星（日、木、土）在昼盘位于地平线
  上、夜盘位于地平线下；夜生行星（月、金、火）在昼盘位于地平线下、
  夜盘位于地平线上（昼夜按太阳几何高度判定，大于 0° 为昼生）；满足
  该半球条件称 halb；
- hayz 要求在 halb 基础上所在星座的性别与行星自身性别一致：阳性
  星座为白羊、双子、狮子、天秤、射手、水瓶，阴性星座为金牛、巨蟹、
  处女、天蝎、摩羯、双鱼；太阳、火星、木星、土星为阳性，月亮、金星
  为阴性；水星为共，采用中性口径，不取 halb/hayz（不按
  morning/evening star 阶段补判）；
- `PlanetaryGender` 为 `Masculine`/`Feminine`/`Neutral`；
  `PlanetaryHayz` 保存 `ruler`、`membership`、`gender`、`sign`、
  `altitude_deg`、`above_horizon`、`halb` 与 `hayz`；`HayzSet` 保存
  本命昼夜宗派与 `bodies`（按日、月、水、金、火、木、土排列）；
- 行星高度由黄经/黄纬、真黄赤交角、地方视恒星时与地理纬度按球面
  几何求，不修正折射；高度恰为 0° 时视为地平线下；
- 需要七曜位置齐全、各曜黄经与黄纬有限、太阳坐标有限、地球定向与
  真黄赤交角有效、地点有效；不读取宫头、角度、速度或相位，不调用
  星历、不修改 `Chart`；不并入“星盘宗派须与行星宗派一致”的变体、
  其他流派差异规则、解释文本或页面/LAP。见
  [ADR-0221](adr/0221-western-halb-hayz.md)。

### 接纳（Reception）

`western::receptions(chart, options)` 求七古典行星之间的有向接纳：

- 接收者是拥有该项尊贵的行星，被接收者是位于该接收者庙、旺、三分、
  界或十度中的行星；排除行星接纳自身，旺主星不存在时跳过；三分沿用
  `DignityOptions` 的昼夜、体系和参与主星开关，不另造三分表；
- 同一对行星可因多项尊贵出现多条接纳；结果按接收者、被接收者、尊贵
  类别（庙、旺、三分、界、十度）的枚举顺序排列；
- 默认 `require_aspect=false`，只按尊贵关系确定接纳；设为真时，两星须
  按 `AspectOrbs` 匹配到相位（默认只启用五个主相位，六个次相位须显式
  赋值）。`Reception::aspect` 保存最佳匹配，无相位时为 `nullopt`；
  `ReceptionSet` 保存实际采用的尊贵与相位选项；
- 互惠接纳对 `mutual_receptions` 为两个方向都存在且满足当前选项的行星
  对，`first < second` 按 `ClassicalRuler` 枚举顺序排列；
- 需要七古典行星齐全、黄经有限、太阳黄纬有限、地球定向与真黄赤交角
  合法、地点合法；不要求宫头、上升或中天，不读取 `Chart::aspects`，
  不调用星历；不修改 `Chart`、既有相位表、盘种、界面或 LAP；
- 不包含外行星、交点、上升/中天或宫头接纳，也不包含接纳评分/强弱、
  入相/出相、光线围攻/传递、定位星链、宫神星或特殊度。见
  [ADR-0166](adr/0166-western-receptions.md)。

### 定位星链（Dispositor Chains）

`western::dispositor_chains(chart)` 由本命七古典行星黄经求定位星链：

- 参与星曜只限七古典行星（日、月、水、金、火、木、土），守护体系只用
  传统庙主（白羊/天蝎→火星、金牛/天秤→金星、双子/处女→水星、巨蟹→
  月亮、狮子→太阳、射手/双鱼→木星、摩羯/水瓶→土星）；每颗星的定位星
  为其所在星座的庙主；
- 只读取 `Chart::bodies` 的七古典行星黄经，按归一化黄经每 30° 一宫判
  星座；不读取外行星、交点、虚点、宫头、相位或地球定向，不调用星历；
  不使用旺/三分/界/十度/宫位或现代守护；
- `DispositorChain`：`chain` 从 `subject` 起到终止，每个星曜至多一次；
  自庙星终止为 `FinalDispositor`；进入已出现星曜的闭环（含庙主互容）
  终止为 `TerminalCycle`，`cycle_members` 按链中从环入口起的顺序列出
  （不含重复入口）；`is_self_disposed` 表示 `subject` 在自己的庙宫
  （此时链仅含该星）；
- `DispositorSet`：`chains` 固定按 `ClassicalRuler` 枚举序（日、月、水、
  金、火、木、土）给出七条；`final_dispositors` 只列实际作为某条链终点
  的自庙星（去重、枚举序）；`cycles` 只列本盘实际到达的闭环（去重；
  每环成员按枚举序、环间按字典序）；当前范围不会产生 unresolved 终止；
- 七古典黄经非有限或手工构造的 `Chart` 缺少七曜之一时返回错误；其他
  字段非有限不影响；不修改 `Chart`、既有接纳/尊贵 API、盘种、界面或
  LAP；
- 不包含外行星/交点参与、旺/三分/界/十度/宫位或现代守护的定位体系、
  宫位/宫主定位、未解决终止分类、评分或解释文本。见
  [ADR-0183](adr/0183-western-dispositor-chains.md)。

### 光线传递与收集（Translation and Collection of Light）

`western::translations_of_light(chart, orbs)` 与
`collections_of_light(chart, orbs)` 求七古典行星的两种传统关系：

- 参与星曜只限七古典行星，按 `Body` 枚举序；轻重采用迦勒底序（重→轻）：
  土星、木星、火星、太阳、金星、水星、月亮；
- 只读取 `Chart::bodies` 的七古典行星黄经与视黄经速度；不读取外行星、
  交点、虚点、宫头、角度、地球定向或 `Chart::aspects`，不调用星历；
- 相位匹配沿用 `AspectOrbs` 与最佳匹配规则；默认合、六合、刑、拱、冲，
  六个次相位字段显式赋值时按其启用集合参与。入相/出相由双方当前速度与
  角距误差方向判定；误差为 0 或相对速度为 0 时两者都不算；
- 传递（`TranslationOfLight`）：`translator` 比 `source`、`target` 都轻
  且三者互异；当前与 `source` 在容许度内且正在分离、与 `target` 在
  容许度内且正在入相；`source` 与 `target` 是否成相不限；结果按
  `translator`、`source`、`target` 的 `Body` 枚举序排列；
- 收集（`CollectionOfLight`）：`collector` 比 `first`、`second` 都重；
  两星当前都与 `collector` 在容许度内且正在入相，且两星彼此当前不匹配
  任何启用相位；`first < second` 按 `Body` 枚举序；结果按 `collector`、
  `first`、`second` 排列；
- 只报告当前时刻仍在容许度内的关系，不搜索超出容许度或历史/未来的
  入相，不判断提问象征星、宫主、完美化先后或宫位；七古典黄经或速度
  非有限、缺七曜之一、`orbs` 非法时返回错误；不修改 `Chart`、既有相位
  表、盘种、界面或 LAP；不包含外行星/交点参与、解释文本或页面。见
  [ADR-0185](adr/0185-western-translation-collection-of-light.md)。

### 夹宫/身体围攻（Besiegement）

`western::besiegements(chart, options)` 求七古典行星中的身体夹宫：

- 火星与土星是两颗凶星，目标只取其余五颗（太阳、月亮、水星、金星、
  木星）；外行星、交点与虚点不参与；
- 黄经递增方向上，若火星在目标之后、土星在目标之前，或二者互换，且
  两颗凶星各自与目标的间距都不超过 `options.orb_deg`（默认 12°，须
  有限、非负且小于 180°），则目标列为夹宫；两段间距都必须严格大于 0，
  目标与凶星恰同经不计；
- `Besiegement` 保存 `target`、`behind`（沿黄经倒退一侧的凶星）、`ahead`
  （沿黄经前进一侧的凶星）、`behind_gap_deg` 与 `ahead_gap_deg`；
- 不要求三者同星座，也不要求凶星是目标的最近邻（其他行星可位于其间）；
  不检查吉星解救、相位/光线围攻、Bonatus 的分离—入相定义或偶然尊贵；
- 只读取 `Chart::bodies` 的七古典行星归一化黄经；不读取 `Chart::aspects`、
  速度、宫头、角度、地点或地球定向，不调用星历，不修改 `Chart`；结果按
  `target` 的 `Body` 枚举序排列，每个目标最多一条，多个目标可同时满足；
  七古典黄经非有限、缺七曜之一或容差非法时返回错误；
- 不实现光线围攻、吉星解救、同星座限制、最近邻限制、Bonatus 定义、
  吉星夹持（另见下面的 `benefic_besiegements`）、外行星/交点参与、
  解释文本、盘面或 LAP。见
  [ADR-0187](adr/0187-western-besiegement.md)。

### 吉星围合（Benefic Besiegement）

`western::benefic_besiegements(chart, options)` 求七古典行星中的吉星围合：

- 复用 `besiegements` 的黄经几何、`BesiegementOptions` 与 `Besiegement`
  结果；选项 `orb_deg` 默认 12°，须有限、非负且小于 180°；
  `behind`/`ahead` 记录沿黄经倒退/前进一侧的夹持星与相应间隙；
- 以金星、木星为夹持星，目标为其余五颗（日、月、水、火、土）；目标
  位于两颗吉星之间且两侧间距都不超过容差时报告；两吉星可互换
  behind/ahead；目标与某颗吉星同经时不报告；两方向同时成立或同时
  不成立时不报告；
- 不要求三者同星座，也不要求吉星是最近邻居，其他行星可位于目标与
  吉星之间；不检查相位/光线、救应/介入、Porphyry/al-Biruni 口径、
  同星座/相邻星座限制、偶然尊贵或其他条件；不评分、不并入偶然尊贵；
- 只读取 `Chart::bodies` 中七古典行星的归一化黄经；不读取
  `Chart::aspects`、速度、宫头、角度、地点或地球定向，不调用星历，
  不修改 `Chart`；结果按 `target` 的 `Body` 枚举序排列，每个目标最多
  一条；七古典黄经非有限、缺曜或选项非法时返回错误；
- 不包含火土夹宫（见 `besiegements`）、Sahl 光线围攻（见
  `ray_besiegements`）、Porphyry/al-Biruni 其他口径、光线解除或解释
  文本。见 [ADR-0230](adr/0230-western-benefic-besiegement.md)。

### 光线围攻（Ray Besiegement）

`western::ray_besiegements(chart, options)` 按 Sahl 口径求七古典行星中的
光线围攻：

- 选项 `RayBesiegementOptions`：`conjunction_deg`（默认 8°）、
  `square_deg`（默认 7°）与 `opposition_deg`（默认 8°），须有限且非负；
  只使用合/刑/冲，六合、拱与其他次相位不参与；
- 只以火星、土星为凶星，目标为其余五颗（日、月、水、金、木）；目标
  与一颗凶星以硬相位正在分离、与另一颗以硬相位正在入相，且两对关系
  当前都在容许度内时，报告一条 `RayBesiegement`：`target`、
  `separating_from`、`applying_to`、两边相位类型与 `orb` 残差；
- 入相/出相由目标与凶星当前视黄经速度和角距误差方向判定（口径同
  `translations_of_light`）；精确相位（误差 0）或相对速度为 0 不算；
  不要求目标在两凶星黄经之间，也不检查救应/介入、接收、偶然尊贵；
- 只读取七古典行星黄经与速度，不读取 `Chart::aspects`、外行星、宫头、
  角度、地点或地球定向，不调用星历，不修改 `Chart`；结果按 `target`
  的 `Body` 枚举序排列，每个目标最多一条；选项非法、缺曜、黄经或速度
  非有限时返回错误；
- 不实现身体夹宫（见 `besiegements`）、吉星围合、Porphyry/al-Biruni
  口径、同星座限制、其他相位、历史/未来搜索、解释文本、盘面或 LAP。
  见 [ADR-0191](adr/0191-western-ray-besiegement.md)。

### al-Biruni 围合（Al-Biruni Besiegement）

`western::al_biruni_besiegements(chart, options)` 按 al-Biruni
《占星学入门》§500 的公开转述求七古典行星中的星座层面身体围困：

- `AlBiruniBesiegementKind`：`SameSign`（目标与两颗夹持星同星座，
  目标黄经严格位于两者之间）与 `NeighbouringSigns`（目标位于某星座，
  两颗夹持星分别位于它的前一个与后一个星座）；
- `AlBiruniBesiegementPair`：`Malefics`（火星、土星，默认）与
  `Benefics`（金星、木星）；由 `AlBiruniBesiegementOptions::pair` 选择；
- `AlBiruniBesiegement` 保存 `target`、`behind`（沿黄经倒退一侧的夹持
  星）、`ahead`（沿黄经前进一侧的夹持星）、`kind`、`behind_gap_deg`
  与 `ahead_gap_deg`（`(target − behind) mod 360` 与
  `(ahead − target) mod 360`）；两种形态互斥；
- 目标与夹持星同经（差为 0）、夹持星同侧或分处同星座与相邻星座时
  不报告；不要求同星座内没有其他行星或夹持星是最近邻；不检查相位/
  光线、救应/解除、距离容差、接纳、偶然尊贵，不评分、不并入偶然
  尊贵；
- 只读取 `Chart::bodies` 中七古典行星的归一化黄经；不读取
  `Chart::aspects`、速度、宫头、角度、地点或地球定向，不调用星历、
  不修改 `Chart`；结果按 `target` 的 `Body` 枚举序排列，每个目标最多
  一条；非有限黄经、缺七古典或 `pair` 非法时返回错误；
- 不包含 Porphyry 两侧 7° 距离、al-Biruni 六合/刑光线围困、救应/
  解除、其他历史分支、解释文本或盘面/LAP。见
  [ADR-0233](adr/0233-western-al-biruni-besiegement.md)。

### al-Biruni 光线围困（Al-Biruni Ray Besiegement）

`western::al_biruni_ray_besiegements(chart, options)` 按 al-Biruni
《占星学入门》§500 公开转述求“光线围困”：

- 选项 `AlBiruniRayBesiegementOptions`：`pair` 复用
  `AlBiruniBesiegementPair`（默认火/土，可选金/木）；`sextile_deg`
  默认 6°、`square_deg` 默认 7°，须有限、非负且分别小于 60°、90°；
- 目标前方与后方须各有一颗夹持星以同一相位成相：前方有向差
  `(ahead − target) mod 360` 与后方有向差 `(target − behind) mod 360`
  与 60°（六合）或 90°（刑）的绝对差都不超过对应容许度；两颗夹持星可
  互换 ahead/behind；同侧或一颗六合一颗刑时不报告；
- `AlBiruniRayBesiegement` 保存 `target`、`ahead`、`behind`、`aspect`
  （`Sextile`/`Square`）、`ahead_gap_deg`、`behind_gap_deg`、
  `ahead_orb_deg` 与 `behind_orb_deg`；六合与刑同时满足时取两侧误差和
  较小者（相同按六合），每目标最多一条；
- 只读取七古典黄经；不读取速度/相位表/宫头/角度/地点或地球定向，
  不调用星历、不修改 `Chart`；不检查入相/出相、身体围困、Sahl
  分离—入相、合/冲相位、救应/解除或其他条件，不评分；结果按 `target`
  枚举序；与 [ADR-0191](adr/0191-western-ray-besiegement.md) 的 Sahl
  口径不同；见 [ADR-0234](adr/0234-western-al-biruni-ray-besiegement.md)。

### 围困干预（Enclosure Intervention）

`western::enclosure_interventions(chart, options)` 按 Porphyry 传统的
“第三颗星向中间度数投射光线”规则求可干预围困的光线：

- 选项 `EnclosureInterventionOptions`：`pair` 复用
  `AlBiruniBesiegementPair`（默认火/土，可选金/木；夹持星与目标自身
  不参与干预）；`orb_deg` 默认 7°，须有限、非负且小于 90°；
- 对每颗目标（`pair` 夹持星之外的五颗古典行星）与每颗干预星（除目标
  与两颗夹持星之外的古典行星）检查合/六合/刑/拱/冲五主要相位：星与
  目标的角距与精确角的绝对差不超过 `orb_deg` 时，把从干预星朝目标
  方向偏移精确角的光线落点记为一次干预；同一对取误差最小的相位
  （相同按相位枚举序），每对最多一条；
- `EnclosureIntervention` 保存 `target`、`intervenor`、`aspect`、
  `point_longitude_deg`、`offset_from_target_deg`（正为前方、负为
  后方、0 为恰落目标）与 `orb_deg`（绝对偏差）；结果按 `target` 再按
  `intervenor` 的 `Body` 枚举序排列；
- 不判定围困本身、不要求目标确实被围困，也不限定干预星必须是吉星；
  不检查身体距离、入相/出相、接纳或偶然尊贵，不评分；只读取七古典
  黄经，不读取速度/相位表/宫头/角度/地点或地球定向，不调用星历、
  不修改 `Chart`；
- 非有限黄经、缺七古典、非法 `pair` 或非法 `orb_deg` 返回错误；
  不包含其他相位、其他救应/解除变体或盘面/LAP。见
  [ADR-0235](adr/0235-western-enclosure-interventions.md)。

### 遏制（Containment）

`western::containments(chart)` 按 Porphyry/Antiochus 传统求整宫（星座）
层面的遏制（containment，perischesis）：

- 单颗包围星向目标所在星座的两侧相邻星座各发一条主要相位光线：
  包围星的光线落点为其所在星座加 ±2（六合）、±3（刑）、±4（拱）与
  6（冲）个星座，共 7 条，不含合相与梅花/半六合；
- 目标与包围星均取七古典行星，排除自身；目标星座 `T` 的前一星座
  `(T−1) mod 12` 与后一星座 `(T+1) mod 12` 都在包围星的光线落点上时
  报告一条 `Containment`；
- `Containment` 保存 `target`、`encloser`、`target_sign`、
  `behind_sign`/`ahead_sign` 与 `behind_aspect`/`ahead_aspect`
  （`Sextile`/`Square`/`Trine`/`Opposition`）；结果按 `target` 再按
  `encloser` 的 `Body` 枚举序排列；无自对；
- 不使用 `AspectOrbs`、度数容许度、速度、入相/出相或 `Chart::aspects`；
  不检查第三星干预（另见 `enclosure_interventions`），不判定其他围攻
  口径，不评分；只读取七古典黄经，不读取宫头/角度/地点或地球定向，
  不调用星历、不修改 `Chart`；
- 非有限黄经或缺七古典返回错误；不包含逐度容许度版本、合相光线、
  第三星干预判定或盘面/LAP。见
  [ADR-0236](adr/0236-western-containment.md)。

### 未受干预的身体围困（Unmitigated Besiegement）

`western::unmitigated_besiegements(chart, options)` 把身体围困与第三星
干预光线组合，返回未被任何第三星光线干预的身体围困：

- `UnmitigatedBesiegementOptions`：`pair` 复用
  `AlBiruniBesiegementPair`（默认火/土，可选金/木）；`body_orb_deg`
  默认 12°（传给 `BesiegementOptions::orb_deg`）；`intervention_orb_deg`
  默认 7°（传给 `EnclosureInterventionOptions::orb_deg`）；
- 按 `pair` 调用 `besiegements` 或 `benefic_besiegements` 求身体围困，
  再以同一 `pair` 调用 `enclosure_interventions`；目标在干预结果中出现
  （任意干涉星）则视为被缓解、不返回；其余围困原样保留；结果按
  `target` 的 `Body` 枚举序；
- 不限定干预星为吉星；不处理光线围困/遏制或其他救应，不评分、不并入
  偶然尊贵；只读取七古典黄经，不读取速度/相位表/宫头/角度/地点或地球
  定向，不调用星历、不修改 `Chart`；
- `pair`、`body_orb_deg`、`intervention_orb_deg` 非法或黄经非有限/缺古典
  时返回错误；不包含其他围攻口径、救应/解除变体或盘面/LAP。见
  [ADR-0237](adr/0237-western-unmitigated-besiegements.md)。

### 特殊度数（Special Degrees）

`western::special_degree_at(longitude_deg)` 与
`western::special_degree_positions(chart)` 按 William Lilly《Christian
Astrology》的“Two necessary tables of the signs”求三类古典特殊度数：

- 三类为陷度（deep or pitted）、慢病（lame or deficient，亦称
  Azimene）与增福（increasing fortune）；原表用 1-based “Dg. 1” 表示
  0°00'–0°59'，本库用 0-based `degree_index` 0..29 表示同一序号
  （Dg. N 对应 N−1）；同一度可同时命中多类；
- `special_degree_at(longitude_deg)` 校验黄经有限并归一到 [0, 360)，
  返回 `SpecialDegreeInfo`：归一化黄经、`ZodiacPosition`、
  `degree_index` 与 `deep`/`lame`/`increasing_fortune` 三个布尔；
  不属于任何一类时三个布尔均为 false；黄经非有限时返回错误；
- `special_degree_positions(chart)` 按 `AntiscionSet` 的锚点顺序返回
  十曜、上升、中天的 12 个 `SpecialDegreePosition`（每项含 `point` 与
  `SpecialDegreeInfo`）；要求十曜齐全且黄经有限、上升/中天黄经有限，
  错误带 `special degree positions` 上下文；
- 只读取十二锚点的黄经，不读取黄纬、宫头、地点、相位或地球定向，
  不调用星历、不修改 `Chart`；不包含现代 critical degrees（关键度数）、
  anaretic 29°、单度主星、light/dark/smoky/void、masculine/feminine
  等其他度表、福点/宫头等其他点、解释文本、吉凶评分、落宫、盘面或
  LAP。见 [ADR-0190](adr/0190-western-special-degrees.md)。

### 尊贵评分与宫神星（Dignity Scores and Almuten Figuris）

`western::dignity_scores(chart, options)` 求七古典行星在各自本命位置上
的 Lilly 尊贵评分：

- 权重为庙 +5、旺 +4、三分 +3、界 +2、十度 +1、陷 -5、弱 -4；既无
  尊贵也无陷/弱时为游走，再计 -5；多项同时成立时相加；
- 三分沿用 `DignityOptions` 的体系、昼夜与参与主星规则；参与主星在
  本项目按一次三分尊贵计 +3；界仍可显式选择埃及或托勒密体系；
- `DignityScore` 保存行星、总分与 `peregrine`；`DignityScoreSet` 保存
  昼夜、实际选项与七行星结果（日、月、水、金、火、木、土）；
- 需要七曜位置、太阳黄纬、地球定向与地点有效；不要求宫头；不调用
  星历、不读取 `Chart::aspects`、不修改 `Chart`；不包含偶然尊贵、宫位、
  相位或接纳。

`western::prenatal_syzygy(provider, jd_tdb)` 查找目标时刻当时或之前最近
一次太阳—月亮合或冲：

- 从目标时刻向前最多 16 天（大于半个会合月），以 0.25 天步长和二分
  搜索；目标时刻恰为朔望时返回该时刻；
- `PrenatalSyzygy` 保存 `NewMoon`/`FullMoon`、合/冲的 TDB 时刻、该时刻
  太阳与月亮的归一黄经；provider 失败、日月黄经非有限、目标时刻非有限
  或 16 天内无朔望时返回错误；
- 本函数只使用 provider 的太阳/月亮视地心黄经，不写入 `Chart`、不引入
  新的星历数据。

`western::almuten_figuris(provider, chart, options)` 求宫神星：

- 五处按太阳、月亮、上升、福点、出生前朔望排列；福点按既有
  `part_of_fortune` 的昼夜公式，朔望按 `prenatal_syzygy` 搜索并取月亮
  在朔望时的黄经；
- 每处以与 `DignityScore` 相同的评分得到七行星分数，`AlmutenPlace` 保存
  位置类型、黄经/星座、七行星分数与该处并列最高者；`totals` 为五处
  合计，`almuten_figuris` 的结果 `almutens` 为总分并列最高者；并列时
  全部按枚举顺序返回；
- 需要太阳、月亮、上升、地球定向、真黄赤交角与地点有效，provider 用于
  搜索朔望；不要求宫头或其他五颗古典行星的位置；不读取
  `Chart::aspects`、不修改 `Chart`、不写入既有相位表、盘种、界面或 LAP；
- 不包含偶然尊贵、宫位/日主/时主、中天宫神星、宫神星的中世纪加重规则、
  接纳评分联动、特殊度、夹宫、光线围攻/传递、定位星链或界面显示；
  偶然尊贵与互容另见 ADR-0225 的 `dignity_totals` 合计。见
  [ADR-0167](adr/0167-western-dignity-scores-almuten.md)。

### 尊贵合计（Essential, Mutual Reception, and Accidental Totals）

`western::dignity_totals(chart, options)` 把必然尊贵、同类型互容与偶然
尊贵按七古典行星合计：

- `DignityTotalOptions` 保存 `essential`（`DignityOptions`，同时用于
  互容的尊贵判定）、`accidental`（`AccidentalDignityOptions`，默认含
  部分相成相与火土夹宫）与 `include_mutual_reception`（默认真）；
- `DignityTotal` 保存 `ruler`、`essential_score`、`mutual_reception_score`、
  `accidental_score` 与 `total_score`；`DignityTotalSet` 保存选项与
  `bodies`（日、月、水、金、火、木、土）；
- `essential_score` 取 `dignity_scores(chart, options.essential)`；
  `accidental_score` 取 `accidental_dignities(chart, options.accidental)`
  的 `total_score`；
- `mutual_reception_score` 只计入同类型双向互容：双方互在对方庙宫时
  各 +5，双方互在对方旺宫时各 +4；混合庙/旺、单向接纳与三分/界/十度
  互惠不计；互容不要求成相；`include_mutual_reception` 为假时为 0；
- `total_score = essential_score + mutual_reception_score +
  accidental_score`；
- 需要同时满足 `dignity_scores` 与 `accidental_dignities` 的输入要求；
  不读取 `Chart::aspects`、不调用星历、不修改 `Chart`；不包含宫位/日主/
  时主、中天宫神星、宫神星加重、交点/固定恒星合相或其他 Lilly 项；
  结果不是完整 Lilly 尊贵总分。见
  [ADR-0225](adr/0225-western-dignity-totals.md)。

### 任意度数、中天与宫头宫神星（Degree and House Almutens）

`western::almuten_of_degree(chart, longitude_deg, options)` 求任意黄经处
的宫神星：

- 按 `DignityOptions` 的必然尊贵权重对归一化黄经评分，权重与
  `dignity_scores` 相同；昼夜沿用太阳几何高度判定；`DegreeAlmuten`
  保存归一化黄经、`day_chart`、`ZodiacPosition`、七古典行星分数与
  `almutens`（并列最高者，按 `ClassicalRuler` 枚举顺序）；
- 需要太阳黄经/黄纬有限、地球定向与真黄赤交角有效、地点有效；不要求
  其他行星、宫头、角度、速度或相位，不调用星历、不修改 `Chart`；
- `midheaven_almuten(chart, options)` 使用 `Chart::angles.midheaven_deg`；
  `house_almutens(chart, options)` 对
  `Chart::houses.cusp_longitudes_deg[0..11]` 逐一调用
  `almuten_of_degree` 并返回 `HouseAlmutenSet`，任一宫头非有限即返回
  错误；第 10 宫宫头不必等于中天（整宫制等）；
- 不包含日主/时主/宫位加权、宫神星加重、偶然尊贵或互容加分，不改变
  `almuten_figuris` 的太阳、月亮、上升、福点与朔望五处结果。见
  [ADR-0226](adr/0226-western-degree-and-house-almutens.md)。

### 映点与赤纬（Antiscia and Declination）

`ChartPoint` 是已有 `MidpointAnchor` 的别名，包含十曜、上升与中天共
12 个锚点；`chart_point_name` 返回其通用中文名。以下函数都使用同一
锚点集合与顺序：

- `antiscion_longitude_deg(longitude_deg)` 与
  `contra_antiscion_longitude_deg(longitude_deg)` 按至点轴反射给出
  映点 `(180° − λ) mod 360°` 与对映点 `(360° − λ) mod 360°`；
  输入须有限，结果归一；
- `antiscion_positions(chart)` 为 12 个锚点返回源黄经/星座、映点与
  对映点的黄经/星座/落宫。需要十曜与上升/中天黄经有限、十二宫头有限
  且覆盖全部反射点；不调用星历、不修改 `Chart`；不完整宫头返回错误，
  不用整宫制代替；
- `antiscion_contacts(chart, options)` 只判断第二锚点接近第一锚点的映点
  或对映点的直接接触，排除自身，按锚点对顺序排列；不判断对反射点的
  六合/刑/拱/冲，也不检查宫头。`AntiscionContactOptions::orb_deg`
  默认 1°，是本项目入口默认值而非传统固定值；
- `house_cusp_antiscia(chart)` 为十二宫头（`Chart::houses.cusp_longitudes_deg`
  第 1..12 宫）返回源黄经/星座、映点与对映点的黄经/星座/落宫；宫头
  黄经 `λ` 的映点 `(180° − λ) mod 360°`、对映点 `(360° − λ) mod 360°`；
  需要十二宫头有限且覆盖全部反射点，否则返回错误；不调用星历、不修改
  `Chart`；不计算宫头与其他锚点的接触或对反射点的其他相位；
- `antiscion_aspects(chart, options)` 对每个有序锚点对 `(first, second)`
  （`first != second`）与两种映点类别，取 `second` 与 `first` 的映点/
  对映点之间所有已启用相位中最小 `orb` 的一条；默认五项主相位，次相位
  可显式启用；同差按 `AspectKind` 顺序；每 (first, second, kind) 至多
  一条，结果按 first、second、`AntiscionKind` 枚举序；只读十曜与上升/
  中天黄经、不要求宫头；不含直接接触与宫头映点相位；
- `house_cusp_antiscion_aspects(chart, options)` 对十二宫头（1..12）×
  十二锚点（十曜、上升、中天）× 两种映点类别，取锚点与宫头映点/对映点
  之间已启用相位中最小 `orb` 的一条；默认五项主相位，次相位可显式启用；
  同差按 `AspectKind` 顺序；每 (house, point, kind) 至多一条，结果按
  house、point、`AntiscionKind` 枚举序；需十二宫头与十二锚点黄经有限；
  不含宫头映点彼此相位、宫头与锚点直接相位或入相/出相；
- `declination_deg(longitude_deg, latitude_deg, true_obliquity_deg)`
  按 `sin δ = sin β cos ε + cos β sin ε sin λ` 由黄经、黄纬与真黄赤
  交角求赤纬；黄纬须在 `[-90, 90]`，真黄赤交角须在 `(0, 90)`；
- `declination_positions(chart)` 为 12 个锚点求赤纬；十曜使用各自黄纬，
  上升与中天按黄纬 0° 计算；不要求宫头、GAST 或地点；
- `declination_aspects(chart, options)` 判断赤纬平行/反平行：同号赤纬
  （含任一为 0）比较 `|d1 − d2|` 记平行，严格异号比较 `|d1 + d2|`
  记反平行；每对最多一条。`DeclinationAspectOptions::orb_deg` 默认
  1.2°（1°12′），结果中的 `orb_deg` 是相对精确关系的偏差；
- `house_cusp_declinations(chart)` 求十二宫头赤纬：宫头黄纬按 0°、黄经
  归一到 [0, 360)，按 `Chart::orientation.true_obliquity_deg` 代入
  `declination_deg`；`HouseCuspDeclination` 返回 house、黄经与赤纬；
- `house_cusp_declination_aspects(chart, options)` 求十二宫头与十二锚点
  （十曜、上升、中天）的赤纬平行/反平行：同号（含任一为 0）取
  `|宫头 − 锚点|` 记平行，严格异号取 `|宫头 + 锚点|` 记反平行，偏差
  不超过 `orb_deg` 才返回；`HouseCuspDeclinationAspectOptions::orb_deg` 默认 1.2°，每 (house, point) 至多一条，
  结果按 house、point 枚举序；
- 不调用星历、不修改 `Chart`、不写入相位/宫位/盘种或 LAP；不包含
  宫头映点彼此相位、宫头之间赤纬关系、接纳、宫神星、特殊度等。见
  [ADR-0164](adr/0164-western-antiscia-declination.md)。

### 固定恒星（Fixed Stars）

`qizheng/western_stars.hpp`（实现属于 `qizheng_ephemeris`）提供 60 颗
传统固定恒星的目录、视位置、黄经相位、合相接触与每日升落/中天：

- `FixedStar` 为 60 颗星的枚举（Achernar、Acubens、Adhara、Alcyone、
  Aldebaran、Algenib、Algol、Alhena、Alioth、Alkaid、Alphard、
  Alpheratz、Altair、Aludra、Antares、Arcturus、Bellatrix、Betelgeuse、
  Canopus、Capella、Caph、Deneb、Deneb Algedi、Deneb Kaitos、Denebola、
  Dubhe、Elnath、Fomalhaut、Gomeisa、Hamal、Kaus Australis、Kochab、
  Megrez、Menkar、Merak、Mirach、Mirfak、Mirzam、Nashira、Nunki、
  Phecda、Polaris、Pollux、Procyon、Regulus、Rigel、Sadalmelik、
  Sadalsuud、Saiph、Scheat、Schedar、Shaula、Sheratan、Sirius、Spica、
  Vega、Vindemiatrix、Wezen、Zosma、Zubeneschamali）；
  `FixedStarDefinition` 保存英文名、Bayer 缩写、HR 编号、BSC5 J2000
  赤经/赤纬、自行运动（RA 分量为 μα*）与视星等；`fixed_star_catalog`
  返回全部 60 项，`fixed_star_name`/`fixed_star_designation` 返回名称与
  Bayer 缩写，未知枚举值为空；
- `fixed_star_position(provider, star, jd_tdb, options)` 从 J2000 位置
  出发，按线性自行运动到目标时刻，先按无穷远源口径应用太阳引力
  偏折（默认开启，可用 `FixedStarPositionOptions::solar_deflection =
  false` 关闭，关闭后为旧口径），再应用周年光行差（provider 的地球
  速度与日地距离）、IAU 2006 岁差与 IAU 2000B 章动，返回日期真赤道
  RA/Dec 与日期真黄道黄经/黄纬（热带黄道口径）；偏折使用源方向本身
  作为太阳到源的方向，与行星 `deflect_by_sun` 同为紧凑公式；恒星视为
  无穷远仍不做光行时、周年视差（目录无距离/视差数据）或径向速度
  透视加速；
- `fixed_star_contacts(provider, chart, options)` 以
  `chart.request.jd_tdb` 的恒星视黄经，与十曜、上升、中天的黄经比较
  圆周角距，小于等于 `options.orb_deg`（默认 1°）时报告
  `FixedStarContact`（star、point、orb）；结果按恒星枚举序、再按
  `ChartPoint` 枚举序排列；只判断黄经合相，不判断其他相位、黄纬、
  落宫或恒星之间相位；
- 接触只读取 `Chart::request.jd_tdb`、十曜黄经与上升/中天黄经；
  不读取黄纬、宫头、地点、相位表或地球定向，不修改 `Chart`；十曜
  须齐全且黄经有限、上升/中天须有限；非法恒星、非有限时间、provider
  失败、orb 非有限或为负、缺失/非有限星体或角度时返回错误；函数
  实现属于 `qizheng_ephemeris`，仅链接 `Qizheng::Core` 时不可用；
- `fixed_star_aspects(provider, chart, options)` 以恒星视黄经与十曜、上升、
  中天黄经，按 `AspectOrbs` 求最佳黄经相位（默认五项主相位，含合相；
  次相位显式赋非负值后启用）；每对只报告一条最小 `orb` 的最佳相位，
  同差按 `AspectKind` 顺序取前者，结果按恒星枚举序、锚点枚举序排列；
  只判断黄经相位，不判断黄纬、落宫、恒星之间相位或入相/出相（入相/
  出相另由下方 `fixed_star_phased_aspects` 提供；与
  `fixed_star_contacts` 并存，后者仍为合相专用入口）；
- `fixed_star_phased_aspects(provider, chart, options)` 求固定恒星与
  十曜的入相/出相：相位匹配与容许度沿用 `fixed_star_aspects`
  （`AspectOrbs`，默认五项主相位，次相位可显式启用），不含上升/中天；
  恒星视黄经取 `fixed_star_position`，恒星视黄经速度取
  `jd_tdb ± 0.5` 天中心差分 `remainder(λ₊ − λ₋, 360)`，星体速度取
  `BodyPosition::longitude_speed_deg_per_day`；入相/出相与
  `phased_aspects` 共用 `aspect_core::aspect_application`：残差在
  1e-12° 内或相对速度为零为 `Neither`，角距减小为 `Applying`、增大为
  `Separating`；结果按恒星枚举序、再按 `kBodyOrder` 排列，每对至多
  一条；不读取上升/中天、宫头、黄纬、地点或地球定向（上升/中天另由
  下方 `fixed_star_angle_phased_aspects` 提供）；
- `fixed_star_angle_phased_aspects(provider, chart, options)` 求固定
  恒星与上升点、中天的入相/出相：相位匹配与容许度沿用
  `fixed_star_aspects`（`AspectOrbs`，默认五项主相位，次相位可显式
  启用）；锚点黄经取 `chart.angles.ascendant_deg` / `midheaven_deg`；
  恒星视黄经与速度同 `fixed_star_phased_aspects`（±0.5 天中心差分）；
  上升/中天速度在 `jd_ut1`、`jd_tt ± 0.001` 天重算 `earth_orientation`
  →地方视恒星时→`angles` 后作中心差分除以 0.002 天，恒星黄道盘再按
  该体系/平真扣除 `ayanamsa_deg` 在 `jd_tt ± 0.001` 天的差分速率；入相/
  出相共用 `aspect_core::aspect_application`，残差 1e-12° 内或相对速度
  为 0 为 `Neither`，角距减小为 `Applying`、增大为 `Separating`；结果按
  恒星枚举序、再按 `{Ascendant, Midheaven}` 排列；需要 TDB/UT1/TT 有限、
  地点合法、`chart.angles` 有限、容许度合法，provider/地球定向/`angles`/
  ayanamsa 失败报错；只匹配上升与中天，不含十曜锚点、宫头、黄纬或落宫；
- `fixed_star_cusp_phased_aspects(provider, chart, options)` 求固定恒星
  与十二宫宫头的入相/出相：相位匹配与容许度沿用 `fixed_star_aspects`；
  锚点黄经取 `chart.houses.cusp_longitudes_deg[0..11]`（宫头 1..12）；
  恒星视黄经与速度同 `fixed_star_phased_aspects`；宫头速度按
  `chart.request.options.house_system` 在 `jd_ut1`、`jd_tt ± 0.001` 天
  重算 `earth_orientation` → LAST → `house_cusps` 后对 12 个黄经作中心
  差分除以 0.002 天，恒星黄道盘再扣除 `ayanamsa_deg` 的差分速率；入相/
  出相共用 `aspect_core::aspect_application`；结果按恒星枚举序、再按
  宫头 1..12 排列，每星每宫头至多一条；`FixedStarCuspPhasedAspect`
  含 `house`（1..12）；需要 TDB/UT1/TT 有限、地点合法、12 宫头有限、
  容许度合法，provider/地球定向/`house_cusps`（如高纬 Placidus 不可
  定义）/ayanamsa 失败报错；`HouseSystem::SunshineTreindl` 或
  `SunshineMakransky` 时另以 provider
  的太阳视黄经/黄纬在 `jd_tdb ± 0.001` 天与该时刻真黄赤交角求太阳视赤纬
  并调用五参 `house_cusps`（宫头速度含太阳视赤纬随时间的变化）；其他宫制
  不增加星历调用；
- `fixed_star_pair_aspects(provider, jd_tdb, options)` 在目标 TDB 一次求
  全部 60 颗恒星的视黄经，对 `first < second` 的每一对按 `AspectOrbs`
  求最佳黄经相位（默认主相位，含合相；次相位可显式启用）；结果按
  `first`、再按 `second` 枚举序排列，每对至多一条；只读恒星视黄经，
  不需要 `Chart`、宫头、地点或速度；
- `fixed_star_pair_phased_aspects(provider, jd_tdb, options)` 求固定
  恒星两两的入相/出相：相位匹配与 `AspectOrbs` 沿用
  `fixed_star_pair_aspects`；每颗恒星视黄经与速度由 `fixed_star_position`
  在 `jd_tdb` 与 `jd_tdb ± 0.5` 天求得，速度取
  `remainder(λ₊ − λ₋, 360)`；入相/出相共用
  `aspect_core::aspect_application`（以 first 为第一方、second 为第二方）；
  结果按 first、再按 second 枚举序，每对至多一条；不读取 `Chart`、地点、
  地球定向或宫头；
- `fixed_star_declination_aspects(provider, chart, options)` 以
  `fixed_star_position` 在 `chart.request.jd_tdb` 的日期真赤道赤纬与
  `declination_positions(chart)`（十曜、上升、中天）比较：赤纬同号
  （含任一为 0）判平行、偏差 `|d_star − d_point|`，严格异号判反平行、
  偏差 `|d_star + d_point|`；偏差不超过 `options.orb_deg`（默认 1.2°）
  时每星-锚点对报告一条；结果按恒星、锚点枚举序排列；只判断赤纬
  平行/反平行，不判断黄经相位、黄纬、落宫或恒星之间赤纬相位；
- `fixed_star_pair_declination_aspects(provider, jd_tdb, options)` 在
  目标 TDB 求全部 60 颗恒星的日期真赤道赤纬，对 `first < second` 的
  每一对：赤纬同号（含任一为 0）判平行、偏差 `|d_first − d_second|`，
  严格异号判反平行、偏差 `|d_first + d_second|`；偏差不超过
  `options.orb_deg`（默认 1.2°）时返回一条；结果按 first、再按 second
  枚举序排列；只判断恒星之间赤纬平行/反平行，不判断黄经相位、黄纬、
  落宫或与盘点的赤纬相位；不需要 `Chart`；
- `fixed_star_latitude_aspects(provider, chart, options)` 以
  `fixed_star_position` 的日期真黄道黄纬与本命锚点黄纬（十曜实际视
  黄纬，上升/中天按 0°）比较：黄纬同号（含任一为 0）判平行、偏差
  `|β_star − β_point|`，严格异号判反平行、偏差 `|β_star + β_point|`；
  `FixedStarLatitudeAspectOptions::orb_deg` 默认 1.2°，每星-锚点对至多
  一条；结果按恒星、锚点枚举序；类别枚举为 `LatitudeAspectKind`
  （`Parallel`/`Contraparallel`）；
- `fixed_star_pair_latitude_aspects(provider, jd_tdb, options)` 对全部
  60 颗恒星两两（`first < second`）按同样规则求黄纬平行/反平行，默认
  1.2°，每对至多一条，按 first/second 枚举序；不需要 `Chart`；
- `fixed_star_rise_set_events(provider, star, start_jd_tdb, end_jd_tdb,
  location, options)` 按 `fixed_star_position` 的日期真赤道 RA/Dec 与
  地方视恒星时求高度/时角，返回 `FixedStarRiseSetResult`（star、起止
  TDB、`RiseSetWindowState` 与 `RiseSetEvent` 事件）；默认阈值
  -0.5667°（仅标准折射，可用 `RiseSetOptions` 覆盖），窗口正且不超过
  32 天，0.01 天采样、穿越二分 60 次、上下中天补查，事件排序/去重与
  状态语义同 `rise_set_events`；恒星视为无穷远，不计算视差、光行时或
  视半径（恒星位置已含太阳引力偏折）；只做每日升落/中天，不含偕日
  升/偕日合；
- `heliacal_events(provider, star, start_jd_tdb, end_jd_tdb, location,
  options)` 求偕日升/偕日没：以 `fixed_star_rise_set_events` 的升起/
  落下为候选（窗口按 ≤31 天分块、重叠 1 天去重），用 provider 太阳
  视黄经/黄纬、地球定向与地点求太阳几何高度与地方时角；
  `HeliacalOptions::sun_altitude_deg` 默认 −6°（民用昏影）、恒星阈值
  空值沿用 −0.5667°（仅标准折射）；晨见判据为升起时太阳高度 ≤ 阈值且
  时角 < 0°，昏见为落下时太阳高度 ≤ 阈值且时角 > 0°；升起序列的
  不可见→可见处报告 `HeliacalRising`，落下序列的可见→不可见处报告
  `HeliacalSetting`；事件按 `jd_tdb` 升序，窗口须正且 ≤366 天；不含
  偕日合（另由下方 `heliacal_conjunctions` 提供）；
- `heliacal_conjunctions(provider, star, start_jd_tdb, end_jd_tdb)` 求
  偕日合：以 1 天步长采样
  `remainder(star 视黄经 − sun 视黄经, 360)`，在正值转非正处 60 次二分
  求零点，事件按 `jd_tdb` 升序；`HeliacalConjunction` 返回合时 `jd_tdb`、
  恒星归一角经与分离角距（近 0）；窗口 ≤366 天；不读取地点/地球定向；
- 不实现更多恒星或完整 BSC5、视差/透视加速、恒星环界面、页面或 LAP。
  见 [ADR-0192](adr/0192-western-fixed-stars.md)、
  [ADR-0206](adr/0206-western-fixed-star-rise-set.md)、
  [ADR-0207](adr/0207-western-fixed-star-aspects.md)、
  [ADR-0208](adr/0208-western-fixed-star-pair-aspects.md)、
  [ADR-0269](adr/0269-western-fixed-star-declination-aspects.md)、
  [ADR-0270](adr/0270-western-fixed-star-pair-declination-aspects.md)、
  [ADR-0283](adr/0283-western-fixed-star-heliacal-events.md)、
  [ADR-0284](adr/0284-western-fixed-star-heliacal-conjunctions.md) 与
  [ADR-0286](adr/0286-western-fixed-star-solar-deflection.md)。

### 龙首盘与泛音盘（Draconic and Harmonic Charts）

`western::build_draconic_chart(provider, natal, node_model = NodeModel::TrueNode)`
构建龙首盘（核心库）：

- 在 `natal.request.jd_tdb` 调用 `provider.lunar_points`，按
  `node_model` 取真/平北交点黄经；从十曜、上升/中天与十二宫头黄经中
  整体减去该节点黄经并归一到 `[0, 360)`，重算星体星座内度数；
- `DraconicChart` 保存 `chart`、`node_longitude_deg` 与 `node_model`；
  星体黄纬、速度、逆行、落宫编号、`Chart::aspects`、`request` 与
  `orientation` 直接保留（整体平移不改变相对角距与宫头关系；
  `request`/`orientation` 只是本命来源标识）；
- 要求 `node_model` 为真/平交点、本命时间/十曜/上升/中天/十二宫头
  有限且十曜齐全、节点黄经有限；provider 失败、节点非有限、缺星曜或
  非有限字段返回错误，带 `draconic chart` 上下文；不修改 `natal`；
- 不处理南交点起盘、显式节点黄经、重算相位、盘面、界面或 LAP。

`western::build_harmonic_chart(chart, harmonic, options = {})` 构建泛音盘：

- 选项 `HarmonicChartOptions { AspectOrbs aspect_orbs{}; }`；
  `harmonic` 须为 1..360 的整数；
- 将十曜、上升、中天（`ChartPoint` 十二锚点）的归一化黄经乘以
  `harmonic` 后归一到 `[0, 360)`，重算星座内度数；不读取或变换宫头、
  黄纬、地点、相位表或地球定向；
- `HarmonicChart` 保存 `harmonic`、`aspect_orbs`、`points`（十二锚点）
  与 `aspects`；在变换后的十二锚点之间按 `options.aspect_orbs` 的最佳
  匹配求相位，结果按 `first < second` 的锚点对顺序排列；
- 非法谐波数/容许度、缺锚点或非有限黄经返回错误，带
  `harmonic chart` 上下文；不输出宫头/落宫、不解释谐波含义、不接入
  盘面、界面或 LAP。见
  [ADR-0194](adr/0194-western-draconic-harmonic-charts.md)。

### 返照时刻

`western::find_return(provider, body, natal_longitude_deg, target_jd_tdb,
search_span_days)` 查找太阳或太阴的视地心黄经回到本命黄经的最近时刻：

- `ReturnBody` 目前只有 `Sun`（太阳返照）与 `Moon`（太阴返照）；
- `ReturnMoment` 返回 `body`、`jd_tdb`、返照时黄经
  `longitude_deg` 与相对目标时刻的 `delta_days`；
- 在 `target_jd_tdb ± search_span_days` 内以 0.25 天步长采样，对
  `remainder(黄经 − 本命黄经, 360)` 捕捉向前过零并二分细化；跨度须为正
  且不超过 30 天；
- 区间内若有多次返照（常见于太阴），取离目标最近者，等距取较早者；
  不会搜索区间之外的返照；
- 本函数只返回 TDB 时刻，不直接建盘。要用返照时刻构造
  `ChartRequest`，调用方需用 `tt_jd_from_tdb` 与 `ut1_jd_from_tdb`
  求 TT/UT1，并显式给出地点、宫制与容许度。

应用已提供太阳返照与太阴返照两个返照盘种（见应用层）；目标时刻在输入
面板的“返照目标时刻”填写，留空取本命后的下一返照。返照时刻 API、
`ut1_jd_from_tdb` 与 `civil_from_ut1_jd` 见
[ADR-0029](adr/0029-western-return-moments.md) 与
[ADR-0030](adr/0030-app-western-return-charts.md)。

### 流年叠盘（transit）

`western::build_transit_chart(provider, natal, transit_jd_tdb, options)`
把指定流年时刻的十曜叠加到一张已经建立的本命盘上，返回
`TransitChart`：

- `TransitChart::jd_tdb` 是流年时刻；
- `bodies` 按 `kBodyOrder` 排列，每项为 `TransitBodyPosition`：流年时刻的
  视地心黄经、星座/度数、±0.5 天中心差分视黄经速度与逆行标志；
  `natal_house` 是该黄经在**本命宫头**中的宫位，1..12；
- `aspects` 是 `TransitAspect` 的列表，只包含流年十曜对本命十曜的相位；
  每项显式保存 `transit_body`、`natal_body`、相位类型、精确角、实际角距
  与容许度误差。遍历顺序固定：外层为流年十曜、内层为本命十曜；
- `TransitOptions` 显式提供相位容许度，默认沿用本命盘的默认主相位值
  （合 8°、六合 6°、刑 7°、拱 7°、冲 8°）；调用方可用
  `TransitOptions::aspect_orbs` 覆盖，并为次相位赋值以启用它们。

本函数不计算流年时刻自身的上升/中天、流年宫头，也不计算流年星体之间
的相位；按日期范围的精确相位搜索由单独的 `find_transit_aspects` 提供。
`transit_jd_tdb` 必须是有限值；本命黄经或宫头不完整、容许度非法或
provider 返回错误时返回错误。领域层不接收流年 UT1/TT：流年星体位置只需
TDB，应用显示时间时显式换算 UT1/TT。实现与 Java 版盘种列表、双轮流年
语义的关系见 [ADR-0031](adr/0031-western-transit-domain.md)。

### 流年相位范围搜索（transit search）

`western::find_transit_aspects(provider, natal, transit_body,
start_jd_tdb, end_jd_tdb, options)` 在日期区间内搜索**单个流年星体**对
本命十曜的精确相位时刻（默认主要相位）：

- 选项 `TransitSearchOptions`：`step_days` 默认 `0.5` 天，须为正、有限
  且不超过 `1.0` 天（更小步长更可靠地捕捉逆行回摆）；`max_events` 默认
  `1024`，须为正；`aspect_orbs` 决定启用哪些相位，主相位始终启用、
  次相位默认空，赋值非负后加入搜索，仍是精确相位搜索、不按容许度
  截断；
- 返回 `std::expected<std::vector<TransitAspectEvent>, std::string>`；
  事件按 `jd_tdb` 升序，包含 `transit_body`、`natal_body`、相位类型、
  精确相位角、流年黄经、实际角距与 `orb_deg` 残差；区间起止均包含，
  同一相位在逆行中多次过境会分别列出；
- 对每颗本命星分别以已启用相位生成目标黄经：0° 与 180° 各一个目标，
  其余角度各两个带符号目标；默认只搜索主相位，不按 `AspectOrbs` 截断，
  只在精确命中时刻返回（`orb_deg` 为根求解残差，不是容许度阈值）；
- 实现以采样点间的连续（解缠）黄经判断目标整数圈跨越，并对每个区间做
  二分细化；单步黄经差为 180° 时方向无法判定，返回错误。步长、时间、
  本命黄经非法，日期倒置，流年体不在 `kBodyOrder`，provider 失败或事件
  数超过 `max_events` 时返回错误；
- 只支持 `kBodyOrder` 十曜作为流年体；流年自身角度/宫位、流年星体之间
  相位、按容许度筛选事件、应用界面日期范围和按日期范围输出 HTML 不在
  本函数范围。调用方需要对全部流年十曜搜索时逐个调用本函数；
- 该函数与 `build_transit_chart` 共用视黄经与相位角定义，但独立调用
  provider，不生成 `Chart`。领域决定见
  [ADR-0050](adr/0050-western-transit-range-search.md)。

### 流年角度相位范围搜索（transit angle search）

`western::find_transit_angle_aspects(provider, natal, transit_body,
start_jd_tdb, end_jd_tdb, options)` 在日期区间内搜索**单个流年星体**对
本命上升或中天（`Chart::angles.ascendant_deg` / `midheaven_deg`）的精确
相位时刻：

- 与 `find_transit_aspects` 共用 `TransitSearchOptions`（`step_days`
  默认 `0.5` 天，须为正且不超过 `1.0` 天；`max_events` 默认 `1024`；
  `aspect_orbs` 默认五项主相位，次相位字段显式赋值非负后加入）；仍是
  精确相位搜索、不按容许度截断，`orb_deg` 为根求解残差；
- 返回 `std::expected<std::vector<TransitAngleAspectEvent>, std::string>`；
  事件含 `jd_tdb`、`transit_body`、`angle`（仅 `ChartPoint::Ascendant` 与
  `ChartPoint::Midheaven`）、`kind`、`exact_angle_deg`、
  `transit_longitude_deg`、`separation_deg`、`orb_deg`；按 `jd_tdb` 升序，
  同一时刻按 `angle` 枚举序、再按 `kind` 排序，逆行多次过境分别列出；
- 只读取 `Chart::angles` 的上升与中天黄经（须有限），不读取本命十曜、
  宫头、`Chart::aspects` 或速度；流年体只支持 `kBodyOrder` 十曜；
- 时间非有限、日期倒置、`step_days` 非正或大于 `1.0`、`max_events`
  为零、容许度非法、流年体不支持、上升/中天非有限、provider 失败或事件
  数超过 `max_events` 时返回带 `transit angle search` 上下文的错误；
- 不含流年星体对十二宫头其余宫头、流年自身角度/宫位、流年星体之间
  相位、按容许度筛选、应用视图、LAP 状态或页面；领域决定见
  [ADR-0487](adr/0487-western-transit-angle-aspect-search.md)。

### 流年宫头相位范围搜索（transit house cusp search）

`western::find_transit_house_cusp_aspects(provider, natal, transit_body,
start_jd_tdb, end_jd_tdb, options)` 在日期区间内搜索**单个流年星体**对
本命十二宫头（`Chart::houses.cusp_longitudes_deg` 第 1..12 宫）的精确相位
时刻：

- 与 `find_transit_angle_aspects` 共用 `TransitSearchOptions`（`step_days`
  默认 `0.5` 天，须为正且不超过 `1.0` 天；`max_events` 默认 `1024`；
  `aspect_orbs` 默认五项主相位，次相位字段显式赋值非负后加入）；仍是
  精确相位搜索、不按容许度截断，`orb_deg` 为根求解残差；
- 返回 `std::expected<std::vector<TransitHouseCuspAspectEvent>, std::string>`；
  事件含 `jd_tdb`、`transit_body`、`house`（1..12）、`kind`、
  `exact_angle_deg`、`transit_longitude_deg`、`separation_deg`、`orb_deg`；
  按 `jd_tdb` 升序，同一时刻按 `house` 再按 `kind` 排序，逆行多次过境
  分别列出；
- 只读取 `Chart::houses.cusp_longitudes_deg` 的十二宫头黄经（须有限），
  不读取 `Chart::angles`、本命十曜、`Chart::aspects` 或速度；流年体只
  支持 `kBodyOrder` 十曜；当第 1/10 宫头等于上升/中天时，对应事件与
  `find_transit_angle_aspects` 一致，否则按宫头表独立计算；
- 时间非有限、日期倒置、`step_days` 非正或大于 `1.0`、`max_events`
  为零、容许度非法、流年体不支持、宫头非有限、provider 失败或事件数
  超过 `max_events` 时返回带 `transit house cusp search` 上下文的错误；
- 不含流年星体对本命上升/中天（由 `find_transit_angle_aspects` 提供）、
  流年自身角度/宫位、流年星体之间相位、按容许度筛选、应用视图、LAP
  状态或页面；领域决定见
  [ADR-0490](adr/0490-western-transit-house-cusp-aspect-search.md)。

### 流年星体之间相位范围搜索（transit pair search）

`western::find_transit_pair_aspects(provider, first_body, second_body,
start_jd_tdb, end_jd_tdb, options)` 在日期区间内搜索**两颗流年星体之间**
的精确相位时刻：

- 与 `find_transit_aspects` 共用 `TransitSearchOptions`（`step_days`
  默认 `0.5` 天，须为正且不超过 `1.0` 天；`max_events` 默认 `1024`；
  `aspect_orbs` 默认五项主相位，次相位字段显式赋值非负后加入）；仍是
  精确相位搜索、不按容许度截断，`orb_deg` 为根求解残差；
- 返回 `std::expected<std::vector<TransitPairAspectEvent>, std::string>`；
  事件含 `jd_tdb`、`first_body`、`second_body`、`kind`、`exact_angle_deg`、
  `first_longitude_deg`、`second_longitude_deg`、`separation_deg`、`orb_deg`；
  对 `first_body - second_body` 的相对黄经按已启用相位生成目标（0°/180°
  各一个、其余角度各两个带符号目标），按相对黄经连续展开与二分细化求根；
- 按 `jd_tdb` 升序、同一时刻按 `kind` 排序，同一 `kind` 在 `1e-5` 天内
  去重，逆行回摆多次过境分别列出；
- 两颗星都只支持 `kBodyOrder` 十曜且须不同；不读取本命盘、`Chart`、角度
  或宫头；时间非有限、日期倒置、`step_days` 非正或大于 `1.0`、
  `max_events` 为零、容许度非法、星体不受支持或相同、provider 失败、
  非有限黄经或相对黄经单步达到 180° 时返回带 `transit pair search`
  上下文的错误；
- 不含流年星体对本命十曜/上升/中天/宫头的相位（分别由
  `find_transit_aspects`、`find_transit_angle_aspects`、
  `find_transit_house_cusp_aspects` 提供）、流年自身角度/宫位、按容许度
  筛选、应用视图、LAP 状态或页面；领域决定见
  [ADR-0492](adr/0492-western-transit-pair-aspect-search.md)。

### 次限推运时间键（secondary progression）

`western::secondary_progression_moment(natal_jd_tdb, target_jd_tdb,
options)` 把真实世界目标时刻映射为次限推运的星历时刻：

- 选项 `SecondaryProgressionOptions`：`days_per_year` 默认 `1.0`（每个
  回归年推进 1 个星历日），`year_days` 默认 `365.2422`；两者均须为正且
  有限；`allow_converse` 默认 `false`，为 `true` 时允许目标早于本命；
- 计算：`age_years = (target_jd_tdb - natal_jd_tdb) / year_days`，
  `progressed_jd_tdb = natal_jd_tdb + age_years * days_per_year`；
- 结果 `SecondaryProgressionMoment` 保留本命/目标 TDB、推进 TDB 与
  `age_years`。目标等于本命时年龄为 0、推进时刻等于本命；
- 目标早于本命时：`allow_converse=false`（默认）返回错误；
  `allow_converse=true` 时得到负 `age_years` 与早于本命的推进 TDB
  （逆向次限推运），不另设逆向推进率。输入非有限或结果非有限时返回
  错误；不处理主限或太阳弧；
- 该函数只做时间键映射，不生成星盘。调用方需用
  `tt_jd_from_tdb`/`ut1_jd_from_tdb` 把推进 TDB 换算为 TT/UT1，并以
  本命地点/宫制构造 `ChartRequest` 后调用 `build_chart`。Java 版把
  次限推运列为单轮模式；本项目应用也采用单轮，见
  [ADR-0034](adr/0034-app-western-progression-chart.md)。

### 三限推运时间键（tertiary progression，T I）

`western::tertiary_progression_moment(natal_jd_tdb, target_jd_tdb, options)`
把真实世界目标时刻映射为三限推运（T I，“一天代表一月”）的星历时刻：

- 选项 `TertiaryProgressionOptions`：`days_per_month` 默认 `1.0`（每个
  回归月推进 1 个星历日），`month_days` 默认 `27.321582`（回归月），
  `allow_converse` 默认 `false`；`days_per_month` 与 `month_days` 须为
  正且有限；
- 计算：`age_months = (target_jd_tdb - natal_jd_tdb) / month_days`，
  `progressed_jd_tdb = natal_jd_tdb + age_months * days_per_month`；
- 结果 `TertiaryProgressionMoment` 保留本命/目标/推进 TDB 与
  `age_months`。目标等于本命时月数为 0、推进时刻等于本命；默认
  `month_days = 27.321582` 对应公开的 T I 回归月约定，可用恒星月
  `27.321661`、朔望月 `29.530588` 或自定义值覆盖；若需
  “1 恒星日 = 1 恒星月”可设 `days_per_month = 0.99726966` 并配合恒星月；
- 目标早于本命时，`allow_converse=false` 返回错误；为 `true` 时得到负
  `age_months` 与早于本命的推进 TDB（逆向三限），不另设逆向推进率；
  输入非有限、选项非正/非有限或结果非有限时返回错误；
- 该函数只做时间键映射，以 TDB 天为单位，不处理民用日期、时区/DST，
  不生成星盘。调用方需用 `tt_jd_from_tdb`/`ut1_jd_from_tdb` 把推进 TDB
  换算为 TT/UT1，再以本命地点/宫制构造 `ChartRequest` 后调用
  `build_chart`。三限盘领域构建由下方
  `build_tertiary_progression_chart` 提供，三限相位范围搜索由下方
  `find_tertiary_progression_aspects` 提供。本函数不含 T II
  （1 个月 = 1 年）或 minor/quaternary 推运、主限与界面。时间键决定见
  [ADR-0175](adr/0175-western-tertiary-progression-time-key.md)。

### T II/minor 推运时间键（tertiary II / minor progression）

`western::tertiary_ii_progression_moment(natal_jd_tdb, target_jd_tdb, options)`
把真实世界目标时刻映射为 T II/minor（“一月代表一年”）的星历时刻：

- 选项 `TertiaryIIProgressionOptions`：`month_days` 默认 `29.530588`
  （朔望月）TDB 天，`year_days` 默认 `365.2422`（回归年）TDB 天，
  `allow_converse` 默认 `false`；两者须有限且大于 0。T II、minor 与
  quaternary 在本 API 中使用同一时间键，月长/年长口径由显式选项决定
  （也可用恒星月 `27.321582`、恒星年 `365.25636` 等）；
- 计算：`age_years = (target_jd_tdb - natal_jd_tdb) / year_days`，
  `progressed_jd_tdb = natal_jd_tdb + age_years * month_days`；
- 结果 `TertiaryIIProgressionMoment` 保存本命/目标/推进 TDB 与
  `age_years`。目标等于本命时年龄 0、推进时刻等于本命；目标早于本命时
  默认返回错误，`allow_converse=true` 得到负年龄与早于本命的推进 TDB；
- 只做时间键映射，不生成星盘、角度、宫位、相位或解释文本；输入/选项
  非有限、非正或结果非有限时返回错误；不处理 T I、次限、相位搜索或
  页面。推运盘由下方 `build_tertiary_ii_progression_chart` 提供，见
  [ADR-0203](adr/0203-western-tertiary-ii-minor-progressions.md)。

### 次限推运相位范围搜索（progression search）

`western::find_progression_aspects(provider, natal, progressed_body,
start_jd_tdb, end_jd_tdb, options)` 在目标日期范围内查找单个推运星体对
本命十曜的精确相位时刻（默认主要相位）：

- 选项 `ProgressionSearchOptions`：
  - `sample_days` 默认 `10.0`，是目标日期的采样步长；换算为推进星历
    步长 `sample_days * days_per_year / year_days` 后必须为正且不超过
    1.0 天；
  - `max_events` 默认 `1024`；
  - `progression` 与 `SecondaryProgressionOptions` 相同（默认 1 天 =
     1 回归年）；目标早于本命时是否允许由
     `progression.allow_converse` 控制；
  - `aspect_orbs` 传入精确相位搜索，默认只启用主相位，为次相位赋值
     后加入搜索；它不按容许度截断事件。
- 计算：先把目标起止 TDB 映射为推进 TDB 范围，按上述推进步长调用
  `find_transit_aspects` 求精确事件，再把每个推进时刻反算为目标日期：
  `age = (progressed - natal) / days_per_year`，
  `target = natal + age * year_days`。事件按目标日期升序；
- 结果 `ProgressionAspectEvent` 保存目标 TDB、推进 TDB、年龄年数、
  推运体、本命体、相位类型、精确相位角、推运黄经、实际角距与
  `orb_deg` 残差；
- 只支持 `kBodyOrder` 十曜作为推运体，不按容许度截断，不包含主限、
  太阳弧、推运星体自身宫位/角度或推运星体之间的相位；
- 目标日期由推进根反算，时间误差会按
  `year_days / days_per_year` 放大；当前领域测试对目标日期使用
  1e-3 天容差（真实星历另核对推进黄经、角距与残差）。应用层推运搜索
  面板已由 [ADR-0069](adr/0069-app-progression-range-search.md) 接入；
  领域决定见 [ADR-0068](adr/0068-western-progression-range-search.md)。

### 三限推运相位范围搜索（tertiary progression search）

`western::find_tertiary_progression_aspects(provider, natal, progressed_body, start_jd_tdb, end_jd_tdb, options)`
在目标日期范围内查找单个三限推运（T I）星体对本命十曜的精确相位时刻
（默认主要相位）：

- 选项 `TertiaryProgressionSearchOptions`：`sample_days` 默认 10.0，是
  目标日期采样步长；按 T I 推进率换算的推进星历步长
  `sample_days × days_per_month / month_days` 必须为正且不超过 1.0 天；
  `max_events` 默认 1024；`progression` 复用 `TertiaryProgressionOptions`
  （默认 1 天 = 1 回归月 27.321582 天，含 `allow_converse`）；
  `aspect_orbs` 传入精确相位搜索，默认只启用主相位，为次相位赋值后加入
  搜索；不按容许度截断事件；
- 计算：先用 `tertiary_progression_moment` 把目标起止 TDB 映射为推进
  TDB 范围，按换算后的推进步长调用 `find_transit_aspects` 求精确事件，
  再把每个推进时刻反算为目标日期：
  `age_months = (progressed - natal) / days_per_month`，
  `target = natal + age_months * month_days`；事件按目标日期升序；
- 结果 `TertiaryProgressionAspectEvent` 保存目标 TDB、推进 TDB、年龄
  月数、推运体、本命体、相位类型、精确相位角、推运黄经、实际角距与
  `orb_deg` 残差；
- 只支持 `kBodyOrder` 十曜作为推运体；目标早于本命时的允许与否由
  `progression.allow_converse` 控制；不按容许度截断，不包含 T II/minor
  （由下方 `find_tertiary_ii_progression_aspects` 提供）、推运星体自身
  宫位/角度、推运星体之间的相位、主限、太阳弧或三限盘构建；
- 目标日期由推进根反算，时间误差会按 `month_days / days_per_month`
  放大；真实星历测试逐事件核对范围、年龄月数、推进黄经、角距与残差；
  领域决定见
  [ADR-0189](adr/0189-western-tertiary-progression-range-search.md)。

### T II/minor 推运相位范围搜索（tertiary II progression search）

`western::find_tertiary_ii_progression_aspects(provider, natal, progressed_body, start_jd_tdb, end_jd_tdb, options)`
在目标日期范围内查找单个 T II/minor（“一月代表一年”）推运星体对本命
十曜的精确相位时刻（默认主要相位）：

- 选项 `TertiaryIIProgressionSearchOptions`：`sample_days` 默认 10.0，
  是目标日期采样步长；按 T II 推进率换算的推进星历步长
  `sample_days × month_days / year_days` 必须为正且不超过 1.0 天；
  `max_events` 默认 1024；`progression` 复用
  `TertiaryIIProgressionOptions`（默认 `month_days = 29.530588`、
  `year_days = 365.2422`，含 `allow_converse`）；
  `aspect_orbs` 传入精确相位搜索，默认只启用主相位，为次相位赋值后加入
  搜索；不按容许度截断事件；
- 计算：先用 `tertiary_ii_progression_moment` 把目标起止 TDB 映射为
  推进 TDB 范围，按换算后的推进步长调用 `find_transit_aspects` 求精确
  事件，再把每个推进时刻反算为目标日期：
  `age_years = (progressed - natal) / month_days`，
  `target = natal + age_years * year_days`；事件按目标日期升序；
- 结果 `TertiaryIIProgressionAspectEvent` 保存目标 TDB、推进 TDB、年龄
  年数、推运体、本命体、相位类型、精确相位角、推运黄经、实际角距与
  `orb_deg` 残差；
- 只支持 `kBodyOrder` 十曜作为推运体；目标早于本命时的允许与否由
  `progression.allow_converse` 控制；不按容许度截断，不包含 T I、次限、
  推运星体自身宫位/角度、推运星体之间的相位、主限、太阳弧或 T II 盘
  构建；
- 目标日期由推进根反算，时间误差会按 `year_days / month_days` 放大；
  真实星历测试逐事件核对范围、年龄年数、推进黄经、角距与残差；领域
  决定见
  [ADR-0204](adr/0204-western-tertiary-ii-progression-range-search.md)。

### 次限/三限/T II 推运盘（progression charts）

`western::build_secondary_progression_chart(provider, natal, target_jd_tdb, options)`
与
`western::build_tertiary_progression_chart(provider, natal, target_jd_tdb, options)`
与
`western::build_tertiary_ii_progression_chart(provider, natal, target_jd_tdb, options)`
由本命盘与目标时刻构建推进时刻的完整星盘（实现属于
`qizheng_ephemeris`）：

- 选项分别为 `SecondaryProgressionOptions`、`TertiaryProgressionOptions`
  与 `TertiaryIIProgressionOptions`；目标早于本命是否允许由
  `allow_converse` 控制，时间键与目标时刻语义同
  ADR-0033/0044/0175/0203；
- 先用对应时间键求推进 TDB 与年龄；年龄为 0
  （`age_years == 0` / `age_months == 0`）时，推进盘的 UT1/TT 直接沿用
  本命请求的 UT1/TT，否则由推进 TDB 反算 UT1/TT；
- 以推进 TDB、UT1/TT、本命地点与本命 `ChartOptions` 调用
  `build_chart`；结果 `SecondaryProgressionChart`/
  `TertiaryProgressionChart`/`TertiaryIIProgressionChart` 保存
  `moment` 与 `chart`。星体位置/速度、
  上升/中天、宫头、落宫与盘内相位均按推进时刻重算；只读取
  `natal.request` 的时间/地点/选项，不读取本命盘已算结果，不修改
  `natal`；
- 目标非有限、时间键错误、UT1/TT 换算失败、provider 失败或排盘失败时
  返回错误，带 `secondary progression chart`/
  `tertiary progression chart`/`tertiary II progression chart` 上下文；
- 不实现应用盘种/页面、LAP、主限、太阳弧、返照、T I/T II 相位搜索
  （另由 `find_tertiary_progression_aspects`/
  `find_tertiary_ii_progression_aspects` 提供）、解释文本或地点/盘选项
  覆盖；见 [ADR-0193](adr/0193-western-progression-charts.md)、
  [ADR-0203](adr/0203-western-tertiary-ii-minor-progressions.md) 与
  [ADR-0204](adr/0204-western-tertiary-ii-progression-range-search.md)。

### 太阳弧角方向（solar arc）

`western::build_solar_arc_chart(provider, natal, target_jd_tdb, options)`
由已建本命盘与目标时刻派生太阳弧方向结果：

- 选项 `SolarArcOptions`：`days_per_year` 默认 `1.0`、`year_days` 默认
  `365.2422`，压缩率与次限推运相同；`aspect_orbs` 默认沿用本命盘的
  主相位容许度，为次相位赋值即可启用。目标早于本命按次限默认规则
  返回错误，本轮不提供逆向太阳弧；
- 计算：先用次限压缩率求推进 TDB（结果保存为 `moment`），再由同一
  provider 在推进 TDB 求太阳视黄经；太阳弧为
  `normalize(推进太阳 − 本命太阳)`（[0, 360)）；
- 结果 `SolarArcChart`：`arc_deg` 为太阳弧，`bodies` 按 `kBodyOrder`
  排列，方向星曜黄经统一为 `normalize(本命黄经 + arc_deg)`，按方向黄经求
  热带星座/度数、按本命宫头求宫位；`aspects` 只含方向十曜→本命十曜的
  10×10 已启用相位（默认主相位，含同曜组合），记录双方星体、相位类型、
  精确相位角、实际角距与容许度误差；
- 不保留或重算方向星体的速度/逆行，不生成方向自身上升/中天、宫头，
  不含方向星体之间的相位、日期范围搜索或应用盘种；
- 本命十曜黄经或宫头非有限、容许度非法、目标早于本命、星历失败或宫头
  不覆盖时返回错误；
- 对齐 Java 版的双轮语义（内圈本命、外圈方向、宫位按本命宫头），但公式
  按公开太阳弧定义独立实现，不调用或复制 Java 版代码；应用页面由
  [ADR-0048](adr/0048-app-western-solar-arc-chart.md) 接入。领域决定见
  [ADR-0047](adr/0047-western-solar-arc.md)。

### 太阳弧相位范围搜索（solar arc search）

`western::find_solar_arc_aspects(provider, natal, directed_body,
start_jd_tdb, end_jd_tdb, options)` 在目标日期范围内查找单个太阳弧方向
星体对本命十曜的精确相位时刻（默认主要相位）：

- 选项 `SolarArcSearchOptions`：`sample_days` 默认 `10.0`，是目标日期的
  采样步长，换算为推进星历步长
  `sample_days * days_per_year / year_days` 后必须为正且不超过 1 天；
  `max_events` 默认 `1024`；`days_per_year` 默认 `1.0`、`year_days`
  默认 `365.2422`，与太阳弧盘压缩率相同；`aspect_orbs` 默认只启用主
  相位，为次相位赋值后加入搜索。目标日期不得早于本命，不提供逆向
  太阳弧搜索；
- 计算：固定方向星体 k 后，本命星体 i 的相位要求太阳弧
  `arc = natal_i ± aspect − natal_k`，对应推进太阳目标黄经
  `natal_sun + arc`。实现把合成十曜黄经设为
  `natal_i + natal_sun − natal_k`，复用 `find_transit_aspects` 在推进
  TDB 范围搜索太阳，再将推进时刻反算为目标日期/年龄；
  `arc = normalize(progression_sun − natal_sun)`，方向黄经为
  `normalize(natal_k + arc)`，角距与残差按方向黄经和原 natal_i 复核；
- 结果 `SolarArcAspectEvent` 保存目标 TDB、推进 TDB、年龄年数、方向
  星体、本命星体、相位类型、精确相位角、方向黄经、太阳弧、实际角距与
  `orb_deg` 残差；事件按目标日期升序；
- 只支持单个 `kBodyOrder` 十曜作为方向星体，不按容许度截断，不包含
  主限、次限、方向星体自身宫位/角度或方向星体之间的相位；
- 目标日期由推进根反算，时间误差按 `year_days / days_per_year` 放大
  （领域测试使用 1e-3 天目标容差，真实星历另核对推进黄经、角距与残差）。
  应用层太阳弧搜索面板已由 [ADR-0071](adr/0071-app-solar-arc-range-search.md)
  接入；领域决定见 [ADR-0070](adr/0070-western-solar-arc-range-search.md)。

### 主限：十曜至四角点（in mundo 与 in zodiaco）

`western::primary_directions(chart, options)` 求十曜到中天、天底、上升、
下降的主限弧方向，`options.frame` 选择坐标口径：

- `PrimaryDirectionFrame` 有 `InMundo`（默认，使用视黄经与视黄纬）与
  `InZodiaco`（黄道投影：只取视黄经，黄纬视为 0）；
  `primary_direction_frame_name` 返回“实际位置”“黄道投影”，未知枚举为空；
- `PrimaryDirectionTarget` 有 `Midheaven`、`ImumCoeli`、`Ascendant`、
  `Descendant` 四项；`primary_direction_target_name` 返回“中天”“天底”
  “上升”“下降”，未知枚举为空；
- 由选定的黄经/黄纬与 `Chart::orientation` 的真黄赤交角求日期真
  赤道 `RA`/`δ`；由本命地点、GAST 求地方视恒星时 `RAMC`（即本命的
  `RAMC`）；地理纬度为 φ；
- 斜升差 `AD = asin(tan φ tan δ)`（带符号）；斜升
  `OA = RA - AD`，斜降 `OD = RA + AD`；直接弧归一到 `[0, 360)`：
  - 中天：`RA - RAMC`；
  - 天底：`RA - (RAMC + 180°)`；
  - 上升：`OA - (RAMC + 90°)`；
  - 下降：`OD - (RAMC + 270°)`；
- 直接弧沿日周运动方向（地方视恒星时增加方向），`1e-9°` 内视为出生时
  精确；`converse_arc_deg` 是反方向弧，非零时与直接弧之和为 360°，
  精确时二者均为 0；
- `PrimaryDirectionOptions`：`arc_deg_per_year` 默认 `1.0`（Ptolemy 键，
  1° = 1 年；Naibod 键可用约 `0.9856`），`year_days` 默认 `365.2422`；
  两者须有限且大于 0；`frame` 默认 `InMundo`。时间键另有具名枚举
  `PrimaryDirectionTimeKey`（`Ptolemy`/`Naibod`/`Cardan`）、
  `primary_direction_time_key_name`、`primary_direction_arc_deg_per_year`
  （Ptolemy `1.0`、Naibod `360/365.2422` ≈ `0.9856473`、Cardan `59′12″` ≈ `0.9866667`）与
  `primary_direction_options_for_time_key`（只设速率、其余默认；未知枚举
  得 `0.0` 速率并交由主限 API 报错），不改变既有字段。
  `direct_years` 为弧/速率、
  `converse_years` 为负的逆向弧/速率；`direct_jd_tdb`/
  `converse_jd_tdb` 是 TDB 符号日期，不是星历搜索或真实天象事件；
- `PrimaryDirectionSet` 保存本命 TDB、`ramc_deg`、采用的选项、
  `directions` 与 `frame` 回显；`directions` 按 `kBodyOrder` 排列星体、
  每个星体内按目标枚举顺序排列，固定 40 条；
- `InMundo` 需要十曜齐全且黄经/黄纬有限、黄纬在 `[-90, 90]`；
  `InZodiaco` 只读取视黄经（黄纬可为非有限值，不影响结果）。两种模式
  都要求本命时刻与地理经度有限、地理纬度在 `(-90, 90)`、GAST 有限、
  真黄赤交角在 `(0, 90)`，且每颗星体的 `tan φ tan δ` 落在
  `[-1, 1]`（极轴或极圈外不能升落的星体返回错误）。不读取宫头、本命
  上升/中天、宫位、速度或 `Chart::aspects`，不读取 GMST、不调用星历、
  不修改 `Chart`；非法 `frame` 枚举值返回错误；
- 不包含行星至行星主限（另见下节 `primary_directions_between_bodies`）、
  黄道平行/反平行（见 ADR-0309）、十曜至十二宫头（见 ADR-0310）、
  恒星黄道主限的方向、其他半日弧/极球法体系、具名时间键
  （Ptolemy/Naibod/Cardan）之外的速率规则、其他方向点、解释文本或页面/LAP。
  时间键具名枚举与选项工厂见
  [ADR-0455](adr/0455-western-primary-direction-time-key.md)。见
  [ADR-0202](adr/0202-western-primary-direction-arcs.md) 与
  [ADR-0255](adr/0255-western-primary-direction-in-zodiaco.md)。

### 主限：行星至行星（Placidus 比例半日弧）

`western::primary_directions_between_bodies(chart, options)` 求十曜两两
之间的 Placidus 比例半日弧主限，复用 `PrimaryDirectionOptions`（默认
1°/年、365.2422 天/年、`InMundo`）：

- 每颗星由选定黄经/黄纬与真黄赤交角求日期真赤道 RA/δ；
  `AD = asin(tan φ tan δ)`、日半弧 `DSA = 90° + AD`、夜半弧
  `NSA = 90° − AD`；`H = RAMC − RA` 归一到 `(-180°, 180°]`；
  `|H| < DSA` 为地平线上（`SA = DSA`、`MD = |H|`，到上中天的赤道
  距离），否则地平线下（`SA = NSA`、`MD = 180° − |H|`，到下中天的赤道
  距离）；`|H| = DSA` 的地平点按地平线下处理（`MD = SA`）；
- 正向弧 `direct_arc_deg = |MD_p − SA_p × MD_s / SA_s|`；逆向弧
  `converse_arc_deg = |MD_s − SA_s × MD_p / SA_p|`，也等于 promissor
  至 significator 的正向弧；两弧都在 `[0, 180]`，除退化情形外不互补；
  1e-9° 内视为 0；
- `PrimaryDirectionBetween` 保存 `significator`、`promissor`、正逆向弧、
  年与符号 TDB 日期；`direct_years` 非负、`converse_years` 非正；
  `PrimaryDirectionBetweenSet` 保存本命 TDB、`ramc_deg`、选项、`frame`
  与 `directions`；`directions` 按 `kBodyOrder` 排列 significator、再按
  `kBodyOrder` 排列 promissor 并跳过同一星体，固定 90 条；
- `options.frame` 为 `InMundo` 时使用实际视黄纬；`InZodiaco` 时只取
  视黄经（黄纬视为 0，可为非有限值）；本命时刻、地理经度、GAST 与真
  黄赤交角须有效，地理纬度在 `(-90, 90)`；每颗星 `tan φ tan δ` 须在
  `[-1, 1]`；天球极、不能在本命纬度升落、半天弧退化或 `MD` 越过
  `[0, SA]` 1e-9° 以上时返回带 `primary directions between bodies`
  上下文的错误；
- 不读取宫头、本命上升/中天、宫位、速度、`Chart::aspects` 或 GMST，
  不调用星历、不修改 `Chart`；不包含星体至角点（见上节）、Regiomontanus
  极球法（见下节）、其他半日弧体系、平行/反平行（黄道平行族另见下节）、恒星/
  虚点参与、其他时间键、
  解释文本或页面/LAP。见
  [ADR-0264](adr/0264-western-primary-direction-between-bodies.md)。

### 主限：行星至行星（Regiomontanus 极球法）

`western::primary_directions_between_bodies_regiomontanus(chart, options)`
求十曜两两之间的 Regiomontanus 极球法（under-the-pole）主限，复用
`PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）：

- 每颗星先按选定黄经/黄纬与真黄赤交角求日期真赤道 RA/δ；其位置圈为
  经过该星与南北地平点的大圆。取南地平点
  `S = (sin φ cos RAMC, sin φ sin RAMC, −cos φ)` 与该星单位向量
  `X = (cos δ cos RA, cos δ sin RA, sin δ)` 的叉积 `Q = S × X`；
  `Q` 归一化后的 Z 分量反正弦给出带符号极高度 `P = asin(Q_z/|Q|)`
  （北半球东侧为正、西侧为负，南半球相反）；
- 斜升坐标 `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`；
  直接弧（推动星到 significator 的位置圈）为
  `normalize(W_{P_s}(promissor) − W_{P_s}(significator))`；逆向弧交换
  两星角色为
  `normalize(W_{P_p}(significator) − W_{P_p}(promissor))`；两弧都在
  `[0, 360)`，1e-9° 内视为 0；与 Placidus 比例半日弧不同，两弧不必
  互补，也不折叠到 `[0, 180]`；
- `PrimaryDirectionRegiomontanusBetween` 保存 `significator`、
  `promissor`、正逆向弧、年与符号 TDB 日期；`direct_years` 非负、
  `converse_years` 非正；`PrimaryDirectionRegiomontanusSet` 保存本命
  TDB、`ramc_deg`、选项、`frame` 与 `directions`；`directions` 按
  `kBodyOrder` 排列 significator、再按 `kBodyOrder` 排列 promissor
  并跳过同一星体，固定 90 条；
- `options.frame` 为 `InMundo` 时使用实际视黄纬；`InZodiaco` 时只用
  视黄经（黄纬视为 0，可为非有限值）；本命时刻、地理经度、GAST 与真
  黄赤交角须有效，地理纬度在 `(-90, 90)`；十曜须不在天球极或南北
  地平点上；对每个相关极高度，`tan P · tan δ` 须落在 `[-1, 1]`，否则
  返回带 `Regiomontanus primary directions between bodies` 上下文的错误；
- 不读取宫头、本命上升/中天、宫位、速度、`Chart::aspects` 或 GMST，
  不调用星历、不修改 `Chart`；不包含星体至角点（见上节）、宫头、
  方向点、其他体系、解释文本或页面/LAP。见
  [ADR-0522](adr/0522-western-regiomontanus-primary-directions.md)。

### 主限：Meridian、Topocentric 与 Koch 十曜至十二宫头

`western::primary_directions_to_house_cusps_meridian`、`_topocentric` 与
`_koch`（`western.hpp`，`qizheng_core`）求十曜（significator，外循环按
`kBodyOrder`）至十二宫头（方向点，内循环 cusp 1..12）共 120 条主限：

- 宫头方向点统一取 `chart.houses.cusp_longitudes_deg[cusp-1]`（黄纬 0，
  12 个黄经均须有限，不设角宫特例）；`InZodiaco` 将 significator 黄纬置 0；
- Meridian 取 `normalize(RA_cusp − RA_s)` 与逆向 `normalize(RA_s − RA_cusp)`
  （80° 高纬可算）；Topocentric 用 significator 极 `P_s` 求 direct、方向点
  自身极 `P_c` 反推 converse；Koch 按各点东西侧取极 `±φ` 得 `OA`/`OD` 后
  同规则求正逆弧；两弧均在 `[0,360)` 不必互补，年数与 TDB 映射同既有主限；
- 返回结构体字段与 `PrimaryDirectionRegiomontanusCusp`/`Set` 相同，错误
  前缀含各自方法名。见
  [ADR-0555](adr/0555-western-meridian-topocentric-koch-cusp-directions.md)。

### 主限：Meridian、Topocentric 与 Koch 十曜至七赫尔墨斯点

`western::primary_directions_to_hermetic_lots_meridian`、`_topocentric` 与
`_koch`（`western.hpp`，`qizheng_core`）求十曜（`kBodyOrder` 外循环）至七
赫尔墨斯点（`LotKind` 福/精神/爱欲/必然/勇气/胜利/复仇内循环）共固定 70 条主限：

- 方向点黄经取自 `hermetic_lots(chart)` 的七点（黄纬一律视为 0，不设特例，
  继承 `hermetic_lots` 全部前提）；星体为 significator（`InMundo` 用视黄经黄纬，
  `InZodiaco` 黄纬置 0）；
- 几何规则与对应的三体系十二宫头版完全一致：Meridian 取赤经差；Topocentric
  用 significator 极 `P_s` 求 `direct`、点自身极 `P_lot` 求 `converse`；Koch
  按各点东西侧取 `±φ` 求 `OA`/`OD`；年数与时间映射沿用 `PrimaryDirectionOptions`；
- 返回 `PrimaryDirectionMeridianLot`/`Topocentric`/`Koch`（`body`、`lot` 字段）
  及各自 `Set`，错误前缀含各自方法与 `to hermetic lots`。见
  [ADR-0563](adr/0563-western-meridian-topocentric-koch-lot-directions.md)。

### 主限：Meridian、Topocentric 与 Koch 十曜至四辅助点

`western::primary_directions_to_auxiliary_points_meridian`、`_topocentric` 与
`_koch`（`western.hpp`，`qizheng_core`）求十曜（`kBodyOrder`）至四辅助点
（`AuxiliaryPointKind`：宿命点、反宿命点、东升点、西降点）共固定 40 条主限：

- 方向点黄经取自 `auxiliary_points(chart)` 四点（**其中 `EastPoint` 按本仓库
  ADR-0215 定义为赤道上升点 Equatorial Ascendant，不是地平正东几何点**；
  四点黄纬一律为 0，继承 `auxiliary_points` 全部前提）；
- 几何规则与对应宫头版/七赫点版完全一致：Meridian 赤经差，Topocentric 与
  Koch 用位置圈极 `W`（converse 在目标点自身极下反推），正逆弧在 `[0,360)`
  一般不必互补，年数与 TDB 映射沿用 `PrimaryDirectionOptions`；
- 返回 `PrimaryDirection*AuxiliaryPoint`（`body`、`point` 字段）及各自 `Set`，
  错误前缀含 `to auxiliary points`。见
  [ADR-0564](adr/0564-western-meridian-topocentric-koch-auxiliary-point-directions.md)。

### 主限：Meridian、Topocentric 与 Koch 十曜至十曜映点

`western::primary_directions_to_antiscia_meridian`、`_topocentric` 与 `_koch`
（`western.hpp`，`qizheng_core`）求十曜至十曜映点与对映点共固定 200 条主限：

- 方向点取 `antiscion_positions(chart)` 十曜（`positions[0..9]`，不含 Asc/MC）的
  映点（`normalize(180° − λ)`）与对映点（`normalize(−λ)`）黄经，黄纬恒为 0；
  排序为 `body`（`kBodyOrder`）× `source`（`kBodyOrder`）× `kind`（映点、对映点）；
- 返回 `PrimaryDirection*AntiscionPoint`（`body`、`source`、`kind` 字段）与各自 `Set`；
  Meridian 为赤经差，Topocentric/Koch 为位置圈 `W` 差（正逆不互补），错误前缀含
  `to antiscia`。见 [ADR-0565](adr/0565-western-meridian-topocentric-koch-antiscia-directions.md)。

### 主限：Meridian、Topocentric 与 Koch 十曜至本命中点

`western::primary_directions_to_midpoints_meridian`、`_topocentric` 与 `_koch`
（`western.hpp`，`qizheng_core`）求十曜至 66 对本命中点（direct 与对点共 132 个
方向极点，黄纬 0）的固定 1320 条主限，排序为 `body` → `chart_midpoints` 中点对
顺序 → direct/opposite；返回 `PrimaryDirection*Midpoint`（`body`、`first`、
`second`、`opposite` 字段）及各自 `Set`，几何与三体系宫头/映点版一致，错误前缀
含 `to midpoints`。见 [ADR-0566](adr/0566-western-meridian-topocentric-koch-midpoint-directions.md)。

### 主限：Meridian、Topocentric 与 Koch 十曜至十二宫头映点

`western::primary_directions_to_house_cusp_antiscia_meridian`、`_topocentric` 与
`_koch`（`western.hpp`，`qizheng_core`）求十曜至十二宫头的映点与对映点（24 个
黄纬为 0 的方向点）共固定 240 条主限，排序 `body` → `house`（1..12）→ `kind`
（映点、对映点），含宫头 1 与 10 的映点。方向点取 `house_cusp_antiscia` 黄经，
返回 `PrimaryDirection*HouseCuspAntiscion`（`body`、`house`、`kind`）与各自 `Set`，
错误前缀含 `to house cusp antiscia`。见
[ADR-0567](adr/0567-western-meridian-topocentric-koch-house-cusp-antiscia-directions.md)。

### 主限：Meridian、Topocentric 与 Koch 十曜至扩展中点

`western::primary_directions_to_extended_midpoints_meridian`、`_topocentric` 与
`_koch`（`western.hpp`，`qizheng_core`）求十曜至 171 对扩展中点（含七赫尔墨斯点的
19 锚点，direct/opposite 共 342 个方向点，黄纬 0）共固定 3420 条主限；排序
`body` → `chart_midpoints_extended` 顺序 → direct/opposite；返回含 `body`、
`first`、`second`、`opposite` 的 `PrimaryDirection*ExtendedMidpoint` 与各自 `Set`，
错误前缀含 `to extended midpoints`。见
[ADR-0568](adr/0568-western-meridian-topocentric-koch-extended-midpoint-directions.md)。

### 主限：Meridian、Topocentric 与 Koch 十曜至六月球虚点

`western::primary_directions_to_lunar_points_meridian`、`_topocentric` 与 `_koch`
（`western.hpp`，`qizheng_core`）按 `(provider, chart, node_model, options)` 求十曜
至六个虚点（北交点、南交点、平莉莉丝、真莉莉丝、平近地点、真近地点）的固定
60 条主限；方向点取 `lunar_point_positions` 黄经（黄纬 0），返回含 `point` 字段与
`node_model` 回显的 `PrimaryDirection*LunarPointSet`，错误前缀含 `to lunar points`。
见 [ADR-0569](adr/0569-western-meridian-topocentric-koch-lunar-point-directions.md)。

### 主限：Meridian、Topocentric 与 Koch 十曜至固定恒星

`western::primary_directions_to_fixed_stars_meridian`、`_topocentric` 与 `_koch`
（`western_stars.hpp`，`qizheng_ephemeris`）按 `(provider, chart, options, star_options)`
求十曜至六十固定恒星的主限：`InMundo` 取恒星视黄经与视黄纬、`InZodiaco` 黄纬置 0，
位置圈几何与 ADR-0551 星体间一致；不可升落或位置圈无定义的恒星/星对被跳过，
返回最多 600 条的 `PrimaryDirection*StarSet`。见
[ADR-0570](adr/0570-western-meridian-topocentric-koch-fixed-star-directions.md)。

### 界限分布（distributions through the bounds）

`western::term_distribution(chart, options)`（声明在 `western.hpp`，位于
`qizheng_core`）按埃及界或托勒密界表（`TermSystem::Egyptian`/`Ptolemaic`）
把从起运黄经开始的黄道区间逐段分配给各段界限主星：

- 起点 `options.origin` 支持上升（默认）、中天或显式黄经；`converse` 选择
  沿黄经增大（默认）或减小方向分布，年龄与 TDB 日期始终向人生未来递增
  （`start_jd_tdb = natal_jd_tdb + start_years * year_days`）；
- 默认 `years_per_degree = 1.0`（1° = 1 岁）、`year_days = 365.2422`、
  `max_years = 80`（有效范围 `(0, 1200]` 岁）；末段在 `max_years` 处截断，
  相邻段首尾严格相接、无重叠无零长段；每段含 `sign_index`、`ruler`、
  `start/end_offset_deg`、`start/end_longitude_deg`、`start/end_years` 与
  `start/end_jd_tdb`；不调用星历、不修改 `Chart`，错误带 `term distribution`
  上下文。见
  [ADR-0554](adr/0554-western-term-distributions.md)。

### 界限绕行（circumambulations through the bounds）

`western::circumambulations(chart, options)`（声明在 `western.hpp`，位于
`qizheng_core`）按主限式周日运动几何计算释放点依次经过 60 段界（埃及界或
托勒密界）边界的时主期间，与纯黄经线性分布的 `term_distribution` 不同：

- 推进坐标 in zodiaco（界边界黄纬取 0）：起点为 `Midheaven` 时取**赤经 RA**
  （按过中天恒星时量度，与地理纬度无关）；起点为 `Ascendant`（默认）或
  `Explicit`（`start_longitude_deg`）时取**斜升 OA**（`RA − asin(tan φ ·
  tan δ)`，对应黄道各度依次升起越过东方地平线的赤道时间），因此同一黄道
  宽度的界段在不同位置对应更多或更少的年数；
- 首段主星取起推点黄经所在界段（左闭右开 `[lo, hi)`）；direct 时各段进入
  边界为段起点 `lo`，`converse = true` 时取段终点 `hi`（保证逆向越过该边界
  后进入黄经减小方向的段），命中后由下一段对应界主星掌权。年龄与日期始终
  向人生未来递增（`years = arc_deg / arc_deg_per_year`）；
- 时间键复用 `PrimaryDirectionTimeKey`（默认 `Ptolemy` 1°/年、`Naibod`
  `360/365.2422`°/年、`Cardan` 59′12″/年），也可由 `arc_deg_per_year`
  自定义覆盖；`year_days` 默认 365.2422，`max_years` 默认 80（范围
  `(0, 1200]`），末段在 `max_years` 处精确截断并反解对应黄经；
- 高纬极圈内不升起的黄道边界不产生独立升起事件而并入相邻区间；起推点在
  斜升模式下须本身可升且纬度在 `(-90, 90)` 内。每段含 `sign_index`、`ruler`、
  `start/end_arc_deg`（累计推进赤道弧，跨圈可大于 360）、`start/end_longitude_deg`、
  `start/end_years` 与 `start/end_jd_tdb`，相邻段严格衔接；不调用星历、不修改
  `Chart`，错误带 `circumambulation` 上下文。见
  [ADR-0560](adr/0560-western-circumambulations-through-bounds.md)。

### 行星入座与留时刻搜索

`western::find_planetary_motion_events(provider, body, start_jd_tdb,
end_jd_tdb, sample_step_days = 0.5)`（`planetary_hours.hpp`，位于
`qizheng_ephemeris`）搜索十曜之一在窗口（跨度 `≤ 800` 天，
`sample_step_days ∈ (0,2]`）内的全部视黄经入座（穿过 `30°` 整数倍边界）
与留（速度过零：留逆由正转负、留顺由负转正）事件，按 `jd_tdb` 升序返回。
采样以 `remainder` 累计连续黄经避免回绕；入座在半开值域 `(min,max]` 内
枚举边界并二分至 `≤ 1e-9` 天；留以 0.06 天中心差分速度二分至 `≤ 1e-9` 天。
返回 `PlanetaryMotionEvent`（`body`/`kind`/`jd_tdb`/`longitude_deg`/
`sign_index`/`direct_motion`/`speed_deg_per_day`）；当前视黄经为回归黄道，
不修改 `Chart`；错误带 `planetary motion events` 上下文。见
[ADR-0553](adr/0553-western-planetary-motion-events.md)。

### 主限时间键：真太阳弧（True Solar Arc in RA）

`western::true_solar_arc_mapping` 与 `true_solar_arc_pair_mapping`（声明在
`western_keys.hpp`，实现属于 `qizheng_ephemeris`）把主限弧按星历中太阳
真实的次限推进运动换算为年龄与日期，不依赖固定度数速率（公开定义参照
Makransky 第 III 章 Placidus' method）：

- 基准为本命 TDB 与太阳本命视赤经 `RA_sun`（`Chart` 重载由太阳黄经/黄纬
  与真黄赤交角求出）；正弧 `A` 目标赤经 `RA_sun + A` 在星历未来求解、
  负弧 `-A` 目标赤经 `RA_sun − A` 在星历过去求解（对应逆向次限太阳），
  求得 `reach_jd_tdb`；`days = |reach − natal|` 为星历天数幅值，
  `years = sign(arc) * days`（1 星历天 = 1 岁，顺正逆负）；
- 事件在人生时间轴上的 TDB 为 `event_jd_tdb = natal_jd_tdb + years *
  year_days`（`year_days` 默认 365.2422），与星历上的 `reach_jd_tdb`
  区分；`target_longitude_deg` 回显 `reach_jd_tdb` 处太阳实际视黄经；
- 求解用“平均运动趋势 + `remainder` 微差”的连续赤经函数二分至
  `≤ 1e-9` 天，支持 `0 ≤ |arc| ≤ 36000` 度；`true_solar_arc_pair_mapping`
  把非负 `direct_arc`/`converse_arc` 分别映射为正年龄 `direct` 与负年龄
  `converse`；非法输入或星历失败返回带 `true solar arc time key` 上下文的
  错误；不修改 `Chart`。见
  [ADR-0552](adr/0552-western-true-solar-arc-key.md)。

### 主限：Meridian、Topocentric 与 Koch 星体间主限

`western::primary_directions_between_bodies_meridian`、
`primary_directions_between_bodies_topocentric` 与
`primary_directions_between_bodies_koch`（声明在 `western.hpp`，位于
`qizheng_core`，不需要星历 provider）分别求十曜有序对（固定 90 条，
按 `kBodyOrder` 先 significator 再 promissor 跳过同星）在这三种体系下
的主限合相弧，复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422
天/年、`InMundo`，可选 `InZodiaco` 将黄纬置 0 且忽略非有限黄纬）：

- 三者共享返回与映射约定：`direct_arc_deg` 与 `converse_arc_deg` 均在
  `[0,360)`（1e-9° 内视为 0），不必互补、不折叠到 `[0,180]`；
  `direct_years` 非负、`converse_years` 非正，符号 TDB 按速率与
  `year_days` 映射；各结构体字段与 `PrimaryDirectionRegiomontanusBetween`/
  `Set` 相同（Set 含 `natal_jd_tdb`/`ramc_deg`/`arc_deg_per_year`/
  `year_days`/`frame`/`directions`）；
- **Meridian（子午法）**：位置圈为时圈（过南北天极），位置即赤经
  `RA`；直接弧 `normalize(RA_p − RA_s)`、逆向弧 `normalize(RA_s − RA_p)`
  （非精确时互补为 360°）；不读取黄纬参与计算（仅校验其有限性）也不做
  半日弧检查，高纬 80° 仍可计算；错误前缀
  `Meridian primary directions between bodies`；
- **Topocentric（可变斜升圈法）**：按日/夜半弧 `DSA = 90° + AD`、
  `NSA = 90° − AD`（`AD = asin(tan φ tan δ)`）与 `H = RAMC − RA`（归一
  到 (-180°,180°]）求 `MD`（地平线上 `|H|`、地平线下 `180°−|H|`）与
  `SA`，位置圈极满足 `tan P_s = sgn · tan φ · (MD_s/SA_s)`（东侧 `sin(RA_s
  − RAMC) ≥ 0` 时 `sgn = +1`，否则 `−1`）；`W_P(x) = normalize(RA_x −
  asin(tan P · tan δ_x))`，直接弧 `normalize(W_{P_s}(promissor) −
  W_{P_s}(significator))`，逆向弧交换角色；需要 `tan φ tan δ ∈ [-1,1]`、
  半弧非退化与所有极下 `tan P · tan δ ∈ [-1,1]`；中天时 `P_s = 0` 退化
  为 RA 差、地平线上东侧时退化为 `OA_p − OA_s`；错误前缀
  `Topocentric primary directions between bodies`；
- **Koch（斜升/斜降圈法）**：位置圈极取 `P_s = φ`（东侧 significator）
  或 `−φ`（西侧），`W_{P_s}(x)` 东侧即斜升 `OA`、西侧即斜降 `OD`；直接弧
  为 `normalize(OA_p − OA_s)`（S 东）或 `normalize(OD_p − OD_s)`（S 西），
  逆向弧按 promissor 所在侧取 `normalize(OA_s − OA_p)` 或
  `normalize(OD_s − OD_p)`；要求每颗星 `tan φ tan δ ∈ [-1,1]`；错误前缀
  `Koch primary directions between bodies`；
- 三者只读十曜黄经/黄纬、本命时刻、GAST、真黄赤交角与地理经纬度，不读取
  宫头、速度、`Chart::aspects` 或 GMST，不修改 `Chart`；公开定义参考
  Makransky《Primary Directions》第 VI/VIII 章，按本仓库向量与球面几何
  自行推导；不含宫头/虚点/恒星/中点等方向点、世俗相位角、其他体系、页面
  或解释文本。应用视图与只读 LAP 状态见 [APP.md](APP.md) 与
  [LAP.md](LAP.md)。见
  [ADR-0551](adr/0551-western-meridian-topocentric-koch-directions.md)。

### 主限：黄道平行/反平行（Ptolemaic 黄道平行族）

`western::primary_directions_zodiacal_parallels(chart, options)` 求十曜
两两之间的黄道平行/反平行主限弧，复用 `PrimaryDirectionOptions`（默认
1°/年、365.2422 天/年、`InMundo`）：

- `PrimaryDirectionParallelKind` 有 `Parallel` 与 `ContraParallel`；
  `primary_direction_parallel_kind_name` 返回“平行”“反平行”，未知枚举
  为空；
- 源星（promissor）赤纬：`InMundo` 用实际视黄经/黄纬求日期真赤道
  赤纬，`InZodiaco` 只用视黄经、黄纬视为 0；`Parallel` 取
  `δ_目标 = +δ_源`，`ContraParallel` 取 `δ_目标 = −δ_源`；
- 等效黄道度数（黄纬 0）满足 `sin δ_目标 = sin ε · sin λ`（ε 为本命
  日期真黄赤交角）：`λ = asin(sin δ_目标 / sin ε)` 与 `180° − λ` 两个
  解（归一到 `[0,360)`，至点处合并），按黄经升序；源星
  `|δ_源| > ε` 时无解，该有序对与类型不输出；
- 弧把等效黄道度数作为受推点，按与 `primary_directions_between_bodies`
  相同的 Placidus 比例半日弧求正逆弧；被推动星与目标点各自求
  `AD = asin(tan φ tan δ)`、半天弧与子午距；
  `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
  `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`，均在
  `[0, 180]`，1e-9° 内视为 0；
- `PrimaryDirectionParallel` 保存 `significator`/`promissor`/`kind`/
  `target_longitude_deg`/`target_declination_deg`/正逆弧/年数/TDB；
  `PrimaryDirectionParallelSet` 保存本命 TDB、`ramc_deg`、时间键选项、
  `frame` 与 `directions`；`directions` 按 `kBodyOrder` 排列
  `significator`、再按 `kBodyOrder` 排列 `promissor` 并跳过同一星体，
  再按 `Parallel`/`ContraParallel`、最后按 `target_longitude_deg` 升序，
  每个有序对与类型最多两条；
- 某等效黄道点在本命纬度不能升落、半天弧退化或子午距越界时该解跳过；
  选项、本命时刻、GAST、地理位置、真黄赤交角、缺曜、必要黄经/黄纬或
  星体作为被推动星候选时的半日弧失败返回带
  `primary directions zodiacal parallels` 上下文的错误；
- 只求黄道平行族（declination-equivalent zodiacal parallel /
  contra-parallel）；不含世界平行（Placidian mundane parallel）、rapt
  parallel、Regiomontanus 等其他体系、恒星或虚点参与、其他时间键、
  解释文本或页面/LAP；不读取宫头/本命上升/中天/速度/`Chart::aspects`/
  GMST，不调用星历、不修改 `Chart`；见
  [ADR-0309](adr/0309-western-primary-direction-zodiacal-parallels.md)。

### 主限：十曜至十二宫头

`western::primary_directions_to_house_cusps(chart, options)` 求十曜到
十二宫头的主限弧，复用 `PrimaryDirectionOptions`（默认 1°/年、
365.2422 天/年、`InMundo`），固定 120 条（十曜按 `kBodyOrder`，每曜
内按宫头编号 1..12）：

- 四角宫头（1 上升、4 天底、7 下降、10 中天）直接取
  `primary_directions(chart, options)` 的对应条目，弧/年数/TDB 一致，
  不读取 `houses` 中这四个宫头的黄经；
- 其余八个宫头（2、3、5、6、8、9、11、12）的黄经取
  `chart.houses.cusp_longitudes_deg[cusp-1]`，黄纬视为 0，按与
  `primary_directions_between_bodies` 相同的 Placidus 比例半日弧求
  `direct_arc_deg`、`converse_arc_deg`；星体坐标按 `options.frame`
  （`InMundo` 实际黄纬、`InZodiaco` 黄纬视为 0）；
- `PrimaryDirectionCusp` 保存 `body`/`cusp`/正逆弧/年数/TDB，
  `PrimaryDirectionCuspSet` 保存本命 TDB、`ramc_deg`、选项、`frame`
  与 `directions`；四角弧在 `[0,360)` 且正逆互补，非角弧在 `[0,180]`；
  1e-9° 内视为 0；
- 八个非角宫头的黄经须有限且其半天弧/子午距可计算；
  `primary_directions` 的前提或升落错误原样带
  `primary directions to house cusps` 上下文返回；四角宫头黄经即使
  非有限也不读取；
- 不包含行星至行星、平行/反平行、其他方向点（恒星、虚点、中点、
  阿拉伯点）、其他时间键、解释文本或页面/LAP；不调用星历、不修改
  `Chart`、既有主限 API、盘种或界面；四角采用角点子法则、非角采用
  比例半日弧子法则，是本仓库显式口径。见
  [ADR-0310](adr/0310-western-primary-direction-house-cusps.md)。

### 主限：十曜至十二宫头（Regiomontanus 极球法）

`western::primary_directions_to_house_cusps_regiomontanus(chart, options)`
求十曜到十二宫头的 Regiomontanus 极球法主限弧，复用
`PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`），
固定 120 条（十曜按 `kBodyOrder`，每曜内按宫头编号 1..12）：

- 四角宫头（1 上升、4 天底、7 下降、10 中天）直接取
  `primary_directions(chart, options)` 的对应条目，不读取 `houses` 中
  这四个宫头的黄经；
- 其余八个宫头（2、3、5、6、8、9、11、12）的黄经取
  `chart.houses.cusp_longitudes_deg[cusp-1]`，黄纬视为 0；以星体为
  significator、宫头为 promissor，两者先各求位置圈带符号极高度
  `P = asin(Q_z/|Q|)` 与斜升坐标
  `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`（极与 Q 的公式见
  “行星至行星（Regiomontanus 极球法）”节），直接弧为
  `normalize(W_{P_body}(cusp) − W_{P_body}(body))`，逆向弧为
  `normalize(W_{P_cusp}(body) − W_{P_cusp}(cusp))`；星体坐标按
  `options.frame`（`InMundo` 实际黄纬、`InZodiaco` 黄纬视为 0），
  宫头始终是黄道上的点；
- `PrimaryDirectionRegiomontanusCusp` 保存 `body`/`cusp`/正逆弧/年数/TDB，
  `PrimaryDirectionRegiomontanusCuspSet` 保存本命 TDB、`ramc_deg`、选项、
  `frame` 与 `directions`；非角弧在 `[0,360)` 且不必互补；四角弧在
  `[0,360)` 且非零时正逆互补；1e-9° 内视为 0；
- 需要 `primary_directions` 的全部前提；八个非角宫头的黄经须有限，
  十曜与宫头的位置圈极及对相关星体/宫头的斜升坐标须有定义，否则返回
  带 `Regiomontanus primary directions to house cusps` 上下文的错误；
  四角宫头黄经即使非有限也不读取；
- 不包含行星至行星、平行/反平行、其他方向点（恒星、虚点、中点、
  阿拉伯点）、其他半日弧体系、其他时间键、解释文本或页面/LAP；不读取
  速度、`Chart::aspects` 或 GMST；不调用星历、不修改 `Chart`、既有主限
  API、盘种或界面。见
  [ADR-0523](adr/0523-western-regiomontanus-house-cusps.md)。

### 主限：Placidian rapt parallel（联合运动）

`western::primary_directions_rapt_parallels(chart, options)` 求十曜两两
之间的 Placidian rapt parallel 主限弧，复用 `PrimaryDirectionOptions`
（默认 1°/年、365.2422 天/年、`InMundo`），固定 90 条：

- `promissor` 是公开公式中 “planet applying to the angle”（被推动/
  接近角点的星），`significator` 是固定参照星；两者互不相同，结果按
  `promissor`（`kBodyOrder`）→`significator`（`kBodyOrder`，跳过同星）
  排列；
- 每星按 `options.frame`（`InMundo` 实际黄纬、`InZodiaco` 黄纬视为 0）
  求 RA/δ、`AD = asin(tan φ tan δ)`、`DSA/NSA`、`H = RAMC − RA`、
  地平线上/下、当前半天弧 `SA_primary`、相反半天弧 `SA_converse`、
  子午距 `MD`（上方 `|H|`、下方 `180° − |H|`）与
  `MD_converse = 180° − MD`；
- 直接弧：两星分处地平线上下时先把 `significator` 的赤经加 180°；
  `ΔRA` 为 `promissor` 赤经与该处理后的最小角距；
  `secondary = ΔRA × SA_primary(prom) / (SA_primary(prom) +
  SA_primary(sig))`；`direct_arc_deg = |MD_prom − secondary|`；
- 逆向弧：`ΔRA' = (RA_sig − RA_prom) mod 360`（不做对宫调整）；
  `secondary' = ΔRA' × SA_converse(prom) / (SA_converse(prom) +
  SA_primary(sig))`；
  `converse_arc_deg = |MD_converse(prom) − secondary'|`；
- 两条弧均在 `[0,180]`，1e-9° 内视为 0；`direct_years` 非负、
  `converse_years` 非正，日期按时间键映射；`PrimaryDirectionRaptParallel`
  保存 `promissor`/`significator`/正逆弧/年数/TDB，
  `PrimaryDirectionRaptParallelSet` 保存本命 TDB、`ramc_deg`、选项、
  `frame` 与 `directions`；
- 要求十曜齐全、本命/地点/GAST/真黄赤交角有效、每星 `tan φ tan δ` 在
  `[-1,1]` 且半天弧/`MD` 有效，错误带
  `primary directions rapt parallels` 上下文；不读取宫头、上升/中天、
  速度、`Chart::aspects` 或 GMST，不调用星历、不修改 `Chart`、既有
  主限 API、盘种或界面；
- 这是两星同时被日周运动推动的 rapt parallel 窄分支，不是赤纬平行/
  反平行（ADR-0309）、世界平行（Placidus mundane parallel）或
  Regiomontanus 等体系；不含其他方向点、其他时间键、解释文本、页面或
  LAP。见 [ADR-0312](adr/0312-western-primary-direction-rapt-parallels.md)。

### 主限：Placidian mundane parallel（世界平行）

`western::primary_directions_mundane_parallels(chart, options)` 求十曜
两两之间的 Placidian mundane parallel（单动点）主限弧，复用
`PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`），
固定 90 条：

- `promissor` 是沿日周运动被推动的星，`significator` 是固定在本命位置
  的参照星；两者互不相同，结果按 `promissor`（`kBodyOrder`）→
  `significator`（`kBodyOrder`，跳过同星）排列；
- 每星按 `options.frame`（`InMundo` 实际黄纬、`InZodiaco` 黄纬视为 0）
  求 RA/δ、`AD = asin(tan φ tan δ)`、`DSA = 90° + AD`、`NSA = 90° − AD`、
  `H = signed(RAMC − RA)`、地平线上/下、子午距 `MD`（上方 `|H|`、
  下方 `180° − |H|`）与当前半天弧 `SA`；
- 归一化带符号子午比例 `f = sign(H) × MD / SA`（地平线上 `MD = |H|`、
  `SA = DSA`，下方 `MD = 180° − |H|`、`SA = NSA`）；`f ∈ [-1,1]`，
  东侧为负、西侧为正，`0` 在子午圈（中天/天底），`±1` 在地平线；
- 目标 `t = −f_significator`，即被推动星到子午圈另一侧的等比例位置；
  一个日周内两个解：`H_upper = t × DSA_promissor`（地平线上）与
  `H_lower = signed(180° − t × NSA_promissor)`（地平线下）；
- 直接弧取沿 `H` 增加方向（日周顺行、星向西移动）到两个解的最小非负
  模 360° 弧；逆向弧取沿 `H` 减少方向到两个解的最小非负模 360° 弧；
  两条弧各在 `[0,360)`，1e-9° 内视为 0；通常至多 180°，仅参照星恰在
  地平线（`|f_significator| = 1`）而两个解合一时，直接或逆向弧可接近
  360°；`direct_years` 非负、`converse_years` 非正，日期按时间键映射；
  `PrimaryDirectionMundaneParallel` 保存 `promissor`/`significator`/
  正逆弧/年数/TDB，`PrimaryDirectionMundaneParallelSet` 保存本命 TDB、
  `ramc_deg`、选项、`frame` 与 `directions`；
- 要求十曜齐全、本命/地点/GAST/真黄赤交角有效、每星 `tan φ tan δ` 在
  `[-1,1]` 且 `DSA/NSA > 1e-9`，错误带
  `primary directions mundane parallels` 上下文；不读取宫头、上升/中天、
  速度、`Chart::aspects` 或 GMST，不调用星历、不修改 `Chart`、既有
  主限 API、盘种或界面；
- 不含世界反平行（mundane contra-parallel，另见 ADR-0415）、rapt
  parallel（ADR-0312）、黄道平行/反平行（ADR-0309）、以地平线为轴的
  平行、Regiomontanus 等
  体系、其他方向点、其他时间键、解释文本、页面或 LAP。见
  [ADR-0313](adr/0313-western-primary-direction-mundane-parallels.md)。

### 主限：Placidian mundane contra-parallel（世界反平行）

`western::primary_directions_mundane_contra_parallels(chart, options)` 求
十曜两两之间的 Placidian mundane contra-parallel 主限弧，复用
`PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`），
固定 90 条：

- 公开 Placidus 定义：两星位于子午圈同侧、地平线异侧，且各自的
  `MD / SA` 比值相等；与 mundane parallel（子午圈异侧、地平线同侧）相对；
  `promissor` 被推动、`significator` 固定，顺序同 mundane parallel；
- 每星按 `options.frame`（`InMundo` 实际黄纬、`InZodiaco` 黄纬视为 0）
  求 RA/δ、`AD = asin(tan φ tan δ)`、`DSA = 90° + AD`、`NSA = 90° − AD`、
  `H = signed(RAMC − RA)`、`MD` 与半天弧 `SA`，以及带符号归一化子午
  比例 `f = sign(H) × MD / SA`（上方 `MD = |H|`、`SA = DSA`；下方
  `MD = 180° − |H|`、`SA = NSA`）；
- 目标 `f_promissor = f_significator`，且位于与参照星相反的地平线侧：
  参照星在上方时取下方解
  `H_target = signed(180° − f_significator × NSA_promissor)`，参照星在
  下方时取上方解 `H_target = f_significator × DSA_promissor`；
- 直接弧为沿 `H` 增加方向到唯一目标的最小非负模 360° 弧，逆向弧为沿
  `H` 减少方向的最小非负模 360° 弧（`[0, 360)`，1e-9° 内视为 0）；
  `direct_years` 非负、`converse_years` 非正，日期按同一时间键映射；
- 校验与错误处理同 mundane parallel（十曜齐全、本命/地点/GAST/真黄赤
  交角有效、每星 `tan φ tan δ` 在 `[-1,1]` 且 `DSA/NSA > 1e-9`），错误
  带 `primary directions mundane contra parallels` 上下文；不读取宫头、
  上升/中天、速度、`Chart::aspects` 或 GMST，不调用星历、不修改
  `Chart`、既有主限 API、盘种或界面；
- 不含 mundane parallel（ADR-0313）、rapt parallel（ADR-0312）、黄道
  平行/反平行（ADR-0309）、Regiomontanus 等其他半日弧体系、其他方向
  点、其他时间键、解释文本、页面或 LAP。见
  [ADR-0415](adr/0415-western-primary-direction-mundane-contra-parallels.md)。

### 主限：十曜至七赫尔墨斯点

`western::primary_directions_to_hermetic_lots(chart, options)` 求十曜
至七赫尔墨斯点（福、精神、爱欲、必然、勇气、胜利、复仇）的主限弧，
复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、
`InMundo`），固定 70 条：

- 方向点取 `hermetic_lots(chart)` 的七个黄经并视为黄纬 0；十曜按
  `options.frame` 取实际视黄纬（`InMundo`）或 0（`InZodiaco`）；
- 与 `PrimaryDirectionCusp` 的非角宫头相同，每颗星与每个点按 Placidus
  比例半日弧求半天弧 `SA` 与子午距 `MD`：
  `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
  `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；
- 结果按 `body`（`kBodyOrder`）→`lot`（`LotKind` 顺序：福、精神、爱欲、
  必然、勇气、胜利、复仇）排列，固定 70 条；两条弧在 `[0,180]`，通常
  不互补，1e-9° 内视为 0；`direct_years` 非负、`converse_years` 非正，
  日期按时间键映射；`PrimaryDirectionLot` 保存 `body`/`lot`/正逆弧/年数/
  TDB，`PrimaryDirectionLotSet` 保存本命 TDB、`ramc_deg`、选项、`frame`
  与 `directions`；
- 校验先调用 `primary_directions(chart, options)`，再调用
  `hermetic_lots(chart)`，二者错误带
  `primary directions to hermetic lots` 上下文返回；十曜与七个点的半日弧
  必须可计算，否则带星名/点名报错；不读取速度、`Chart::aspects` 或
  GMST，不调用星历、不修改 `Chart`、既有主限 API、盘种或界面；
- 不包含恒星、月球交点/莉莉丝/近地点、宿命点/反宿命点/东升点/西降点、
  中点、其他阿拉伯点（177 项全表）、其他方向点（十二宫头与七赫尔墨斯点
  之外）、其他时间键、解释文本、页面或 LAP。见
  [ADR-0314](adr/0314-western-primary-direction-hermetic-lots.md)。

### 主限：十曜至七赫尔墨斯点（Regiomontanus 极球法）

`western::primary_directions_to_hermetic_lots_regiomontanus(chart, options)`
求十曜至七赫尔墨斯点的 Regiomontanus 极球法主限弧，复用
`PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`），
固定 70 条：

- 方向点取 `hermetic_lots(chart)` 的七个黄经并视为黄纬 0；星体为
  significator、点为 promissor；星体坐标按 `options.frame`（`InMundo`
  实际黄纬、`InZodiaco` 黄纬视为 0）；
- 星体与点各自先求位置圈带符号极高度 `P = asin(Q_z/|Q|)` 与斜升坐标
  `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`（公式见
  “行星至行星（Regiomontanus 极球法）”节），直接弧
  `normalize(W_{P_body}(lot) − W_{P_body}(body))`、逆向弧
  `normalize(W_{P_lot}(body) − W_{P_lot}(lot))`；两弧在 `[0,360)` 且
  不必互补；1e-9° 内视为 0；
- `PrimaryDirectionRegiomontanusLot` 保存 `body`/`lot`/正逆弧/年数/TDB；
  `PrimaryDirectionRegiomontanusLotSet` 保存本命 TDB、`ramc_deg`、选项、
  `frame` 与 `directions`；`directions` 按 `kBodyOrder` 排列星体、每个
  星体内按 `LotKind` 顺序排列，固定 70 条；年份与 TDB 映射同既有主限；
- 校验先调用 `primary_directions(chart, options)`，再调用
  `hermetic_lots(chart)`；七点黄经须有限，十曜与七点的位置圈极及对相关
  星体/点的斜升坐标须有定义，否则返回带
  `Regiomontanus primary directions to hermetic lots` 上下文的错误；
- 不读取速度、`Chart::aspects` 或 GMST，不调用星历、不修改 `Chart`、
  既有主限 API、盘种或界面；不包含恒星、虚点、中点、其他阿拉伯点或
  方向点、其他半日弧体系、其他时间键、解释文本、页面或 LAP。见
  [ADR-0525](adr/0525-western-regiomontanus-hermetic-lots.md)。

### 主限：十曜至四辅助点

`western::primary_directions_to_auxiliary_points(chart, options)` 求十曜
至宿命点、反宿命点、东升点与西降点的主限弧，复用
`PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`），
固定 40 条：

- 方向点取 `auxiliary_points(chart)` 的四个黄经并视为黄纬 0；十曜按
  `options.frame` 取实际视黄纬（`InMundo`）或 0（`InZodiaco`）；
- 与 `PrimaryDirectionLot`、非角宫头相同，按 Placidus 比例半日弧：
  `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
  `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；
- 结果按 `body`（`kBodyOrder`）→`point`（`AuxiliaryPointKind` 顺序：
  宿命点、反宿命点、东升点、西降点）排列，固定 40 条；两条弧在
  `[0,180]`，通常不互补，1e-9° 内视为 0；`direct_years` 非负、
  `converse_years` 非正，日期按时间键映射；
  `PrimaryDirectionAuxiliaryPoint` 保存 `body`/`point`/正逆弧/年数/TDB，
  `PrimaryDirectionAuxiliaryPointSet` 保存本命 TDB、`ramc_deg`、选项、
  `frame` 与 `directions`；
- 校验先调用 `primary_directions(chart, options)`，再调用
  `auxiliary_points(chart)`，二者错误带
  `primary directions to auxiliary points` 上下文返回（宿命点在主垂圈
  交点恰落天顶/天底时报错，宫头须有限）；十曜与四个点的半日弧必须可
  计算，否则报错；不读取速度、`Chart::aspects` 或 GMST，不调用星历、
  不修改 `Chart`、既有主限 API、盘种或界面；
- 不包含恒星、月球交点/莉莉丝/近地点、七赫尔墨斯点、中点、其他阿拉伯
  点、其他方向点（四角、十二宫头、七赫尔墨斯点与四辅助点之外）、其他
  时间键、解释文本、页面或 LAP。见
  [ADR-0315](adr/0315-western-primary-direction-auxiliary-points.md)。

### 主限：十曜至四辅助点（Regiomontanus 极球法）

`western::primary_directions_to_auxiliary_points_regiomontanus(chart, options)`
求十曜至宿命点、反宿命点、东升点与西降点的 Regiomontanus 极球法主限弧，
复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`），
固定 40 条：

- 方向点取 `auxiliary_points(chart)` 的四个黄经并视为黄纬 0；星体为
  significator、点为 promissor；星体坐标按 `options.frame`（`InMundo`
  实际黄纬、`InZodiaco` 黄纬视为 0）；
- 星体与点各自先求位置圈带符号极高度 `P = asin(Q_z/|Q|)` 与斜升坐标
  `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`（公式见
  “行星至行星（Regiomontanus 极球法）”节），直接弧
  `normalize(W_{P_body}(point) − W_{P_body}(body))`、逆向弧
  `normalize(W_{P_point}(body) − W_{P_point}(point))`；两弧在 `[0,360)`
  且不必互补；1e-9° 内视为 0；
- `PrimaryDirectionRegiomontanusAuxiliaryPoint` 保存 `body`/`point`/正逆弧/
  年数/TDB；`PrimaryDirectionRegiomontanusAuxiliaryPointSet` 保存本命 TDB、
  `ramc_deg`、选项、`frame` 与 `directions`；`directions` 按 `kBodyOrder`
  排列星体、每个星体内按 `AuxiliaryPointKind` 顺序排列，固定 40 条；年份
  与 TDB 映射同既有主限；
- 校验先调用 `primary_directions(chart, options)`，再调用
  `auxiliary_points(chart)`；四点黄经须有限，十曜与四点的位置圈极及对相关
  星体/点的斜升坐标须有定义，否则返回带
  `Regiomontanus primary directions to auxiliary points` 上下文的错误；
- 不读取速度、`Chart::aspects` 或 GMST，不调用星历、不修改 `Chart`、
  既有主限 API、盘种或界面；不包含其他方向点、其他半日弧体系、其他时间键、
  解释文本、页面或 LAP。见
  [ADR-0526](adr/0526-western-regiomontanus-auxiliary-points.md)。

### 主限：十曜至映点与对映点

`western::primary_directions_to_antiscia(chart, options)` 求十曜至十曜映点
与对映点的主限弧，复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/
年、`InMundo`），固定 200 条：

- 方向点取 `antiscion_positions(chart)` 中十曜的映点
  `normalize(180° − L)` 与对映点 `normalize(360° − L)` 黄经（黄纬视为 0），
  `source` 为映点来源星、`kind` 区分映点/对映点；十曜按 `options.frame` 取
  实际视黄纬（`InMundo`）或 0（`InZodiaco`）；
- 与 `PrimaryDirectionCusp` 的非角宫头、`PrimaryDirectionLot`、
  `PrimaryDirectionAuxiliaryPoint` 相同，按 Placidus 比例半日弧：
  `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
  `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；
- 结果按 `body`（`kBodyOrder`）→`source`（`kBodyOrder`）→`kind`（映点、
  对映点）排列，固定 200 条（10 × 10 × 2，含星体到自身映点/对映点的方向）；
  两条弧在 `[0,180]`，通常不互补，1e-9° 内视为 0；`direct_years` 非负、
  `converse_years` 非正，日期按时间键映射；`PrimaryDirectionAntiscionPoint`
  保存 `body`/`source`/`kind`/正逆弧/年数/TDB，
  `PrimaryDirectionAntiscionPointSet` 保存本命 TDB、`ramc_deg`、选项、
  `frame` 与 `directions`；
- 校验先调用 `primary_directions(chart, options)`，再调用
  `antiscion_positions(chart)`，二者错误带 `primary directions to antiscia`
  上下文返回（需十曜与上升/中天黄经有限、十二宫头有限）；十曜与 20 个方向
  点的半日弧必须可计算，否则带星名报错；不读取速度、`Chart::aspects` 或
  GMST，不调用星历、不修改 `Chart`、既有主限 API、盘种或界面；
- 不包含上升/中天映点、恒星、月球虚点、七赫尔墨斯点、中点、其他阿拉伯点、
  其他方向点（四角、十二宫头、七赫尔墨斯点、四辅助点、六月球虚点、固定
  恒星、中点与映点之外）、其他时间键、解释文本、页面或 LAP。见
  [ADR-0426](adr/0426-western-primary-direction-antiscia.md)。

### 主限：十曜至映点与对映点（Regiomontanus 极球法）

`western::primary_directions_to_antiscia_regiomontanus(chart, options)`
求十曜至十曜映点与对映点的 Regiomontanus 极球法主限弧，复用
`PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`），
固定 200 条：

- 方向点取 `antiscion_positions(chart)` 的十曜映点与对映点黄经（共
  20 个）并视为黄纬 0；星体为 significator、点为 promissor；星体坐标
  按 `options.frame`（`InMundo` 实际黄纬、`InZodiaco` 黄纬视为 0）；
- 星体与点各自先求位置圈带符号极高度 `P = asin(Q_z/|Q|)` 与斜升坐标
  `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`（公式见
  “行星至行星（Regiomontanus 极球法）”节），直接弧
  `normalize(W_{P_body}(point) − W_{P_body}(body))`、逆向弧
  `normalize(W_{P_point}(body) − W_{P_point}(point))`；两弧在 `[0,360)`
  且不必互补；1e-9° 内视为 0；
- `PrimaryDirectionRegiomontanusAntiscionPoint` 保存 `body`/`source`/
  `kind`/正逆弧/年数/TDB；`PrimaryDirectionRegiomontanusAntiscionPointSet`
  保存本命 TDB、`ramc_deg`、选项、`frame` 与 `directions`；`directions`
  按 `kBodyOrder` 排列 body、source，再按映点/对映点顺序排列，固定 200 条
  （含星体到自身映点与对映点）；
- 校验先调用 `primary_directions(chart, options)`，再调用
  `antiscion_positions(chart)`；20 个方向点黄经须有限，十曜与 20 个点的
  位置圈极及对相关星体/点的斜升坐标须有定义，否则返回带
  `Regiomontanus primary directions to antiscia` 上下文的错误；
- 不读取速度、`Chart::aspects` 或 GMST，不调用星历、不修改 `Chart`、
  既有主限 API、盘种或界面；不包含上升/中天映点、恒星、月球虚点、
  七赫尔墨斯点、中点或其他阿拉伯点作为方向点、其他半日弧体系、其他
  时间键、解释文本、页面或 LAP。见
  [ADR-0527](adr/0527-western-regiomontanus-antiscia.md)。

### 主限：十曜至十二宫头映点与对映点

`western::primary_directions_to_house_cusp_antiscia(chart, options)` 求
十曜至十二宫头映点与对映点的主限弧，复用 `PrimaryDirectionOptions`
（默认 1°/年、365.2422 天/年、`InMundo`），固定 240 条：

- 方向点取 `house_cusp_antiscia(chart)` 十二宫头（1..12）的映点与对映点
  黄经（`normalize(180° − L)`/`normalize(360° − L)`），视为黄纬 0；
  `house` 为来源宫头、`kind` 区分映点/对映点；十曜按 `options.frame` 取
  实际视黄纬或 0；
- 与既有非角宫头、辅助点、映点方向点相同，按 Placidus 比例半日弧：
  `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
  `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；
- 结果按 `body`（`kBodyOrder`）→`house`（1..12）→`kind`（映点、对映点）
  排列，固定 240 条（10 × 12 × 2）；两条弧在 `[0,180]`，1e-9° 内视为 0；
  `direct_years` 非负、`converse_years` 非正，日期按时间键映射；
  `PrimaryDirectionHouseCuspAntiscion` 保存 `body`/`house`/`kind`/正逆弧/
  年数/TDB，`PrimaryDirectionHouseCuspAntiscionSet` 保存本命 TDB、
  `ramc_deg`、选项、`frame` 与 `directions`；
- 校验先调用 `primary_directions(chart, options)`，再调用
  `house_cusp_antiscia(chart)`，错误带
  `primary directions to house cusp antiscia` 上下文返回（需十二宫头有限
  并覆盖全部映点/对映点）；十曜与 24 个方向点的半日弧须可计算，否则带
  宫头号报错；不读取速度、`Chart::aspects` 或 GMST，不调用星历、不修改
  `Chart`、既有主限 API、盘种或界面；
- 宫头 1/10 的映点与 `primary_directions_to_antiscia` 的上升/中天映点在
  相同黄经上可能重复，本入口按宫头来源单独报告；不包含宫头直接黄经
  （另见 `primary_directions_to_house_cusps`）、上升/中天映点、恒星、月球
  虚点、七赫尔墨斯点、中点、其他阿拉伯点、其他时间键、解释文本、页面或
  LAP。见
  [ADR-0433](adr/0433-western-primary-direction-house-cusp-antiscia.md)。

### 主限：十曜至十二宫头映点与对映点（Regiomontanus 极球法）

`western::primary_directions_to_house_cusp_antiscia_regiomontanus(chart, options)`
求十曜至十二宫头映点与对映点的 Regiomontanus 极球法主限弧，复用
`PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`），
固定 240 条：

- 方向点取 `house_cusp_antiscia(chart)` 的十二宫头（1..12）映点与对映点
  黄经（共 24 个）并视为黄纬 0；星体为 significator、点为 promissor；
  星体坐标按 `options.frame`（`InMundo` 实际黄纬、`InZodiaco` 黄纬视为 0）；
- 星体与点各自先求位置圈带符号极高度 `P = asin(Q_z/|Q|)` 与斜升坐标
  `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`（公式见
  “行星至行星（Regiomontanus 极球法）”节），直接弧
  `normalize(W_{P_body}(point) − W_{P_body}(body))`、逆向弧
  `normalize(W_{P_point}(body) − W_{P_point}(point))`；两弧在 `[0,360)`
  且不必互补；1e-9° 内视为 0；
- `PrimaryDirectionRegiomontanusHouseCuspAntiscion` 保存 `body`/`house`/
  `kind`/正逆弧/年数/TDB；`PrimaryDirectionRegiomontanusHouseCuspAntiscionSet`
  保存本命 TDB、`ramc_deg`、选项、`frame` 与 `directions`；`directions`
  按 `kBodyOrder` 排列星体、再按宫头 1..12 与映点/对映点顺序排列，固定
  240 条；
- 校验先调用 `primary_directions(chart, options)`，再调用
  `house_cusp_antiscia(chart)`；24 个方向点黄经须有限，十曜与 24 个点的
  位置圈极及对相关星体/点的斜升坐标须有定义，否则返回带
  `Regiomontanus primary directions to house cusp antiscia` 上下文的错误；
- 不读取速度、`Chart::aspects` 或 GMST，不调用星历、不修改 `Chart`、
  既有主限 API、盘种或界面；不包含宫头直接黄经、上升/中天映点、恒星、
  月球虚点、七赫尔墨斯点、中点、其他阿拉伯点、其他半日弧体系、其他
  时间键、解释文本、页面或 LAP。见
  [ADR-0528](adr/0528-western-regiomontanus-house-cusp-antiscia.md)。

### 主限：十曜至六月球虚点

`western::primary_directions_to_lunar_points(provider, chart, node_model,
options)` 求十曜至北交点、南交点、平莉莉丝、真莉莉丝、平近地点与真近
地点的主限弧，复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、
`InMundo`），固定 60 条：

- 方向点取 `lunar_point_positions(provider, chart.request.jd_tdb,
  chart.houses, node_model)` 的六个黄经并视为黄纬 0；星体按
  `options.frame` 取实际视黄纬（`InMundo`）或 0（`InZodiaco`）；
- 与 `PrimaryDirectionLot`、`PrimaryDirectionAuxiliaryPoint`、非角宫头
  相同，按 Placidus 比例半日弧：
  `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
  `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；
- 结果按 `body`（`kBodyOrder`）→`point`（`LunarPointKind` 顺序：北交点、
  南交点、平莉莉丝、真莉莉丝、平近地点、真近地点）排列，固定 60 条；
  两条弧在 `[0,180]`，通常不互补，1e-9° 内视为 0；`direct_years` 非负、
  `converse_years` 非正，日期按时间键映射；`PrimaryDirectionLunarPoint`
  保存 `body`/`point`/正逆弧/年数/TDB，
  `PrimaryDirectionLunarPointSet` 保存本命 TDB、`ramc_deg`、选项、
  `frame`、`node_model` 与 `directions`；
- 校验先调用 `primary_directions(chart, options)`，再调用
  `lunar_point_positions`（交点取法显式由 `node_model` 选择，
  `jd_tdb`/宫头须有效且覆盖六点，provider 在 `jd_tdb` 与 `jd_tdb ± 0.5`
  天须成功返回有限六点黄经）；两类错误带
  `primary directions to lunar points` 上下文返回；十曜与六个点的半日弧
  必须可计算，否则报错；不读取速度、`Chart::aspects` 或 GMST，不修改
  `Chart`、既有主限 API、盘种或界面；本函数只在求虚点位置时调用
  provider，不在函数内做星历归算；
- 不包含恒星、七赫尔墨斯点、四辅助点、中点、其他阿拉伯点、其他方向点
  （四角、十二宫头、七赫尔墨斯点、四辅助点与六月球虚点之外）、其他
  时间键、解释文本、页面或 LAP。见
  [ADR-0316](adr/0316-western-primary-direction-lunar-points.md)。

### 主限：十曜至六月球虚点（Regiomontanus 极球法）

`western::primary_directions_to_lunar_points_regiomontanus(provider, chart,
node_model, options)` 求十曜至六月球虚点的 Regiomontanus 极球法主限弧，复用
`PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`），固定 60 条：

- 方向点取 `lunar_point_positions(provider, chart.request.jd_tdb,
  chart.houses, node_model)` 的六个黄经（北交点、南交点、平莉莉丝、
  真莉莉丝、平近地点、真近地点）并视为黄纬 0；星体为 significator、
  点为 promissor；星体坐标按 `options.frame`（`InMundo` 实际黄纬、
  `InZodiaco` 黄纬视为 0）；
- 星体与点各自先求位置圈带符号极高度 `P = asin(Q_z/|Q|)` 与斜升坐标
  `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`（公式见
  “行星至行星（Regiomontanus 极球法）”节），直接弧
  `normalize(W_{P_body}(point) − W_{P_body}(body))`、逆向弧
  `normalize(W_{P_point}(body) − W_{P_point}(point))`；两弧在 `[0,360)`
  且不必互补；1e-9° 内视为 0；
- `PrimaryDirectionRegiomontanusLunarPoint` 保存 `body`/`point`/正逆弧/
  年数/TDB；`PrimaryDirectionRegiomontanusLunarPointSet` 保存本命 TDB、
  `ramc_deg`、选项、`frame`、`node_model` 与 `directions`；`directions`
  按 `kBodyOrder` 排列星体、再按 `LunarPointKind` 顺序排列，固定 60 条；
- 校验先调用 `primary_directions(chart, options)`，再调用
  `lunar_point_positions`（交点取法由 `node_model` 选择，`jd_tdb`/宫头须
  有效且覆盖六点，provider 在 `jd_tdb` 与 `jd_tdb ± 0.5` 天须成功返回
  有限六点黄经，六点黄经须有限）；十曜与六个点的位置圈极及对相关星体/
  点的斜升坐标须有定义，否则返回带
  `Regiomontanus primary directions to lunar points` 上下文的错误；
- 不读取速度、`Chart::aspects` 或 GMST，不修改 `Chart`、既有主限 API、
  盘种或界面；本函数只在求虚点位置时调用 provider，不在函数内做星历
  归算；不包含恒星、七赫尔墨斯点、四辅助点、中点、其他阿拉伯点、其他
  方向点、其他半日弧体系、其他时间键、解释文本、页面或 LAP。见
  [ADR-0529](adr/0529-western-regiomontanus-lunar-points.md)。

### 主限：十曜至固定恒星

`western::primary_directions_to_fixed_stars(provider, chart, options,
star_options)`（声明在 `western_stars.hpp`，实现属于
`qizheng_ephemeris`）求十曜至六十固定恒星的主限弧，复用
`PrimaryDirectionOptions` 与 `FixedStarPositionOptions`，最多 600 条：

- 恒星位置取 `fixed_star_position(provider, star, chart.request.jd_tdb,
  star_options)`（BSC5 子集，含自行/光行差/岁差章动，`star_options`
  可关闭太阳引力偏折）；`InMundo` 用恒星视黄经与视黄纬，`InZodiaco`
  只用视黄经（黄纬视为 0）；十曜按 `options.frame` 取实际黄纬或 0；
- 与 `PrimaryDirectionLot` 等相同，按 Placidus 比例半日弧：
  `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
  `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；
- 在本命纬度 `tan φ tan δ` 超出 `[-1,1]`、天球极或半天弧退化（不能
  升落）的恒星跳过，不产生条目（例如北京约 40°N 的 Achernar）；
  其余按 `body`（`kBodyOrder`）→`star`（`FixedStar` 目录顺序）排列，
  最多 `10 × 60 = 600` 条；两条弧在 `[0,180]`，通常不互补，1e-9° 内
  视为 0；`direct_years` 非负、`converse_years` 非正，日期按时间键映射；
- 校验先调用 `primary_directions(chart, options)`，再逐颗调用
  `fixed_star_position`，两类错误带 `primary directions to fixed stars`
  上下文返回；十曜半天弧不可计算时带星名报错；不读取速度、
  `Chart::aspects` 或 GMST，不修改 `Chart`、既有主限 API、盘种或界面；
- 不包含中点、其他阿拉伯点、七赫尔墨斯点、四辅助点、交点/莉莉丝/
  近地点作为方向点、其他方向点（四角、十二宫头、七赫尔墨斯点、四辅助
  点、六月球虚点与固定恒星之外）、其他时间键、解释文本、页面或 LAP。
  需要 `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。见
  [ADR-0317](adr/0317-western-primary-direction-fixed-stars.md)。

### 主限：十曜至固定恒星（Regiomontanus 极球法）

`western::primary_directions_to_fixed_stars_regiomontanus(provider, chart,
options, star_options)`（声明在 `western_stars.hpp`，实现属于
`qizheng_ephemeris`）求十曜至六十固定恒星的 Regiomontanus 极球法主限弧，
复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）与
`FixedStarPositionOptions`，最多 600 条：

- 恒星位置取 `fixed_star_position(provider, star, chart.request.jd_tdb,
  star_options)`（BSC5 子集，含自行/光行差/岁差章动，`star_options` 可关闭
  太阳引力偏折）；`InMundo` 用恒星视黄经与视黄纬，`InZodiaco` 只用视黄经
  （黄纬视为 0）；星体为 significator、点为 promissor；星体坐标按
  `options.frame`（`InMundo` 实际黄纬、`InZodiaco` 黄纬视为 0）；
- 星体与点各自先求位置圈带符号极高度 `P = asin(Q_z/|Q|)` 与斜升坐标
  `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`（公式见
  “行星至行星（Regiomontanus 极球法）”节），直接弧
  `normalize(W_{P_body}(point) − W_{P_body}(body))`、逆向弧
  `normalize(W_{P_point}(body) − W_{P_point}(point))`；两弧在 `[0,360)`
  且不必互补；1e-9° 内视为 0；
- 十曜的位置圈极或自身斜升坐标无定义时带星名报错；恒星的位置圈极或自身
  斜升坐标无定义时跳过该恒星，十曜与恒星的交叉斜升坐标无定义时跳过该
  星对，不产生条目；`PrimaryDirectionRegiomontanusStar` 保存
  `body`/`star`/正逆弧/年数/TDB，
  `PrimaryDirectionRegiomontanusStarSet` 保存本命 TDB、`ramc_deg`、选项、
  `frame` 与 `directions`；`directions` 按 `kBodyOrder` 排列星体、再按
  `FixedStar` 目录顺序排列，最多 600 条；
- 校验先调用 `primary_directions(chart, options)`，再逐颗调用
  `fixed_star_position`，错误带
  `Regiomontanus primary directions to fixed stars` 上下文返回；恒星黄经/
  黄纬须有限且在 `[-90,90]`；不读取速度、`Chart::aspects` 或 GMST，不修改
  `Chart`、既有主限 API、盘种或界面；
- 不包含其他方向点、其他半日弧体系、其他时间键、解释文本、页面或 LAP。
  需要 `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。见
  [ADR-0539](adr/0539-western-regiomontanus-fixed-stars.md)。

### 主限：固定恒星至四角点

`western::primary_directions_from_fixed_stars(provider, chart, options,
star_options)`（声明在 `western_stars.hpp`，实现属于
`qizheng_ephemeris`）求六十固定恒星到中天/天底/上升/下降的主限弧，复用
`PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）与
`FixedStarPositionOptions`，最多 240 条：

- 恒星取 `fixed_star_position` 的日期真赤道/真黄道位置；`InMundo` 直接
  使用位置的 `right_ascension_deg`/`declination_deg`，`InZodiaco` 只用
  真黄经、黄纬视为 0 并按本命真黄赤交角换算 RA/δ；
- 由 `AD = asin(tan φ tan δ)`、`OA = RA − AD`、`OD = RA + AD` 求四角弧：
  中天 `RA − RAMC`、天底 `RA − (RAMC + 180°)`、上升
  `OA − (RAMC + 90°)`、下降 `OD − (RAMC + 270°)`，归一到 `[0,360)`，
  `1e-9°` 内视为 0；直接/逆向非精确时互补 360°，年数与符号 TDB 按时间键
  与 `year_days` 映射（与 `primary_directions` 同一几何）；
- 在本命纬度不能升落（`tan φ tan δ` 超出 `[-1,1]`）或天球极/半天弧退化
  的恒星跳过；结果按 `FixedStar` 目录顺序、再目标枚举顺序（中天、天底、
  上升、下降）排列，最多 240 条；`PrimaryDirectionFromStar` 保存
  `star`/`target`/正逆弧/年数/TDB，`PrimaryDirectionFromStarSet` 保存本命
  TDB、`ramc_deg`、选项、`frame` 与 `directions`；
- 只读取本命 TDB、GAST、真黄赤交角、地理经纬度与 `fixed_star_position`，
  不读取十曜、宫头、速度或 `Chart::aspects`，不调用 `primary_directions`，
  不修改 `Chart`；选项、本命 TDB、GAST、交角、地点或恒星坐标非法、
  `fixed_star_position` 失败时带 `primary directions from fixed stars`
  上下文报错；
- 不包含十曜至恒星（另由 `primary_directions_to_fixed_stars` 提供）、
  恒星之间（另由 `primary_directions_between_fixed_stars` 提供）、恒星至
  其他方向点、其他体系、解释文本、页面或 LAP。需要
  `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。见
  [ADR-0458](adr/0458-western-primary-direction-from-fixed-stars.md)。

### 主限：固定恒星之间（Placidus 比例半日弧）

`western::primary_directions_between_fixed_stars(provider, chart, options,
star_options)`（声明在 `western_stars.hpp`，实现属于
`qizheng_ephemeris`）求六十固定恒星两两之间的主限弧，复用
`PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）与
`FixedStarPositionOptions`，最多 3540 条：

- 恒星取 `fixed_star_position`：`InMundo` 直接使用位置的日期真赤道 RA/δ，
  `InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算；
- 按 `AD = asin(tan φ tan δ)` 求日/夜半弧，`H = RAMC − RA` 归一到
  `(-180°, 180°]`；`|H| < DSA` 取地平线上（`SA=DSA`、`MD=|H|`），否则
  地平线下（`SA=NSA`、`MD=180° − |H|`，`|H| = DSA` 按地平线下）；半弧
  `≤ 1e-9` 或非有限、`MD` 超出 `[0, SA]` 1e-9 以上的恒星跳过；
- 对每对有序 `(significator, promissor)`（`significator != promissor`）：
  `direct_arc_deg = |MD_p − SA_p × MD_s / SA_s|`、
  `converse_arc_deg = |MD_s − SA_s × MD_p / SA_p|`；弧在 `[0,180]`、
  `1e-9°` 内视为 0，直接/逆向通常不互补；年数与符号 TDB 按时间键与
  `year_days` 映射；
- 结果按 `FixedStar` 目录顺序先 significator 再 promissor（跳过同一
  恒星），最多 `60 × 59 = 3540` 条；`PrimaryDirectionStarPair` 保存
  `significator`/`promissor`/正逆弧/年数/TDB，
  `PrimaryDirectionStarPairSet` 保存本命 TDB、`ramc_deg`、选项、`frame` 与
  `directions`；
- 只读取本命 TDB、GAST、真黄赤交角、地理经纬度与 `fixed_star_position`，
  不读取十曜、宫头、速度或 `Chart::aspects`，不调用其他主限 API，不修改
  `Chart`；选项、TDB、GAST、交角、地点或恒星坐标非法、
  `fixed_star_position` 失败时带
  `primary directions between fixed stars` 上下文报错；
- 不包含十曜至恒星、恒星至四角点、恒星至其他方向点、其他体系、解释
  文本、页面或 LAP。需要 `Qizheng::Ephemeris`，仅链接 `Qizheng::Core`
  时不可用。见
### 主限：固定恒星之间（Regiomontanus 极球法）

`western::primary_directions_between_fixed_stars_regiomontanus(provider,
chart, options, star_options)`（声明在 `western_stars.hpp`，实现属于
`qizheng_ephemeris`）求六十固定恒星两两之间的 Regiomontanus 极球法主限弧，
复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）与
`FixedStarPositionOptions`，最多 3540 条：

- 两星位置均取 `fixed_star_position(provider, star, chart.request.jd_tdb,
  star_options)`（`InMundo` 视黄经与视黄纬，`InZodiaco` 只用视黄经、黄纬
  视为 0）；significator 与 promissor 均为固定恒星；
- 两星各自先求位置圈带符号极高度 `P = asin(Q_z/|Q|)` 与斜升坐标
  `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`（公式见
  “行星至行星（Regiomontanus 极球法）”节），直接弧
  `normalize(W_{P_significator}(promissor) − W_{P_significator}(significator))`、
  逆向弧
  `normalize(W_{P_promissor}(significator) − W_{P_promissor}(promissor))`；
  两弧在 `[0,360)` 且不必互补；1e-9° 内视为 0；
- 恒星的位置圈极或自身斜升坐标无定义时跳过该恒星，两星交叉斜升坐标无
  定义时跳过该星对；`PrimaryDirectionRegiomontanusStarPair` 保存
  `significator`/`promissor`/正逆弧/年数/TDB，
  `PrimaryDirectionRegiomontanusStarPairSet` 保存本命 TDB、`ramc_deg`、
  选项、`frame` 与 `directions`；`directions` 按 `FixedStar` 目录顺序先
  significator 再 promissor（跳过同一恒星）排列，最多 3540 条；
- 校验先调用 `primary_directions(chart, options)`，再逐颗调用
  `fixed_star_position`，错误带
  `Regiomontanus primary directions between fixed stars` 上下文返回；不读取
  速度、`Chart::aspects` 或 GMST，不修改 `Chart`、既有主限 API、盘种或
  界面；
- 不包含十曜至恒星、恒星至其他方向点、其他半日弧体系、其他时间键、
  解释文本、页面或 LAP。需要 `Qizheng::Ephemeris`，仅链接
  `Qizheng::Core` 时不可用。见
  [ADR-0546](adr/0546-western-regiomontanus-fixed-stars-between.md)。

### 主限：固定恒星至十二宫头

`western::primary_directions_from_fixed_stars_to_house_cusps(provider,
chart, options, star_options)`（声明在 `western_stars.hpp`，实现属于
`qizheng_ephemeris`）求六十固定恒星至十二宫头的主限弧，复用
`PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）与
`FixedStarPositionOptions`，最多 720 条：

- 恒星取 `fixed_star_position`：`InMundo` 直接使用位置的真赤道 RA/δ，
  `InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算；
- 角宫头（1/4/7/10）沿用四角点弧：上升 `OA − (RAMC + 90°)`、天底
  `RA − (RAMC + 180°)`、下降 `OD − (RAMC + 270°)`、中天 `RA − RAMC`，
  归一到 `[0,360)`，`1e-9°` 内视为 0，直接/逆向非精确时互补 360°；
- 其余宫头取 `chart.houses.cusp_longitudes_deg[house-1]`（黄纬视为 0）按
  本命真黄赤交角换算 RA/δ，并按 Placidus 比例半日弧：
  `direct_arc_deg = |MD_宫 − SA_宫 × MD_星 / SA_星|`、
  `converse_arc_deg = |MD_星 − SA_星 × MD_宫 / SA_宫|`，弧在 `[0,180]`、
  `1e-9°` 内视为 0；年数与符号 TDB 按时间键与 `year_days` 映射；
- 在本命纬度不能升落或半天弧/子午距退化的恒星跳过（整颗星不产生 12
  条）；非角宫头黄经非有限或宫头半日弧不能计算时返回
  `primary directions from fixed stars to house cusps` 上下文错误；结果按
  `FixedStar` 目录顺序、每个恒星内宫头 1..12 排列，最多 `60 × 12 = 720`
  条；`PrimaryDirectionStarCusp` 保存 `star`/`house`/正逆弧/年数/TDB，
  `PrimaryDirectionStarCuspSet` 保存本命 TDB、`ramc_deg`、选项、`frame` 与
  `directions`；
- 只读取本命 TDB、GAST、真黄赤交角、地理经纬度、本命宫头与
  `fixed_star_position`，不读取十曜、速度或 `Chart::aspects`，不调用其他
  主限 API；不修改 `Chart`；不包含十曜至恒星/宫头、恒星至四角点、恒星
  之间、其他方向点、其他体系、解释文本、页面或 LAP。需要
  `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。见
### 主限：固定恒星至十二宫头（Regiomontanus 极球法）

`western::primary_directions_from_fixed_stars_to_house_cusps_regiomontanus(
provider, chart, options, star_options)`（声明在 `western_stars.hpp`，实现
属于 `qizheng_ephemeris`）求六十固定恒星至十二宫头的 Regiomontanus 极球法
主限弧，复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、
`InMundo`）与 `FixedStarPositionOptions`，最多 720 条：

- 恒星位置取 `fixed_star_position(provider, star, chart.request.jd_tdb,
  star_options)`（`InMundo` 视黄经与视黄纬，`InZodiaco` 只用视黄经、黄纬
  视为 0），按本命真黄赤交角换算 RA/δ；
- 角宫头（1 上升、4 天底、7 下降、10 中天）沿用固定恒星至四角点公式：
  `AD = asin(tan φ tan δ)`、`OA = RA − AD`、`OD = RA + AD`，上升
  `OA − (RAMC + 90°)`、天底 `RA − (RAMC + 180°)`、下降
  `OD − (RAMC + 270°)`、中天 `RA − RAMC`，归一到 `[0,360)`，直接/逆向
  非精确时互补 360°；
- 其余八个宫头取 `chart.houses.cusp_longitudes_deg[house-1]` 的黄经并视为
  黄纬 0；恒星为 significator、宫头为 promissor，星体与宫头各自先求位置圈
  带符号极高度 `P = asin(Q_z/|Q|)` 与斜升坐标
  `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`（公式见
  “行星至行星（Regiomontanus 极球法）”节），直接弧
  `normalize(W_{P_star}(cusp) − W_{P_star}(star))`、逆向弧
  `normalize(W_{P_cusp}(star) − W_{P_cusp}(cusp))`；两弧在 `[0,360)` 且
  不必互补；1e-9° 内视为 0；
- 恒星的位置圈极、自身斜升坐标或 AD 无定义时跳过该恒星；非角宫头的位置
  圈极或自身斜升坐标无定义时带宫头号报错，非角宫头与恒星的交叉斜升坐标
  无定义时跳过该宫头；`PrimaryDirectionRegiomontanusStarCusp` 保存
  `star`/`house`/正逆弧/年数/TDB，
  `PrimaryDirectionRegiomontanusStarCuspSet` 保存本命 TDB、`ramc_deg`、选项、
  `frame` 与 `directions`；`directions` 按 `FixedStar` 目录顺序排列恒星、
  每个恒星内按宫头 1..12 排列，最多 720 条；
- 校验先调用 `primary_directions(chart, options)`，再逐颗调用
  `fixed_star_position` 并预计算非角宫头数据，错误带
  `Regiomontanus primary directions from fixed stars to house cusps` 上下文
  返回；不读取速度、`Chart::aspects` 或 GMST，不修改 `Chart`、既有主限
  API、盘种或界面；
- 不包含其他方向点、其他半日弧体系、其他时间键、解释文本、页面或 LAP。
  需要 `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。见
  [ADR-0547](adr/0547-western-regiomontanus-fixed-stars-to-house-cusps.md)。

### 主限：固定恒星至七赫尔墨斯点

`western::primary_directions_from_fixed_stars_to_hermetic_lots(provider,
chart, options, star_options)`（声明在 `western_stars.hpp`，实现属于
`qizheng_ephemeris`）求六十固定恒星至七赫尔墨斯点的主限弧，复用
`PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）与
`FixedStarPositionOptions`，最多 420 条：

- 恒星取 `fixed_star_position`：`InMundo` 直接使用位置的真赤道 RA/δ，
  `InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算；方向点取
  `hermetic_lots(chart)` 的七个黄经（黄纬视为 0）；
- 按 `AD = asin(tan φ tan δ)`、日/夜半弧、子午距求 Placidus 比例半日弧：
  `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
  `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`，弧在 `[0,180]`、
  `1e-9°` 内视为 0；年数与符号 TDB 按时间键与 `year_days` 映射；
- 需要 `hermetic_lots` 的全部前提（日、月、水、金、火、木、土七古典、
  上升、宫头、地球定向、地点等）；`hermetic_lots`、选项、TDB、GAST、交角、
  地点、恒星坐标或七点黄经/半日弧非法时带
  `primary directions from fixed stars to hermetic lots` 上下文报错；在本命
  纬度不能升落或半天弧/子午距退化的恒星跳过；
- 结果按 `FixedStar` 目录顺序、每个恒星内按 `LotKind` 顺序（福、精神、
  爱欲、必然、勇气、胜利、复仇）排列，最多 `60 × 7 = 420` 条；
  `PrimaryDirectionStarLot` 保存 `star`/`lot`/正逆弧/年数/TDB，
  `PrimaryDirectionStarLotSet` 保存本命 TDB、`ramc_deg`、选项、`frame` 与
  `directions`；
- 只读取本命 TDB、GAST、真黄赤交角、地理经纬度、七赫尔墨斯点与恒星位置，
  不读取速度或 `Chart::aspects`，不调用其他主限 API，不修改 `Chart`；不含
  十曜至恒星/七点、恒星至四角点/宫头、恒星之间、其他方向点、其他体系、
  解释文本、页面或 LAP。需要 `Qizheng::Ephemeris`，仅链接 `Qizheng::Core`
  时不可用。见
### 主限：固定恒星至七赫尔墨斯点（Regiomontanus 极球法）

`western::primary_directions_from_fixed_stars_to_hermetic_lots_regiomontanus(
provider, chart, options, star_options)`（声明在 `western_stars.hpp`，实现
属于 `qizheng_ephemeris`）求六十固定恒星至七赫尔墨斯点的 Regiomontanus
极球法主限弧，复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、
`InMundo`）与 `FixedStarPositionOptions`，最多 420 条：

- 恒星位置取 `fixed_star_position(provider, star, chart.request.jd_tdb,
  star_options)`（`InMundo` 视黄经与视黄纬，`InZodiaco` 只用视黄经、黄纬
  视为 0）；方向点取 `hermetic_lots(chart)` 的七个黄经并视为黄纬 0；恒星
  为 significator、七点为 promissor；
- 恒星与点各自先求位置圈带符号极高度 `P = asin(Q_z/|Q|)` 与斜升坐标
  `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`（公式见
  “行星至行星（Regiomontanus 极球法）”节），直接弧
  `normalize(W_{P_star}(lot) − W_{P_star}(star))`、逆向弧
  `normalize(W_{P_lot}(star) − W_{P_lot}(lot))`；两弧在 `[0,360)` 且不必
  互补；1e-9° 内视为 0；
- 七点的位置圈极或自身斜升坐标无定义时带点名报错；恒星的位置圈极或自身
  斜升坐标无定义时跳过该恒星，恒星与七点的交叉斜升坐标无定义时跳过该
  星对；`PrimaryDirectionRegiomontanusStarLot` 保存 `star`/`lot`/正逆弧/
  年数/TDB，`PrimaryDirectionRegiomontanusStarLotSet` 保存本命 TDB、
  `ramc_deg`、选项、`frame` 与 `directions`；`directions` 按 `FixedStar`
  目录顺序排列恒星、每个恒星内按 `LotKind` 顺序排列，最多 420 条；
- 校验先调用 `primary_directions(chart, options)`，再调用
  `hermetic_lots(chart)` 并逐颗调用 `fixed_star_position`，错误带
  `Regiomontanus primary directions from fixed stars to hermetic lots`
  上下文返回；不读取速度、`Chart::aspects` 或 GMST，不修改 `Chart`、既有
  主限 API、盘种或界面；
- 不包含其他方向点、其他半日弧体系、其他时间键、解释文本、页面或 LAP。
  需要 `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。见
  [ADR-0540](adr/0540-western-regiomontanus-fixed-stars-to-lots.md)。

### 主限：固定恒星至四辅助点

`western::primary_directions_from_fixed_stars_to_auxiliary_points(provider,
chart, options, star_options)`（声明在 `western_stars.hpp`，实现属于
`qizheng_ephemeris`）求六十固定恒星至四辅助点的主限弧，复用
`PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）与
`FixedStarPositionOptions`，最多 240 条：

- 恒星取 `fixed_star_position`：`InMundo` 直接使用位置的真赤道 RA/δ，
  `InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算；方向点取
  `auxiliary_points(chart)` 的四点黄经（黄纬视为 0）；
- 按 `AD = asin(tan φ tan δ)`、日/夜半弧、子午距求 Placidus 比例半日弧：
  `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
  `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`，弧在 `[0,180]`、
  `1e-9°` 内视为 0；年数与符号 TDB 按时间键与 `year_days` 映射；
- 需要 `auxiliary_points` 的全部前提（GAST、真黄赤交角、地点、宫头等）；
  `auxiliary_points`、选项、TDB、GAST、交角、地点、恒星坐标或辅助点黄经/
  半日弧非法时带
  `primary directions from fixed stars to auxiliary points` 上下文报错；
  在本命纬度不能升落或半天弧/子午距退化的恒星跳过；
- 结果按 `FixedStar` 目录顺序、每个恒星内按 `AuxiliaryPointKind` 顺序
  （宿命点、反宿命点、东升点、西降点）排列，最多 `60 × 4 = 240` 条；
  `PrimaryDirectionStarAuxiliaryPoint` 保存 `star`/`point`/正逆弧/年数/TDB，
  `PrimaryDirectionStarAuxiliaryPointSet` 保存本命 TDB、`ramc_deg`、选项、
  `frame` 与 `directions`；
- 只读取本命 TDB、GAST、真黄赤交角、地理经纬度、四辅助点与恒星位置，不
  读取速度或 `Chart::aspects`，不调用其他主限 API，不修改 `Chart`；不含
  十曜至恒星/辅助点、恒星至四角点/宫头/七赫尔墨斯点、恒星之间、其他方向
  点、其他体系、解释文本、页面或 LAP。需要 `Qizheng::Ephemeris`，仅链接
  `Qizheng::Core` 时不可用。见
  [ADR-0468](adr/0468-western-primary-direction-fixed-stars-to-auxiliary-points.md)。

### 主限：固定恒星至四辅助点（Regiomontanus 极球法）

`western::primary_directions_from_fixed_stars_to_auxiliary_points_regiomontanus(
provider, chart, options, star_options)`（声明在 `western_stars.hpp`，实现
属于 `qizheng_ephemeris`）求六十固定恒星至四辅助点的 Regiomontanus
极球法主限弧，复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、
`InMundo`）与 `FixedStarPositionOptions`，最多 240 条：

- 恒星位置取 `fixed_star_position(provider, star, chart.request.jd_tdb,
  star_options)`（`InMundo` 视黄经与视黄纬，`InZodiaco` 只用视黄经、黄纬
  视为 0）；方向点取 `auxiliary_points(chart)` 的四个黄经（宿命点、
  反宿命点、东升点、西降点）并视为黄纬 0；恒星为 significator、辅助点为
  promissor；
- 恒星与点各自先求位置圈带符号极高度 `P = asin(Q_z/|Q|)` 与斜升坐标
  `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`（公式见
  “行星至行星（Regiomontanus 极球法）”节），直接弧
  `normalize(W_{P_star}(point) − W_{P_star}(star))`、逆向弧
  `normalize(W_{P_point}(star) − W_{P_point}(point))`；两弧在 `[0,360)`
  且不必互补；1e-9° 内视为 0；
- 辅助点的位置圈极或自身斜升坐标无定义时带点名报错；恒星的位置圈极或
  自身斜升坐标无定义时跳过该恒星，恒星与辅助点的交叉斜升坐标无定义时
  跳过该星对；`PrimaryDirectionRegiomontanusStarAuxiliaryPoint` 保存
  `star`/`point`/正逆弧/年数/TDB，
  `PrimaryDirectionRegiomontanusStarAuxiliaryPointSet` 保存本命 TDB、
  `ramc_deg`、选项、`frame` 与 `directions`；`directions` 按 `FixedStar`
  目录顺序排列恒星、每个恒星内按 `AuxiliaryPointKind` 顺序排列，最多
  240 条；
- 校验先调用 `primary_directions(chart, options)`，再调用
  `auxiliary_points(chart)` 并逐颗调用 `fixed_star_position`，错误带
  `Regiomontanus primary directions from fixed stars to auxiliary points`
  上下文返回；不读取速度、`Chart::aspects` 或 GMST，不修改 `Chart`、既有
  主限 API、盘种或界面；
- 不包含其他方向点、其他半日弧体系、其他时间键、解释文本、页面或 LAP。
  需要 `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。见
  [ADR-0541](adr/0541-western-regiomontanus-fixed-stars-to-auxiliary-points.md)。

### 主限：固定恒星至本命中点

`western::primary_directions_from_fixed_stars_to_midpoints(provider, chart,
options, star_options)`（声明在 `western_stars.hpp`，实现属于
`qizheng_ephemeris`）求六十固定恒星至本命中点（含对点）的主限弧，复用
`PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）与
`FixedStarPositionOptions`，最多 7920 条：

- 恒星取 `fixed_star_position`：`InMundo` 直接使用位置的真赤道 RA/δ，
  `InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算；方向点取
  `chart_midpoints(chart)` 的 `direct_longitude_deg`（`opposite=false`）与
  `opposite_longitude_deg`（`opposite=true`），黄纬均视为 0；
- 按 Placidus 比例半日弧：`direct_arc_deg = |MD_点 − SA_点 × MD_星 /
  SA_星|`、`converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`，弧在
  `[0,180]`、`1e-9°` 内视为 0；年数与符号 TDB 按时间键与 `year_days` 映射；
- 需要 `chart_midpoints` 的全部前提（十曜与上升/中天黄经有限、宫头覆盖全部
  132 个中点极点）与恒星位置前提；错误带
  `primary directions from fixed stars to midpoints` 上下文；在本命纬度不能
  升落或半天弧/子午距退化的恒星跳过；
- 结果按 `FixedStar` 目录顺序、每个恒星内按中点对顺序（`first <
  second`）、每对先 `direct` 后 `opposite` 排列，最多 `60 × 66 × 2 =
  7920` 条；`PrimaryDirectionStarMidpoint` 保存 `star`/`first`/`second`/
  `opposite`/正逆弧/年数/TDB，`PrimaryDirectionStarMidpointSet` 保存本命
  TDB、`ramc_deg`、选项、`frame` 与 `directions`；
- 只读取本命 TDB、GAST、真黄赤交角、地理经纬度、本命中点与恒星位置，不
  读取速度或 `Chart::aspects`，不调用其他主限 API，不修改 `Chart`；不含
  十曜至恒星/中点、恒星的其余方向点、其他体系、解释文本、页面或 LAP。
  需要 `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。见
### 主限：固定恒星至本命中点（Regiomontanus 极球法）

`western::primary_directions_from_fixed_stars_to_midpoints_regiomontanus(
provider, chart, options, star_options)`（声明在 `western_stars.hpp`，实现
属于 `qizheng_ephemeris`）求六十固定恒星至本命中点的 Regiomontanus 极球法
主限弧，复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、
`InMundo`）与 `FixedStarPositionOptions`，最多 7920 条：

- 恒星位置取 `fixed_star_position(provider, star, chart.request.jd_tdb,
  star_options)`（`InMundo` 视黄经与视黄纬，`InZodiaco` 只用视黄经、黄纬
  视为 0）；方向点取 `chart_midpoints(chart)` 的 66 对中点
  `direct_longitude_deg`（`opposite=false`）与 `opposite_longitude_deg`
  （`opposite=true`）并视为黄纬 0；恒星为 significator、中点方向点为
  promissor；
- 恒星与点各自先求位置圈带符号极高度 `P = asin(Q_z/|Q|)` 与斜升坐标
  `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`（公式见
  “行星至行星（Regiomontanus 极球法）”节），直接弧
  `normalize(W_{P_star}(point) − W_{P_star}(star))`、逆向弧
  `normalize(W_{P_point}(star) − W_{P_point}(point))`；两弧在 `[0,360)`
  且不必互补；1e-9° 内视为 0；
- 中点方向点的位置圈极或自身斜升坐标无定义时带锚点对报错；恒星的位置圈
  极或自身斜升坐标无定义时跳过该恒星，恒星与方向的交叉斜升坐标无定义时
  跳过该星对；`PrimaryDirectionRegiomontanusStarMidpoint` 保存 `star`/
  `first`/`second`/`opposite`/正逆弧/年数/TDB，
  `PrimaryDirectionRegiomontanusStarMidpointSet` 保存本命 TDB、`ramc_deg`、
  选项、`frame` 与 `directions`；`directions` 按 `FixedStar` 目录顺序排列
  恒星、每个恒星内按 `chart_midpoints` 的中点对顺序（`first < second`）与
  极点（direct、opposite）排列，最多 7920 条；
- 校验先调用 `primary_directions(chart, options)`，再调用
  `chart_midpoints(chart)` 并逐颗调用 `fixed_star_position`，错误带
  `Regiomontanus primary directions from fixed stars to midpoints` 上下文
  返回；不读取速度、`Chart::aspects` 或 GMST，不修改 `Chart`、既有主限
  API、盘种或界面；
- 不包含扩展中点、其他方向点、其他半日弧体系、其他时间键、解释文本、
  页面或 LAP。需要 `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。
  见
  [ADR-0545](adr/0545-western-regiomontanus-fixed-stars-to-midpoints.md)。

### 主限：固定恒星至映点与对映点

`western::primary_directions_from_fixed_stars_to_antiscia(provider, chart,
options, star_options)`（声明在 `western_stars.hpp`，实现属于
`qizheng_ephemeris`）求六十固定恒星至十曜映点与对映点（含对点）的主限弧，
复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）与
`FixedStarPositionOptions`，最多 1200 条：

- 恒星取 `fixed_star_position`：`InMundo` 直接使用位置的真赤道 RA/δ，
  `InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算；方向点取
  `antiscion_positions(chart)` 中十曜的 `antiscion_longitude_deg` 与
  `contra_antiscion_longitude_deg`（黄纬视为 0），不含上升/中天映点；
- 按 Placidus 比例半日弧：`direct_arc_deg = |MD_点 − SA_点 × MD_星 /
  SA_星|`、`converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`，弧在
  `[0,180]`、`1e-9°` 内视为 0；年数与符号 TDB 按时间键与 `year_days` 映射；
- 需要 `antiscion_positions` 的全部前提（十曜与上升/中天黄经有限、宫头覆盖
  映点与对映点）与恒星位置前提；错误带
  `primary directions from fixed stars to antiscia` 上下文；在本命纬度不能
  升落或半天弧/子午距退化的恒星跳过；
- 结果按 `FixedStar` 目录顺序、每个恒星内按 `source`（`kBodyOrder`）、
  `kind`（映点、对映点）排列，最多 `60 × 10 × 2 = 1200` 条；
  `PrimaryDirectionStarAntiscion` 保存 `star`/`source`/`kind`/正逆弧/年数/
  TDB，`PrimaryDirectionStarAntiscionSet` 保存本命 TDB、`ramc_deg`、选项、
  `frame` 与 `directions`；
- 只读取本命 TDB、GAST、真黄赤交角、地理经纬度、十曜映点与恒星位置，不
  读取十曜黄纬或速度（`antiscion_positions` 所需黄经与宫头除外），不修改
  `Chart`；不含上升/中天或宫头映点、十曜至恒星/映点、恒星至四角点/宫头/
  七赫尔墨斯点/四辅助点/中点、恒星之间、其他方向点、解释文本、页面或
  LAP。需要 `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。见
### 主限：固定恒星至映点与对映点（Regiomontanus 极球法）

`western::primary_directions_from_fixed_stars_to_antiscia_regiomontanus(
provider, chart, options, star_options)`（声明在 `western_stars.hpp`，实现
属于 `qizheng_ephemeris`）求六十固定恒星至十曜映点与对映点的
Regiomontanus 极球法主限弧，复用 `PrimaryDirectionOptions`（默认 1°/年、
365.2422 天/年、`InMundo`）与 `FixedStarPositionOptions`，最多 1200 条：

- 恒星位置取 `fixed_star_position(provider, star, chart.request.jd_tdb,
  star_options)`（`InMundo` 视黄经与视黄纬，`InZodiaco` 只用视黄经、黄纬
  视为 0）；方向点取 `antiscion_positions(chart)` 中十曜的
  `antiscion_longitude_deg` 与 `contra_antiscion_longitude_deg`（黄纬视为
  0），不含上升/中天映点；恒星为 significator、映点/对映点为 promissor；
- 恒星与点各自先求位置圈带符号极高度 `P = asin(Q_z/|Q|)` 与斜升坐标
  `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`（公式见
  “行星至行星（Regiomontanus 极球法）”节），直接弧
  `normalize(W_{P_star}(point) − W_{P_star}(star))`、逆向弧
  `normalize(W_{P_point}(star) − W_{P_point}(point))`；两弧在 `[0,360)`
  且不必互补；1e-9° 内视为 0；
- 映点/对映点的位置圈极或自身斜升坐标无定义时带来源与类型报错；恒星的
  位置圈极或自身斜升坐标无定义时跳过该恒星，恒星与映点的交叉斜升坐标
  无定义时跳过该星对；`PrimaryDirectionRegiomontanusStarAntiscion` 保存
  `star`/`source`/`kind`/正逆弧/年数/TDB，
  `PrimaryDirectionRegiomontanusStarAntiscionSet` 保存本命 TDB、`ramc_deg`、
  选项、`frame` 与 `directions`；`directions` 按 `FixedStar` 目录顺序排列
  恒星、每个恒星内按 `source`（`kBodyOrder`）、`kind`（映点、对映点）
  排列，最多 1200 条；
- 校验先调用 `primary_directions(chart, options)`，再调用
  `antiscion_positions(chart)` 并逐颗调用 `fixed_star_position`，错误带
  `Regiomontanus primary directions from fixed stars to antiscia` 上下文
  返回；不读取速度、`Chart::aspects` 或 GMST，不修改 `Chart`、既有主限
  API、盘种或界面；
- 不包含上升/中天或宫头映点、其他方向点、其他半日弧体系、其他时间键、
  解释文本、页面或 LAP。需要 `Qizheng::Ephemeris`，仅链接
  `Qizheng::Core` 时不可用。见
  [ADR-0542](adr/0542-western-regiomontanus-fixed-stars-to-antiscia.md)。

### 主限：固定恒星至十二宫头映点与对映点

`western::primary_directions_from_fixed_stars_to_house_cusp_antiscia(provider,
chart, options, star_options)`（声明在 `western_stars.hpp`，实现属于
`qizheng_ephemeris`）求六十固定恒星至十二宫头映点与对映点（含对点）的
主限弧，复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、
`InMundo`）与 `FixedStarPositionOptions`，最多 1440 条：

- 恒星取 `fixed_star_position`：`InMundo` 直接使用位置的真赤道 RA/δ，
  `InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算；方向点取
  `house_cusp_antiscia(chart)` 的 `antiscion_longitude_deg` 与
  `contra_antiscion_longitude_deg`（黄纬视为 0）；
- 按 Placidus 比例半日弧：`direct_arc_deg = |MD_点 − SA_点 × MD_星 /
  SA_星|`、`converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`，弧在
  `[0,180]`、`1e-9°` 内视为 0；年数与符号 TDB 按时间键与 `year_days` 映射；
- 需要 `house_cusp_antiscia` 的全部前提（十二宫头有限并覆盖全部映点与
  对映点）与恒星位置前提；错误带
  `primary directions from fixed stars to house cusp antiscia` 上下文；
  在本命纬度不能升落或半天弧/子午距退化的恒星跳过；
- 结果按 `FixedStar` 目录顺序、每个恒星内按 `house`（1..12）、`kind`
  （映点、对映点）排列，最多 `60 × 12 × 2 = 1440` 条；
  `PrimaryDirectionStarHouseCuspAntiscion` 保存 `star`/`house`/`kind`/
  正逆弧/年数/TDB，`PrimaryDirectionStarHouseCuspAntiscionSet` 保存本命
  TDB、`ramc_deg`、选项、`frame` 与 `directions`；
- 只读取本命 TDB、GAST、真黄赤交角、地理经纬度、宫头映点与恒星位置，不
  读取十曜黄纬或速度（`house_cusp_antiscia` 所需的宫头除外），不修改
  `Chart`；不含十曜至恒星/宫头映点、恒星至四角点/宫头/七赫尔墨斯点/
  四辅助点/中点/十曜映点、恒星之间、其他方向点、解释文本、页面或 LAP。
  需要 `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。见
### 主限：固定恒星至十二宫头映点与对映点（Regiomontanus 极球法）

`western::primary_directions_from_fixed_stars_to_house_cusp_antiscia_regiomontanus(
provider, chart, options, star_options)`（声明在 `western_stars.hpp`，实现
属于 `qizheng_ephemeris`）求六十固定恒星至十二宫头映点与对映点的
Regiomontanus 极球法主限弧，复用 `PrimaryDirectionOptions`（默认 1°/年、
365.2422 天/年、`InMundo`）与 `FixedStarPositionOptions`，最多 1440 条：

- 恒星位置取 `fixed_star_position(provider, star, chart.request.jd_tdb,
  star_options)`（`InMundo` 视黄经与视黄纬，`InZodiaco` 只用视黄经、黄纬
  视为 0）；方向点取 `house_cusp_antiscia(chart)` 的十二宫头（1..12）映点
  与对映点黄经并视为黄纬 0；恒星为 significator、宫头映点/对映点为
  promissor；
- 恒星与点各自先求位置圈带符号极高度 `P = asin(Q_z/|Q|)` 与斜升坐标
  `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`（公式见
  “行星至行星（Regiomontanus 极球法）”节），直接弧
  `normalize(W_{P_star}(point) − W_{P_star}(star))`、逆向弧
  `normalize(W_{P_point}(star) − W_{P_point}(point))`；两弧在 `[0,360)`
  且不必互补；1e-9° 内视为 0；
- 宫头映点/对映点的位置圈极或自身斜升坐标无定义时带宫头号报错；恒星的
  位置圈极或自身斜升坐标无定义时跳过该恒星，恒星与方向的交叉斜升坐标
  无定义时跳过该星对；
  `PrimaryDirectionRegiomontanusStarHouseCuspAntiscion` 保存 `star`/
  `house`/`kind`/正逆弧/年数/TDB，
  `PrimaryDirectionRegiomontanusStarHouseCuspAntiscionSet` 保存本命 TDB、
  `ramc_deg`、选项、`frame` 与 `directions`；`directions` 按 `FixedStar`
  目录顺序排列恒星、每个恒星内按 `house`（1..12）、`kind`（映点、对映点）
  排列，最多 1440 条；
- 校验先调用 `primary_directions(chart, options)`，再调用
  `house_cusp_antiscia(chart)` 并逐颗调用 `fixed_star_position`，错误带
  `Regiomontanus primary directions from fixed stars to house cusp antiscia`
  上下文返回；不读取速度、`Chart::aspects` 或 GMST，不修改 `Chart`、既有
  主限 API、盘种或界面；
- 不包含其他方向点、其他半日弧体系、其他时间键、解释文本、页面或 LAP。
  需要 `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。见
  [ADR-0543](adr/0543-western-regiomontanus-fixed-stars-to-house-cusp-antiscia.md)。

### 主限：固定恒星至六月球虚点

`western::primary_directions_from_fixed_stars_to_lunar_points(provider,
chart, node_model, options, star_options)`（声明在 `western_stars.hpp`，
实现属于 `qizheng_ephemeris`）求六十固定恒星至六月球虚点（北/南交点、
平/真莉莉丝、平/真近地点）的主限弧，复用 `PrimaryDirectionOptions`
（默认 1°/年、365.2422 天/年、`InMundo`）与 `FixedStarPositionOptions`，
最多 360 条：

- 恒星取 `fixed_star_position`：`InMundo` 直接使用位置的真赤道 RA/δ，
  `InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算；方向点取
  `lunar_point_positions(provider, chart.request.jd_tdb, chart.houses,
  node_model)` 的六个黄经（黄纬视为 0），`node_model` 显式选择真/平交点；
- 按 Placidus 比例半日弧：`direct_arc_deg = |MD_点 − SA_点 × MD_星 /
  SA_星|`、`converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`，弧在
  `[0,180]`、`1e-9°` 内视为 0；年数与符号 TDB 按时间键与 `year_days` 映射；
- 需要 `lunar_point_positions` 的全部前提（provider 在 TDB 与 TDB ± 0.5
  天三次调用、六点黄经有限、宫头覆盖六点、`node_model` 合法）与恒星位置
  前提；错误带 `primary directions from fixed stars to lunar points` 上下文；
  在本命纬度不能升落或半天弧/子午距退化的恒星跳过；
- 结果按 `FixedStar` 目录顺序、每个恒星内按 `LunarPointKind` 顺序排列，
  最多 `60 × 6 = 360` 条；`PrimaryDirectionStarLunarPoint` 保存
  `star`/`point`/正逆弧/年数/TDB，`PrimaryDirectionStarLunarPointSet` 保存
  本命 TDB、`ramc_deg`、选项、`frame`、`node_model` 与 `directions`；
- 只读取本命 TDB、GAST、真黄赤交角、地理经纬度、六月球虚点与恒星位置，不
  读取十曜黄纬或速度，不修改 `Chart`；不含十曜至恒星/虚点、恒星至四角点/
  宫头/七赫尔墨斯点/四辅助点/中点/十曜映点/宫头映点、恒星之间、其他方向
  点、解释文本、页面或 LAP。需要 `Qizheng::Ephemeris`，仅链接
  `Qizheng::Core` 时不可用。见
### 主限：固定恒星至六月球虚点（Regiomontanus 极球法）

`western::primary_directions_from_fixed_stars_to_lunar_points_regiomontanus(
provider, chart, node_model, options, star_options)`（声明在
`western_stars.hpp`，实现属于 `qizheng_ephemeris`）求六十固定恒星至六月球
虚点的 Regiomontanus 极球法主限弧，复用 `PrimaryDirectionOptions`（默认
1°/年、365.2422 天/年、`InMundo`）与 `FixedStarPositionOptions`，最多
360 条：

- 恒星位置取 `fixed_star_position(provider, star, chart.request.jd_tdb,
  star_options)`（`InMundo` 视黄经与视黄纬，`InZodiaco` 只用视黄经、黄纬
  视为 0）；方向点取 `lunar_point_positions(provider,
  chart.request.jd_tdb, chart.houses, node_model)` 的六个黄经（北交点、
  南交点、平莉莉丝、真莉莉丝、平近地点、真近地点）并视为黄纬 0；
  `node_model` 显式选择真/平交点；恒星为 significator、虚点为 promissor；
- 恒星与点各自先求位置圈带符号极高度 `P = asin(Q_z/|Q|)` 与斜升坐标
  `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`（公式见
  “行星至行星（Regiomontanus 极球法）”节），直接弧
  `normalize(W_{P_star}(point) − W_{P_star}(star))`、逆向弧
  `normalize(W_{P_point}(star) − W_{P_point}(point))`；两弧在 `[0,360)`
  且不必互补；1e-9° 内视为 0；
- 虚点的位置圈极或自身斜升坐标无定义时带点名报错；恒星的位置圈极或自身
  斜升坐标无定义时跳过该恒星，恒星与虚点的交叉斜升坐标无定义时跳过该
  星对；`PrimaryDirectionRegiomontanusStarLunarPoint` 保存
  `star`/`point`/正逆弧/年数/TDB，
  `PrimaryDirectionRegiomontanusStarLunarPointSet` 保存本命 TDB、
  `ramc_deg`、选项、`frame`、`node_model` 与 `directions`；`directions`
  按 `FixedStar` 目录顺序排列恒星、每个恒星内按 `LunarPointKind` 顺序
  排列，最多 360 条；
- 校验先调用 `primary_directions(chart, options)`，再调用
  `lunar_point_positions` 并逐颗调用 `fixed_star_position`，错误带
  `Regiomontanus primary directions from fixed stars to lunar points` 上下文
  返回；不读取速度、`Chart::aspects` 或 GMST，不修改 `Chart`、既有主限
  API、盘种或界面；
- 不包含其他方向点、其他半日弧体系、其他时间键、解释文本、页面或 LAP。
  需要 `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。见
  [ADR-0544](adr/0544-western-regiomontanus-fixed-stars-to-lunar-points.md)。

### 主限：十曜至本命中点（含对点）

`western::primary_directions_to_midpoints(chart, options)` 求十曜至
本命 66 对中点（含对点）的主限弧，复用 `PrimaryDirectionOptions`
（默认 1°/年、365.2422 天/年、`InMundo`），固定 1320 条：

- 方向点取 `chart_midpoints(chart)` 的 66 对中点，每对取
  `direct_longitude_deg`（`opposite=false`）与
  `opposite_longitude_deg`（`opposite=true`），均视为黄纬 0；十曜按
  `options.frame` 取实际视黄纬（`InMundo`）或 0（`InZodiaco`）；
- 与 `PrimaryDirectionLot` 等相同，按 Placidus 比例半日弧：
  `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
  `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；
- 结果按 `body`（`kBodyOrder`）→ 中点对（`chart_midpoints` 顺序，
  `first < second`）→ 极点（direct、opposite）排列，固定
  `10 × 66 × 2 = 1320` 条；两条弧在 `[0,180]`，通常不互补，1e-9° 内
  视为 0；`direct_years` 非负、`converse_years` 非正，日期按时间键映射；
  `PrimaryDirectionMidpoint` 保存 `body`/`first`/`second`/`opposite`/
  正逆弧/年数/TDB，`PrimaryDirectionMidpointSet` 保存本命 TDB、
  `ramc_deg`、选项、`frame` 与 `directions`；
- 校验先调用 `primary_directions(chart, options)`，再调用
  `chart_midpoints(chart)`，二者错误带
  `primary directions to midpoints` 上下文返回（十曜黄经、上升/中天与
  宫头须有限且宫头覆盖全部 132 个中点极点）；十曜与 132 个方向点的
  半天弧必须可计算，否则报错；不读取速度、`Chart::aspects` 或 GMST，
  不调用星历、不修改 `Chart`、既有主限 API、盘种或界面；
- 不包含扩展中点（含七赫尔墨斯点的 171 对，另由 ADR-0321 的
  `primary_directions_to_extended_midpoints` 提供）、恒星、七赫尔墨斯点、
  四辅助点、月球虚点、其他阿拉伯点、其他方向点（四角、十二宫头、七赫
  尔墨斯点、四辅助点、六月球虚点、六十固定恒星与 66 对本命中点之外）、
  其他时间键、解释文本、页面或 LAP。见
  [ADR-0318](adr/0318-western-primary-direction-midpoints.md)。

### 主限：十曜至本命中点（含对点）（Regiomontanus 极球法）

`western::primary_directions_to_midpoints_regiomontanus(chart, options)` 求
十曜至本命中点（含对点）的 Regiomontanus 极球法主限弧，复用
`PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`），固定
1320 条：

- 方向点取 `chart_midpoints(chart)` 的 66 对中点，每对取
  `direct_longitude_deg`（`opposite=false`）与
  `opposite_longitude_deg`（`opposite=true`），均视为黄纬 0；星体为
  significator、点为 promissor；星体坐标按 `options.frame`（`InMundo`
  实际黄纬、`InZodiaco` 黄纬视为 0）；
- 星体与点各自先求位置圈带符号极高度 `P = asin(Q_z/|Q|)` 与斜升坐标
  `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`（公式见
  “行星至行星（Regiomontanus 极球法）”节），直接弧
  `normalize(W_{P_body}(point) − W_{P_body}(body))`、逆向弧
  `normalize(W_{P_point}(body) − W_{P_point}(point))`；两弧在 `[0,360)`
  且不必互补；1e-9° 内视为 0；
- `PrimaryDirectionRegiomontanusMidpoint` 保存 `body`/`first`/`second`/
  `opposite`/正逆弧/年数/TDB；
  `PrimaryDirectionRegiomontanusMidpointSet` 保存本命 TDB、`ramc_deg`、
  选项、`frame` 与 `directions`；`directions` 按 `kBodyOrder` 排列星体、
  再按 `chart_midpoints` 的中点对顺序（`first < second`）与极点
  （direct、opposite）排列，固定 1320 条；
- 校验先调用 `primary_directions(chart, options)`，再调用
  `chart_midpoints(chart)`；132 个方向点黄经须有限，十曜与 132 个点的
  位置圈极及对相关星体/点的斜升坐标须有定义，否则返回带
  `Regiomontanus primary directions to midpoints` 上下文的错误；
- 不读取速度、`Chart::aspects` 或 GMST，不调用星历、不修改 `Chart`、
  既有主限 API、盘种或界面；不包含扩展中点（含七赫尔墨斯点的 171 对）、
  恒星、七赫尔墨斯点、四辅助点、月球虚点、其他阿拉伯点、其他方向点、
  其他半日弧体系、其他时间键、解释文本、页面或 LAP。见
  [ADR-0530](adr/0530-western-regiomontanus-midpoints.md)。

### 主限：十曜至扩展中点（含七赫尔墨斯点）

`western::primary_directions_to_extended_midpoints(chart, options)` 求
十曜至含七赫尔墨斯点的扩展中点（19 锚点 171 对，含对点）的主限弧，
复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、
`InMundo`），固定 3420 条：

- 方向点取 `chart_midpoints_extended(chart)` 的 171 对中点，每对取
  `direct_longitude_deg`（`opposite=false`）与
  `opposite_longitude_deg`（`opposite=true`），均视为黄纬 0；锚点为
  `ExtendedMidpointAnchor`（十曜、上升、中天与七个赫尔墨斯点）；十曜按
  `options.frame` 取实际视黄纬（`InMundo`）或 0（`InZodiaco`）；
- 与 `PrimaryDirectionMidpoint` 相同，按 Placidus 比例半日弧：
  `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
  `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；
- 结果按 `body`（`kBodyOrder`）→ 扩展中点对
  （`chart_midpoints_extended` 顺序，`first < second`）→ 极点
  （direct、opposite）排列，固定 `10 × 171 × 2 = 3420` 条；两条弧在
  `[0,180]`，通常不互补，1e-9° 内视为 0；`direct_years` 非负、
  `converse_years` 非正，日期按时间键映射；
  `PrimaryDirectionExtendedMidpoint` 保存 `body`/`first`/`second`/
  `opposite`/正逆弧/年数/TDB，
  `PrimaryDirectionExtendedMidpointSet` 保存本命 TDB、`ramc_deg`、
  选项、`frame` 与 `directions`；
- 校验先调用 `primary_directions(chart, options)`，再调用
  `chart_midpoints_extended(chart)`（继承十曜、上升/中天、十二宫头
  有限与 `hermetic_lots` 的七古典行星、地球定向、真黄赤交角、地点
  前提），二者错误带
  `primary directions to extended midpoints` 上下文返回；十曜与 342 个
  方向点的半天弧必须可计算，否则报错；不读取速度、`Chart::aspects`
  或 GMST，不调用星历、不修改 `Chart`、既有主限 API、盘种或界面；
- 不包含其他阿拉伯点/方向点、世界反平行、Regiomontanus 等其他体系、
  其他时间键、解释文本、页面或 LAP。见
  [ADR-0321](adr/0321-western-primary-direction-extended-midpoints.md)。

### 主限：十曜至扩展中点（含七赫尔墨斯点）（Regiomontanus 极球法）

`western::primary_directions_to_extended_midpoints_regiomontanus(chart, options)`
求十曜至扩展中点的 Regiomontanus 极球法主限弧，复用
`PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`），固定
3420 条：

- 方向点取 `chart_midpoints_extended(chart)` 的 171 对中点（19 锚点：十曜、
  上升、中天与七赫尔墨斯点），每对取 `direct_longitude_deg` 与
  `opposite_longitude_deg`，均视为黄纬 0；星体为 significator、点为
  promissor；星体坐标按 `options.frame`（`InMundo` 实际黄纬、`InZodiaco`
  黄纬视为 0）；
- 星体与点各自先求位置圈带符号极高度 `P = asin(Q_z/|Q|)` 与斜升坐标
  `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`（公式见
  “行星至行星（Regiomontanus 极球法）”节），直接弧
  `normalize(W_{P_body}(point) − W_{P_body}(body))`、逆向弧
  `normalize(W_{P_point}(body) − W_{P_point}(point))`；两弧在 `[0,360)`
  且不必互补；1e-9° 内视为 0；
- `PrimaryDirectionRegiomontanusExtendedMidpoint` 保存 `body`/`first`/
  `second`/`opposite`/正逆弧/年数/TDB；
  `PrimaryDirectionRegiomontanusExtendedMidpointSet` 保存本命 TDB、
  `ramc_deg`、选项、`frame` 与 `directions`；`directions` 按
  `kBodyOrder` 排列星体、再按 `chart_midpoints_extended` 的中点对顺序
  （`first < second`）与极点（direct、opposite）排列，固定 3420 条；
- 校验先调用 `primary_directions(chart, options)`，再调用
  `chart_midpoints_extended(chart)`（继承十曜、上升/中天与宫头有限、
  `hermetic_lots` 的七古典行星、地球定向、真黄赤交角与地点前提）；
  342 个方向点黄经须有限，十曜与 342 个点的位置圈极及对相关星体/点的
  斜升坐标须有定义，否则返回带
  `Regiomontanus primary directions to extended midpoints` 上下文的错误；
- 不读取速度、`Chart::aspects` 或 GMST，不调用星历、不修改 `Chart`、
  既有主限 API、盘种或界面；不包含其他方向点、其他半日弧体系、其他
  时间键、解释文本、页面或 LAP。见
  [ADR-0531](adr/0531-western-regiomontanus-extended-midpoints.md)。

### 关系盘（relationship/合盘）

`western::build_relationship_chart(base, partner, options)` 由两张已建
本命盘派生关系盘（合盘）领域结果，不调用星历、不重算或修改任何一方盘：

- 选项 `RelationshipOptions`：`aspect_orbs` 默认沿用本命盘的主相位
  容许度（合 8°、六合 6°、刑 7°、拱 7°、冲 8°），可由调用方显式
  覆盖；为次相位赋值即启用对应次相位；
- 结果 `RelationshipChart`：`base_bodies`/`partner_bodies` 各按
  `kBodyOrder` 排列，保留该方 `ecliptic`、`zodiac`、速度与逆行，并新增
  `other_house`——base 星体按 partner 宫头求宫位、partner 星体按 base
  宫头求宫位（1..12）；
- `aspects` 按 base 十曜（外层）→ partner 十曜（内层）的 `kBodyOrder`
  遍历 10×10 组合，每条记录 `base_body`、`partner_body`、相位类型、
  精确相位角、实际角距与容许度误差；相位选择沿用 `AspectOrbs` 的
  最小误差规则，边界 `orb == 容许度` 保留；同一星体组合不重复反向；
- 不含双方各自盘内相位、组合中点盘（星体/宫头中点）、比较盘并排
  显示、跨盘相位对象对上升/中天/宫头的相位、入相/出相或日期范围搜索；
- 双方十曜黄经或宫头非有限、宫头不完整、容许度非法时返回错误；
  双方可以是同一张盘（自比较）；
- Java 版把关系、组合与比较列为多盘类型；本项目已实现关系盘与组合中点盘
  领域及其应用页面，关系盘复用第二盘输入面板（ADR-0038）；比较盘应用
  页面由 ADR-0076 以两张本命盘独立展示接入，不调用关系/组合算法；见
  [ADR-0035](adr/0035-western-relationship-domain.md) 与
  [ADR-0076](adr/0076-app-western-comparison-chart.md)。

### 组合中点盘（composite）

`western::build_composite_chart(base, partner, options)` 由两张已建本命盘
派生组合中点盘；不调用星历、不修改双方盘：

- 选项 `CompositeOptions`：`aspect_orbs` 默认沿用本命盘主相位容许度，
  次相位可显式启用；`reference_place` 为空时使用默认中点宫头法，有值
  时使用参考地点宫头法（见下）；
- 星曜：`CompositeChart::bodies` 按 `kBodyOrder` 排列，每颗取双方对应
  黄经的较短弧中点（`|a−b| > 180°` 时减去 180°；角距恰为 180° 时取归一化
  算术平均）；含 `longitude_deg`、`zodiac` 与按合成宫头判定的 `house`；
  合成盘不计算也不保留星体速度/逆行；
- 宫头（默认中点宫头法）：先把两盘十二宫头各自按宫序解缠为递增序列，
  再逐宫取平均；以两盘第十宫宫头的较短弧中点作为合成中天，若平均后的
  第十宫与它相差超过 1° 则整体减 180°；`angles` 的上升/中天取合成第一/
  第十宫宫头；
- 宫头（参考地点宫头法，`options.reference_place` 有值）：以两盘第十宫
  宫头的较短弧中点为合成中天，由合成中天与真黄赤交角反推地方恒星时
  `atan2(sin λ·cos ε, cos λ)`（等价 `tan θ = tan λ·cos ε`），再调用共享的
  `angles` 与 `house_cusps` 按参考地点纬度与指定宫制重新计算宫头。真黄赤
  交角取第二盘的 `orientation.true_obliquity_deg`；参考地点经度只做有限性
  校验，不参与宫头计算。该方法的 `angles` 为参考地点的实际上升与合成
  中天：Placidus 时与第 1/10 宫头一致；整宫制时第一宫宫头仍取上升所在
  星座起点，实际上升与中天保留在 `angles`。参考地点纬度须在 `(-90, 90)`；
  极区 Placidus 或未知宫制直接返回错误，不退化；
- 合成盘内部相位按 `kBodyOrder` 的两两组合（`first < second`）与
  `AspectOrbs` 规则计算，多类命中取误差最小者；
- 不含双方盘内相位、跨盘相位、关系盘互落宫位、星体速度/逆行、比较盘
  并排显示或日期搜索；默认只做中点宫头法，需由 `reference_place` 显式
  选择参考地点宫头法（应用经顶部“参考地点”面板提供该输入）；
- 双方黄经或宫头非有限、宫头不完整/顺序不合法、容许度非法时返回错误，
  错误信息带 `base`/`partner` 前缀；参考地点法另校验参考地点纬度/经度、
  未知宫制与该盘真黄赤交角，错误带 `composite reference place` 前缀；
  见 [ADR-0036](adr/0036-western-composite-domain.md) 与
  [ADR-0040](adr/0040-western-composite-reference-place.md)。

### 戴维森时空盘（Davison chart）

`western::build_davison_chart(provider, first, second, options)`（公共头
`qizheng/davison.hpp`，实现位于 `qizheng_ephemeris`）由两人显式 UT1 瞬时
与地点构建真正戴维森盘（uncorrected）：

- `DavisonBirth { jd_ut1, location }`；`DavisonOptions { chart_options }`。
  两方只使用 UT1 与地点，不读取其 TDB/TT 字段或各自 `ChartOptions`；
- 时间中点：`mid_ut1 = 0.5 × first.jd_ut1 + 0.5 × second.jd_ut1`，再由
  `tt_jd_from_ut1` / `tdb_jd_from_ut1` 求 TT 与 TDB；
- 空间中点：纬度为两侧算术平均；经度沿用组合盘/独立中点表的较短弧
  平均（两侧归一后差值 > 180° 时从算术平均减 180°，恰 180° 时取归一化
  算术平均）；
- 以 `mid_tdb`、`mid_ut1`、`mid_tt`、中点地点和 `options.chart_options`
  构造 `ChartRequest` 并调用 `build_chart`；结果为该真实时刻/地点的
  `Chart`，星体、速度、宫位、角度与相位均按中点重算；
- 非有限 UT1、经度非有限/纬度不在 `(-90,90)`、UT1 年份越界、时间反算
  失败、provider 失败、宫制/容许度非法或中点地点排盘失败（如极区
  Placidus）时返回错误，错误带 `davison chart` 上下文；不静默改用其他
  宫制、地点或平均 TDB/UT1/TT；
- 不处理 UTC/时区/DST 到 UT1 的输入换算、城市库、大圆空间中点、校正
  中天的 Davison 变体、马盘（由下节 `build_marks_chart` 单独提供）、
  戴维森的推运/流年/返照、解释文本、盘种、
  界面或 LAP；不修改 `Chart`、组合盘或关系盘。见
  [ADR-0177](adr/0177-western-davison-chart.md)。

### 马盘（Marks chart）

`western::build_marks_chart(provider, natal, relationship, options)`（公共头
`qizheng/davison.hpp`，实现位于 `qizheng_ephemeris`）由一方本命盘与
戴维森关系盘构建该方的马盘：

- 公开定义：先由双方出生建立戴维森关系盘，再取一方本命与该关系盘做
  第二张戴维森盘；两方各得一张马盘；
- `natal` 为该方本命 `Chart`，`relationship` 为戴维森关系 `Chart`；
  只读取两者 `request.jd_ut1` 与 `request.location`，不读取其他时刻字段、
  星曜/宫头或各自 `ChartOptions`；`relationship` 应为
  `build_davison_chart` 的结果，本函数不验证其来源；
- 时间与空间复用戴维森中点：时间取两盘 UT1 平均（A 马盘为
  `0.75A + 0.25B`，B 马盘为 `0.25A + 0.75B`），再反算 TT/TDB；纬度取
  算术平均，经度取两次较短弧中点；按 `options.chart_options` 调用
  `build_chart`，结果为真实时刻/地点的 `Chart`；
- 错误边界同 `build_davison_chart`（非有限 UT1、非法地点、时间反算
  失败、provider 失败、极区 Placidus 等），错误带 `marks chart` 前缀；
- 不包含两方出生一次返回两张马盘的高级封装、时区/DST/城市库、大圆
  中点、关系盘或马盘的推运/返照、解释文本、盘面或 LAP。见
  [ADR-0181](adr/0181-western-marks-chart.md)。

### 比较盘（comparison）

比较盘不新增领域算法：`make_western_comparison_view_model(provider,
first_request, second_request)` 分别调用 `make_western_view_model`，
得到两个独立本命视图，再包装为 `WesternComparisonViewModel{first,
second, rows, footer}`。每盘独立计算星体、宫位、上升/中天、盘内相位与
福点；不计算跨盘相位、互落宫位或合成中点。

- 入口：盘种菜单追加“比较盘”（LAP/CLI 标识 `comparison`，第 10 项），
  LAP 菜单对象为 `chart_menu.comparison`，状态为 `state.comparison`；
  第二盘沿用现有启动参数与“第二盘”面板，未覆盖字段跟随第一盘；
- 页面（1640×900 基准）：页头“比较盘”“两盘并列 · 各盘独立宫位与相位”；
  左右两列各是一张完整本命轮盘（中心 x=420/1230、y=330、半径 235），
  各自使用自己的上升/中天、宫头、星体、福点与盘内相位；
- 每张轮盘下方显示本盘 UT1 与地点、上升/中天/宫制；左半栏十曜表列出
  曜、星座度数、宫位、速度，右半栏以“盘内相位（N）”列出本盘相位表的
  全部行，按条数分 2–4 列并自适应字号；下方显示本盘 TDB/UT1/TT；
  页脚显示两盘共用的星历/时间来源；
- 不含跨盘相位、互落宫位、组合中点、宫头数字表或城市名称；不实现
  主限、小行星或恒星；第二盘输入提交、清除覆盖或第一盘更新会重建
  比较盘视图；
- 决定见 [ADR-0076](adr/0076-app-western-comparison-chart.md) 与
  [ADR-0143](adr/0143-western-comparison-aspect-table.md)。

### 太阳出没与行星时（Planetary Hours）

`qizheng/planetary_hours.hpp`（实现在 `qizheng_ephemeris` 目标）：

- `solar_day_times(provider, target_jd_tdb, location, options)` 求目标
  所在太阳日的日出、日落、下一次日出与太阳上中天（均为 TDB）；
  在目标前后约 4.5 天窗口按 0.25 天采样太阳高度，捕捉阈值
  `sunrise_altitude_deg` 的上下穿越并二分细化，太阳上中天在日出与日落
  之间对太阳时角跨零二分求得；
- 太阳高度由 provider 的太阳视黄经/黄纬、UT1/TT 时间换算、地球定向
  与真黄赤交角、地方视恒星时求时角和高度；默认阈值 -0.8333°（太阳上缘
  与标准折射的项目入口约定），可由选项覆盖且须在 (-90, 90)；
- 太阳日按日出起算，目标属于 `[sunrise, next_sunrise)`；极昼/极夜、
  缺少完整日出-日落-日出序列或高纬极短日照无法被采样解析时返回错误，
  不静默采用等时、暮光或最近纬度等替代约定；
- `planetary_hours(provider, target_jd_tdb, location, day_weekday, options)`
  返回该太阳日 24 个行星时：`day_weekday` 由调用方给出，表示起始日出
  所在当地民用日期的星期（星期日太阳、星期一月亮、星期二火星、星期三
  水星、星期四木星、星期五金星、星期六土星）；昼时 0..11 从日出到日落
  等分，夜时 12..23 从日落到下一次日出等分，各时主星从日主星起按迦勒底
  顺序“太阳、金星、水星、月亮、土星、木星、火星”连续循环；结果含
  `day_ruler`、`active_index` 与 24 个时段的起止 TDB；
- 时界、太阳日边界均为左闭右开；`weekday_name` 返回中文星期名，未知
  枚举为空；非法星期/地点/目标/阈值、边界长度非正或 provider 失败时
  返回错误；
- 不处理时区/DST/日期线换算；不计算月相时刻（ADR-0173）或星体升落与
  中天（ADR-0174），也不实现极区替代、逐时折射/太阳视半径/地形/视差
  或解释文本；
  不接入 `Chart`、相位表、盘面或 LAP。因需要 UT1/TT/TDB 换算与地球
  定向，调用方须链接 `Qizheng::Ephemeris` 或 `Qizheng::Full`，仅有
  `Qizheng::Core` 时不能使用这些函数。见
  [ADR-0172](adr/0172-western-planetary-hours.md)。

### 月相时刻（Lunar Phases）

`western::lunar_phase_times(provider, start_jd_tdb, end_jd_tdb)` 在核心库
按日月视黄经差求主要月相：

补充行星合日/冲日、内行星上合/下合与日月朔望搜索（[ADR-0582](adr/0582-planetary-sun-conjunctions-elongation-events.md)）：领域函数 `qizheng::find_sun_elongation_events(provider, body, start_jd_tdb, end_jd_tdb, options)`（`qizheng_core`，头文件 `planetary_sun.hpp`）支持除太阳外的九颗十曜星体；水星与金星返回 `SuperiorConjunction`（上合，`d(λp−λsun)/dt > 0`）与 `InferiorConjunction`（下合，`< 0`）且严格交替，外行星返回合日 `Conjunction` 与冲日 `Opposition`，月球返回朔（日月合）与望（日月冲，与 `lunar_phase_times` 精确一致）。`SunElongationFrame` 可选 `EclipticLongitude`（默认视黄经差）或 `RightAscension`（赤道赤经差，按当日真黄赤交角换算）；事件附带经纬/赤经坐标、球面视位置角距 `separation_deg`、相对角速度与地心距 AU。注意视位置（含周年光行差 κ≈20.5″）与纯几何黄经星历表时刻有约 4~8 分钟差异，大黄纬时赤经合与黄经合可偏移数日（金星 2025-03 下合实测赤经下合比黄经下合早约 2.30 天）。应用视图 `make_sun_elongation_view_model`、参数 `--sun-elongation-body` / `--sun-elongation-frame` 与只读 LAP `state.sun_elongation`/`_list` 同步提供；不改视觉。

补充行星距角、圆面相位与内行星东西大距（[ADR-0583](adr/0583-planetary-phase-and-greatest-elongation.md)）：`qizheng::planetary_phase_at(provider, body, jd_tdb)` 返回九颗非太阳星体的有符号黄经距角 `longitude_elongation_deg`、球面角距 `angular_separation_deg`、相位角 `phase_angle_deg`（太阳—行星—地球夹角）、圆面几何照亮比例 `illuminated_fraction`（`(1+cos i)/2`）与赤道视直径 `apparent_diameter_arcsec`（半径取 NASA 赤道半径，木星/土星不含环；区别于 ADR-0222 的黄经相位东出/西入 `planetary_phases`）。`qizheng::find_greatest_elongation_events` 搜索水星/金星的东大距（太阳以东极大值，昏星）与西大距（太阳以西极大值，晨星），可选 `ElongationMeasure::LongitudeDifference`（默认黄经距角极值，经典历书口径）或 `AngularSeparation`（球面角距极值），用离散局部峰粗邻域内中心差分导数二分（突破黄金分割 sqrt(ε) 精度平台）求得高精度时刻；附带极值处相位角、照亮比例与视直径。应用 `make_planetary_phase_view_model`、参数 `--elongation-measure lon|ang` 与 `--greatest-elongation-days`（默认 ±120 天）及只读 LAP `state.planet_disk_phase`/`_list`、`state.greatest_elongation`/`_list` 同步提供；不改视觉。

- 相位角为 `moon.longitude - sun.longitude` 归一到 `[0, 360)`，两者取自
  `provider.apparent_geocentric_ecliptic`；0° 为新月、90° 为上弦、180°
  为满月、270° 为下弦；
- 在包含两端的 `[start, end]` 内按 0.25 天采样，捕捉四个相位角的
  前向穿越并用 60 次二分细化；返回 `LunarPhaseEvent` 按时间、再按
  相位枚举序排列，同一种相位在 1e-9 天内的边界重复会合并；
- 窗口须为正且不超过 400 天；非有限时间、窗口倒置、provider 失败或
  日月黄经非有限时返回错误；`lunar_phase_name` 返回“新月”“上弦”
  “满月”“下弦”，未知枚举为空；
- 只用日月视黄经，不需要黄纬、地点、宫头、地球定向或 UT1/TT 换算，
  因此位于 `qizheng_core`；月升落与其他星体升落/中天由 ADR-0174 提供；
  本函数不含月食/日食、时区/民用历换算或解释文本；月相照明（相位角、
  照亮比例与日月距离）由 ADR-0409 的 `moon_illumination` 单独提供；
  不修改 `Chart`、相位表、盘种、界面或 LAP。见
  [ADR-0173](adr/0173-western-lunar-phase-times.md)。

### 月相照明（Moon Illumination）

`western::moon_illumination(provider, jd_tdb)` 位于核心库，由日月视地心
位置计算月面照明：

- 取 `provider.apparent_geocentric_ecliptic(Body::Sun/Moon, jd_tdb)`；
  黄经、黄纬与距离须有限且距离为正；`jd_tdb` 非有限或 provider 失败
  返回错误；
- `MoonIllumination::elongation_deg` 为日月视黄经差（moon − sun）归一到
  `[0, 360)`，与月相时刻同一口径；`phase_angle_deg` 为从月球看太阳与
  地球方向的夹角（`[0, 180]`，0° 满月、90° 上下弦、180° 新月），由
  `cos ψ = cos βs cos βm cos(λm − λs) + sin βs sin βm` 的日月地心
  角距 ψ 与 `i = atan2(R sin ψ, Δ − R cos ψ)` 求相位角（Meeus 第 48
  章），R/Δ 为太阳/月球地心视距离；`illuminated_fraction = (1 + cos i) / 2`
  （`[0, 1]`），`moon_distance_km`/`sun_distance_km` 为 provider 给出的
  地心视距离；
- `waxing` 在视黄经差 `(0, 180)` 内为 true，`[180, 360)` 与精确的
  0°/180° 为 false；
- 只用日月视位置，不依赖地点、宫头、地球定向或 UT1/TT 换算，因此位于
  `qizheng_core`；不含食相、月升落、地方视差/视半径修正、时区/民用历
  或解释文本；不修改 `Chart`、相位表、盘种、界面或 LAP。见
  [ADR-0409](adr/0409-western-moon-illumination.md)。应用月相照明视图与
  只读 LAP 语义状态由
  [ADR-0410](adr/0410-app-moon-illumination-view-lap-state.md) 接入（不
  改变视觉）。

### 月食几何（Lunar Eclipses）

`western::lunar_eclipse_state(provider, jd_tdb)` 与
`western::find_lunar_eclipses(provider, start_jd_tdb, end_jd_tdb)` 位于核心
库，按球体影锥几何给出月食状态与最大食：

- 取 `provider.apparent_geocentric_ecliptic(Body::Sun/Moon, jd_tdb)`；TDB、
  黄经、黄纬与距离须有限且距离为正；常量地球赤道半径 6378.137 km、太阳
  半径 695700 km、月球平均半径 1737.4 km；
- 本影/半影在地球到月球距离处的截面半径
  `r_u = R_e − Δ (R_s − R_e) / D_s`、`r_p = R_e + Δ (R_s + R_e) / D_s`，
  地心角半径 `asin(r / Δ)`、月球角半径 `asin(R_m / Δ)`；月球中心到地影
  轴（反日点方向）角距 `d = atan2(sin ψ, −cos ψ)`（ψ 为日月地心角距）；
- 地影模型：`LunarEclipseOptions::shadow_model` 默认 `Geometric`（上述纯
  几何公式）；`Danjon` 用 `Ru = 1.01 × Pm − Ss + Ps`、
  `Rp = 1.01 × Pm + Ss + Ps`；`Chauvenet` 用
  `Ru = 1.02 × (0.998340 × Pm − Ss + Ps)`、
  `Rp = 1.02 × (0.998340 × Pm + Ss + Ps)`（Pm 为月球地平视差
  `asin(R_e / Δ_m)`、Ss 为太阳地心视半径 `asin(R_s / D_s)`、Ps 为太阳
  地平视差 `asin(R_e / D_s)`，均按弧度计算后转度）；该选项作用于
  `lunar_eclipse_state`、`find_lunar_eclipses`、`lunar_eclipse_contacts`
  与 `lunar_eclipse_visibility` 的 `options` 形参；默认保持既有几何结果。
  见 [ADR-0422](adr/0422-lunar-eclipse-shadow-model-options.md)；
- 类型：`d ≥ ρ_p + ρ_m` 为无月食；否则 `d ≥ ρ_u + ρ_m` 为半影月食；
  否则 `d > ρ_u − ρ_m` 为月偏食；否则为月全食；本影/半影食分为
  `(ρ + ρ_m − d) / (2 ρ_m)`，未进入对应影锥时可为负；`lunar_eclipse_name`
  返回“无月食”“半影月食”“月偏食”“月全食”，未知枚举为空；
- `lunar_eclipse_state` 返回给定时刻的 `LunarEclipseState`；
  `find_lunar_eclipses` 先调用 `lunar_phase_times` 取窗口内（含两端，
  ≤400 天）的满月，再在满月 ±1 天内 0.05 天粗扫 + 60 次黄金分割细化
  最小角距时刻（最大食），只返回非 None 事件且按时间升序；最大食可略
  越出请求窗口（仍在满月 ±1 天内）；
- 接触时刻：`western::lunar_eclipse_contacts(provider, maximum_jd_tdb)` 在
  最大食 ±0.5 天内以 0.02 天步长向两侧扫描 + 60 次二分，对
  `d(t) − (ρ_p(t) + ρ_m(t))`（P1/P4）、`d(t) − (ρ_u(t) + ρ_m(t))`（U1/U4）、
  `d(t) − (ρ_u(t) − ρ_m(t))`（U2/U3）求根，返回 `LunarEclipseContacts`
  （`p1_jd_tdb`/`u1_jd_tdb`/`u2_jd_tdb`/`u3_jd_tdb`/`u4_jd_tdb`/`p4_jd_tdb`，
  缺失以 `std::nullopt` 表示）；半影月食仅 P1/P4、月偏食 P1/U1/U4/P4、
  月全食全部六项；输入须为该次月食的最大食时刻（如 `find_lunar_eclipses`
  输出），不重新求最大食；返回 TDB 时刻；不含日食、可见性或地球椭率；
  地影放大模型由 `options` 选择（默认 `Geometric`，见 ADR-0422）。见
  [ADR-0413](adr/0413-western-lunar-eclipse-contacts.md)。
- 只用日月视位置，不依赖地点、宫头、地球定向或 UT1/TT 换算，因此位于
  `qizheng_core`；默认 `Geometric` 不含大气放大，可用
  `LunarEclipseOptions` 选择 `Danjon`/`Chauvenet` 地影放大模型（见
  ADR-0422）；不含地球椭率、月面地形或可见性；不含日食、时区/民用历、
  盘种、界面或 LAP。见
  [ADR-0411](adr/0411-western-lunar-eclipse.md)。应用月食视图与只读 LAP
  语义状态由
  [ADR-0412](adr/0412-app-lunar-eclipse-view-lap-state.md) 接入（不改变
  视觉）。窗口事件接触时刻另由
  [ADR-0414](adr/0414-app-lunar-eclipse-contacts-view-lap-state.md) 接入
  应用月食视图与只读 LAP（不改变视觉）。

### 日食几何（Solar Eclipses）

`western::solar_eclipse_state(provider, jd_tdb)` 与
`western::find_solar_eclipses(provider, start_jd_tdb, end_jd_tdb)` 位于
核心库，按球体影轴几何给出日食状态、类型与最大食：

- 取 `provider.apparent_geocentric_ecliptic(Body::Sun/Moon, jd_tdb)`；
  TDB、黄经、黄纬与距离须有限且距离为正；地球赤道半径 6378.137 km、
  太阳半径 695700 km、月球平均半径 1737.4 km；
- 影轴为过月球、背离太阳的直线（由日月位置向量确定）；
  `axis_distance_km` 为地心到影轴的垂直距离，`gamma` 为带符号的
  `axis_distance_km / 6378.137`（影轴过地心北侧、即月球黄纬高于太阳时
  为正，与 NASA 目录同一口径）；
- 地心到月影基本平面的轴向距离 s 处本影半径
  `R_m − s tan f2`（负值为反本影）、半影半径 `R_m + s tan f1`，
  `sin f1 = (R_s + R_m) / 日月距离`、`sin f2 = (R_s − R_m) / 日月距离`；
- 类型：`d > R_e + 半影半径` 为无日食；`d < R_e` 时按影轴与地表两个
  交点处本影半径符号判日全食（均正）、日环食（均负）或全环食（一正一
  负）；`d ≥ R_e` 但本影/反本影擦过地球（`d − R_e < |本影半径|`）时为
  日全食/日环食（非中心食），否则为日偏食；`solar_eclipse_name` 返回
  “无日食”“日偏食”“日环食”“日全食”“全环食”，未知枚举为空；
- `solar_eclipse_state` 返回给定时刻的 `SolarEclipseState`（类型、日月
  角距、视半直径、gamma、影轴距、本影/半影半径）；
  `find_solar_eclipses` 先调用 `lunar_phase_times` 取窗口内（含两端，
  ≤400 天）的新月，再在每次新月 ±1 天内以 0.05 天步长粗扫 + 60 次
  黄金分割细化地心到影轴距离的最小值作为最大食时刻，只返回非 None
  事件并按时间升序；最大食可略越出请求窗口（仍在对应新月 ±1 天内）；
- 全局接触：`solar_eclipse_contacts(provider, maximum_jd_tdb)` 以最大食
  时刻（`find_solar_eclipses` 输出）求四个全局接触时刻：P1/P4 为
  `d(t) = R_e + 半影半径(t)` 的根（半影始/终），U1/U4 为
  `d(t) = R_e + |本影半径(t)|` 的根（中央食始/终；本影半径负值表示反
  本影）；自最大食以 0.005 天步长向两侧扫描（最多 2 天）包围符号变化后
  二分 60 次；返回 `SolarEclipseContacts`（`p1_jd_tdb`/`u1_jd_tdb`/
  `u4_jd_tdb`/`p4_jd_tdb`）；P1/P4 对所有日食存在，U1/U4 仅日全食、
  日环食与全环食存在（日偏食为 `std::nullopt`）；见
  [ADR-0423](adr/0423-western-solar-eclipse-global-contacts.md)；
- 只用日月视位置，不依赖地点、宫头、地球定向或 UT1/TT，因此位于
  `qizheng_core`；不采用椭球地球、大气折射、月面地形、月缘修正、见食地、
  局部食分/持续期、局部接触时刻或可见性；不含月食、时区/民用历、盘种、
  界面或 LAP。见 [ADR-0417](adr/0417-western-solar-eclipse.md)。应用日食
  视图与只读 LAP 语义状态由
  [ADR-0418](adr/0418-app-solar-eclipse-view-lap-state.md) 接入（不改变
  视觉）。窗口事件全局接触另由
  [ADR-0424](adr/0424-app-solar-eclipse-contacts-view-lap-state.md) 接入
  应用日食视图与只读 LAP（不改变视觉）。

### 月食地点可见性（Lunar Eclipse Visibility）

`western::lunar_eclipse_visibility(provider, maximum_jd_tdb, location)`
位于 `qizheng_ephemeris`，按地平线口径判断月食在给定地点是否可见：

- 以 `lunar_eclipse_state` 确认给定最大食时刻为月食（None 报错），以
  `lunar_eclipse_contacts` 取 P1/P4；
- 以与 `rise_set_events` 相同的月球赤道视位置、真黄赤交角、地方视恒星时
  和几何高度求最大食时月球高度 `maximum_altitude_deg` 与月球默认升落阈值
  `threshold_deg = 0.7275 × asin(6378.14 / 月距) − 0.5667°`；
- `visible_at_maximum` 为最大食时高度 > 阈值；`visible_during_eclipse` 为
  P1–P4 内存在任一时刻高度 > 阈值（用 `rise_set_events` 查升落事件；无
  升落时比较 P1 高度与阈值）；`kind`/`maximum_jd_tdb` 回显类型与最大食
  时刻；
- 最大食 TDB 须有限、地点经度有限且纬度在 `(-90, 90)`，错误带
  `lunar eclipse visibility` 上下文；不含天气、地形、月面亮度/食相颜色、
  局部折射修正、食分可见阈值、大气放大或日食可见性；不修改 `Chart`、
  既有 API、盘种、界面或 LAP。见
  [ADR-0419](adr/0419-lunar-eclipse-location-visibility.md)。应用月食视图
  的带地点重载与只读 LAP 语义状态由
  [ADR-0421](adr/0421-app-eclipse-location-views-lap-state.md) 接入（不
  改变视觉）；应用视图另接受 `LunarEclipseOptions`，主程序以 Danjon 口径
  构建只读 LAP 对照视图（`state.lunar_eclipse_danjon*`，既有几何状态
  不变），由
  [ADR-0425](adr/0425-app-lunar-eclipse-danjon-view-lap-state.md) 接入。

### 日食本地见食（Local Circumstances）

`western::solar_eclipse_local_circumstances(provider, maximum_jd_tdb,
location)` 位于 `qizheng_ephemeris`，以地心最大食时刻（`find_solar_eclipses`
的事件）与地点求本地见食：

- 在给定时刻 ±0.35 天内以 0.005 天粗扫 + 60 次黄金分割最小化站心日月
  视位置角距，得本地最大食 `maximum_jd_tdb`；观测者按椭球地球（赤道
  半径 6378.14 km、扁率 1/298.257223563）与真赤道视位置求站心日月向量
  （含视差），太阳/月球半径取 695700 km / 1737.4 km；
- 本地类型按站心分离角与视半径判：`sep ≥ r_s + r_m` 无日食；
  `sep ≤ |r_m − r_s|` 时按 `r_m > r_s` 判日全食或日环食；其余为日偏食；
  `magnitude = (r_s + r_m − 分离角) / (2 r_s)`（本地无食时可为负），
  `obscuration` 为两圆交叠面积占日面面积的比例；`sun_altitude_deg` 为
  本地最大食时的太阳几何高度，`sun_threshold_deg = −0.8333°`；
- 本地有食时求四个接触时刻：C1/C4 为 `sep = r_s + r_m` 的外切，
  `second_contact_jd_tdb`/`third_contact_jd_tdb` 为 `sep = |r_m − r_s|`
  的内切（本地为日全食或日环食时才存在）；本地无食时四者为
  `std::nullopt`；根用固定步长包围（外切 0.005 天、内切 0.0002 天）+
  70 次二分，无法包围时报错；
- `visible_at_maximum` 为本地有日食且太阳高度 > 阈值；
  `visible_during_eclipse` 为 C1–C4 内太阳高于阈值（`rise_set_events`
  查升落，无升落时看 C1 高度）；给定时刻须本身为地心日食，地点须合法，
  错误带 `solar eclipse local circumstances` 上下文；
- 不依赖天气、地形、气压/折射修正、月面地形或月缘修正（月缘），不含
  时区/民用历、页面或 LAP；不修改 `Chart`、既有日食/月食 API、盘种或
  界面。见
  [ADR-0420](adr/0420-solar-eclipse-local-circumstances.md)。应用日食视图
  的带地点重载与只读 LAP 语义状态由
  [ADR-0421](adr/0421-app-eclipse-location-views-lap-state.md) 接入（不
  改变视觉）。

### 星体升落与中天（Rise, Set, and Transits）

`western::rise_set_events(provider, body, start_jd_tdb, end_jd_tdb,
location, options)` 位于 `qizheng_ephemeris`：

- 支持太阳、月球与水星至冥王星（不含地球）；由
  `provider.apparent_geocentric_ecliptic` 的视黄经/黄纬与距离，经真黄赤
  交角、地方视恒星时求高度与时角；返回 `Rise`、`Set`、`UpperTransit`
  （时角 0°）与 `LowerTransit`（时角 ±180°）事件，按时间、再按枚举序
  排列；
- 默认升落阈值：太阳 -0.8333°（与 `solar_day_times` 一致）、月球
  `0.7275 × 水平视差 − 0.5667°`（水平视差由距离与地球赤道半径
  6378.14 km 求）、其他星体 -0.5667°；`RiseSetOptions::rise_altitude_deg`
  可覆盖，赋值后不再需要月球距离；
- 窗口 `[start, end]` 须为正且不超过 32 天；按 0.01 天采样并对穿越二分
  60 次，另在上下中天处补查高纬掠地升落；起点命中按 1e-9° 容差记录，
  同种事件在 1e-9 天内合并；
- `RiseSetWindowState` 报告窗口内是否出现升落、是否始终高于或低于阈值
  （仅描述本窗口的采样与中天补查，不推断永久极昼/极夜）；若两侧采样
  与中天高度异号却未解析出升落，返回错误；
- 时间/地点/阈值非法、窗口倒置或超长、星体无效、provider 失败、未覆盖
  阈值时月球距离无效，返回错误；恒星每日升落由固定恒星章节的
  `fixed_star_rise_set_events` 提供；本函数不含偕日升落、时区/民用日
  划分、地形/海拔、逐时折射、行星视半径/视差修正或解释文本；不修改
  `Chart`、相位表、盘种、界面或 LAP。调用方要按当地民用日显示须在
  上层把日界换算为 UT1/TDB。见
  [ADR-0174](adr/0174-western-rise-set-transits.md) 与
  [ADR-0206](adr/0206-western-fixed-star-rise-set.md)。

### 占星地理线（Astrocartography）

`western::astrocartography(chart, options)` 求十曜在给定本命时刻的
中天/天底/上升/下降地理线：

补充 ACG 交点查询（ADR-0579）：`western::astrocartography_crossings(chart, options)` 返回不同星体两两线对的精确交点
经纬度列表（解析曲线求根，非网格折线交点），应用视图 `make_western_acg_crossings_view_model` 与只读 LAP
`state.acg_crossings`/`_list` 同步提供；见 [ADR-0579](adr/0579-western-astrocartography-crossings.md)。

- `AstrocartographyLineKind` 有 `Midheaven`、`ImumCoeli`、`Ascendant`、
  `Descendant` 四项；`astrocartography_line_kind_name` 返回“中天”“天底”
  “上升”“下降”，未知枚举为空；
- 用 `Chart::bodies` 的视黄经与视黄纬、`Chart::orientation` 的真黄赤
  交角求日期真赤道/真春分点视赤经 `RA`（`[0, 360)`）与视赤纬 `δ`
  （`[-90, 90]`），再用 `orientation.gast_deg` 作地理线换算；黄纬必须
  参与黄赤转换；
- 中天线经度 `RA - GAST`，天底线 `RA + 180 - GAST`，在采样的纬度区间
  内为常数；上升线在纬度 φ 处取时角 `-H`，下降线取 `+H`，其中
  `cos H = -tan φ tan δ`（`H ∈ [0, 180]`），经度为 `RA ± H - GAST`；
- `AstrocartographyOptions::max_abs_latitude_deg` 南北对称、默认 `89°`；
  `latitude_step_deg` 默认 `1°`；纬度上限须在 `(0, 90)` 内，步长须有限
  且大于 0。每条线在自身区间内按不超过步长的等距点采样并包含区间两端；
  单条线超过 20000 个纬度样本时返回错误；
- 上升/下降线只在星体可升落的纬度范围 `|latitude| <= 90 - |δ|` 与采样
  上限的交集内取点；区间两端包含在内，极圈外无点；`|δ| = 90` 时上升/
  下降线的 `points` 为空；
- 地理经度统一在 `(-180, 180]`，跨 ±180° 的线按该区间回绕，不另作
  连续展开；
- `AstrocartographySet` 保存 `gast_deg`、`true_obliquity_deg`、选项、
  `bodies`（按 `kBodyOrder`）与 `lines`（按角点顺序，再按 `kBodyOrder`，
  固定 40 条）；每个 `AstrocartographyBody` 保存星体的 RA/δ 与 MC/IC
  经度，每条线的 `points` 按纬度严格递增；
- 只读取十曜齐全的黄经、黄纬与 `Chart::orientation` 的 GAST、真黄赤
  交角；不要求宫头、本命上升/中天、地点、速度或相位，不读取 GMST、
  不调用星历、不修改 `Chart`。地方空间线由下方 `local_space_lines`
  单独提供，本命时刻 Parans 由下方 `parans` 单独提供；本函数不包含
  城市沿线（另由下方 `astrocartography_proximities` 提供地点到线的
  最近距离）、地图投影（另由下方 `project_map_path` 提供，见“地图投影”
  一节）、恒星/虚点/中点地理线、解释文本或页面/LAP。见
  [ADR-0201](adr/0201-western-astrocartography-lines.md)。

### 地理线地点最近距离（Astrocartography Place Proximities）

`western::astrocartography_proximities(chart, places, options)` 对调用方
给出的地点坐标列表，求每个地点到最近占星地理线的球面距离与最近点：

- 地理线按 `astrocartography(chart, options)` 生成（同选项、同采样，
  固定 40 条线，含极轴星体的空上升/下降线）；`places` 是
  `GeoLocation` 列表，与结果 `places` 同序；
- `AstrocartographyProximity` 保存输入地点、`distance_deg`（球面角距，
  `[0, 180]`）、最近线的 `body` 与 `kind`、`nearest_point`（纬度
  `[-90, 90]`、经度 `(-180, 180]`）、`line_index`（`lines` 下标）与
  `segment_index`（最近点所在采样段下标；单点线为 0）；
- 对每个地点在全部非空线的相邻采样点折线上，用单位向量投影到大圆并
  判断是否落在短弧内来求最近点（弧外取端点较小距离），取全部线与段中
  最小距离；单点线按该点计算，空线跳过；并列时保留 `lines` 顺序中先
  出现的线，再保留先出现的采样段；
- 地点纬度须有限且在 `(-90, 90)` 内、经度须有限；`places` 为空时仍
  校验 `chart` 与 `options` 并返回空结果；`astrocartography` 的错误原样
  传播；
- 不读取城市名、不导入城市库、不依赖地图投影（通用地图投影另由下方
  `project_map_path` 提供），不调用星历、不修改 `Chart`、既有占星地理线、
  地方空间线、Parans、盘种、界面或 LAP；不含阈值筛选、恒星/虚点/中点
  地理线或解析曲线最近点。见
  [ADR-0253](adr/0253-western-astrocartography-place-proximities.md)。

### 占星地理线本地成角时间窗（ACG 时间窗）

`western::astrocartography_time_windows(provider, location, start_jd_tdb,
end_jd_tdb, options)`（`qizheng_ephemeris`）求某地点上十曜在给定 TDB
时间范围内到达四角的时刻与容许度时间窗：

- `AstrocartographyTimingOptions`：`orb_deg`（默认 1°，须在 [0,90)）与
  `scan_step_days`（默认 0.02 天，须有限且 >0）；
- 每刻由 `tt_jd_from_tdb`/`ut1_jd_from_tdb` 与 `earth_orientation` 得
  GAST 与真黄赤交角，`provider.apparent_geocentric_ecliptic` 得视黄经/
  黄纬（含黄纬）并转为日期真赤道 RA/δ；地方时角 `H = GAST + 东经 − RA`，
  几何高度不修正折射；中天 `H=0°`、天底 `H=180°`、上升/下降为高度 0°
  的升/落穿越；
- 角距：中天 `|wrap(H)|`、天底 `|wrap(H−180°)|`、上升/下降 `|h|`；
  `AstrocartographyTimeWindow` 保存 `body`、`angle`（复用
  `AstrocartographyLineKind`）、`exact_jd_tdb`、`start_jd_tdb`、
  `end_jd_tdb`；窗口为角距 ≤ `orb_deg` 且裁剪到请求范围的区间
  （`orb_deg=0` 为零宽）；`AstrocartographyTimeWindowSet` 回显地点、
  时间范围、容许度、步长与窗口；`windows` 按 `kBodyOrder`、精确时刻、
  角点枚举排序；
- 算法：按步长扫描（末点固定为 end）并以 60 次二分求精确时刻；角距
  边界从 `orb/360` 天倍增试探后用 50 次二分求取；需要地点经度有限、
  纬度 (-90,90)、起止时刻有限且 `end > start`、`orb_deg` 有限且在
  [0,90)、步长有限且 >0、每星体采样数 ≤50000；provider/地球定向/
  星体位置/TDB↔UT1/TT 失败或输入非法报错（`astrocartography time
  windows` 上下文）；
- 不读 `Chart`、宫头、相位、速度或城市库，不修改既有对象；不包含极区
  角点退化替代、恒星/虚点/中点时间窗、地图底图/页面或 LAP；实现位于
  `qizheng_ephemeris`（仅链接 `Qizheng::Core` 时不可用）；见
  [ADR-0299](adr/0299-western-astrocartography-time-windows.md)。

### 地图投影（Map Projection）

`qizheng::project_map_point` 与 `qizheng::project_map_path`（头文件
`qizheng/map_projection.hpp`，位于 `qizheng` 命名空间）把经纬度点/折线
映射到归一化地图坐标，供 ACG 线、地点或任意折线使用：

- `MapProjection` 有 `Equirectangular`（等距圆柱）与 `Mercator`（墨卡托）；
  `map_projection_name` 返回“等距圆柱”“墨卡托”，未知枚举为空；
- `MapViewport` 默认 `[-180, 180] × [-80, 80]`，要求数值有限、
  `west < east`、经度跨度不超过 360°、`south < north`、纬度范围在
  `[-90, 90]`；墨卡托还要求视口纬度严格在 `(-90, 90)` 内；
- `MapPoint` 的 x 向东、y 向南（屏幕坐标），视口内为 `[0, 1]`；经度按
  360° 周期归一到 `[west, west + 360°)` 再映射：整圈视口的 x 在
  `[0, 1)`，部分视口下视口外经度给出 x ≥ 1；纬度不环绕，视口外纬度给出
  在 `[0, 1]` 之外的 y；
- 等距圆柱 `y = (north - lat) / (north - south)`；墨卡托
  `y = (asinh(tan north) - asinh(tan lat)) /
  (asinh(tan north) - asinh(tan south))`（等价于
  `ln(tan(π/4 + φ/2))`）；等距圆柱输入纬度在 `[-90, 90]`，墨卡托输入
  纬度在 `(-90, 90)`；
- `project_map_path` 对相邻点把经度差按最短弧展开（差超过 180° 时把当前
  点经度调整 ±360°），跨 ±180° 的折线在平面内连续，x 可超出 `[0, 1]`
  （不裁剪）；空折线返回空结果；调用方直接把 `AstrocartographyLine::points`
  传入即可投影 ACG 线；
- 非有限输入、非法视口或非法枚举显式报错，错误带 `map projection`
  上下文；不包含城市库/名称、地图底图、椭球测地线、瓦片、页面或 LAP，
  不修改 `Chart` 或既有 ACG/地方空间线/Parans。见
  [ADR-0257](adr/0257-map-projection.md)。

### 地方空间线（Local Space Lines）

`western::local_space_lines(chart, options)` 求十曜在出生地看到的方位角、
高度及从出生地出发的球面大圆：

- `LocalSpaceOptions::line_length_deg` 为沿初始方位的大圆弧长，默认
  `360°` 整圈，须有限且在 `(0, 360]` 内；`180°` 为到对跖点的射线。
  `point_step_deg` 为名义最大采样间隔，默认 `1°`，须有限且大于 0；
  实际采样包含两端，单条线超过 20000 个样本时返回错误；
- `LocalSpaceLine` 保存星体、日期真赤道视赤经 `[0, 360)`、视赤纬
  `[-90, 90]`、方位角 `[0, 360)`、高度角 `[-90, 90]` 与地理采样点。
  方位角从真北顺时针；高度角在地平以上为正、以下为负；星体恰在天顶或
  天底时方位无唯一值，本实现记为 0°。`LocalSpaceSet` 保存 GAST、真黄赤
  交角、本次选项与 `lines`，`lines` 按 `kBodyOrder` 排列；
- 由十曜视黄经/黄纬与真黄赤交角求 RA/δ，再用地方视恒星时求时角；方位
  与高度由本地东/北/天顶分量计算，高度使用 `atan2(up, 水平分量)`，
  方位角严格归一在 `[0, 360)`；
- 大圆从出生地按该方位角出发；`360°` 首末点重合，`180°` 到达对跖点，
  地理经度输出在 `(-180, 180]`，跨日界线时相邻点回绕；这是球面模型，
  不计算椭球测地线或地图投影；
- 要求十曜齐全、黄经/黄纬有限且黄纬在 `[-90, 90]`、GAST 有限、真黄赤
  交角在 `(0, 90)`、地点纬度严格在 `(-90, 90)`、经度有限；不要求
  上升/中天、宫头、速度、相位或 GMST，不调用星历、不修改 `Chart`；
- 不包含城市沿线、Parans、地图投影、椭球、恒星/虚点/中点地方空间线、
  盘面或 LAP。见
  [ADR-0213](adr/0213-western-local-space-lines.md)。

### Parans（同时成角）

`western::parans(chart, options)` 求本命时刻两星同时成角的地图交点：

- `ParanOptions::max_abs_latitude_deg` 默认 `89°`，须有限且在 `(0, 90)`
  内；只返回纬度绝对值不超过该值的事件。`ParanSet` 保存 GAST、真黄赤
  交角、本次上限与 `parans`；
- `Paran` 保存 `first_body`/`first_kind`、`second_body`/`second_kind`、
  纬度与经度；星体按 `Body` 枚举顺序 `first_body < second_body`。至少一个
  角型是上升/下降；另一个是上升/下降或中天/天底。结果按纬度、经度、
  星体、角型顺序排列；
- 只计算本命时刻的角线交点：地平角×子午角在地平星高度为零、时角
  由子午星 RA 固定时求合法纬度；地平角×地平角由两颗星的地球固定单位
  向量叉积求两个对跖交点。地平高度固定为 0°，不处理折射；
- 地平星在上升一侧（时角 < 0）记上升、下降一侧（时角 > 0）记下降；
  恰好在地平与子午圈上（时角 0°/180°）不报告。天球极（`|δ| = 90`）、
  两星位置相同或对跖等退化配对不产生事件；
- 要求十曜齐全、黄经/黄纬有限且黄纬在 `[-90, 90]`、GAST 有限、真黄赤
  交角在 `(0, 90)`；不要求本命地点、上升/中天、宫头、速度或 GMST，
  不调用星历、不修改 `Chart`；
- 不包含城市沿线、地图投影、出生地邻域/容许度筛选、时间窗、恒星/虚点
  参与、页面或 LAP；与经度无关的 Parans 纬度带见下节
  `paran_latitude_bands`。见 [ADR-0214](adr/0214-western-parans.md)。

### Parans 纬度带（与经度无关）

`western::paran_latitude_bands(chart, options)` 求十曜在某个地方视恒星时
下同时成角的地理纬度带（整条纬线）：

- 与上方 `parans` 不同，本函数只读取 `Chart::bodies` 的视黄经/黄纬与真
  黄赤交角求真赤道视 RA/δ，**不读取 GAST、地点、上升/中天、宫头、速度
  或 GMST，也不返回经度**；纬度只由赤经差与赤纬决定，对整圈经度成立：
  同一纬度上存在某个地方视恒星时使两颗星同时位于各自角型；
- 角型组合与求法沿用 `parans`：地平角×子午角（地平星高度为零、时角由
  子午星 RA 固定）与地平角×地平角（两星赤道单位向量叉积的两个对跖
  纬度）；至少一个角型是上升/下降；`first_body < second_body` 按 `Body`
  枚举规范化；地平高度固定为几何 0°，不处理折射；
- `ParanOptions::max_abs_latitude_deg` 默认 `89°`，须有限且在 `(0, 90)`
  内，只返回 `|latitude| <= 上限` 的纬线；`ParanLatitudeBandSet` 保存
  真黄赤交角、本次上限与 `bands`，每条 `ParanLatitudeBand` 保存
  `first_body`/`first_kind`、`second_body`/`second_kind` 与
  `latitude_deg`；`bands` 按纬度、星体枚举、角型枚举顺序排列；
- 与 `parans` 的关系：两者纬度的星对/角型/纬度多重集一致（同一本命
  星位下），但 `parans` 额外用 GAST 给出本命时刻的经度交点，本函数给出
  与经度无关的纬线；`parans` 要求 GAST 有限，本函数把 GAST 设为非有限
  仍可计算；要求十曜齐全、黄经/黄纬有限且黄纬在 `[-90, 90]`、真黄赤
  交角在 `(0, 90)`，缺曜/非有限/越界输入返回带
  `paran latitude bands` 上下文的错误；
- 相同/对跖星体、天球极（`|δ| = 90`）、地平体恰在子午圈（`H = 0°` 或
  `180°`）以及地平星赤纬为 0 且 `|H| = 90°` 的退化情形不产生纬度带；
- 不包含城市沿线、地图投影、时间窗、恒星/虚点参与、页面或 LAP；地点
  纬度筛选见下节 `paran_latitude_proximities`。见
  [ADR-0261](adr/0261-western-parans-latitude-bands.md)。

### Parans 纬度带地点筛选

`western::paran_latitude_proximities(chart, places, options)` 对调用方
给出的地点列表，按纬度容差筛选命中的 Parans 纬度带：

- `ParanLatitudeProximityOptions::bands` 与 `paran_latitude_bands` 的
  选项相同（默认纬度上限 89°）；`orb_deg` 是地点纬度到带纬度的容许差，
  默认 1.0°，须有限且在 `[0, 180)` 内；只匹配
  `|band.latitude_deg - place.latitude_deg| <= orb_deg`（边界包含）的带；
- 每个 `ParanLatitudePlaceProximity` 含地点 `location` 与 `matches`；
  每条 `ParanLatitudeProximity` 含命中带 `band`、最小球面角距
  `distance_deg = |带纬度 - 地点纬度|`、纬线上最近点 `nearest_point`
  （带纬度 + 地点经度）与带在 `paran_latitude_bands` 结果中的下标
  `band_index`；`matches` 按距离升序，距离相同时保持带的纬度/星体/
  角型顺序；
- `ParanLatitudeProximitySet` 回显真黄赤交角、最大纬度、容差与
  `band_count`，`places` 与输入同序；`places` 为空时仍校验 `Chart` 与
  选项并返回空地点列表；
- 只依赖 `paran_latitude_bands`（不读 GAST、`Chart` 的地方/时间/角度/
  宫头/速度，不修改 `Chart`）；地点纬度须有限且严格在 `(-90, 90)`、
  经度须有限；自身错误以 `paran latitude proximities` 开头，纬度带错误
  转为带该前缀的原错误；
- 不包含城市名/城市库、地图底图、时间窗、恒星/虚点/中点参与、页面或
  LAP。见
  [ADR-0263](adr/0263-western-paran-latitude-proximities.md)。

## 应用层

应用的 `qizheng.shell` 叶子在顶部绘制 libliui `MenuButton`（标签
“盘种：当前盘种”）与 `Menu`（七政四余、西洋占星、太阳返照、太阴返照、
流年、推运、组合盘、关系盘、太阳弧角、比较盘十项，当前项带选中标记），以及 `Button`
“时间/地点”“第二盘”与“参考地点”。按钮本身没有
公开命中接口，因此外壳保存按钮矩形并做几何命中；
菜单按钮使用 `measure_menu_button`，菜单使用 `measure_menu`、
`draw_menu` 和 `hit_menu`。菜单在窗口逻辑像素中绘制，不随盘面缩放。
点击菜单项切换盘种，点击菜单外或按 `Esc` 关闭；切换只改变盘种，不改
时间、地点或七政四余的输入状态。时间/地点/宫制/返照目标/流年与推运/
太阳弧目标时刻可在顶部固定面板中修改，提交后重建本命、两个返照盘、
流年盘、推运盘、太阳弧盘、组合盘与关系盘；面板是浮层而非
显示模式。每个盘种仍各自保持单一整页。太阳/太阴返照页复用本命盘页面布局，标题为
“太阳返照”/“太阴返照”，副标题为“返照盘 · 宫制”，并在左侧“说明”下
增加“返照”信息块（本命/返照/目标 UT1 民用时、与目标相差天数；目标留空
时再显示“目标留空，取下一返照”）。目标填写值若前后 30 天内无返照，
该返照页显示不可用说明。

流年页复用同一圆盘框架，但以本命盘为参照系，并同时显示流年自身框架：

- 左栏标题为“本命盘面”“本命/流年十二宫宫头”“说明”和“流年”；圆盘
  内圈为本命十曜、外圈为流年十曜，星座、宫头与上升/中天仍取本命盘；
  圆盘中心只画流年十曜→本命十曜的相位，零长度自合相不画线；
- 左宫头表三列并列“本命/流年”十二宫宫头；“流年”块显示本命与流年的
  UT1 民用时、流年自身上升与中天；目标留空时追加“说明 目标时刻留空，
  取星盘时刻”；
- 右侧“流年十曜”列出流年星体（本命/流年两套宫位并列、速度），“流年
  相位”合并列出跨盘流年→本命相位与流年星体之间的主要相位（标题显示
  “跨盘 N · 自身 M”，跨盘行沿用“流日→月”、自身行以“流日→流月”
  标记；全部给出实际角距/容许度；超过 48 条时改用三列并压缩行高）；
- 流年时刻自身的上升/中天、十二宫宫头、十曜自身宫位与星体间相位由目标
  时刻的 TDB/UT1/TT、本命地点与宫制重建的自身 `Chart` 得到；不显示本命
  自身相位表；日期范围搜索由流年页顶部“流年搜索”面板单独发起，不改变
  本页的单时刻数据；
- 页脚同时列出本命与流年的 TDB/UT1/TT。流年目标由输入面板第七个字段
  “流年/推运/太阳弧目标时刻”填写，使用与星盘时刻相同的格式和 UTC/UT1 基准。
  应用接入决定见 [ADR-0032](adr/0032-app-western-transit-chart.md)，自身
  角度/宫位与星体间相位由
  [ADR-0051](adr/0051-app-transit-own-frame-and-aspects.md) 接入。

推运页是基于次限推运时间键的双轮盘：

- 页头标题“推运”，副标题“次限推运 · 宫制”，右侧显示本命地点；
  目标为空时目标取星盘时刻（年龄 0、推运盘等于本命盘），非空时由
  `secondary_progression_moment`（`allow_converse=true`）求推进时刻，
  目标早于本命时按逆向次限推运计算；显式换算 UT1/TT 后以本命地点与
  宫制重建推运 `Chart`；圆盘内圈为本命十曜，外圈为推运十曜，宫头、
  上升/中天与宫名按推运时刻重算；
- 左栏标题为“推运盘面”“推运十二宫宫头”“说明”“推运”；“推运”块显示
  本命、目标、推运 UT1 民用时与年龄（三位小数年；负年龄追加“（逆向）”，
  如“-5.583 年（逆向）”），目标留空时追加“说明 目标时刻留空，取星盘
  时刻”；
- 右侧“推运十曜”仍列出推运时刻的星座度数、推运宫位、顺逆与速度；“推运
  相位”合并列出自身相位与推运→本命跨盘相位（标题显示“自身 N · 跨盘
  M”，自身行沿用星座简称、跨盘行以“推”开头并带“→”，全部给出实际
  角距/容许度）；超过 48 条时改用三列并压缩行高；
- 视图以内圈保存本命十曜（`progression_natal_bodies`），并复用关系盘的
  10×10 匹配规则生成 `progression_cross_aspects`/`progression_lines`；
  跨盘相位由推运盘十曜到本命盘十曜，不重复反向，不含本命自身相位表；
- 说明写明“次限：1 天 = 1 回归年（365.2422 天）”、内圈本命/外圈推运、
  宫头与角度按推运时刻重算，以及中心线含推运自身与推运→本命相位；
- 推运页顶部在四个通用按钮后显示“推运搜索”按钮，打开与流年搜索相同
  的 540×560 面板；搜索对象为当前西洋本命盘的次限推运，显式启用
  `allow_converse=true`，结果摘要以“推运”开头、事件行以“推”与年龄
  标记；切换盘种关闭面板但保留结果，返回同一搜索页可预填，另一搜索页
  不会显示/预填旧模式结果；搜索面板不改变本页单时刻数据；
- 目标早于本命时按逆向次限推运计算并显示负年龄，不再显示不可用；
  不可用仅来自目标/地点/宫制排盘失败或格式/换算错误；共享目标字段的
  格式/换算错误在输入面板显示“目标时刻格式无效…”/“目标时刻换算失败…”。
  应用接入决定见 [ADR-0034](adr/0034-app-western-progression-chart.md)、
  [ADR-0044](adr/0044-western-converse-progression.md) 与双轮扩展
  [ADR-0049](adr/0049-app-progression-double-wheel.md)；搜索面板见
  [ADR-0069](adr/0069-app-progression-range-search.md)。

太阳弧角页是基于 `build_solar_arc_chart` 的双轮盘：

- 页头标题“太阳弧角”，副标题“太阳弧方向 · 宫制”，右侧显示本命地点；
  目标为空时取星盘时刻（太阳弧 0、方向十曜等于本命十曜），非空时以共享
  目标时刻的 TDB 按次限压缩率求推进 TDB，再用 `build_solar_arc_chart`
  求太阳弧；目标早于本命时该盘不可用；
- 圆盘内圈本命、外圈方向十曜，星座、宫头、上升/中天与宫名均取本命盘；
  中心只画方向十曜→本命十曜相位，零长度自合相不画线；不重算方向自身
  宫位/角度，也不画方向星体间相位；
- 左栏标题为“本命盘面”“本命十二宫宫头”“说明”“太阳弧”，“太阳弧”块
  显示本命、目标、推进 `UT1 YYYY-MM-DD HH:MM:SS`、年龄（三位小数年）与
  太阳弧（三位小数度），目标留空时追加“说明 目标时刻留空，取星盘时刻”；
- 右侧“太阳弧十曜”列出方向星体的星座度数、**本命宫位**与速度“—”，
  “太阳弧相位”列出全部方向十曜→本命十曜相位（简称以“弧”开头、相位、
  实际角距/容许度），超过 48 条时改用三列并压缩行高；
- 太阳弧页顶部在四个通用按钮后显示“太阳弧搜索”按钮，打开与流年/
  推运搜索相同的 540×560 面板；搜索对象为当前西洋本命盘的方向星体
  （默认太阳），目标范围不得早于本命，结果摘要以“太阳弧”开头、事件行
  以“弧”开头并给太阳弧度数；切换盘种关闭面板但保留结果，返回同一
  搜索页可预填，其他搜索模式不会显示/预填旧结果；搜索面板不改变本页
  单时刻数据；
- 说明写明内圈本命、外圈方向、宫位取本命，太阳弧为推进太阳减本命太阳
  （次限压缩）、方向十曜为本命黄经 + 太阳弧且不重算速度；页脚同时列出
  本命、目标、推进 TDB 与推进 UT1/TT；
- 应用接入决定见 [ADR-0048](adr/0048-app-western-solar-arc-chart.md)；
  页面没有页内快捷键，共享目标时刻由顶部“时间/地点”面板的第七个字段
  填写，切换盘种不改变已提交输入；搜索面板见
  [ADR-0071](adr/0071-app-solar-arc-range-search.md)。

组合盘页复用单轮布局：

- 页头标题“组合盘”，副标题在默认中点法下为“组合中点盘 · 宫制”、
  参考地点法下为“组合中点盘 · 参考地点宫头 · 宫制”，右侧以简短坐标
  显示两盘地点；左栏为“组合盘面”“组合十二宫宫头”“说明”“组合”，右侧
  为“组合十曜”与“组合相位”；
- 星体、宫头、上升/中天与相位都是 `build_composite_chart` 的结果；星体
  速度列显示“—”，说明标明两盘黄经较短弧中点、速度与逆行不参与合成；
  宫头说明在中点法下为“两盘宫头中点，按中天对齐 180°”，参考地点法下为
  “按参考地点重算；上升/中天取该地点实际值”；
- “组合”块列出第一盘/第二盘 UT1 民用时、地点一/地点二与说明：中点法为
  “中点合成 · 不合成速度”，参考地点法为“参考地点 22.32°,114.17°”；
  页脚列出两盘 TDB/UT1 与星历来源；
- 第二盘可由启动参数 `--partner-utc`/`--partner-ut1`（或成对的
  `--partner-jd-tdb`/`--partner-jd-ut1`）与 `--partner-latitude`/
  `--partner-longitude` 提供，也可经顶部“第二盘”面板填写；未覆盖的时刻/
  坐标沿用第一盘，显式覆盖值独立保存，清空字段后恢复沿用第一盘；两盘
  共用宫制。
- 第二盘的 JD 覆盖值（成对 `--partner-jd-*`）在面板打开时时刻字段为空且
  留空应用保持该 JD 值，填写民用时才能覆盖；面板同时显示“沿用第一盘
  时刻”按钮，点击即清除 JD 时间覆盖并恢复跟随第一盘（保留坐标覆盖，
  面板保持打开），见 [ADR-0043](adr/0043-app-partner-clear-jd.md)。
- 宫头方法与参考地点由顶部“参考地点”按钮的“组合盘宫头”面板设置：
  “中点”/“参考地点”分段与参考地点纬度/经度；参考地点是独立于两盘的
  第三地点，参考地点法下必填、经度不参与宫头计算；面板另有“取第一盘
  地点”“取第二盘地点”按钮，点击把当前生效地点填入并把草稿切到参考
  地点法，仍需“应用”提交；设置独立保存，切换盘种或修改两盘不会清除，
  第一盘宫制变化时按新宫制重建。面板尺寸、校验与 LAP 对象见
  [APP.md](APP.md) 与 [ADR-0041](adr/0041-app-composite-reference-place.md)、
  [ADR-0045](adr/0045-app-composite-reference-presets.md)。
  应用接入决定见 [ADR-0037](adr/0037-app-western-composite-chart.md)、
  [ADR-0038](adr/0038-app-partner-input-panel.md) 与
  [ADR-0040](adr/0040-western-composite-reference-place.md)。

关系盘页是双轮关系页面：

- 页头标题“关系盘”，副标题“跨盘关系 · 宫制”，右侧以简短坐标显示两盘
  地点；左栏为“关系盘面”“两盘十二宫宫头”“说明”“关系”，右侧为
  “关系十曜”（双方星曜互落对方宫位表）与“跨盘相位”；
- 圆盘内圈第一盘、外圈第二盘，圆盘宫头与中心相位参照系取第一盘，中心
  画第一盘→第二盘跨盘主要相位；右侧互落宫位表列出双方星座度数与落入
  对方宫头的宫位，速度/逆行取各自本命盘；
- 左上“关系盘面”块的上升/中天并列两盘（“一 天秤 29°00′ / 二 天秤
  27°25′”），宫制为两盘共用；宫头表为“宫 / 第一盘 / 第二盘”三列、
  12 行常显两盘宫头；说明写明“内圈第一盘（一），外圈第二盘（二）；
  灰线第一盘宫头，蓝线第二盘宫头”；第二盘自己的升/中与宫头来自第二盘
  本命盘，不改变圆盘宫名与中心相位参照取第一盘的口径；决定见
  [ADR-0042](adr/0042-app-relationship-partner-cusps.md)；
- 圆盘上同时画两套宫头线：浅灰线为第一盘宫头，细蓝线（`rgb(0x5f93b5)`）
  按第二盘宫头数值黄经从中心相位圆画到黄道内缘；不添加第二盘宫名或
  线条开关，蓝线位置与左侧表格第二盘列一致；决定见
  [ADR-0046](adr/0046-app-relationship-wheel-partner-cusps.md)；
- “关系”块列出两盘 UT1、地点一/地点二与“说明 跨盘相位与互落宫位”；
  页脚列出两盘 TDB/UT1；应用接入决定见
  [ADR-0039](adr/0039-app-western-relationship-chart.md)；
- 关系盘与组合盘共用第二盘输入面板与启动参数覆盖值；未覆盖字段随第一盘
  变化；第二盘面板的 JD 覆盖在面板中留空保持、填写民用时才覆盖，也可用
  “沿用第一盘时刻”按钮直接清除为跟随第一盘。
- 跨盘相位表与圆盘中心连线可按相位分组（全部、合冲刑、六合拱）与单星体
  （全部 + 十曜，匹配跨盘相位任一侧）筛选；顶部“相位筛选”按钮打开
  固定 540×310 面板，打开时用已提交筛选预填，应用/回车重建关系盘，
  取消/Esc 丢弃草稿；只筛选相位表与连线，互落宫位表、两盘宫头/升中、
  关系信息与页脚不筛选；页面标题显示“跨盘相位（N · 筛选 …）”，未筛选
  时标签为空；主盘或第二盘更新后筛选保留；决定见
  [ADR-0095](adr/0095-app-relationship-aspect-filter.md)。

西洋本命盘页面包含：

- 页头：标题、副标题（宫制）与经纬度；
- 按上升点位于左侧定向的圆盘：30° 热带星座环、星座名、1°/5° 刻度、
  十二宫头与宫名（命宫、财帛、兄弟……；单轮 `0.77R`、双轮 `0.78R`）、
  十曜位置与四层标签避让、相位连线；
- 西文圆盘（单轮与双轮）在星座名内侧另有“卦＋宫支＋
  宫主”行（如“巽辰金”）：星座到宫支为白羊戌、金牛酉、双子申、巨蟹未、
  狮子午、处女巳、天秤辰、天蝎卯、射手寅、摩羯丑、水瓶子、双鱼亥；
  卦取 `branch_trigram`（子坎、丑寅艮、卯震、辰巳巽、午离、未申坤、
  酉兑、戌亥乾），宫主取 `branch_ruler`；星座名 `0.925R`、分隔圆
  `0.89R`、该行 `0.848R`、黄道带内缘 `0.83R`。单轮宫名 `0.77R`、星曜点
  `0.71R`；双轮宫名 `0.78R`、内圈星曜点 `0.60R`（标签四层
  `0.56/0.52/0.48/0.44R`）、外圈星曜点 `0.74R`（标签三层
  `0.64/0.68/0.72R`），相位圆 `0.40R`。决定见
  [ADR-0060](adr/0060-western-sign-branch-ruler-ring.md) 与
  [ADR-0062](adr/0062-western-double-ring-layout.md)；
- 相位圆内缘在上升与中天黄经位置各画一个强调色实心点，圆内 `0.36R`
  处标“升”“顶”（`TextRole::label`、强调色、10.8 号粗体）；整宫制下
  仍按实际角度绘制，不强制与宫头重合。决定见
  [ADR-0063](adr/0063-western-ascendant-midheaven-markers.md)；
- 左侧：上升/中天、宫制与福点、十二宫宫头、计算说明；
- 福点按主盘与第二张盘分别显示：流年页“流年”块追加“流年福点”，外圈
  星曜组加入流年自身的“福”；关系盘“盘面”福点行显示
  “一 <第一盘> / 二 <第二盘>”，外圈加入第二盘的“福”；推运页“推运”块
  追加“本命福点”，内圈加入本命“福”、外圈加入推运“福”；太阳弧页与
  组合盘仍只显示主盘福点。信息块行数超过 5 时行高由 21 降为 18.5，
  以在页脚分隔线上方容纳“说明”行。决定见
  [ADR-0064](adr/0064-western-part-of-fortune.md) 与
  [ADR-0065](adr/0065-western-double-wheel-fortune.md)；
- 右侧：十曜（星座度数、宫位、顺逆与速度）与按两列排出的全部主要相位
  （星曜简称、相位、实际角距/容许度）；
- 页脚：时间来源、星历与 TDB/UT1/TT。

西洋页的基本输入可由启动参数或顶部“时间/地点”面板提供：
`--chart-kind western`（或 `--chart-kind qizheng` 启动七政四余）、
`--utc`/`--ut1` 或 `--jd-tdb`/`--jd-ut1`、`--latitude`/`--longitude`
（默认 0°/0°，页头显示实际值）以及
`--house-system placidus|whole-sign`。面板可编辑 UTC/UT1 时刻、经纬度
与宫制；时刻留空保持当前 TDB/UT1。TT 由 `tt_jd_from_tdb(jd_tdb)`
反演。Placidus 在极区不可定义时不退出应用：控制台报告错误，西洋页
显示“西洋盘当前不可用，请检查纬度与宫制。”，七政四余仍可使用。

## 公共 API

```cpp
// 以下示例省略 std::expected 的错误检查，并假设 provider 已存在。
const qizheng::GeoLocation location{39.9042, 116.4074};
const double jd_tt = *qizheng::tt_jd_from_tdb(jd_tdb);

const qizheng::EarthOrientation orientation =
    *qizheng::earth_orientation(jd_ut1, jd_tt);
double last = qizheng::local_apparent_sidereal_time_deg(
    orientation.gast_deg, location);

const qizheng::western::Angles angles = *qizheng::western::angles(
    last, orientation.true_obliquity_deg, location.latitude_deg);

const qizheng::western::HouseCusps cusps =
    *qizheng::western::house_cusps(
        qizheng::western::HouseSystem::Placidus, last,
        orientation.true_obliquity_deg, location.latitude_deg);

const qizheng::western::ChartRequest request{
    jd_tdb, jd_ut1, jd_tt, location};
const qizheng::western::Chart chart =
    *qizheng::western::build_chart(provider, request);

// 恒星黄道：ayanamsa（度）；Fagan/Bradley 与 Lahiri，平/真两种春分点。
const double ayanamsa = *qizheng::ayanamsa_deg(
    jd_tt, qizheng::AyanamsaSystem::Lahiri,
    qizheng::AyanamsaKind::True);
const double sidereal_sun =
    *qizheng::sidereal_longitude_deg(
        chart.bodies[0].ecliptic.longitude_deg, jd_tt,
        qizheng::AyanamsaSystem::Lahiri,
        qizheng::AyanamsaKind::True);
// 用户自定义锚点：J2000 的平 ayanamsa 取 12.5°，按 P03 传播到目标日期。
const qizheng::AyanamsaAnchor anchor{2451545.0, 12.5};
const double custom_ayanamsa =
    *qizheng::ayanamsa_deg(jd_tt, anchor,
                           qizheng::AyanamsaKind::Mean);
// 单独的黄经换算；把整张 Chart 转为恒星黄道见下方。
const auto sidereal =
    *qizheng::western::sidereal_chart(
        chart, qizheng::AyanamsaSystem::Lahiri,
        qizheng::AyanamsaKind::True);
// sidereal.chart 为恒星黄道 Chart；相位与落宫保持不变。

// 重置盘：保持本命时刻与选项，仅更换地点；上升/中天/宫头与落宫重算。
const qizheng::GeoLocation new_location{40.7128, -74.0060};
const auto relocated_chart =
    *qizheng::western::build_relocation_chart(provider, chart, new_location);

const double fortune = *qizheng::western::part_of_fortune(chart);

// 七赫尔墨斯点：固定顺序为福点、精神点、爱欲点、必然点、勇气点、
// 胜利点、复仇点；lot.day_chart 为昼夜判定，结果含黄经、星座与落宫。
const auto lots = *qizheng::western::hermetic_lots(chart);

// 自定义阿拉伯点：三项公式 + 可选昼夜翻转；操作数可为 ChartPoint 或
// 七赫尔墨斯点，如福点公式 Asc + Moon − Sun（夜生自动翻转）。
qizheng::western::CustomLotFormula fortune_formula;
fortune_formula.first.kind = qizheng::western::LotOperandKind::ChartPoint;
fortune_formula.first.point = qizheng::western::ChartPoint::Ascendant;
fortune_formula.second.point = qizheng::western::ChartPoint::Moon;
fortune_formula.third.point = qizheng::western::ChartPoint::Sun;
const auto custom_fortune =
    *qizheng::western::custom_lot(chart, fortune_formula);

// 独立中点表：十曜、上升与中天共 66 对；每对含 direct/opposite 极点。
const auto midpoints = *qizheng::western::chart_midpoints(chart);

// 中点相位：第三锚点对 66 个较短弧中点的五个主相位，默认 1.5°。
const auto midpoint_aspects =
    *qizheng::western::midpoint_aspects(chart);
// 显式启用 opposite 对点的独立相位；默认仍只检查 direct。
qizheng::western::MidpointAspectOptions opposite_midpoint;
opposite_midpoint.include_opposite = true;
const auto midpoint_opposite_aspects =
    *qizheng::western::midpoint_aspects(
        chart, opposite_midpoint);
// 45°折叠盘与中点树；22.5°盘使用同一入口，精确盘面角由数值给出。
const auto dial45 =
    *qizheng::western::midpoint_dial(
        chart, qizheng::western::MidpointDialKind::FortyFive);

// 相位格局：十曜黄经上的大三角、T 三角等；默认使用较紧的格局容许度。
const auto patterns =
    *qizheng::western::aspect_patterns(chart);

// 占星地理线：十曜的中天/天底/上升/下降线；默认纬度上限 89°、步长 1°。
const auto geo_lines =
    *qizheng::western::astrocartography(chart);
// geo_lines.bodies[] 为十曜的 RA/δ 与 MC/IC 经度；
// geo_lines.lines[] 按角点顺序、再按 kBodyOrder 排列，固定 40 条。

// 地方空间线：出生地的方位/高度与沿方位采样的大圆；默认整圈 360°。
const auto local_space =
    *qizheng::western::local_space_lines(chart);
// local_space.lines[] 按 kBodyOrder 排列；每条含 RA/δ、方位/高度与
// points；180° 时 points 终点为出生地对跖点。

// Parans：本命时刻两星同时成角的地图交点；默认纬度上限 89°。
const auto paran_events = *qizheng::western::parans(chart);
// paran_events.parans[] 至少一个角型为上升/下降，星体按枚举序排列。

// Parans 纬度带：整条纬线（与经度/GAST 无关）；不返回经度。
const auto paran_bands =
    *qizheng::western::paran_latitude_bands(chart);
// paran_bands.bands[] 每条仅含星对、角型与纬度。

// Parans 纬度带出生地筛选：按地点纬度差筛选；默认容差 1°。
// places 为调用方的 std::vector<GeoLocation>。
const auto paran_places =
    *qizheng::western::paran_latitude_proximities(
        chart, places);
// paran_places.places[] 每个地点含 location 与 matches。

// 宿命点、反宿命点、东升点与西降点；不计入 Chart。
const auto auxiliary =
    *qizheng::western::auxiliary_points(chart);

// 月球虚点：真/平交点、平/真莉莉丝与平/真近地点；按本命宫头判落宫。
const auto lunar_points =
    *qizheng::western::lunar_point_positions(
        provider, jd_tdb, chart.houses,
        qizheng::western::NodeModel::TrueNode);

// 主限：十曜到 MC/IC/ASC/DSC 的直接与逆向弧；默认 in-mundo、1°/年。
const auto primary =
    *qizheng::western::primary_directions(chart);
// 黄道投影（in zodiaco）口径：只取视黄经，黄纬视为 0。
qizheng::western::PrimaryDirectionOptions zodiacal;
zodiacal.frame = qizheng::western::PrimaryDirectionFrame::InZodiaco;
const auto primary_zodiacal =
    *qizheng::western::primary_directions(chart, zodiacal);
// primary.directions[] 按 kBodyOrder、再按目标枚举顺序，固定 40 条；
// 直接与逆向弧、years 与符号 TDB 日期均在每条记录中；frame 回显口径。

// 行星至行星主限（Placidus 比例半日弧）：
const auto between_bodies =
    *qizheng::western::primary_directions_between_bodies(chart);
// between_bodies.directions[] 固定 90 个有序对；正逆弧在 [0,180]。
// 黄道平行/反平行（Ptolemaic 等赤纬黄道点）：
const auto parallels =
    *qizheng::western::primary_directions_zodiacal_parallels(chart);
// 每个有序对/类型最多两条（两个等效黄道度数），按源→目标→类型→黄经排。
// 十曜至十二宫头主限：四角沿用 primary_directions，八个非角宫头按比例半日弧。
const auto cusp_directions =
    *qizheng::western::primary_directions_to_house_cusps(chart);
// 固定 120 条（十曜 × 12 宫头）。
// 主限 Placidian rapt parallel（联合同距）：
const auto rapt_parallels =
    *qizheng::western::primary_directions_rapt_parallels(chart);
// 固定 90 个有序对；promissor 为被推动/应用星，significator 为参照星。
// 主限 Placidian mundane parallel（单动点）：参照星固定，被推动星到子午圈
// 另一侧等归一化子午距的第一个位置；固定 90 个有序对。
const auto mundane_parallels =
    *qizheng::western::primary_directions_mundane_parallels(chart);
// 主限 Placidian mundane contra-parallel（世界反平行）：与参照星同一子午
// 圈侧、相反地平线侧等 MD/SA；固定 90 个有序对。
const auto mundane_contra_parallels =
    *qizheng::western::primary_directions_mundane_contra_parallels(chart);
// 主限十曜至七赫尔墨斯点（方向点黄纬视为 0）：固定 70 条。
const auto lot_directions =
    *qizheng::western::primary_directions_to_hermetic_lots(chart);
// 主限十曜至四辅助点（宿命/反宿命/东升/西降，黄纬视为 0）：固定 40 条。
const auto auxiliary_directions =
    *qizheng::western::primary_directions_to_auxiliary_points(chart);
// 主限十曜至映点与对映点（十曜源星，黄纬视为 0，含星体到自身映点）：
// 固定 200 条；按 body→source→kind 排列。
const auto antiscion_directions =
    *qizheng::western::primary_directions_to_antiscia(chart);
// 主限十曜至十二宫头映点与对映点（12 宫头 × 两面，黄纬视为 0）：
// 固定 240 条；按 body→house（1..12）→kind 排列。
const auto house_cusp_antiscia_directions =
    *qizheng::western::primary_directions_to_house_cusp_antiscia(chart);
// 主限十曜至六月球虚点（交点/莉莉丝/近地点，黄纬视为 0，需星历目标）：
// 固定 60 条；node_model 显式选择真/平交点。
const auto lunar_point_directions =
    *qizheng::western::primary_directions_to_lunar_points(
        provider, chart, qizheng::western::NodeModel::TrueNode);
// 主限十曜至六十固定恒星（BSC5 子集，最多 600 条，需星历目标）：
// InMundo 用恒星黄经与黄纬，InZodiaco 只用黄经。
const auto fixed_star_directions =
    *qizheng::western::primary_directions_to_fixed_stars(
        provider, chart);
// 主限固定恒星至四角点（60 星 × 4 角，需星历目标）：最多 240 条；
// InMundo 用恒星位置的真赤道 RA/δ，InZodiaco 只用真黄经（黄纬视为 0）。
const auto fixed_star_angle_directions =
    *qizheng::western::primary_directions_from_fixed_stars(
        provider, chart);
// 主限十曜至本命中点（66 对 × direct/opposite，黄纬视为 0）：固定 1320 条。
const auto midpoint_directions =
    *qizheng::western::primary_directions_to_midpoints(chart);
// 主限十曜至扩展中点（含七赫尔墨斯点的 19 锚点 171 对 × direct/opposite，
// 黄纬视为 0）：固定 3420 条；继承扩展中点表与七赫尔墨斯点前提。
const auto extended_midpoint_directions =
    *qizheng::western::primary_directions_to_extended_midpoints(chart);

// 太阳出没与行星时（需 Qizheng::Ephemeris 目标）；day_weekday 为起始
// 日出所在民用星期。
const auto solar_day =
    *qizheng::western::solar_day_times(provider, target_jd_tdb, location);
const auto hours =
    *qizheng::western::planetary_hours(provider, target_jd_tdb, location,
                                       qizheng::western::Weekday::Friday);

// 月相时刻：在给定 TDB 窗口内搜索新月、上弦、满月、下弦。
const auto lunar_phases =
    *qizheng::western::lunar_phase_times(provider, target_jd_tdb,
                                         target_jd_tdb + 70.0);

// 月相照明：相位角、照亮比例与日月地心距离（核心库，无需星历目标）。
const auto illumination =
    *qizheng::western::moon_illumination(provider, target_jd_tdb);

// 月食几何：给定 TDB 时刻状态与窗口内最大食搜索（核心库）。
const auto lunar_eclipse =
    *qizheng::western::lunar_eclipse_state(provider, target_jd_tdb);
const auto lunar_eclipses =
    *qizheng::western::find_lunar_eclipses(provider, target_jd_tdb,
                                           target_jd_tdb + 365.0);

// 月食接触：由最大食时刻求 P1/U1/U2/U3/U4/P4（TDB）。
const auto eclipse_contacts =
    *qizheng::western::lunar_eclipse_contacts(
        provider, lunar_eclipses.front().maximum_jd_tdb);

// 月食地影模型：默认 Geometric；Danjon 为 NASA 5MCLE 口径。
const qizheng::western::LunarEclipseOptions danjon_shadow{
    qizheng::western::LunarEclipseShadowModel::Danjon};
const auto lunar_eclipse_danjon =
    *qizheng::western::lunar_eclipse_state(
        provider, target_jd_tdb, danjon_shadow);

// 日食几何：给定 TDB 时刻状态与窗口内最大食搜索（核心库）。
const auto solar_eclipse =
    *qizheng::western::solar_eclipse_state(provider, target_jd_tdb);
const auto solar_eclipses =
    *qizheng::western::find_solar_eclipses(provider, target_jd_tdb,
                                           target_jd_tdb + 365.0);

// 日食全局接触：由最大食时刻求 P1/U1/U4/P4（TDB）。
const auto solar_contacts =
    *qizheng::western::solar_eclipse_contacts(
        provider, solar_eclipses.front().maximum_jd_tdb);

// 月食地点可见性（需 Qizheng::Ephemeris 目标）：以最大食时刻与地点求
// 地平线可见性。
const auto lunar_visibility =
    *qizheng::western::lunar_eclipse_visibility(
        provider, lunar_eclipses.front().maximum_jd_tdb,
        qizheng::GeoLocation{39.9042, 116.4074});

// 日食本地见食（需 Qizheng::Ephemeris 目标）：本地最大食、类型、食分、
// 遮掩率、太阳高度与 C1–C4。
const auto solar_locals =
    *qizheng::western::solar_eclipse_local_circumstances(
        provider, solar_eclipses.front().maximum_jd_tdb,
        qizheng::GeoLocation{32.7767, -96.7970});

// 星体升落与中天（需 Qizheng::Ephemeris 目标）：按 UT1/TDB 窗口搜索；
// 事件含升起、落下、上中天与下中天。
const auto moon_events =
    *qizheng::western::rise_set_events(provider, qizheng::Body::Moon,
                                       target_jd_tdb, target_jd_tdb + 3.0,
                                       location);
// 固定恒星每日升落/中天：恒星视为无穷远，不含偕日升落。
const auto sirius_events =
    *qizheng::western::fixed_star_rise_set_events(
        provider, qizheng::western::FixedStar::Sirius,
        target_jd_tdb, target_jd_tdb + 3.0, location);
// 固定恒星黄经相位：默认主相位，次相位可显式启用。
const auto star_aspects =
    *qizheng::western::fixed_star_aspects(provider, chart);
// 恒星之间相位：默认主相位，每对取最佳启用相位。
const auto star_pair_aspects =
    *qizheng::western::fixed_star_pair_aspects(
        provider, target_jd_tdb);
// 固定恒星赤纬平行/反平行：默认 1.2° 容许度。
const auto star_declination_aspects =
    *qizheng::western::fixed_star_declination_aspects(provider, chart);
// 恒星之间赤纬平行/反平行：默认 1.2° 容许度。
const auto star_pair_declination_aspects =
    *qizheng::western::fixed_star_pair_declination_aspects(
        provider, target_jd_tdb);

// 法达：默认含节点、75 年一轮；options 可切换节点位、是否含节点与两轮。
const auto firdaria = *qizheng::western::firdaria_periods(chart);
const auto firdaria_now =
    *qizheng::western::firdaria_at(chart, target_jd_tdb);
// 显式选用 AB 比例子周期：要求含节点，行星主周期九位参与者按 75 年加权。
qizheng::western::FirdariaOptions firdaria_ab;
firdaria_ab.subperiod_method =
    qizheng::western::FirdariaSubperiodMethod::AbProportional;
const auto firdaria_ab_periods =
    *qizheng::western::firdaria_periods(chart, firdaria_ab);
// 深层细分：max_level=6 时第五、六层出现在 children 链；
// firdaria_at 的 deeper_subperiods 依次给出第五、六层匹配子周期。
qizheng::western::FirdariaOptions firdaria_deep;
firdaria_deep.max_level = 6;
const auto firdaria_deep_periods =
    *qizheng::western::firdaria_periods(chart, firdaria_deep);

// 小限：默认从上升点整宫计；返回年度、十二等分月度与每月份十二等分
// 日度的星座、守护星、宫序与起止 TDB。
const auto profection =
    *qizheng::western::profection_at(chart, target_jd_tdb);
// 显式选用十三等分月/日口径；第十三月/日重复年/月主星座。
qizheng::western::ProfectionOptions thirteen_profection;
thirteen_profection.division =
    qizheng::western::ProfectionDivision::ThirteenEqual;
const auto profection_thirteen =
    *qizheng::western::profection_at(
        chart, target_jd_tdb, thirteen_profection);
// 太阳返照年/太阳 30° 月小限：年界/月界随 provider 的真实太阳。
const auto solar_profection =
    *qizheng::western::solar_profection_at(
        provider, chart, target_jd_tdb);

// 黄道释放：显式起运时刻与黄经；L1..L4，默认 360 天古典年、默认到 L2。
const auto releasing = *qizheng::western::zodiacal_releasing(
    chart.request.jd_tdb, fortune_longitude_deg, 30.0);
// 需要更深层时显式要求 L3/L4：
qizheng::western::ZodiacalReleasingOptions zr_options;
zr_options.max_level = 4;
const auto deep_releasing = *qizheng::western::zodiacal_releasing(
    chart.request.jd_tdb, fortune_longitude_deg, 30.0, zr_options);
// 自动从福点/精神点起运；精神点与福点同宫时前移一宫。
const auto fortune_releasing =
    *qizheng::western::zodiacal_releasing_from_chart(
        chart, qizheng::western::LotKind::Fortune, 30.0);
const auto spirit_releasing =
    *qizheng::western::zodiacal_releasing_from_chart(
        chart, qizheng::western::LotKind::Spirit, 30.0);
// fortune_releasing / spirit_releasing 的每个周期带 is_angular、is_peak
// 与 is_major/is_moderate/is_minor；均以福点为锚点，is_peak 仅指福点起
// 第十宫，is_major 指第 1 或第 10 宫。
// 任意显式起运黄经用 zodiacal_releasing_from_chart_longitude。

// 希腊十年：由本命七曜黄经与昼夜定序列；L1..L4（默认 L2），默认 360 天分配年。
const auto decades =
    *qizheng::western::decennials(chart, 80.0);
// options.max_level 可设为 3 或 4，按小年比例递归展开 L3/L4。
// 日周期族：DayCycle 从 L3 起、DayCycleFromL2 从 L2 起（L1 仍 129 个月）、
// DayCycleFromL1 从 L1 起（每个 L1 为 129 天）。
qizheng::western::DecennialsOptions decennials_day;
decennials_day.subdivision =
    qizheng::western::DecennialsSubdivision::DayCycleFromL2;
const auto decades_day =
    *qizheng::western::decennials(chart, 80.0, decennials_day);

// 古典尊贵：七曜的庙/旺/三分/界/十度与陷/弱；options 可切换三分、界体系。
const auto dignities =
    *qizheng::western::classical_dignities(chart);

// 太阳附近状态：九曜相对太阳；默认日核 17′、焦伤 8°30′、光束下 17°。
const auto solar_proximities =
    *qizheng::western::solar_proximities(chart);

// 行星黄经相位：水、金、火、木、土相对太阳的东出/西入。
const auto planetary_phases =
    *qizheng::western::planetary_phases(chart);

// 偶然尊贵基础评分：宫位、运动/速度、太阳距离、月盈亏与东出/西入。
const auto accidental_dignities =
    *qizheng::western::accidental_dignities(chart);
// 偶然尊贵的星历扩展：追加北/南交点与 Regulus/Spica/Algol 合相。
const auto star_accidental =
    *qizheng::western::accidental_dignities_with_ephemeris(
        provider, chart, qizheng::western::NodeModel::TrueNode);
// 尊贵合计：必然 + 同类型互容 + 偶然。
const auto dignity_totals =
    *qizheng::western::dignity_totals(chart);
// 星历层尊贵合计：必然 + 同类型互容 + 含节点与固定恒星的偶然分。
const auto star_dignity_totals =
    *qizheng::western::dignity_totals_with_ephemeris(
        provider, chart, qizheng::western::NodeModel::TrueNode);

// 月空亡：离开当前星座前是否还有托勒密入相；范围可选传统或现代。
const auto void_of_course =
    *qizheng::western::void_of_course_moon(chart);
// 月空亡的 Lilly 容许度变体：后 12° 按 12.5° 应用容许度。
qizheng::western::VoidOfCourseOptions voc_lilly;
voc_lilly.model =
    qizheng::western::VoidOfCourseModel::LillyOrb;
const auto lilly_void =
    *qizheng::western::void_of_course_moon(
        chart, voc_lilly);

// 喜乐宫与昼夜宗派：七古典行星的传统喜乐宫和宗派状态。
const auto planetary_joys =
    *qizheng::western::planetary_joys(chart);
const auto planetary_sects =
    *qizheng::western::planetary_sects(chart);
// 宗派半球与 hayz：按行星几何高度与自身性别判定 halb/hayz。
const auto planetary_hayz =
    *qizheng::western::planetary_hayz(chart);

// 七古典行星之间的接纳；默认只按尊贵关系，可显式要求相位。
const auto reception_set =
    *qizheng::western::receptions(chart);

// 尊贵评分与宫神星；朔望由 provider 搜索，结果取月亮朔望黄经。
const auto dignity_score_set =
    *qizheng::western::dignity_scores(chart);
const auto prenatal_syzygy =
    *qizheng::western::prenatal_syzygy(
        provider, chart.request.jd_tdb);
const auto almuten =
    *qizheng::western::almuten_figuris(provider, chart);

// 映点/对映点位置、直接接触，以及赤纬位置与平行/反平行。
const auto antiscia =
    *qizheng::western::antiscion_positions(chart);
const auto antiscion_contact_set =
    *qizheng::western::antiscion_contacts(chart);
const auto house_cusp_antiscia =
    *qizheng::western::house_cusp_antiscia(chart);
const auto antiscion_aspects =
    *qizheng::western::antiscion_aspects(chart);
const auto house_cusp_antiscion_aspects =
    *qizheng::western::house_cusp_antiscion_aspects(chart);
// 真太阳时：由本命太阳时角与东经求。
const auto solar_time =
    *qizheng::western::apparent_solar_time(chart);
// 平太阳时与均时差（真太阳时 − 平太阳时）。
const auto mean_solar_time =
    *qizheng::western::mean_solar_time(chart);
const auto equation_of_time =
    *qizheng::western::equation_of_time(chart);
const auto declinations =
    *qizheng::western::declination_positions(chart);
const auto declination_parallels =
    *qizheng::western::declination_aspects(chart);

// 太阳返照：目标时刻前后 3 天内查找；返回 TDB，再换算 TT/UT1 建盘。
const auto solar_return = qizheng::western::find_return(
    provider, qizheng::western::ReturnBody::Sun,
    chart.bodies[0].ecliptic.longitude_deg, jd_tdb + 365.2422, 3.0);
const double return_tt = *qizheng::tt_jd_from_tdb(solar_return->jd_tdb);
const double return_ut1 = *qizheng::ut1_jd_from_tdb(solar_return->jd_tdb);

// 流年叠盘：流年时刻的十曜叠加到本命盘，宫位仍按本命宫头。
const qizheng::western::TransitChart transit =
    *qizheng::western::build_transit_chart(provider, chart, jd_tdb + 30.0);
// transit.bodies[] 为流年十曜；transit.aspects[] 为流年→本命相位。

// 流年相位范围搜索：单个流年星体在本命十曜中的精确相位时刻。
const auto transit_events = *qizheng::western::find_transit_aspects(
    provider, chart, qizheng::Body::Sun, jd_tdb, jd_tdb + 30.0);
// transit_events[] 按时间升序；每项含本命星体、相位、瞬时时黄经/角距。

// 流年星体对本命上升/中天的精确相位搜索（仅读取 Chart::angles）。
const auto transit_angle_events =
    *qizheng::western::find_transit_angle_aspects(
        provider, chart, qizheng::Body::Sun, jd_tdb, jd_tdb + 30.0);
// transit_angle_events[] 含 angle（Ascendant/Midheaven）与相位/黄经/残差。

// 流年星体对本命十二宫头的精确相位搜索（仅读取 Chart::houses）。
const auto transit_house_cusp_events =
    *qizheng::western::find_transit_house_cusp_aspects(
        provider, chart, qizheng::Body::Sun, jd_tdb, jd_tdb + 30.0);
// transit_house_cusp_events[] 含 house（1..12）、相位、黄经与残差。

// 流年星体之间的精确相位搜索（太阳—月亮，不读取本命盘）。
const auto transit_pair_events =
    *qizheng::western::find_transit_pair_aspects(
        provider, qizheng::Body::Sun, qizheng::Body::Moon, jd_tdb,
        jd_tdb + 30.0);
// transit_pair_events[] 含 first_body/second_body、相位、双向黄经与残差。

// 次限推运：默认 1 天 = 1 回归年；推运盘需显式换算 UT1/TT 后重建。
const auto progression = qizheng::western::secondary_progression_moment(
    jd_tdb, jd_tdb + 30.0 * 365.2422);
const double progression_tt =
    *qizheng::tt_jd_from_tdb(progression->progressed_jd_tdb);
const double progression_ut1 =
    *qizheng::ut1_jd_from_tdb(progression->progressed_jd_tdb);
const qizheng::western::Chart progressed_chart =
    *qizheng::western::build_chart(
        provider,
        qizheng::western::ChartRequest{
            progression->progressed_jd_tdb, progression_ut1,
            progression_tt, location});

// 三限（T I，1 天 = 1 回归月）：默认月长 27.321582 天，直接得到推进 TDB。
const auto tertiary_progression =
    qizheng::western::tertiary_progression_moment(
        jd_tdb, jd_tdb + 5.0 * 365.2422);

// T II/minor（1 月 = 1 年）：默认月长 29.530588 天、年长 365.2422 天。
const auto tertiary_ii_progression =
    qizheng::western::tertiary_ii_progression_moment(
        jd_tdb, jd_tdb + 5.0 * 365.2422);

// T II/minor 相位范围搜索：目标日期范围先映射为推进时段再搜索。
const auto tertiary_ii_events =
    *qizheng::western::find_tertiary_ii_progression_aspects(
        provider, chart, qizheng::Body::Sun,
        jd_tdb + 365.2422, jd_tdb + 3.0 * 365.2422);
// tertiary_ii_events[] 按目标日期升序；每项含目标/推进 TDB、年龄年数、
// 本命星体、相位类型、推运黄经、角距与残差。

// 次限推运相位范围搜索：目标日期范围先映射为推进时段再搜索。
const auto progression_events =
    *qizheng::western::find_progression_aspects(
        provider, chart, qizheng::Body::Sun,
        jd_tdb + 365.2422, jd_tdb + 30.0 * 365.2422);
// progression_events[] 按目标日期升序；每项含目标/推进 TDB、年龄、
// 本命星体、相位类型、推运黄经、角距与残差。

// 太阳弧角：按次限压缩率求推进太阳与本命太阳之差，统一前进本命十曜。
const qizheng::western::SolarArcChart solar_arc =
    *qizheng::western::build_solar_arc_chart(
        provider, chart, jd_tdb + 30.0 * 365.2422);
// solar_arc.arc_deg 为太阳弧；bodies[] 为方向十曜并按本命宫头落宫；
// solar_arc.aspects[] 为方向→本命相位；默认主要五项，次相位可选启用。

// 太阳弧相位范围搜索：目标日期范围先映射为推进时段再搜索太阳。
const auto solar_arc_events =
    *qizheng::western::find_solar_arc_aspects(
        provider, chart, qizheng::Body::Sun,
        jd_tdb + 365.2422, jd_tdb + 30.0 * 365.2422);
// solar_arc_events[] 按目标日期升序；每项含目标/推进 TDB、年龄、
// 太阳弧、方向黄经、本命星体、相位类型、角距与残差。

// 关系盘（合盘）：假设 partner_chart 已由另一张 ChartRequest 建好。
const qizheng::western::RelationshipChart relationship =
    *qizheng::western::build_relationship_chart(chart, partner_chart);
// relationship.base_bodies[i].other_house 是 base 星落 partner 宫位；
// relationship.partner_bodies[i].other_house 反之；
// relationship.aspects[] 为 base→partner 跨盘相位。

// 组合中点盘：两盘对应星体与宫头取较短弧中点。
const qizheng::western::CompositeChart composite =
    *qizheng::western::build_composite_chart(chart, partner_chart);
// composite.bodies[] 为合成十曜；composite.houses 为合成宫头；
// composite.aspects[] 为合成盘内部相位；默认主要五项，次相位可选启用。

// 戴维森时空盘（需 Qizheng::Ephemeris 目标）：显式 UT1 与地点；时间取
// UT1 平均，空间取纬度平均与较短弧经度平均，再重建中点时刻/地点的真实盘。
const qizheng::western::DavisonBirth davison_first{
    jd_ut1, location};
const qizheng::western::DavisonBirth davison_second{
    jd_ut1 + 1000.0, qizheng::GeoLocation{40.7128, -74.0060}};
const qizheng::western::Chart davison =
    *qizheng::western::build_davison_chart(
        provider, davison_first, davison_second);
// 马盘：一方本命与戴维森关系盘再做一次戴维森中点；两方各调用一次。
const qizheng::western::Chart marks_a =
    *qizheng::western::build_marks_chart(
        provider, chart, davison);
```

## 验证与精度

- `qizheng.western` 测试覆盖：
  - ERFA 2.0.1 `gmst06`/`gst06a` 的 GMST、GAST、真黄赤交角参考值，
    阈值 `1e-6°`；qizheng 使用 IAU 2000B，GAST 与 ERFA 的 2000A 结果
    允许微小模式差；
  - 极区上升点（ADR-0519）：LAST 270°/ε 23.44/φ 80° → 上升 0°、中天
    270°；LAST 90°/φ 80° → 180°/90°；LAST 30°/φ −89° →
    182.220937091°/32.181397713°；退化 LAST 270°/ε 23.4/φ 66.6° 与边界
    LAST 270°/ε 15°/φ 67° → 0°/270°；开发期 912 组网格与 Swiss 2.10.03
    E 的 `ascmc[0]`/`ascmc[1]` 一致（最大差 4.95e-10°）；
  - 极区宫制收尾（ADR-0520、ADR-0521）：Campanus 在 LAST 30°/ε 23.4/
    φ −89° 与 −80°、Regiomontanus 与 Topocentric 在 LAST 30°/ε 23.4/
    φ −89°、APC 在 LAST 90°/ε 23.4/φ −70° 与 LAST 270°/ε 23.4/φ 67° 的
    12 宫头与 Swiss 2.10.03 一致（1e-6°）；APC 闭式实现经 1008 组网格
    核对（最大差 2.6e-11°）；Placidus 在 |φ| ≥ 90° − ε 显式拒绝；开发期
    22 宫制高纬网格各 160 例全部一致或双方报错（共 3520 例）；
  - Swiss Ephemeris 2.10.03 的 Placidus 宫头与上升/中天参考，覆盖
    J2000、北京、赤道、60°N、悉尼（南半球）和 65°N，阈值 `1e-4°`；
  - 同一组六个参考地点核对 Porphyry、Equal、Alcabitius、Campanus、
    Regiomontanus、Koch、Equal(MC)、Morinus、Topocentric 宫头
    （O/E/B/C/R/K/D/M/T），阈值 `1e-4°`；Vehlow 与 Meridian 另以同一
    组地点核对（参考值由 ERFA GAST 与参考上升/中天按公开公式独立推出），
    并核对 Vehlow 的 30° 等分、Meridian 与纬度无关及第 10/4 宫头等于
    中天/天底、两者在 89°N 的可计算性；
  - Pullen SD/SR（ADR-0242）：赤道、恒星时 0° 时 `q=90°` 两套宫制均退化
    为等宫（90°,120°,…,60°）；65°N、66°N、89°N 样例核对宫头 1/4/7/10
    等于上升/天底/下降/中天、12 宫宽和为 360°、对宫宫宽相等、象限宽和
    为 `q` 与 `180°−q`、侧翼相等，SD 的差值 `n` 与 `q<30°` 零宽修正
    （压缩中宫宽 0、侧翼 `q/2`），SR 的压缩/扩张比值一致且满足
    `q·r³(2+r)/(2r+1)=180°−q`；70°N、恒星时 240° 时经极区上升点修正
    四角顺序成立，两套宫制 12 宫头与 Swiss 2.10.03 参考一致；
  - Koch 在 66°N 可计算、67°N 返回错误；
  - 整宫制宫头与上升星座起点的一致性；
  - APC（ADR-0280、ADR-0521）：LAST 0/123.456、纬度 0/40/60/−30 与六个
    参考地点核对 12 宫头有限且 [0,360)、1/4/7/10 等于上升/天底/下降/中天；
    8 个中间宫头逐项以独立几何验证其在各自位置圈上且与锚点同侧；
    非有限 LAST、0° 交角与 90° 纬度返回错误；
  - Natural Gradient（ADR-0281）：LAST 0/123.456、交角 23.4/10、纬度
    0/40/−30/89 组合下核对 12 宫头恒为 0..330，`house_of_longitude` 将
    0°/30°/359° 判为 1/2/12 宫；非有限 LAST、0° 交角、90° 纬度报错；
  - Horizontal（ADR-0505）：LAST {123.456, 280.457} × ε {23.4, 15} ×
    纬度 {0, ±10, ±40, ±60, ±89} 网格核对宫头 1/2/3/5/6 的方位角与对宫
    +180°、第 4/10 宫头为天底/中天；Swiss 2.10.03 H 参考样本（lat 40/−30）
    差 < 1e-6°；赤道首宫头为 0°（东点）；黄道过天顶/天底与 LAST/ε/纬度
    非法路径报错；
  - Sunshine（Treindl）（ADR-0514）：9 组 Swiss 2.10.03 I 参考样本核对
    12 宫头（差 < 1e-6°）；核对 1/10/4/7 宫头与上升/中天（80°N 轴交换
    时同时 +180°）；覆盖 80°N 中天翻转、89°N、−30°、赤道；200°/70°N 的
    ±20° 太阳赤纬退化输入报错；四参调用、太阳赤纬 NaN/±90°/越界与
    LAST/交角/纬度非法报错；五参对 Placidus/整宫制/Porphyry/Horizontal
    与四参一致；
  - Sunshine（Treindl）接入 `build_chart`（ADR-0515）：桩 provider 核对
    `build_chart` 以 provider 太阳视位置与真黄赤交角求赤纬后与直接五参
    `house_cusps` 的 12 宫头一致（1e-9°）；provider 太阳失败与太阳黄经
    非有限返回 `houses: sun declination:` 错误；无 provider 的
    `house_cusp_phased_aspects` 对 Sunshine 盘报错。真实 DE440s 在 kJd、
    北京构建 Sunshine 盘：太阳
    视赤纬 −19.917688722° 对 Swiss 2.10.03 的 −19.917688698°（差约 2.4e-8°，
    阈值 1e-7°），宫头与直接五参一致（1e-12°）；
  - Sunshine 宫头入相/出相（ADR-0516）：桩 provider 核对带 provider 的
    `house_cusp_phased_aspects` 对 Sunshine 盘成功，逐条 `application` 与
    独立 ±0.001 天五参宫头速度一致；无 provider 重载对 Sunshine 报错；
    非 Sunshine 带 provider（含 Sun 失败 provider）与无 provider 结果一致；
    Sun 失败返回 `sun declination` 上下文。真实 DE440s 的
    `fixed_star_cusp_phased_aspects` 对 Sunshine 盘成功且非空，首条相位
    `application` 与独立恒星速度、±0.001 天五参宫头速度一致；
  - Sunshine（Makransky）（ADR-0517）：9 组 Swiss 2.10.03 'i' 参考样本
    核对 12 宫头（差 < 1e-6°）；核对 1/10/4/7 宫头与上升/中天（轴翻转时
    只上升 +180°、中天不变）；四参调用、太阳赤纬 NaN/±90°、
    |tan δ⊙ tan φ| ≥ 1 报错；桩 `build_chart` 的 Makransky 盘与直接五参
    一致（1e-9°）；真实 DE440s 的 Makransky 盘
    `fixed_star_cusp_phased_aspects` 与 provider `house_cusp_phased_aspects`
    成功；
  - 非法 UT1/TT、黄赤交角、纬度、未知宫制及 70°N Placidus 的错误路径；
  - 高奎林 36 扇区（ADR-0287）：LAST {0,100,210} × 交角 {23.4,10} ×
    纬度 {0,40,−30} 共 18 组，核对扇区起点 1/10/19/28 等于上升/中天/
    下降/天底、8 个扇区起点与对应 Placidus 宫头一致（1e-9°）、36 个宽度
    为正且和为 360°；对每个起点核对 `sector_of` 的起点/中点/两侧边界
    归属（起点顺时针 1e-6° 属于该扇区、逆时针属于前一扇区，扇区 1 的
    前一扇区为 36）；错误路径覆盖 LAST NaN、交角 0°、纬度 90°、89°N、
    黄经 NaN 与全零边界；
  - 高奎林分区与统计（ADR-0298）：1..36 全表正区/中性区与标准一致、
    0/37 报错与名称；以 10 个扇区起点构造十曜，核对边界归属、`zone`、
    逐扇区计数、正区 7/中性区 3 与扇区表回显；十曜全落扇区 1 时计数 10、
    黄经 +360° 归一；错误路径（GAST NaN、交角 0、纬度 95°/89°N、地点
    经度 NaN、十曜黄经 NaN）；真实 DE440s 核对每曜扇区/分区与独立重算
    一致、计数合计 10。
  - `local_apparent_sidereal_time_deg` 的经纬度归一化。
  - ayanamsa（ADR-0216、ADR-0467、ADR-0470）：Lahiri 的 J2000 官方锚定值、
    Fagan/Bradley 的 B1950 字面锚定与 J2000 公共值、P03 世纪进动、真值与
    `earth_orientation` 章动的一致性、双向换算与跨 0°/360° 回绕，以及
    非法 TT/黄经/枚举错误路径；Krishnamurti 的 J1900.0 锚点（Mean）、
    名称、与 Lahiri 之差在两日期恒定；Raman 的 J1912.0 锚点（Mean）、
    名称与同样检查；Yukteshwar 的 1894 年春分锚点（Mean）、名称、小于
    Lahiri 与 Raman 及同样检查；Usha/Shashi 的 J1900.0 锚点（Mean）、
    名称、小于 Lahiri 与 Yukteshwar 及同样检查；DeLuce 的 JD 1721057.5
    零锚点（Mean）、名称、大于 Lahiri 及同样检查；Hipparchos 的
    JD 1674484.0 负锚点（Mean 归一化为 `360° − 9.33333°`）、名称、J2000
    在 15°..25° 之间并与 Lahiri 之差在两日期恒定；Sassanian 的
    JD 1927135.8747793 零锚点（Mean）、名称、J2000 在 15°..25° 之间并与
    Lahiri 之差在两日期恒定；Babylonian/Britton 的 JD 1721057.5 负锚点
    （Mean 归一化为 `360° − 3.2°`）、名称、J2000 在 20°..30° 之间并与 Lahiri
    之差在两日期恒定；Vettius Valens 的 JD 1775845.5 负锚点（Mean 归一化为
    `360° − 2.9422°`）、名称、J2000 在 20°..30° 之间并与 Lahiri 之差在两
    日期恒定；六个 499 CE 印度体系（Suryasiddhanta、Suryasiddhanta,
    mean Sun、Aryabhata、Aryabhata, mean Sun、SS Revati、SS Citra）以表
    驱动核对锚点 Mean、名称、J2000 范围（前四者 20°..22°、SS Revati
    20°..21°、SS Citra 22°..24°）与对 Lahiri 差恒定；六个巴比伦重建
    体系（Babylonian/Kugler 1/2/3、Huber、Eta Piscium、Aldebaran = 15 Tau）
    以表驱动核对锚点 Mean、名称、J2000 范围（Kugler 1 23°..24°、Kugler 2/
    Huber/Eta Piscium/Aldebaran 24°..25.5°、Kugler 3 25°..26.5°）与对
    Lahiri 差恒定；十个剩余有锚点体系（J2000、J1900、B1950、Aryabhata 522、
    Lahiri 1940、Lahiri VP285、Krishnamurti-Senthilathiban、Lahiri ICRC、
    Skydram (Mardyks)、Galactic Equator (Fiorenza)）以表驱动核对锚点 Mean、
    名称、J2000 范围与对 Lahiri 差恒定；
  - 自定义 ayanamsa 锚点（ADR-0430）：以 Lahiri/Fagan 锚点值构造
    `AyanamsaAnchor` 后与系统 Mean/True 值逐位一致、任意锚点 J2000 12.5°
    到 J2100 等于 `12.5 + (Lahiri J2100 − Lahiri J2000)`、双向换算与
    回绕/往返、NaN 锚点 TT/值、非法 kind、NaN TT/黄经错误；真实 DE440s
    以两套锚点在本命 TT 与系统重载差 ≤ 1e-12。
  - 真实 DE440s 核对本命 TT 的真/平 ayanamsa 与 GAST−GMST 推出的章动
    一致，并对本命太阳视黄经做热带↔恒星换算往返。
  - 恒星黄道自定义锚点（ADR-0451）：桩盘以 Lahiri 锚点值调用
    `sidereal_chart(source, anchor, Mean)` 与系统重载一致（1e-12）、回显
    anchor/kind 与 `request.options.sidereal.anchor`，NaN 锚点与已标记输入
    报错；`build_chart` 锚点选项与直接锚点重载一致并回显 anchor，
    `enabled=false` 时保持热带；
  - 恒星黄道化 `Chart`（ADR-0231）：桩盘核对 Lahiri/Mean 的十曜黄经、
    星座/度数、速度与逆行重算、黄纬与落宫保留、上升/中天与十二宫头、
    相位与除恒星标记外的请求字段不变、源 `Chart` 不变；Fagan/Bradley/True
    已知章动时刻；非有限输入与非法枚举错误。真实 DE440s 以 Lahiri/True
    逐项核对并以 `sidereal_longitude_deg` 交叉核对。
  - 恒星黄道 `ChartOptions`/`build_chart`（ADR-0232）：桩测试核对输出
    标记、默认热带、已标记盘拒绝重复转换；真实 DE440s 比较启用选项的
    `build_chart` 与直接 `sidereal_chart` 的十曜、星座、速度/逆行、落宫、
    上升/中天、宫头与相位，并核对源盘不变、非法体系错误。
  - Spica 定义动态 ayanamsa（ADR-0442，真实 DE440s）：核对
    `spica_ayanamsa_deg` 等于 `normalize(Spica 视黄经 − 180°)`、Spica 恒星
    黄经为 180°（1e-12°）、`spica_sidereal_chart` 的 ayanamsa 与 TDB ±0.5
    天中心差分速度、十曜黄经/星座/速度/逆行/黄纬/落宫、上升/中天、宫头、
    相位与 `request.options.sidereal.enabled=false`；错误路径覆盖已标记
    恒星输入、NaN 体黄经与 NaN TDB。
  - 通用恒星定义动态 ayanamsa（ADR-0448，真实 DE440s）：以 Spica + 180°
    核对 `star_ayanamsa_deg`/`spica_ayanamsa_deg` 与两套整盘一致；
    以 Regulus + 150° 核对自星黄经 150°、整盘十曜/上升/中天/宫头换算与
    定义回显；错误路径覆盖非法恒星、NaN 指定黄经、NaN TDB、NaN 体黄经与
    已标记恒星输入。
  - 命名动态 ayanamsa（ADR-0507，真实 DE440s）：True Citra 与
    `spica_ayanamsa_deg` 逐位一致；True Mula 等于
    `normalize(Shaula 视黄经 − 240°)`、与 `star_ayanamsa_deg(...Shaula,
    240°)` 与 `star_sidereal_chart` 的 ayanamsa 一致、Shaula 恒星黄经为
    240°、速度与 TDB ±0.5 天中心差分一致；错误覆盖 NaN TDB。
  - 命名动态 ayanamsa（ADR-0508，真实 DE440s）：True Revati 与 True
    Pushya 在 J2000 约为 20.044°/22.722°（±0.05°）、J2000→J2100 变化约
    1.3972°（±0.02°）；本命日期值在预期范围；NaN TDB 返回错误。
  - 银心动态 ayanamsa（ADR-0509，真实 DE440s）：J2000 四个口径约为
    26.84220°/356.84220°/22.46526°/20.03523°（±0.05°）；0 Cap = 0 Sag −
    30°、Gil Brand = 0 Sag − 4.37694°（1e-9）；J2000→J2100 0 Sag 变化约
    1.4020°、Dhruva 极投影变化约 1.4641°（±0.02°）；NaN TDB 返回错误。
  - 银道面动态 ayanamsa（ADR-0510）：J2000 约 30.0194°/30.0722°/23.4056°
    （±0.03°）；Mula = Galactic Equator − 6°40′（1e-9）；现代 − IAU 1958
    约 0.05287°；J2000→J2100 变化约 1.4094°（测试以 1.3972° ± 0.02°
    容差覆盖交角效应）；NaN TDB 返回错误。
  - 最后三体系（ADR-0511）：Djwhal Khul 与 J.N. Bhasin 核对 J1900 锚点
    （1e-9）、名称、J2000 范围与对 Lahiri 差恒定；True Sheoran 核对 J2000
    约 25.2306°（±0.03°）、与 True Pushya 之差 2.50735778375°（1e-9）、
    J2000→J2100 约 1.3972°（±0.02°）与 NaN TDB 错误。
  - 命名动态统一入口（ADR-0512，真实 DE440s）：12 个枚举逐一核对
    `named_dynamic_ayanamsa_deg` 与对应独立函数一致（1e-12）与名称；
    `named_dynamic_sidereal_chart` 的 ayanamsa、速度、十曜黄经/速度/逆行/
    星座、上升/中天与十二宫头与独立换算一致（1e-12）、
    `request.options.sidereal.enabled=false`、aspects 条数不变；非法枚举、
    NaN TDB、NaN 体黄经与已标记输入报错。
- 同一测试还使用桩 provider 的十曜固定视位置与速度：
  - 核对十曜顺序、经度、速度、逆行、星座/度数与宫位；
  - 用 2025-08-01、北京 Placidus 盘核对上/中天与宫头，并覆盖全部五类
    主相位与六个可选次相位、单条相位容许度覆盖、provider 失败和非法请求；
  - 默认仍为 6 条主相位；六个可选容许度全设为 2° 后核对 14 条相位
    （新增 8 条次相位），逐条核对双方、类型、精确角、实际角距与误差；
  - 六种次相位分别在隔离桩中核对：其余星体同在 0°、主相位容许度为 0，
    目标星体置于精确角，每种得到 9 条对应次相位且太阳→太阴数值正确；
    同时核对 11 个中文名与六个可选容许度的负值错误；
  - 流年/推运/太阳弧精确搜索默认只返回主相位；半六合容许度设为 1°
    后，流年 30 天由 4 条增至 8 条（新增 4 条半六合），推运与太阳弧
    10–12 年各由 1 条增至 2 条（半六合与六合同刻）；三类搜索的负可选
    容许度均返回错误；
  - 相位选择与自定义容许度见 `western_test.cpp`。
- 星体容许度与入相/出相（ADR-0200）：
  - 桩盘核对默认 Lilly 表与 moiety 13.5°；太阳/月亮 118°拱相在月亮
    较快、较慢、同速与逆行时分别得到 Applying、Separating、Neither、
    Separating；精确拱相与同速均为 Neither；
  - 太阳/土星 19°间隔：moiety 12°不含、Sum 24°含为合相并判入相；
    太阳/天王星在零容许度时不参与、显式给 5°后按 10°匹配；
  - 覆盖缺星曜、非有限黄经/速度/容许度、非法组合与求和溢出，并确认
    不依赖宫头、上升/中天与黄纬；
  - 真实 DE440s 核对默认表、moiety 容许度、仅七古典参与、配对顺序与
    入相/出相重算一致。
- 月球虚点参与黄经相位（ADR-0495）：
  - 桩盘（十曜 42°..300°；真交点 345.27°/165.27°、平莉莉丝 236.66°、
    真莉莉丝 250°、平近地点 56.66°、真近地点 70°）默认 31 条；逐条核对
    成员顺序、分离与残差，首条太阳—水星拱相（119°、残差 1°）与北交点—
    南交点冲相（180°）；启用半六合（2°）后 37 条且含 6 条半六合；平交点
    回显，负容许度、NaN 十曜/宫头/时刻、非法 `NodeModel` 与 provider 失败
    报错；
  - 真实 DE440s（`NodeModel::TrueNode`）逐事件独立重算分离与残差、按
    枚举序无重复；启用半六合（8°）出现半六合；错误路径齐备；
    `qizheng.western` 2.17 秒、`qizheng.chart_jpl` 4.26 秒通过。
- 应用月球虚点相位语义视图及只读 LAP 状态（ADR-0496）：
  - `app_test.cpp` 以测试本命盘、provider 与 `NodeModel::TrueNode` 独立调用
    `lunar_point_aspects`，按十曜中文名、`lunar_point_name`、相位中文名与
    三位小数拼装每条行与摘要，核对 `aspects`/`aspects_text`/`summary`；
    启用 `semi_sextile_deg = 8.0` 后与领域一致并出现半六合，负容许度、非法
    `NodeModel`、NaN 十曜与 NaN 宫头返回错误；真实 LAP 读取
    `state.lunar_point_aspects`（`十曜与六月球虚点 · 真交点 · 65 条黄经
    相位`）与 `state.lunar_point_aspects_list`（2199 字符，首条 `太阳 合相
    月亮 分离 7.779° 容许 7.779°`），启动 8.55 秒。
- 七赫尔墨斯点参与黄经相位（ADR-0497）：
  - 桩盘以 `hermetic_lots` 独立的七点与十曜核对：逐条成员顺序、角距与残差、
    升序无重复、`day_chart` 回显；启用半六合（8°）后条数增加并出现半六合；
    负容许度、NaN 十曜/上升/宫头/太阳黄纬报错；
  - 真实 DE440s 以 `hermetic_lots(*natal)` 独立重算 17 点，逐事件核对
    角距与残差、枚举序无重复、`day_chart` 回显；启用半六合（8°）后条数
    增加并出现半六合；错误路径齐备；`qizheng.western` 2.17 秒、
    `qizheng.chart_jpl` 4.32 秒通过。
- 应用七赫尔墨斯点相位语义视图及只读 LAP 状态（ADR-0498）：
  - `app_test.cpp` 以测试本命盘独立调用 `hermetic_lot_aspects`，按十曜中文名、
    `lot_name`、相位中文名与三位小数拼装每条行与摘要，核对
    `aspects`/`aspects_text`/`summary`；启用 `semi_sextile_deg = 8.0` 后与
    领域一致并出现半六合，负容许度、NaN 上升与 NaN 宫头返回错误；真实
    LAP 读取 `state.hermetic_lot_aspects`（`十曜与七赫尔墨斯点 · 夜盘 ·
    55 条黄经相位`）与 `state.hermetic_lot_aspects_list`（1830 字符，首条
    `太阳 合相 月亮 分离 7.779° 容许 7.779°`），启动 8.88 秒。
- 四辅助点参与黄经相位（ADR-0499）：
  - 桩盘以 `auxiliary_points` 独立的四点与十曜核对：逐条成员顺序、角距与
    残差、升序无重复、GAST/交角/纬度回显；启用半六合（8°）后条数增加并
    出现半六合；负容许度、NaN 十曜、NaN GAST、交角 0、纬度 91 与 NaN 宫头
    报错；
  - 真实 DE440s 以 `auxiliary_points(*natal)` 独立重算 14 点，逐事件核对
    角距与残差、枚举序无重复、回显字段；启用半六合（8°）后条数增加并出现
    半六合；错误路径齐备；`qizheng.western` 2.12 秒、`qizheng.chart_jpl`
    4.26 秒通过。
- 应用四辅助点相位语义视图及只读 LAP 状态（ADR-0500）：
  - `app_test.cpp` 以测试本命盘独立调用 `auxiliary_point_aspects`，按十曜
    中文名、`auxiliary_point_name`、相位中文名与三位小数拼装每条行与摘要，
    核对 `aspects`/`aspects_text`/`summary`；启用 `semi_sextile_deg = 8.0`
    后与领域一致并出现半六合，负容许度、NaN GAST、交角 0、纬度 91 与 NaN
    宫头返回错误；真实 LAP 读取 `state.auxiliary_point_aspects`（`十曜与
    四辅助点 · 47 条黄经相位`）与 `state.auxiliary_point_aspects_list`
    （1578 字符，首条 `太阳 合相 月亮 分离 7.779° 容许 7.779°`），启动
    8.96 秒。
- 十二宫头之间入相/出相（ADR-0453）：
  - 桩盘（J2000、地点 0/0、Placidus 宫头）核对成员 1..12、`first < second`、
    按对升序无重复、`exact_angle_deg` 属五主相位、`orb_deg =
    |separation_deg − exact_angle_deg|` 与 `application` 合法；自定义
    `conjunction_deg=30` 可调用；负刑容许度、NaN 宫头、非法纬度、NaN UT1、
    非法宫制报错；`sidereal.enabled=true`（Lahiri）与相同值锚点模式结果
    一致；
  - 真实 DE440s 核对成员合法、按对无重复与 `orb_deg` 关系。
- 占星地理线（ADR-0201）：
  - 桩盘以十曜固定黄经/黄纬（月亮含 10°黄纬）核对日期真赤道 RA/δ、
    MC/IC 经度、角点名称、默认选项与 40 条线顺序；
  - 核对中天/天底全纬度经度恒定并满足地方视恒星时条件；上升/下降线
    每个采样点满足地平高度为零、升落分支符号与预期时角；
  - 核对 `90 - |δ|` 自然纬度截断、采样上限端点、经度 `180` 归入
    `(-180, 180]`；覆盖选项非法、样本过多、缺曜、非有限/越界黄经黄纬、
    非有限 GAST 与非法真黄赤交角错误；确认不依赖宫头、上升/中天、地点、
    GMST 与速度；
  - 真实 DE440s 核对默认 40 条线、RA/δ 与既有赤纬结果一致、经度范围、
    纬度单调性、极圈/采样端点；每条线最接近赤道的采样点用 provider
    独立重算的时角和高度满足中天/天底或上升/下降条件。
- 地理线地点最近距离（ADR-0253）：
  - 桩盘十曜全部黄经 0°/黄纬 0°、GAST 100°、真黄赤交角 23.4392911°：
    太阳 MC 经度 −100°；空地点列表 `line_count` 为 40；
  - 地点 (35°, −100°) 距离 0、线下标 0、类型中天、星体太阳、最近点
    (35°, −100°)；赤道地点 (0°, −99°) 距离 1°，纬度 60° 的
    (60°, −99°) 距离为 `asin(cos 60° × sin 1°)`；多地点结果保持输入
    顺序；
  - 错误路径覆盖南北极、非有限经纬度、非法选项、缺曜、非有限 GAST 与
    空列表仍校验；极轴月亮使两条 AC/DC 线为空时仍成功并跳过空线；
  - 真实 DE440s 取太阳四条线中点作为地点核对距离约 0 且最近点重合，
    再取赤道地点（太阳 MC 经度 + 1°）核对距离不超过 1°。
- ACG 本地成角时间窗（ADR-0299，位于 `qizheng.acg_timing` 与
  `chart_jpl_test`）：
  - 线性桩 provider（1 天窗口、赤道地点、默认 1° 容许度、0.02 天步长）
    独立重算每个窗口精确时刻角距（<1e-5°）、升/落方向、边界角距约 1°
    （1e-3°）、范围与排序；以 0.002 天细扫描独立计数每星每角点穿越次数
    并核对一致；`orb_deg=0` 时窗口零宽；
  - 错误路径覆盖非法纬度、非有限经度/起止时刻、空/反向范围、非法
    容许度（负/90/NaN）、非法步长（0/负/NaN）、超过 50000 采样与 provider
    失败；
  - 真实 DE440s 本命地点本命后 1 天窗口：非空且 ≥40、精确时刻角距
    <1e-4°、边界角距约 1°（1e-3°）、范围与排序。
- 地方空间线（ADR-0213）：
  - 桩盘以出生纬度 40°、经度 0°、GAST 90° 核对正西/正东/天球北极/
    天顶/天底的方位与高度，以及十曜赤道坐标与独立球面三角计算；
  - 默认 360°/1° 每线 361 点且首末重合；360°/90° 核对跨北极大圆在
    0°/90°/180°/270°/360° 的坐标；180°/30° 核对每条线到达对跖点；
  - 赤道正东大圆核对 (0°, 0°) 到 (0°, 90°)；确认忽略上升/中天、宫头、
    GMST 与速度；错误路径覆盖非法弧长/步长、样本过多、缺曜、非有限
    黄经/黄纬/GAST/地点、黄纬越界、非法倾角与极点出生地；
  - 真实 DE440s 核对逐曜 RA/δ 与方位/高度、每线 361 点、首末点等于
    出生地、经纬度范围，以及用独立 haversine 核对 0°/90°/180°/270°/
    360° 采样点的大圆距离；另核对 180°/30° 的 7 点与对跖点终点。
- Parans（ADR-0214）：
  - 桩盘以太阳 RA 0°/δ 30°、月亮 RA 90°/δ 30° 核对 Sun–Moon 的六个
    事件：地平-子午四个与地平-地平两个，含 0°/90°/-90°/180° 子午交点
    与 ±50.7684795° 的地平交点；
  - 对全部事件独立核对至少一个地平角、星体顺序、范围、上升/下降高度
    与朝向、中天/天底时角，并核对排序；`30°` 上限时 Sun–Moon 只剩四个；
  - 错误路径覆盖非法上限、缺曜、非有限黄经/黄纬/GAST、黄纬越界与非法
    真黄赤交角；确认忽略上升/中天、宫头、地点、GMST 与速度；
  - 真实 DE440s 核对默认与 `60°` 上限、逐事件高度/时角、范围与对跖
    事件配对。
- 辅助点（ADR-0215）：
  - 桩盘以纬度 40°、经度 0°、GAST 0° 核对宿命点/反宿命点/东升点/
    西降点；东升点 90°、西降点 270°，宿命点与公开公式一致，四个点
    星座与落宫（9、3、4、10）逐一核对；
  - 赤道且 `LST = 90°` 时核对四个点为 0°/180°/180°/0°；赤道且
    `LST = 0°`/`180°` 时返回错误；确认忽略上升/中天、星体、速度与
    GMST，并覆盖非有限/越界输入与宫头不覆盖；
  - 真实 DE440s 用公开公式独立核对四个点黄经、星座度数与落宫，并核对
    宿命点在主垂圈上且取西侧分支、东升点在赤道观测者地平圈上。
- 主限（ADR-0202）：
  - 桩盘把日、月、水、金精确放在中天、天底、上升、下降，核对四条弧
    与出生时精确结果；太阳→天底弧 180° 的直接/逆向年份与符号日期；
  - 核对默认 1°/年与 Naibod `0.9856` 的弧/years/日期；核对
    `PrimaryDirectionTimeKey` 名称（未知枚举为空）、Ptolemy `1.0`/Naibod
    `360/365.2422`/Cardan `(59×60+12)/3600` 速率、未知枚举 `0.0` 与选项
    工厂的速率/年天数/口径；
    用含 5°黄纬的
    木星和南赤纬火星独立重算 RA/δ、AD、OA 后核对上升弧；
  - 覆盖 40 条顺序、目标名称、极轴与极圈错误、缺曜、非有限/越界坐标、
    非有限/非法选项、无效地点与本命 TDB；确认不读取宫头、角度、GMST
    或速度；
  - 真实 DE440s 核对 40 条主限、RAMC、弧与符号日期；用本命中天/上升/
    下降角点独立核对 RAMC、OA 与 OD 关系，并逐星逐角重算 RA/δ、AD、OA/OD。
- 主限 Regiomontanus 极球法（ADR-0522）：
  - 桩盘（40°N/30°E、GAST 100°、RAMC 130°）以独立“绝对极 + 东/西判定”
    公式逐对核对 90 对正逆弧、年数与 TDB（1e-6°）；锚点 Sun→Saturn
    7.464176455°/352.339908492°、Sun→Pluto、Jupiter→Saturn、
    Mercury→Venus、Mars→Jupiter、Sun→Moon=180°；固定 90 条顺序；
  - 南纬 −35° 锚点与逐对核对；`InZodiaco` 逐对核对 Jupiter→Saturn
    94.928352909°/265.071647091° 并忽略非有限黄纬，`InMundo` 报错；
  - 天球极、南北地平点、高纬 80°、非法选项、缺曜与非有限输入报错；
- 主限十曜至十二宫头 Regiomontanus 极球法（ADR-0523）：
  - 桩盘（40°N/30°E、GAST 100°、RAMC 130°、30° 等宫宫头）四角条目与
    `primary_directions` 一致；八个非角宫头以独立“绝对极 + 东/西判定”
    公式逐对核对 120 条正逆弧、年数与 TDB（1e-6°）；锚点 Sun→第2宫
    109.699792845°/222.079576341°、Sun→第11宫、Moon→第3宫、
    Mercury→第5宫、Mars→第12宫、Jupiter→第8宫、Saturn→第6宫、
    Pluto→第2宫；固定 120 条顺序；
  - 南纬 −35° 锚点与逐对核对；`InZodiaco` 逐对核对 Jupiter→第8宫
    21.058251512°/339.535213111° 并忽略非有限黄纬；Naibod 时间键核对
    年数/日期映射；
  - 非有限非角宫头、缺曜、非法选项、非有限星体黄纬与高纬 80° 报错；
    四角宫头黄经非有限时不读取；
- 主限黄道平行族（ADR-0309）：
  - 桩盘独立按等赤纬黄道点与半日弧生成期望，逐条核对顺序、目标黄经/
    赤纬、正逆弧、年数与 TDB；名称与未知枚举空串；`InZodiaco` 忽略
    黄纬、`InMundo` 对非有限黄纬报错；
  - 错误路径覆盖零速率/年长、非法 `frame`、缺曜、非有限黄经与高纬度；
  - 真实 DE440s 逐条独立重算并核对 `InMundo`/`InZodiaco` 两套结果。
- 主限十二宫头（ADR-0310）：
  - 桩盘固定 120 条、星体/宫头顺序；四角与 `primary_directions` 对应
    条目一致；非角宫头独立重算正逆弧/年数；四角宫头 NaN 忽略、非角
    宫头 NaN 报错；
  - `InZodiaco` 忽略十曜黄纬、`InMundo` 报错；错误路径含零速率与缺曜；
  - 真实 DE440s 同样逐条核对。
- 主限 rapt parallel（ADR-0312）：
  - 桩盘固定 90 条、顺序；独立按半日弧/子午距/半球对宫/最小与顺行
    赤经差重算正逆弧、年数与 TDB；
  - `InZodiaco` 忽略十曜黄纬、`InMundo` 报错；错误路径含零速率与缺曜；
  - 真实 DE440s 同样逐条独立重算。
- 主限 mundane parallel（ADR-0313）：
  - 桩盘固定 90 条、顺序；独立按 RA/δ、AD、DSA/NSA、H、带符号归一化
    子午比例与两解重算直接/逆向弧、年数与 TDB；
  - `InZodiaco` 以黄纬 0 重算并忽略十曜黄纬 NaN、`InMundo` 对 NaN 报错；
    错误路径含零速率与缺曜；真实 DE440s 逐条独立重算。
- 主限 mundane contra-parallel（ADR-0415）：
  - 桩盘固定 90 条、顺序；独立按 f_significator、参照星半球与相反半球
    唯一目标时角重算直接/逆向弧、年数与 TDB；
  - `InZodiaco` 忽略十曜黄纬 NaN、`InMundo` 对 NaN 报错；错误路径含
    零速率与缺曜；真实 DE440s 逐条独立重算并核对 InZodiaco/InMundo NaN。
- 主限十曜至七赫尔墨斯点（ADR-0314）：
  - 桩盘（赤道地点、已知昼生七点黄经 190°/10°/110°/280°/260°/130°/
    240°）独立重算 70 条正逆弧、年数与 TDB；木星 5°黄纬验证 `InMundo`/
    `InZodiaco` 差异；
  - `InZodiaco` 忽略非太阳星体黄纬 NaN、`InMundo` 报错；错误路径含
    上升非有限、零速率与缺曜；真实 DE440s 逐条独立重算。
- 主限十曜至七赫尔墨斯点 Regiomontanus 极球法（ADR-0525）：
  - 桩盘（赤道地点改为 40°N、已知七点黄经）以独立“绝对极 + 东/西判定”
    公式逐对核对 70 条正逆弧、年数与 TDB（1e-6°）；锚点 Sun→福点
    189.189513686°/171.313245649°、Sun→复仇点、Moon→精神点、
    Mercury→爱欲点、Mars→必然点、Jupiter→胜利点、Saturn→勇气点、
    Pluto→福点；南纬 −35° 锚点与逐对核对；`InZodiaco` 逐对核对并忽略
    非太阳星体黄纬 NaN；
  - 非有限星体黄纬、非有限上升点、缺曜与零速率报错；
- 主限十曜至四辅助点（ADR-0315）：
  - 桩盘（40°N/30°E、GAST 100°、RAMC 130°、30° 等宫宫头）以
    `auxiliary_points` 四点黄经为方向点，独立重算 40 条正逆弧、年数与
    TDB；`InZodiaco` 把全部十曜黄纬设 NaN 并按 0 重算，`InMundo` 报错；
    覆盖宫头非有限、零速率与缺曜；真实 DE440s 逐条独立重算。
- 主限十曜至四辅助点 Regiomontanus 极球法（ADR-0526）：
  - 桩盘（40°N/30°E、GAST 100°、RAMC 130°）以独立“绝对极 + 东/西判定”
    公式逐对核对 40 条正逆弧、年数与 TDB（1e-6°）；锚点 Sun→宿命点
    83.856514882°/276.871253798°、Sun→反宿命点、Sun→东升点、Sun→西降点、
    Jupiter→西降点、Pluto→东升点；南纬 −35° 与 `InZodiaco` 逐对核对；
    `InZodiaco` 锚点 Mercury→宿命点、Pluto→东升点；
  - 非有限星体黄纬、非有限宫头、缺曜与零速率报错；
- 主限十曜至映点与对映点（ADR-0426）：
  - 桩盘（40°N/30°E、GAST 100°、RAMC 130°、30° 等宫宫头）以
    `antiscion_positions` 十曜映点/对映点黄经为方向点（并与
    `normalize(180−L)`/`normalize(360−L)` 核对），独立重算 200 条正逆弧、
    年数与 TDB；`InZodiaco` 把全部十曜黄纬设 NaN 并按 0 重算，`InMundo`
    报错；覆盖宫头非有限、零速率与缺曜；真实 DE440s 逐条独立重算。
- 主限十曜至映点与对映点 Regiomontanus 极球法（ADR-0527）：
  - 桩盘（40°N/30°E、GAST 100°、RAMC 130°）以独立“绝对极 + 东/西判定”
    公式逐对核对 200 条正逆弧、年数与 TDB（1e-6°）；锚点 Sun→Sun 映点
    180°/180°、Sun→Sun 对映点 0°/0°、Moon→Mercury 映点、Mars→Jupiter
    对映点、Pluto→Sun 映点、Jupiter→Saturn 对映点、Mercury→Venus 映点；
    南纬 −35° 与 `InZodiaco` 逐对核对；`InZodiaco` 锚点 Mars→Jupiter
    对映点、Pluto→Sun 映点；
  - 非有限星体黄纬、非有限宫头、缺曜与零速率报错；
- 主限十曜至十二宫头映点与对映点（ADR-0433）：
  - 桩盘（40°N/30°E、GAST 100°、RAMC 130°、30° 等宫宫头）以
    `house_cusp_antiscia` 十二宫头映点/对映点黄经为方向点（并与独立公式
    核对），独立重算 240 条正逆弧、年数与 TDB；`InZodiaco` 把全部十曜
    黄纬设 NaN 并按 0 重算，`InMundo` 报错；覆盖宫头非有限、零速率与
    缺曜；真实 DE440s 逐条独立重算。
- 主限十曜至十二宫头映点与对映点 Regiomontanus 极球法（ADR-0528）：
  - 桩盘（40°N/30°E、GAST 100°、RAMC 130°、30° 等宫宫头）以独立“绝对极 +
    东/西判定”公式逐对核对 240 条正逆弧、年数与 TDB（1e-6°）；锚点
    Sun→第1宫映点 180°/180°、Sun→第1宫对映点 0°/0°、
    Moon→第2宫映点 124.178900424°/235.821099576°、
    Mars→第5宫对映点 111.455924500°/212.567713189°、
    Pluto→第1宫映点 258.511631746°/108.640680050°、
    Jupiter→第8宫对映点 0°/0°、Mercury→第3宫映点
    63.193570158°/295.376718644°、Pluto→第12宫映点
    291.084638050°/76.932774706°；南纬 −35° 与 `InZodiaco` 逐对核对；
    `InZodiaco` 锚点 Mars→第5宫对映点 111.960770390°/214.368603781°、
    Pluto→第12宫映点 292.377387594°/73.608216305°；
  - 非有限星体黄纬、非有限宫头、缺曜与零速率报错；
- 主限十曜至六月球虚点 Regiomontanus 极球法（ADR-0529）：
  - 桩 provider（40°N/30°E、GAST 100°、RAMC 130°、30° 等宫宫头、十曜
    黄经 12°/48°/77°/104°/151°/188°/219°/253°/291°/333°）以独立
    “绝对极 + 东/西判定”公式逐对核对 60 条正逆弧、年数与 TDB（1e-6°）；
    覆盖 `TrueNode`/`MeanNode`、南纬 −35° 与 `InZodiaco`（MeanNode）；
    锚点 Sun→北交点 327.375024027°/29.526424480°、Moon→平莉莉丝
    158.043661187°/142.060797085°、Mars→真近地点 271.936934274°/
    77.258609398°、Pluto→南交点 196.617440471°/175.312471514°；
  - provider 失败、非有限虚点黄经、零速率（含错误上下文）与缺曜报错；
    `InZodiaco` 下十曜黄纬为 NaN 按 0 重算不报错。
- 主限十曜至六月球虚点（ADR-0316）：
  - 桩 provider 以默认虚点（真/平交点、平/真远地点与对宫）独立重算 60
    条，`TrueNode` 与 `MeanNode` 分别核对交点条目；`InZodiaco` 十曜黄纬
    全部 NaN 并按 0 重算，`InMundo` 报错；覆盖 provider 失败、非有限
    虚点、宫头未覆盖、零速率与缺曜；真实 DE440s 同样逐条核对。
- 主限十曜至固定恒星 Regiomontanus 极球法（ADR-0539）：
  - 真实 DE440s 北京本命以绝对极 + 东/西判定逐条独立重算 60 颗恒星的
    Regiomontanus 位置圈极与斜升坐标，核对每条正逆弧、年数与 TDB
    （1e-8°/1e-4 天）、表头、条数与顺序；本命最多 600 条，实际 529 条
    （位置圈极或斜升坐标无定义时跳过恒星/星对），首条 Sun→Acubens
    231.284418344°/85.753925685°、末条 Pluto→Zubeneschamali
    276.674555746°/86.653108308°；`InZodiaco` 十曜黄纬全 NaN 按 0 重算
    （恒星只取黄经），`InMundo` 同图报错。
- 主限固定恒星至七赫尔墨斯点 Regiomontanus 极球法（ADR-0540）：
  - 真实 DE440s 北京本命以绝对极 + 东/西判定逐条独立重算 60 颗恒星与七点的
    Regiomontanus 位置圈极与斜升坐标，核对每条正逆弧、年数与 TDB
    （1e-8°/1e-4 天）、表头、条数与顺序；本命最多 420 条，实际 361 条
    （恒星/星对因交叉斜升坐标无定义跳过），首条 Achernar→Victory
    120.018980092°/191.904855823°、末条 Zubeneschamali→Nemesis
    266.839847010°/71.322923738°；`InZodiaco` 非太阳十曜黄纬 NaN 按 0
    重算（七点前提要求太阳黄纬有限），`InMundo` 同图报错。
- 主限固定恒星至四辅助点 Regiomontanus 极球法（ADR-0541）：
  - 真实 DE440s 北京本命以绝对极 + 东/西判定逐条独立重算 60 颗恒星与
    四辅助点的 Regiomontanus 位置圈极与斜升坐标，核对每条正逆弧、年数与
    TDB（1e-8°/1e-4 天）、表头、条数与顺序；本命最多 240 条，实际 210 条
    （恒星/星对因交叉斜升坐标无定义跳过），首条 Achernar→Vertex
    109.866956625°/182.951155135°、末条 Zubeneschamali→WestPoint
    191.520159854°/115.792850694°；`InZodiaco` 十曜黄纬全 NaN 按 0 重算，
    `InMundo` 同图报错。
- 主限固定恒星至映点与对映点 Regiomontanus 极球法（ADR-0542）：
  - 真实 DE440s 北京本命以绝对极 + 东/西判定逐条独立重算 60 颗恒星与
    20 个映点/对映点的 Regiomontanus 位置圈极与斜升坐标，核对每条正逆弧、
    年数与 TDB（1e-8°/1e-4 天）、表头、条数与顺序；本命最多 1200 条，
    实际 1110 条（恒星/星对因交叉斜升坐标无定义跳过），首条
    Achernar→Sun 映点 290.918689614°/128.730621419°、末条
    Zubeneschamali→Pluto 对映点 164.369079661°/148.724138719°；
    `InZodiaco` 十曜黄纬全 NaN 按 0 重算，`InMundo` 同图报错。
- 主限固定恒星至十二宫头映点与对映点 Regiomontanus 极球法（ADR-0543）：
  - 真实 DE440s 北京本命以绝对极 + 东/西判定逐条独立重算 60 颗恒星与
    24 个宫头映点/对映点的 Regiomontanus 位置圈极与斜升坐标，核对每条
    正逆弧、年数与 TDB（1e-8°/1e-4 天）、表头、条数与顺序；本命最多
    1440 条，实际 1340 条（恒星/星对因交叉斜升坐标无定义跳过），首条
    Achernar→第1宫 映点 280.353854344°/153.463847078°、末条
    Zubeneschamali→第12宫 对映点 244.066336053°/82.891631400°；
    `InZodiaco` 十曜黄纬全 NaN 按 0 重算，`InMundo` 同图报错。
- 主限固定恒星至六月球虚点 Regiomontanus 极球法（ADR-0544）：
  - 真实 DE440s 北京本命以绝对极 + 东/西判定逐条独立重算 60 颗恒星与
    六月球虚点的 Regiomontanus 位置圈极与斜升坐标，核对每条正逆弧、年数与
    TDB（1e-8°/1e-4 天）、表头、条数与顺序；`TrueNode` 与 `MeanNode` 各
    实测 314 条（最多 360 条，部分星对因交叉斜升坐标无定义跳过），首条
    TrueNode Achernar→NorthNode 336.721319838°/49.338919019°、MeanNode
    Achernar→NorthNode 335.794954333°/51.060968287°、末条二者均为
    Zubeneschamali→TruePerigee 165.091855187°/147.547648073°；
    `InZodiaco`（MeanNode）十曜黄纬全 NaN 按 0 重算，`InMundo` 同图报错。
- 主限固定恒星至本命中点 Regiomontanus 极球法（ADR-0545）：
  - 真实 DE440s 北京本命以绝对极 + 东/西判定逐条独立重算 60 颗恒星与
    132 个本命中点极点的 Regiomontanus 位置圈极与斜升坐标，核对每条正逆
    弧、年数与 TDB（1e-8°/1e-4 天）、表头、条数与顺序；本命最多 7920 条，
    实际 7176 条（恒星/星对因交叉斜升坐标无定义跳过），首条
    Achernar→Sun/Jupiter direct 168.751037231°/208.555885646°、末条
    Zubeneschamali→Ascendant/Midheaven opposite
    144.502481703°/187.440863496°；`InZodiaco` 十曜黄纬全 NaN 按 0 重算，
    `InMundo` 同图报错。
- 主限固定恒星之间 Regiomontanus 极球法（ADR-0546）：
  - 真实 DE440s 北京本命以绝对极 + 东/西判定逐条独立重算 60 颗恒星有序对
    的 Regiomontanus 位置圈极与斜升坐标，核对每条正逆弧、年数与 TDB
    （1e-8°/1e-4 天）、表头、条数与顺序；本命最多 3540 条，实际 2884 条
    （恒星/星对因交叉斜升坐标无定义跳过），首条 Achernar→Acubens
    128.425583831°/195.102055543°、末条 Zubeneschamali→Zosma
    276.679656883°/58.152511107°；`InZodiaco` 十曜黄纬全 NaN 按 0 重算，
    `InMundo` 同图报错。
- 主限固定恒星至十二宫头 Regiomontanus 极球法（ADR-0547）：
  - 真实 DE440s 北京本命以角点弧（角宫头）与绝对极 + 东/西判定（非角
    宫头）逐条独立重算 60 颗恒星至十二宫头的 Regiomontanus 位置圈极与
    斜升坐标，核对每条正逆弧、年数与 TDB（1e-8°/1e-4 天）、表头、条数与
    顺序；本命最多 720 条，实际 588 条（部分恒星/宫头因无定义跳过），首条
    Acubens→第1宫 218.585434289°/141.414565711°、末条 Zubeneschamali→
    第12宫 2.827840749°/356.975535783°；`InZodiaco` 十曜黄纬全 NaN 按 0
    重算，`InMundo` 同图报错。
- 主限十曜至固定恒星（ADR-0317）：
  - 真实 DE440s 以北京本命逐条独立重算每条 `body`→`star` 的直接/逆向
    弧、年数与 TDB；按本命纬度能否升落筛选恒星并核对条数 = `10 × 可
    升落恒星数`；`InZodiaco` 十曜黄纬 NaN 按 0 重算（恒星只取黄经），
    `InMundo` 报错；核对表头。
- 主限十曜至本命中点 Regiomontanus 极球法（ADR-0530）：
  - 桩盘（40°N/30°E、GAST 100°、`Angles{100°,10°}`、30° 等宫宫头、十曜
    黄经 0°/45°/90°/135°/180°/225°/270°/315°/10°/100°）以独立“绝对极 +
    东/西判定”公式逐对核对 1320 条正逆弧、年数与 TDB（1e-6°）；覆盖
    南纬 −35° 与 `InZodiaco`；锚点 Sun→Sun/Moon 26.490093235°/
    331.927262155°（direct）、195.126844529°/151.927262155°（opposite）、
    Sun→Ascendant/Midheaven 65.448989770°/292.488289460°、Moon→Venus/Mars
    109.584437324°/239.715651693°、Pluto→Saturn/Neptune
    210.113186467°/143.576160966°；南纬 −35° Sun→Sun/Moon
    16.069661825°/344.809285589°；`InZodiaco` Moon→Sun/Moon
    331.740529203°/28.387032157°、Pluto→Ascendant/Midheaven
    310.326800578°/51.840005549°；
  - `InZodiaco` 下十曜黄纬为 NaN 按 0 重算不报错；非有限星体黄纬、非有限
    上升/中天、非有限宫头、缺曜与零速率（含错误上下文）报错。
- 主限十曜至本命中点（ADR-0318）：
  - 桩盘（40°N/30°E、GAST 100°、`Angles{100°,10°}`、30° 等宫宫头）
    以 `chart_midpoints` 的 66 对 direct/opposite 黄经为方向点，独立重算
    1320 条正逆弧、年数与 TDB；`InZodiaco` 十曜黄纬 NaN 按 0 重算，
    `InMundo` 报错；覆盖上升/宫头非有限、零速率与缺曜；真实 DE440s
    逐条独立重算。
- 主限十曜至扩展中点 Regiomontanus 极球法（ADR-0531）：
  - 桩盘（40°N/30°E、GAST 100°、`Angles{100°,10°}`、30° 等宫宫头）以
    独立“绝对极 + 东/西判定”公式逐对核对 3420 条正逆弧、年数与 TDB
    （1e-6°）；覆盖南纬 −35° 与 `InZodiaco`；锚点 Sun→Sun/Moon
    26.490093235°/331.927262155°（direct）、Sun→Sun/Fortune
    32.427875616°/325.491622875°、Sun→Fortune/Spirit
    116.761812135°/251.573090719°、Moon→Moon/Fortune
    5.736382543°/354.277473452°、Pluto→Ascendant/Fortune
    336.820612903°/22.437121128°；南纬 −35° 与 `InZodiaco` 锚点；
  - `InZodiaco`（太阳黄纬有限、其他星体黄纬 NaN）按 0 重算不报错；
    非有限星体黄纬、非有限太阳黄纬（InZodiaco）、非有限上升/中天、
    非有限宫头、缺曜与零速率（含错误上下文）报错。
- 主限十曜至扩展中点（ADR-0321）：
  - 桩盘以 `chart_midpoints_extended` 的 171 对 direct/opposite 黄经为
    方向点，逐条独立重算 3420 条正逆弧、年数与 TDB；`InZodiaco` 非太阳
    十曜黄纬 NaN 按 0 重算（太阳黄纬须有限），`InMundo` 报错；覆盖
    上升/宫头非有限、零速率、缺曜与 `InZodiaco` 太阳黄纬非有限；
    真实 DE440s 逐条独立重算并核对 `InZodiaco` 与表头；
  - 结果按 `body`→扩展中点对→`direct`/`opposite` 极点排列，固定 3420 条。
- 重置盘（ADR-0176）：
  - 桩盘以同一时刻、自定义 Equal 宫制与六合容许度、北京地点构建本命，
    换到纽约后核对请求时刻/宫制/容许度保持不变、星体与相位不变，
    上升/中天/宫头/落宫与直接 `build_chart` 新地点结果一致；核对本命盘
    对象未被修改；
  - 真实 DE440s 以北京本命→纽约重置盘复核同类不变项与差异项，并覆盖
    非法地点与新地点下极区 Placidus 的错误路径；
  - 错误路径另覆盖 provider 失败与非有限本命时刻。
- 福点（ADR-0064）：以人工盘（升 100°、日 0°、月 90°、赤道地点）核对
  日生 190°、夜生 10°（阈值 `1e-10°`），并核对非法黄赤交角报错。
- 七赫尔墨斯点（ADR-0159）：
  - 桩盘以 `Asc=100°`、日 0°、月 90°、水 10°、金 20°、火 30°、
    木 40°、土 50° 与等宫宫头，核对昼生/夜生两组七个点的黄经、顺序、
    星座度数与落宫；核对七个中文名称和未知枚举名空值；
  - 核对两种昼夜下福点与 `part_of_fortune` 一致，并覆盖缺少古典星曜、
    非有限星曜黄经、非有限太阳黄纬、非法黄赤交角、非法地点、非有限
    上升点、非有限宫头与宫头不覆盖；
  - 真实 DE440s 本命盘上核对 `hermetic_lots` 可计算、顺序正确、福点与
    `part_of_fortune` 一致、各点星座度数与落宫字段和盘一致。
- 自定义阿拉伯点公式（ADR-0437）：
  - 桩盘核对 Fortune `{Asc, Moon, Sun}` 与精神点 `{Asc, Sun, Moon}` 昼夜
    黄经/落宫和 `hermetic_lots` 一致；自定义 `{Asc, Venus, Saturn}` 昼 70°、
    夜 130°，`sect_flip=false` 昼夜均 70°；`Lot` 操作数
    `{Fortune, Moon, Sun}` 昼夜为 `normalize(Fortune + 90)`；错误路径覆盖
    非法操作数类别/坐标/点、NaN 星曜/上升/宫头/太阳黄纬/地点、非法黄赤
    交角与缺少星曜；
  - 真实 DE440s 本命盘核对 Fortune/精神点与 `hermetic_lots` 一致（1e-9）、
    自定义 `{Asc, Venus, Saturn}` 按昼夜与独立公式一致、`Lot` 操作数与
    `normalize(Fortune + Moon − Sun)` 一致。
- 独立中点表（ADR-0160）：
  - 桩盘以 `Angles{100°, 15°}`、十曜含 0°/190°、0°/180°、0°/350° 与
    等宫宫头，核对 66 对、首尾顺序、较短弧中点、对点、星座/度数与落宫，
    覆盖跨 0°、恰 180° 与跨 180° 情形；
  - 核对 12 个锚点中文名与未知枚举空值；错误路径覆盖缺星曜、非有限
    黄经、非有限上升/中天、非有限宫头与宫头不覆盖；
  - 真实 DE440s 本命盘核对 66 对、首尾顺序、对点为 `direct + 180°`、
    星座/落宫一致，以及日月中点与盘上黄经按同一公式一致。
- 含七赫尔墨斯点的扩展中点表（ADR-0245）：
  - 桩盘核对 19 个锚点名称、171 对、首对 Sun/Moon 与末对
    Victory/Nemesis、索引 11 为 Sun/Fortune；过滤基础对后共 66 对与
    `chart_midpoints` 顺序、黄经、星座/度数与落宫一致；
  - 核对 Sun/Fortune 275°/95°、Asc/Spirit 55°/235°、Moon/Eros
    100°/280°、Fortune/Spirit 100°/280°；速度与月亮黄纬非有限不影响
    结果；
  - 错误路径覆盖缺十曜、十曜黄经/上升/中天/宫头/太阳黄纬/地球定向非
    有限、非法地点与宫头不覆盖；
  - 真实 DE440s 以 `hermetic_lots` 与 `chart_midpoints` 独立取点，核对
    171 对与顺序，独立重算全部对的 direct/opposite、星座/度数与落宫，
    并核对基础 66 对一致。
- 中点相位（ADR-0165）：
  - 桩盘以全部 12 锚点核对 66 个中点上的合/六合/刑/拱/冲、direct
    对点以冲相出现、排除组成锚点与结果顺序；
  - 核对每条结果的 direct 中点、精确角、角距、偏差与容许度，核对默认
    1.5° 与自定义 1.0° 的包含/排除；确认中点相位不依赖宫头与黄纬；
  - 错误路径覆盖缺星曜、非有限黄经、非有限上升/中天与非法容许度；
  - 真实 DE440s 核对与独立中点表 direct 黄经一致、锚点顺序、五个主
    相位一致性以及默认 1.5°。
- 扩展中点相位（ADR-0246）：
  - 桩盘以 19 个扩展锚点核对默认 310 条 direct：首条 Sun/Venus 对
    Mercury 的 10° 合相、末条 Courage/Nemesis 对 Victory 的 250° 拱相；
    过滤三个锚点都小于 12 的项后与 `midpoint_aspects` 逐字段一致；
  - 核对 `include_opposite=true` 的 620 条与成对顺序、对点黄经 180°、
    角距之和 180° 与相同偏差；
  - 月亮改 90.4° 后核对七点与 `orb_deg=0.5`/`0.1` 的 286/68 条包含
    与排除；隔离速度与非太阳黄纬；错误路径覆盖缺曜、非有限黄经/
    角度/宫头、太阳黄纬、定向、地点、宫头不覆盖与非法容许度；
  - 真实 DE440s 以 `hermetic_lots` 与 `Chart` 重建 19 锚点，对 171
    中点×17 触发点独立重算 direct 与 opposite 逐字段比较。
- 中点与中点相位（ADR-0250）：
  - 桩盘以 12 锚点（十曜含 190.4°、上升 100°、中天 15°）核对默认
    148 条、排除共享锚点 118 条，核对首条 Sun/Moon 对 Sun/Mercury 的
    275.2°/5.0° 刑相（偏差 0.2°）与末条 Uranus/Pluto 对
    Neptune/Ascendant 的冲相；排除共享时逐条核对四个锚点互异；
  - 核对 `orb_deg=0.2` 的 121/101 条与 `orb_deg=0.1` 的 87/77 条
    边界，以及 0.1° 时共享项/0.2° 项的排除；修改宫头/定向/速度/
    非太阳黄纬不影响结果；错误路径覆盖非法容许度、缺曜、非有限黄经/
    上升/中天；
  - 真实 DE440s 重建 12 锚点与 66 个中点，对默认、排除共享与
    `orb_deg=0.5` 三种选项独立重算全部结果并逐字段比较。
- 扩展中点与中点相位（ADR-0252）：
  - 桩盘以十曜 0°/90.4°/10°…80°、上升 100°、中天 10°、宫头 100° 起
    每 30° 核对 `hermetic_lots` 七点为 190.4°/9.6°/110.4°/280.4°/
    260.4°/130.4°/240.4°；
  - 默认 1544 条、首条 Sun/Moon 对 Moon/Nemesis 的 45.2°/165.4° 拱相
    （偏差 0.2°）、末条 Eros/Courage 对 Victory/Nemesis 的
    185.4°/185.4° 合相；排除共享 1272 条、首条 Sun/Moon 对
    Mercury/Pluto 的 45.2°/45.0° 合相（偏差 0.2°），逐条核对四个锚点
    互异；
  - 核对 `orb_deg=0.5` 为 1520 条、0.2 为 920/773 条、0.1 为 451/434 条，
    0.2 首条 Sun/Moon 对 Mercury/Courage 的 45.2°/315.2° 刑相与 0.1 时
    0.2 条目的排除；宫头整体偏移与速度/非太阳黄纬不影响结果；错误路径
    覆盖非法/非有限容许度、缺曜、非有限黄经/上升/中天、非有限太阳黄纬
    与宫头不覆盖七点；
  - 真实 DE440s 以 `Chart` 与 `hermetic_lots` 重建 19 锚点与 171 中点，
    对默认、排除共享与 `orb_deg=0.5` 三种选项独立重算全部五主相位并
    逐字段比较。
- 中点与中点相位 opposite 极点（ADR-0254）：
  - 12 锚点默认 `include_opposite=false` 结果不变；开启后 296 条：首条
    Direct 刑（275.2°/5.0°、间隔 89.8°、偏差 0.2°），第二条 Opposite 刑
    （275.2°/185.0°、间隔 90.2°、偏差 0.2°），末条 Opposite 合；
    Direct 子序列逐字段等于默认；排除共享与 opposite 同开 236 条、首条
    Direct 冲、第二条 Opposite 合（275.2°/275.0°）；
  - 19 锚点默认结果不变；开启后 3088 条：首条 Direct 拱
    （45.2°/165.4°、间隔 120.2°），第二条 Opposite 六合（45.2°/345.4°、
    间隔 59.8°、偏差 0.2°），末条 Opposite 冲（185.4°/5.4°）；排除共享
    与 opposite 同开 2544 条、首条 Direct 合、第二条 Opposite 冲
    （45.2°/225.0°、间隔 179.8°）；Direct 子序列逐字段等于默认；
  - 真实 DE440s 的 12/19 锚点两处独立重算各增加
    `include_opposite=true` 选项，期望结构加入 `pole`，逐字段核对
    direct/opposite 与集合字段。
- 90°盘与中点树（ADR-0199）：
  - 桩盘以 12 个确定黄经核对十二锚点的黄经与盘面位置、默认 1.0°；
  - 核对合/刑/冲接触的锚点顺序、相位类型、精确角、黄道间隔与偏差，
    确认六合 60°等非硬相位不进入接触；
  - 核对太阳/月亮中点的合/刑/冲图像、木星 75°不出现默认容许度内图像、
    焦点排除自身、`first < second`、图像中点黄经/盘面位置与顺序；
  - 核对 30°容许度下 30°间隔按最近硬相位合相进入接触、89.9999999995°
    在盘上归零，以及负/非有限容许度、缺曜、非有限黄经错误；
  - 确认不依赖黄纬与宫头；真实 DE440s 核对盘位置、接触界限、焦点排除
    与树顺序。
- 扩展 90°盘与中点树（ADR-0247）：
  - 桩盘 19 个扩展锚点默认返回 19 个盘面位置、20 个接触与 153 条树
    图像；首接触 Sun/Moon 90° 刑相、末接触 Spirit/Necessity 90° 刑相；
    首图像 Sun 对 Saturn/Victory 的 90° 中点刑相、末图像 Nemesis 对
    Spirit/Eros 的 60° 中点冲相；
  - 盘面位置、接触与按焦点过滤的基础树与 `dial90` 逐字段一致；
  - 月亮 90.4° 时 `orb_deg=0.5` 返回 18 接触/142 图像（Sun/Moon 90.4°
    刑相偏差 0.4°、Fortune/Spirit 0.8° 排除，首图像 90.2° 偏差 0.2°），
    `orb_deg=0.1` 返回 4 接触/39 图像并排除上述项；
  - 隔离速度与非太阳黄纬；错误路径覆盖缺曜、非有限黄经/角度、太阳
    黄纬、定向、地点、宫头与非法容许度；
  - 真实 DE440s 重建 19 锚点，独立重算 19 个位置、全部接触与 19 焦点
    ×153 对的树图像逐字段比较。
- 45°/22.5°折叠中点盘（ADR-0210）：
  - 桩盘以 12 个 22.5° 等差锚点核对 45°盘位置交替 0°/22.5°、30 条偶数
    间隔接触、Sun–Mercury 45°/Sun–Mars 90°/Sun–Saturn 135°/
    Sun–Neptune 180° 及 Sun–Moon 22.5° 默认不接触；
  - 22.5°盘全部位置归 0、66 对接触精确角等于间隔且偏差 0；两组均核对
    Moon 以 Sun/Mercury 为中点时的精确图像、焦点排除、`first < second`、
    排序、非法盘种/容许度与缺曜/非有限黄经；
  - 真实 DE440s 核对 45°/22.5°盘位置、接触倍数/偏差界限、焦点排除、
    中点树顺序与接触精确角为模数倍数。
- 扩展 45°/22.5°折叠盘（ADR-0248）：
  - 桩盘两盘均返回 19 个位置、20 个接触与 345 条树图像；首接触
    Sun/Moon 90°、末接触 Spirit/Necessity 90°；首图像 Sun 对
    Mercury/Pluto 的 45° 中点，末图像 Nemesis 对 Courage/Victory 的
    45° 中点；海王星 70°/冥王星 80°/Victory 130° 在 45°盘为
    25°/35°/40°，在 22.5°盘为 2.5°/12.5°/17.5°；
  - 两盘的盘面位置、接触与基础 12 锚点树与 `midpoint_dial` 逐字段一致；
  - 外行星改 22.5°/67.5°/112.5° 后，45°盘为 21 接触/205 图像、
    22.5°盘为 27 接触/239 图像；
  - 月亮 90.4° 时 `orb_deg=0.5` 两盘均为 18 接触/321 图像（Sun/Moon
    90.4° 偏差 0.4°、Fortune/Spirit 0.8° 排除、首图像 44.8° 间隔、
    0.2° 偏差、中点 315.2°），`orb_deg=0.1` 为 4 接触/86 图像；
  - 隔离速度与非太阳黄纬；错误路径覆盖非法盘种/容许度、缺曜、非有限
    黄经/角度/宫头、太阳黄纬、定向、地点与宫头不覆盖七点；
  - 真实 DE440s 重建 19 锚点，对两盘独立重算 19 个位置、全部接触与
    19 焦点 ×153 对的树图像逐字段比较。
- 中点对点独立相位（ADR-0211）：
  - 桩盘核对默认 `include_opposite=false`、全部行 `pole=Direct`，Sun/Moon
    中点既有 9 条 direct 相位与顺序不变；
  - 启用后 Sun/Moon 中点每个触发锚点按 Direct 后 Opposite 输出：中点黄经
    0°/180°、相位互补（合↔冲、六合↔拱、刑↔刑）、对点间隔
    `180 − direct`、偏差与容许度一致；核对中天触发点 1.5° 边界；
  - 真实 DE440s 核对 opposite 结果数恰为默认两倍、相邻 Direct/Opposite
    行的中点/触发点相同、Direct 行与默认结果逐项一致、Opposite 行互补
    且黄经相差 180°。
- 相位格局（ADR-0171）：
  - 桩盘逐一构造大三角、T 三角、大十字、Yod、风筝、神秘矩形与星群，
    核对成员顺序、子格局（大十字含 4 个 T 三角）、星群星座与结果顺序；
  - 核对默认与自定义容许度边界（拱、刑、梅花相各自生效）、星群阈值、
    名称与未知枚举、非有限黄经与非法选项错误；确认只依赖十曜黄经；
  - 真实 DE440s 对每条返回格局独立复核几何、成员顺序、星群星座、
    去重、排序与星群阈值。
  - 摇篮与大六合（ADR-0182）：桩盘核对 0°/60°/120°/180° 摇篮与
    0°/60°/120°/180°/240°/300° 大六合的成员顺序（轴+支撑、Body
    枚举序）；默认容许度下偏移 6° 的边界用例不检出、放宽后检出；
    真实 DE440s 的独立复核扩展到新增两类的结构分支。
  - 六合链（ADR-0184）：桩盘核对 0°/65°/130°/185° 仅检出六合链
    （摇篮 0 条，成员 `{Sun, Moon, Mercury, Venus}`）、完整
    0°/60°/120°/180° 时摇篮与六合链同时报告；0°/66°/131°/185° 默认
    六合 5° 不检出、放宽至 6° 检出；真实 DE440s 独立复核扩展六合链
    结构分支。
  - 小三角、楔形、回旋镖 Yod 与雷神之锤（ADR-0186）：桩盘核对
    0°/120°/60° 小三角、0°/180°/60° 楔形、0°/60°/210°/30° 回旋镖 Yod、
    0°/90°/225° 雷神之锤的成员顺序；雷神之锤顶点 228° 默认不检出、
    补八分相放宽至 3° 检出；名称表 14 项与负补八分相容许度错误；
    真实 DE440s 独立复核扩展四类结构分支。
  - 大五分相（ADR-0288）：桩盘核对 Sun 0°、Moon 72°、Mercury 144°、
    Venus 216°、Mars 288°（其余 45°）在默认空选项下不报、设置
    `quintile_orb_deg = 1.0` 时恰 1 条且成员为 `{Sun, Moon, Mercury,
    Venus, Mars}`（Body 枚举序）；偏移盘 0/73/144/216/288 在 0.5° 不报；
    负/NaN 五分相容许度返回错误；名称表扩展为 15 项；既有格局测试
    继续通过。
  - 五分相三角与七分相三角（ADR-0303）：桩盘 `Sun 0°、Moon 72°、
    Mercury 216°` 在仅设 `quintile_orb_deg` 时不报、`biquintile_orb_deg`
    也为 1 时恰 1 条且成员 `{Sun, Moon, Mercury}`，顶点偏 1.2° 时不报；
    七分相桩盘 `0°、360/7、3×360/7` 与乱序 `0°、2×360/7、3×360/7`
    在 `septile_orb_deg = 1` 时各 1 条、默认不报、顶点偏 1.2° 时不报；
    负补五分相容许度与 NaN 七分相容许度报错；角点参与核对
    `QuintileTriangle` 映射为 `{Sun, Moon, Mercury}`；名称表扩展为
    17 项。
  - Huber 格局族（ADR-0307）：名称表扩展为 27 项；桩盘逐一构造 Eye、
    Irritation Triangle、Hard Wedge、Dominant Triangle、三种 Learning
    Triangle、Search Triangle、Irritation Rectangle、Trapeze（余曜 7°），
    默认选项下不报，开启 `include_huber_patterns` 后各恰 1 条且成员为
    预期星曜；半六合容许度 1.0° 下 32° 偏移的 Eye 不报、2.5° 下报；
    半刑/补八分相 4.0° 下 48° 偏移的 Hard Wedge 报、默认 2° 不报；
    负半六合与 NaN 半刑容许度报错。
  - 角点参与（ADR-0293）：桩盘 10 条子集结果与 `aspect_patterns` 一致
    （映射到 `ChartPoint` 后每条存在、纯十曜条目数相同、`point_count
    = 12`）；`Ascendant` 参与的 0/120/240 大三角检出 `{Sun, Moon,
    Ascendant}`；`Ascendant` 参与的 Aries 星群检出 `{Sun, Moon,
    Ascendant}`；12 点同星座且 `min_stellium_bodies = 12` 时检出 12 成员
    星群；错误路径覆盖最小值 2/13、负/非有限容许度、非有限星体/上升/
    中天黄经。
  - 虚点参与（ADR-0297）：桩盘核对十曜非星群结果与 `aspect_patterns`
    双向一致（映射成员、`point_count=16`、节点模型回显、排序）；真交点
    240° 与太阳 0/月亮 120 成大三角、平交点 180° 不检出；十曜 + 北交 +
    平莉莉丝同落白羊的 12 成员星群及 `min_stellium_bodies=13` 排除；
    北交 288° 参与的 0/72/144/216/288 大五分相；全部 8008 个 10 点子集
    暴力枚举对照一致；错误路径（负容许度、最小 2/17、非法 `node_model`、
    非有限十曜黄经、provider 失败、非有限宫头）；真实 DE440s 核对
    真/平交点回显与十曜非星群一致性。
  - 宫头参与（ADR-0435）：桩盘 22 点盘检出 `{Sun, Moon, House1}` 大三角
    与白羊 `{Sun, Moon, House1}` 星群、`point_count=22`，最小星群 2/23、
    负容许度、NaN 宫头与 NaN 星体报错；真实 DE440s 核对纯十曜非星群
    格局与 `aspect_patterns` 双向一致、无重复、成员合法、`min_stellium_bodies`
    22 可接受与 23/NaN 宫头报错。
  - 七赫尔墨斯点参与（ADR-0444）：桩盘 17 点盘（十曜 0°/120°/240° 与
    10°）检出 `{Sun, Moon, Mercury}` 大三角与星群、`point_count=17`、
    `day_chart` 与 `hermetic_lots` 一致，纯十曜非星群与 `aspect_patterns`
    双向一致且纯十曜条数相同，`min_stellium_bodies=16/17` 可接受、
    2/18、负容许度、NaN 体与缺星曜报错；真实 DE440s 核对纯十曜非星群
    双向一致、`day_chart` 回显、最小 17 可接受与 18/NaN 体/缺星曜报错。
  - 四辅助点参与（ADR-0446）：桩盘 14 点盘检出 `{Sun, Mars, Neptune}`
    大三角、`point_count=14` 与辅助点回显一致，纯十曜非星群与
    `aspect_patterns` 双向一致且纯十曜条数相同，`min_stellium_bodies=14`
    可接受、2/15、负拱容许度、NaN 体与 NaN GAST 报错；真实 DE440s 核对
    纯十曜非星群双向一致、回显、最小 14 可接受与 15/NaN 体/NaN GAST 报错。
- 太阳出没与行星时（ADR-0172，位于 `chart_jpl_test` 以链接星历目标）：
  - 线性太阳桩 provider 核对日出/日落时太阳高度等于阈值、穿越方向、
    日出 < 上中天 < 日落 < 下一次日出、上中天时角归零、自定义高度
    阈值、太阳日长度与小时序列；
  - 核对 24 行星时的连续性、昼/夜等分、日主星期映射、当前时归属与
    边界；错误路径覆盖非法星期/地点/目标/阈值、极昼与 provider 失败；
  - 真实 DE440s 复核北京目标的太阳日边界、日出/日落高度与 24 行星时。
- 月相时刻（ADR-0173）：
  - 桩盘用太阳 0.9856°/天、月亮 13.176°/天核对四个相位角和下一新月
    的时刻、起点边界事件、无事件窗口、名称与错误路径；
  - 真实 DE440s 核对 70 天窗口内四类相位齐全、连续相位次序、时间递增、
    间隔与每个事件处的日月视黄经差；
- 月相时刻实现位于核心库，桩测试在 `western_test`；真实盘在
  `chart_jpl_test`。
- 月相照明（ADR-0409）：
  - 桩盘核对新月/满月/上下弦的相位角与照亮比例、黄经差归一、黄纬与
    距离比的影响、`waxing` 边界与错误（非有限 TDB/位置/距离、provider
    失败、零/负距离）；
  - 真实 DE440s 在月相时刻处核对照亮比例范围（新月 < 0.01、满月
    > 0.99、弦月 ≈ 0.5）、距离一致与新月/满月前后 1 天的 `waxing` 翻转；
- 月相照明实现位于核心库，桩测试在 `western_test`，真实盘在
  `chart_jpl_test`。
- 月食几何（ADR-0411）：
  - 桩盘核对全食/偏食/半影/无食的分类、地心角半径与食分、轴距 10°、
    名称与错误路径，以及搜索的 1/2 事件与最大食时刻；
  - 真实 DE440s 核对 2025 年两次月全食（2025-03-14、2025-09-07）、
    2026-03-03 月全食与 2026-08-28 月偏食的类型、最大食时刻与食分，
    并与 NASA 目录对照（本实现无 Danjon 放大，食分约小 0.018）。
- 月食地影模型选项（ADR-0422）：
  - 桩盘核对 `Danjon` 与 `Chauvenet` 半径/食分对 Pm、Ss、Ps 的独立公式，
    以及 `Chauvenet > Danjon > Geometric`；搜索与接触在 `Danjon` 下逐项
    满足放大后的接触条件，且 P1 早于、P4 晚于几何模型；
  - 真实 DE440s 的 `Danjon` 食分与 NASA 5MCLE 目录差 ≤ 0.0005
    （2025-03-14 1.1789/2.2598、2025-09-07 1.3623/2.3444、2026-03-03
    1.1511/2.1842、2026-08-28 0.9303/1.9648），持续期 326.7/209.4/82.1
    与 337.8/198.1 分钟与目录一致；默认几何既有断言不变。
- 月食几何实现位于核心库，桩测试在 `western_test`，真实盘在
  `chart_jpl_test`。
- 日食几何（ADR-0417）：
  - 桩盘核对全食（月球 360000 km）、环食（400000 km）、全环食
    （373000 km）、偏食（月黄纬 1.1°）与无食（2.0°）的类型、gamma 符号、
    日月角距、视半直径、影轴距与影锥半径，全部独立重算；搜索核对单事件、
    多新月与无食新月；名称与错误路径；
  - 真实 DE440s 核对 NASA 目录 8 次事件（2005-04-08 全环食、2023-10-14
    环食、2024-04-08 全食、2025-03-29 偏食、2025-09-21 偏食、2026-02-17
    环食、2026-08-12 全食、2027-08-02 全食）的类型、最大食时刻（容差
    60 秒，实测偏差 < 1 秒）与 gamma（容差 0.001，与目录 4 位小数一致），
    以及 2024-05 无食新月返回空。
- 日食全局接触（ADR-0423）：
  - 真实 DE440s 核对 2024-04-08 日全食 P1 15:42:14、U1 16:38:50、U4
    19:55:50、P4 20:52:29 UT1（对照公开表差 ≤ 21 秒）、2023-10-14 日环食
    P1 15:03:40/U1 16:09:57/U4 19:49:02/P4 20:55:17（KASI 差 ≤ 10 秒）、
    2025-03-29 日偏食仅 P1/P4（差 ≤ 26 秒，`u1`/`u4` 为空）、2026-02-17
    掠地日环食（KASI 差 ≤ 60 秒）；核对顺序与各接触时刻的
    `d ≈ R_e + 半径` 条件（容差 1e-2 km）；错误路径覆盖非有限最大食与
    非日食输入。
- 月食地点可见性（ADR-0419）：
  - 桩盘以满月（月黄纬 0.2°）联动月球赤纬与地方恒星时，核对上/下中天处
    最大食高度 `±(90° − |δ|)`、月球阈值与两种可见性，并覆盖非有限最大
    食、非法地点、无月食时刻与 provider 失败；
  - 真实 DE440s 核对 2025-03-14 全食、2025-09-07 全食与 2026-08-28 偏食
    在北京/伦敦/纽约的最大食高度与可见性（北京 2025-09-07 36.5245° 可见，
    2025-03-14 不可见；伦敦两次全食期间可见但最大食时在地平线下；纽约
    2025-03-14 可见 44.2276°、2025-09-07 不可见），并以 NASA 5MCLE 的
    Greatest in Zenith 坐标核对最大食高度约 89.6°–89.7° 与对跖点。
- 日食本地见食（ADR-0420）：
  - 真实 DE440s 以 2024-04-08 日全食核对 Waco 本地 C1 17:20:27、C2 18:38:00、
    最大 18:40:07、C3 18:42:13、C4 20:00:44 UTC（差 ≤ 6 秒）与食分 1.01993；
    Dallas 差 < 1 分钟、食分 1.0154；New York 与 Los Angeles 为本地偏食
    （0.91085/0.57993）且只有 C1/C4；Sydney 与 London 有本地偏食但太阳在
    地平线下不可见；Cape Town 本地无食（食分 −1.0550）；Anchorage 本地
    无食但太阳在地平线上仍不可见；错误路径覆盖非有限最大食、非法地点、
    非日食输入。
- 月食接触时刻（ADR-0413）：
  - 桩盘核对全食六接触顺序与 P1/U1/U2/U3/U4/P4 处接触条件
    （`d = ρ_p+ρ_m`、`ρ_u+ρ_m`、`ρ_u−ρ_m`，容差 1e-6°）；月偏食仅
    P1/U1/U4/P4；半影月食仅 P1/P4；无食/非有限/provider 失败/非月食
    时刻返回错误；
  - 真实 DE440s 核对 2025-09-07 月全食六接触（UT1 P1 15:29:31、
    U1 16:28:14、U2 17:32:05、U3 18:51:35、U4 19:55:26、P4 20:54:02；
    持续期 324.506/207.194/79.495 分钟 vs NASA 326.7/209.4/82.1，容差
    5 分钟）与 2026-08-28 月偏食（P1 01:25:12、U1 02:35:12、U4 05:50:43、
    P4 07:00:35 UT1；U2/U3 缺失；持续期 335.375/195.516 分钟 vs NASA
    337.8/198.1）。
- 星体升落与中天（ADR-0174，位于 `chart_jpl_test` 以链接星历目标）：
  - 固定星体桩核对月球默认阈值与四类事件、事件排序/去重、升落方向、
    上下中天时角残差、起点边界；
  - 核对木星 -0.5667°、太阳与 `solar_day_times` 的日出/日落/下一次
    日出/上中天一致；核对极区“始终高于/始终低于”状态；
  - 在上下中天附近构造短于采样步长的掠地窗口，核对中天补查能补出
    升落；核对阈值覆盖可绕过无效月球距离；错误路径覆盖非法星体/
    地点/时间/窗口/阈值与 provider 失败；
  - 真实 DE440s 复核北京月球、木星、太阳的升落高度与上下中天时角。
- 固定恒星每日升落与中天（ADR-0206，位于 `chart_jpl_test`）：
  - 共享升落核心重构后，既有月球/木星/太阳升落、阈值、极区、掠地与
    错误路径保持通过；
  - 真实 DE440s 以北京核对天狼星默认 -0.5667° 与自定义 10° 阈值：
    升落高度、事件前后方向、上下中天时角残差、四类事件计数、排序与
    去重；
  - 核对北极星 `AboveThresholdThroughout`、Achernar
    `BelowThresholdThroughout`，两者无升落但仍报告中天；
  - 错误路径覆盖非法恒星、非有限起止、倒置/空/超长窗口、非法纬度、
    非有限经度、非有限/±90° 阈值与 provider 失败。
- 固定恒星偕日升/偕日没（ADR-0283，位于 `chart_jpl_test`）：
  - 真实 DE440s 以 Sirius、北京、`[kJd, kJd+366]` 核对默认 −6° 下
    事件有序且落在窗口内、太阳高度 ≤ 阈值、偕日升时角 < 0°、偕日没
    时角 > 0°，统计为 1 次偕日升与 1 次偕日没；
  - 在事件 ±0.05 天小窗口重查升落事件，核对升起/落下类别与时刻
    （1e-6 天）；自定义太阳阈值 −12° 与自定义恒星阈值 0° 作同类核对
    （恒星阈值重查使用相同阈值）；
  - 错误路径覆盖非法恒星、非有限起止、倒置/超长（367 天）窗口、
    纬度 90°、经度 NaN、太阳/恒星阈值 −90/90/NaN 与 provider 失败。
- 固定恒星偕日合（ADR-0284，位于 `chart_jpl_test`）：
  - 真实 DE440s 以 Sirius、`[kJd, kJd+366]` 核对恰作 1 条合相、事件落在
    窗口、`longitude_deg` 与恒星视黄经一致、`separation_deg` 与恒星/太阳
    视黄经差一致且 ≤1e-6°；
  - 合相时刻 ±10 天窗口重查仍得到同一条（1e-6 天），+10..+20 天窗口
    返回空；
  - 错误路径覆盖非法恒星、非有限起止、倒置窗口、367 天窗口与 provider
    失败。
- 固定恒星非合相相位（ADR-0207，位于 `chart_jpl_test`）：
  - 真实 DE440s 以 Regulus 构造已知相位盘，默认核对太阳刑、月亮拱、
    水星六合、金星冲、火星合，且木星 30°、上升 45°、中天 135° 在次相位
    关闭时不报告；
  - 启用半六合、半刑、补八分相后核对上述三对分别出现对应相位；
  - 用独立相位表重算全部 60 恒星 × 12 锚点的最佳相位，逐项比较排序、
    类型、精确角、实际角距与 `orb_deg`；错误路径覆盖负/非有限容忍度、
    非有限星体/上升/中天/本命 TDB 与 provider 失败。
- 固定恒星入相/出相（ADR-0285，位于 `chart_jpl_test`）：
  - 真实 DE440s 以 Regulus 视黄经 `r` 构造十曜为 `r+90`（刑，精确）、
    `r+118`（拱，残差 2°）、`r+62`（六合，残差 2°）、`r+180`（冲，精确）
    的合成盘，核对精确者为 `Neither`、月亮（角距减小）为 `Applying`、
    水星（角距增大）为 `Separating`、`orb_deg` 为 2°；
  - 火星 `r+30` 与木星 `r+32` 在默认主相位下不报告；显式
    `semi_sextile_deg = 1.0` 时只报告火星半六合；
  - 与 `fixed_star_aspects` 的十曜锚点（排除上升/中天）条数一致；
  - 错误路径覆盖负/非有限可选容许度、缺星体、非有限星体黄经/速度、
    非有限本命 TDB 与 provider 失败。
- 固定恒星与上升/中天入相/出相（ADR-0289，位于 `chart_jpl_test`）：
  - 真实 DE440s 以 kJd、北京 `build_chart` 热带盘核对与
    `fixed_star_aspects` 的 Asc/MC 条数一致并逐项比较 star/point/kind/
    精确角/角距/orb；
  - 独立重算恒星速度（±0.5 天）与角点速度（±0.001 天的
    `earth_orientation` → LAST → `angles`），逐条核对 `application`；
    核对结果按恒星枚举序、先上升后中天，且非空；
  - 恒星黄道盘（`ChartOptions::sidereal.enabled`）核对条数一致并独立
    扣除 `ayanamsa_deg`（`jd_tt ± 0.001` 天）差分速度后逐条核对
    `application`；
  - 错误路径覆盖非有限 TDB/UT1/TT、经度 NaN、纬度 90°、非有限角度、
    非有限/负可选容许度与 provider 失败。
- 固定恒星与十二宫宫头入相/出相（ADR-0292，位于 `chart_jpl_test`）：
  - 真实 DE440s 以 kJd、北京 `build_chart`（默认 Placidus）热带盘：独立
    枚举 60 恒星 × 12 宫头按默认五项主相位与 `AspectOrbs` 核对条数一致，
    逐条核对 `house`（1..12）、`separation_deg`、`exact_angle_deg` 与
    `orb_deg`；
  - 宫头 1 与 10 的条目与 `fixed_star_angle_phased_aspects` 的上升/中天
    条目核对（star、kind、separation、orb，1e-9°）且条数一致；结果按
    恒星枚举序、宫头 1..12 排序且非空；
  - `WholeSign` 盘核对非空、宫头为 30° 倍数、每条 `separation_deg` 与
    恒星—宫头重算一致；
  - 错误路径覆盖非有限 TDB/UT1/TT、纬度 90°、非有限宫头、非有限/负
    可选容许度与 provider 失败。
- 固定恒星之间相位（ADR-0208，位于 `chart_jpl_test`）：
  - 真实 DE440s 在 `kJd` 对默认与启用半六合/半刑/补八分相两组选项，
    独立重算全部 60×59/2 对恒星的最佳相位，逐项比较 `first < second`、
    排序、类型、精确角、实际角距与 `orb_deg`；
  - 已知星对核对 Regulus–Spica 默认六合、Regulus–Vega 补八分相、
    Antares–Spica 半刑；错误路径覆盖负次相位容许度、非有限时间与
    provider 失败。
- 固定恒星两两入相/出相（ADR-0294，位于 `chart_jpl_test`）：
  - 真实 DE440s 在 `kJd` 默认选项下与 `fixed_star_pair_aspects` 逐条
    比较 first/second/kind/精确角/角距/orb（1e-12°）且条数一致；
  - 独立以 `fixed_star_position` 重算 60 颗恒星的视黄经与 ±0.5 天速度，
    核对每条角距与 `application`；自定义 `semi_square_deg = 1.0` 选项
    与 `fixed_star_pair_aspects` 同选项条数/字段一致；核对 first < second
    与排序；
  - 错误路径覆盖负/非有限可选容许度、非有限 `jd_tdb` 与 provider 失败。
- 固定恒星赤纬平行/反平行（ADR-0269，位于 `chart_jpl_test`）：
  - 真实 DE440s 在 `kJd` 建本命盘，独立重算全部 60 恒星 × 12 锚点的
    赤纬平行/反平行，比较默认 1.2° 与自定义 5° 的排序、类别、两方赤纬
    与 `orb_deg`；
  - 构造 Regulus 同黄经/黄纬的太阳（精确平行）与 `λ+180°`、反号黄纬的
    月亮（精确反平行），核对类别与 `orb ≈ 0`；
  - 错误路径覆盖负/非有限 `orb_deg`、非有限本命 TDB、非有限黄纬与
    provider 失败。
- 固定恒星之间赤纬平行/反平行（ADR-0270，位于 `chart_jpl_test`）：
  - 真实 DE440s 在 `kJd` 独立重算全部 60×59/2 对恒星的赤纬，比较默认
    1.2° 与自定义 5° 的数量、排序、类别、两方赤纬与 `orb_deg`；
  - 错误路径覆盖负/非有限 `orb_deg`、非有限时间与 provider 失败。
- 固定恒星黄纬平行/反平行（ADR-0279，位于 `chart_jpl_test`）：
  - 桩构造以 Regulus 视黄纬设太阳同号、月亮异号，核对默认容许度下
    平行/反平行的类别、黄纬与 `orb ≈ 0`；
  - 真实 DE440s 独立重算 60 恒星 × 12 锚点（默认 1.2°、0.5°、3.0°）
    与 60×59/2 恒星对的黄纬平行/反平行，比较数量、顺序、类别、黄纬与
    偏差；核对类别名称；
  - 错误路径覆盖负/非有限 orb、非有限黄纬、黄纬 91°、缺曜、非有限
    上升、非有限时间、provider 失败，以及 pair 的负/非有限 orb、非有限
    时间与 provider 失败。
- 法达（ADR-0161）：
  - 桩盘以太阳 0°、赤道地点、真黄赤交角与 GAST 0°/180° 区分昼夜，
    核对昼生/夜生主周期顺序、起止年龄与 TDB、七个子周期及其迦勒底
    循环、节点主周期无子周期；
  - 核对夜生 `AfterAllPlanets` 与 `AfterMars` 两派、昼生两派一致、
    `include_nodes=false`、`cycle_count=2` 与自定义 `year_days`；
  - `firdaria_at` 核对出生点、主周期/子周期边界、节点主周期无子周期、
    第二轮起点以及早于本命/超出末轮/非有限目标；
  - 错误路径覆盖缺太阳、非有限太阳黄经/黄纬、非有限本命时刻、非有限
    GAST、非法黄赤交角、非法地点，以及非法年长、轮数与节点排法；
  - 真实 DE440s 本命盘核对 9 个主周期、首轮 75 年、首周期与昼夜一致、
    行星七子周期、`firdaria_at` 出生/节点查询、不含节点与两轮周期。
- 法达 AB 比例子周期（ADR-0212）：
  - 默认 `subperiod_method` 为 `Equal`，既有七等分结果不变；
  - 桩盘核对日生太阳主周期九位顺序（七曜后南北交点）、金星主周期从
    金星起轮转、夜生月亮主周期与夜生 `AfterMars` 火星主周期中节点位置；
  - 核对每位时长为主周期年数乘参与者年数除以 75、起止年龄/TDB 连续、
    节点主周期无子周期、`firdaria_at` 在 AB 子周期边界定位正确；
  - 错误路径覆盖 AB 与无节点组合、非法子周期方法；
  - 真实 DE440s 核对 AB 九子周期的顺序（按本命主序列轮转）、权重、
    连续边界、首尾贴合主周期与节点主周期无子周期。
- 法达节点主周期细分（ADR-0251）：
  - 默认日/夜盘 `include_node_subperiods` 为 false，节点主周期无子周期；
  - 开启后白盘/夜盘南北节点各有 7 个子周期，顺序火星→太阳→金星→
    水星→月亮→土星→木星，长度分别 3/7 与 2/7 年，年龄连续覆盖主
    周期、TDB 与 `natal + age * year_days` 一致；行星子周期与默认
    集合逐字段一致；
  - 夜盘 `AfterMars` 节点主周期位于索引 4、5 且同样细分；`firdaria_at`
    在节点第一、二子周期中间返回火星、太阳；
  - AB 与 `include_node_subperiods=true` 同时启用返回错误；
  - 真实 DE440s 核对节点子周期统治者、长度、年龄与 TDB 及行星子周期
    不变，并在 70.214 年附近核对北交点主周期与火星子周期。
- 法达第四层细分（ADR-0320）：
  - 桩盘 `max_level = 4` 的 Equal、AB 与开启节点细分的周期表逐层独立
    重算每个 L4 段（统治者、起止年龄/TDB、末段对齐父 L3 终点），并核对
    达到层级上限的 L4 没有更深的 `children`；
  - `firdaria_at` 在 L4 段起点返回 L2/L3/L4 三级统治者一致的
    `subperiod`/`subsubperiod`/`subsubsubperiod`；`max_level = 5` 报错，
    `max_level = 1..3` 与默认行为不变。
- 法达第五、六层细分（ADR-0428）：
  - 桩盘 `max_level = 5` 的 Equal 周期表核对 L2→L3→L4→L5 每层 7 项与
    L5 `children` 为空，`firdaria_at` 在 1 岁目标返回
    `deeper_subperiods.size() == 1`、第五层包含目标且与父 L4 子项一致；
    `max_level = 6` 时 L6 非空、L6 `children` 为空，
    `deeper_subperiods.size() == 2` 且第六层与第五层子项一致；AB 比例法
    `max_level = 5` 每层 9 项、第五层 `children` 为空且 `firdaria_at`
    返回 1 个更深子周期；`max_level = 7` 报错；真实 DE440s 重复五、六层
    结构与路径核对。
- 小限（ADR-0162、ADR-0168）：
  - 桩盘以 `Asc=100°`（巨蟹）核对年龄 0–13 的年度星座、宫序与守护星
    循环，以及年度/月度/日度起止 TDB；
  - 核对年龄 0 年内的十二个月度星座、宫序、守护星与首尾月界，覆盖
    月初/年末边界；核对十二份日度星座、宫序、守护星与日界/月界，
    以及日度顺行/逆行；核对自定义起点（白羊、归一化双鱼）、顺/逆方向、
    自定义年长与缺少上升点但提供显式起点；
  - 错误路径覆盖早于本命、非有限本命/目标、零或非有限 `year_days`、
    非法方向、非有限起点、过大年龄与缺少有限上升点；
  - 真实 DE440s 本命盘核对出生点、日度、一周年、自定义太阳起点、逆行
    的前一行星与早于本命错误。
- 小限十三等分月/日（ADR-0205）：
  - 桩盘核对默认结果仍为 `TwelveEqual` 且既有十二月/日测试不变；
    十三等分出生、月份 0..12、日度 0..12 的星座、守护星、宫序与起止
    TDB，第十三个月/日重复年/月主星座；月界与年界用 `nextafter` 核对
    前后归段，另覆盖顺/逆行、自定义 `year_days=390` 与非法 `division`
    错误；
  - 真实 DE440s 本命盘核对十三等分出生、首日、第十三月、跨年后的月/
    日星座与宫序，以及逆向月。
- 小限时度（ADR-0302）：
  - 桩盘 `Asc=100°` 核对十二等分首日 0..11 时度的序号、星座、守护星、
    宫序与起止 TDB，以及第 5 日第 3 时度的联合序号/星座/宫序和起止；
    逆行时星座按逆向计数而宫序不变；
  - 日界处归入下一日第 0 时度，界前 `nextafter` 属上一日末时度；
  - 十三等分首日 0..12 时度、第十三时度重复当日星座与整宫宫序，
    日界/界前及 `division` 回显核对；既有年/月/日断言继续通过。
- 固定月长小限（ADR-0278）：
  - 桩盘 `Asc=100°` 核对出生与第一个 28 天月界前后的 `completed_months`、
    `month_index`、星座、守护星、宫序与起止 TDB；逐月 0..12 验证 12 宫
    循环与十三个月后的重复；
  - 核对逆行（双子/水星）、显式起点 345° +2 月（金牛/金星）、自定义
    30 天月长与月界，以及既有 `profection_at` 在 +28 天仍为月序号 0；
  - 错误路径覆盖零/非有限 `days_per_month`、非法方向、非有限起点、
    缺少上升、早于本命、非有限目标与过大月数。
- 固定日长小限（ADR-0282）：
  - 桩盘 `Asc=100°` 核对出生、第一天界前后与 +1 天的 `completed_days`、
    `day_index`、星座、守护星、宫序与起止 TDB；逐日 0..12 验证 12 宫循环；
  - 核对逆行（双子/水星）、显式起点 345° +2 天（金牛/金星）、自定义
    2 天步长与边界，以及既有 `profection_at` 在 +1 天仍为日序号 0；
  - 错误路径覆盖零/非有限 `days_per_house`、非法方向、非有限起点、
    缺少上升、早于本命、非有限目标与过大步数。
- 太阳返照年/月小限（ADR-0209）：
  - 真实 DE440s 核对出生、第一次太阳返照后 +1 天、第二次太阳返照后
    +1 天、第一次返照后 40 天：年/月起止 TDB、目标太阳视黄经、推进角、
    `month_index`、年/月星座与宫序；
  - 月界与独立的 30°/60° 太阳推进 `find_return` 一致；核对起点白羊、
    逆行时年 1/月 1 的星座与宫序，以及缺上升但显式起点可用；
  - 错误路径覆盖早于本命、非有限目标/起点、非法方向、缺太阳、非有限
    本命太阳、缺上升、年龄过大与 provider 失败。
  - 等分月制（ADR-0308）：默认结果回显 `SunAdvance`；`TwelveEqual` 以
    第 1 年 `[first, second)` 核对年长中点月序号 6、月宫序 8、月星座为
    上升 +7、起止为 `first + 6/12` 与 `7/12` 年长；`first + 年长/12`
    归月 1、`nextafter(边界, first)` 归月 0；`ThirteenEqual` 核对中点
    月序号 6、`first + 12/13` 年长归月 12、月星座与宫序重复年主、
    末月终点为年终点；名称表三项与未知枚举空串；非法月制枚举报错。
- 中世纪连续度数小限（ADR-0198）：
  - 桩盘 `Asc=100°` 核对出生、半年、一周年、双鱼 15°/12.5 岁、逆行、
    自定义年长、整年年界前后与缺上升但显式起点；
  - 核对连续推进位置、累计位移、完成年数、年主星座与守护星的分离；
  - 错误路径覆盖早于本命、非有限时间/选项、非法方向、非有限起点、
    过大年龄与缺少有限上升点；
  - 真实 DE440s 本命盘核对出生、一周年与 12.5 年的连续位置，并与既有
    整宫小限的年主星座/守护星对照。
  - 命名起点（ADR-0432）：上升 100°、中天 10°、太阳 123.45°、月亮
    234.56°、30° 等宫盘核对六种 `origin` 的起点黄经与结果回显，福点/精神点
    与 `hermetic_lots` 一致；冲突、非法 origin、缺中天、缺太阳、缺福点
    前提与名称表；真实 DE440s 核对六种起点与相应角度/黄经一致。
- 中世纪小限精确相位搜索（ADR-0238）：
  - 桩盘以起点 0° 核对 Sun 合相（2 岁）、六合（4/0 岁）、Moon 合相 0
    岁与刑 3 岁、Venus 冲 11 岁、Mars 拱 10 岁、Saturn 六合 6 岁，并核
    对 `jd_tdb = natal + age × 365.2422`、年龄/body/aspect 排序、逆向
    （Sun 合 10 岁）、显式起点（Sun 合 0 岁）、`max_age_years` 11.99 与
    12.0 边界、非有限隔离，以及缺上升/非有限本命/缺古典/非有限黄经/非
    法年长、年龄上限、方向、起点错误；
  - 真实 DE440s 核对非空、排序与字段范围，并对每个事件用
    `medieval_profection_at` 交叉核对推进黄经（模 360）；逆向非空。
- 中世纪小限整盘旋转点列表（ADR-0239）：
  - 桩盘（十曜黄经 60/0/90/150/180/210/240/270/300/330，上升 350、
    中天 10）核对出生时 12 项与 `progressed == natal`；一周年逐点核对
    `normalize(natal + 30)`（含 Pluto 330→0、上升 350→20、中天 10→40）、
    `ChartPoint` 顺序、逆向（Sun 60→30、上升 350→320）；
  - 错误路径覆盖缺十曜、十曜黄经非有限、上升/中天非有限（含显式起点
    但上升非有限）、早于本命、目标非有限与 `year_days=0`；速度/黄纬/
    宫头非有限不影响结果；
  - 真实 DE440s 以 `target = natal + 5 × 365.2422` 核对 12 项与顺序，
    并用 `medieval_profection_at` 的 `shift_deg` 独立重算逐字段比较；
    逆向同样为 12 项且 Sun 推进黄经与顺行不同。
- 中世纪小限上升/中天精确相位搜索（ADR-0240）：
  - 桩盘（上升 0°、中天 90°、上限 12 年）逐项核对 18 个事件的年龄、
    `point`、`aspect`、`progressed_longitude_deg` 与 `jd_tdb`，覆盖上升
    合相（0、12 岁）、六合（2、10 岁）、刑（3、9 岁）、拱（4、8 岁）、
    冲（6 岁）与中天合相（3 岁）、六合（1、5 岁）、刑（0、6、12 岁）、
    拱（7、11 岁）、冲（9 岁）；核对按年龄、`point`、`aspect` 的排序；
  - 逆向事件数相同且上升刑 3 岁落 270°、中天合相 9 岁落 90°；显式起点
    60° 时中天合相 1 岁落 90°、上升合相 10 岁落 0°；十曜、宫头、地球
    定向与地点全为 NaN 不影响结果；
  - 错误路径覆盖缺上升（无起点与给出显式起点）、缺中天、非有限本命
    时刻、零年长、零年龄上限、10000.5 上限、非法方向、非有限起点；
  - 真实 DE440s 核对非空与排序，逐事件核对 `jd_tdb`、用
    `medieval_profection_at` 核对推进黄经（模 360）并把推进黄经与本命
    上升/中天的角距与事件相位角核对；逆向非空。
- 中世纪小限福点/精神点精确相位搜索（ADR-0243）：
  - 桩盘（太阳 0°、月亮 100°、上升 100°、昼生）核对福点 200°、精神点
    0° 与 16 个事件的年龄、`lot`、`aspect`、推进黄经与 `jd_tdb`；
  - 逆向（福点拱 20/3 岁落 80°、精神点刑 10/3 岁落 90°）、显式起点 0°
    （精神点合相 0/12 岁）、夜生盘（福点 180°、精神点 20°）与隔离；
  - 错误路径覆盖缺月亮、太阳黄纬非有限、地球定向非有限、非法地点、
    缺上升（无起点与显式起点）、非有限本命/选项；
  - 真实 DE440s 以 `part_of_fortune` 与镜像公式独立求目标，核对排序、
    `jd_tdb`、用 `medieval_profection_at` 核对推进黄经（模 360）及角距-
    相位一致性；逆向非空。
- 中世纪小限七赫尔墨斯点精确相位搜索（ADR-0244）：
  - 桩盘核对 `hermetic_lots` 的昼生七点（福 190°、精神 10°、爱欲 110°、
    必然 280°、勇气 260°、胜利 130°、复仇 240°），以及
    `max_age_years=3` 时 18 个事件的年龄/`lot`/`aspect`/推进黄经/
    `jd_tdb`；核对排序与原两点接口仍只返回福点/精神点；
  - 天王/海王/冥王、速度与月亮黄纬非有限不影响结果；错误路径覆盖缺
    古典行星、宫头非有限、缺上升（无起点与显式起点）、非有限本命与
    非法选项；
  - 真实 DE440s 以 `hermetic_lots` 独立取点，核对排序、`jd_tdb`、
    `medieval_profection_at` 推进黄经（模 360）及角距-相位一致性；
    逆向非空。
- 黄道释放（ADR-0169）：
  - 桩盘以处女 20 年为例核对 L1、15 个 L2 子周期、211 个月后的 LB
    跳转、星座/守护星与起止 TDB；
  - 核对 30 年跨度下的 L1 循环与末项截断、`max_level=1`、起运黄经
    不缩短首段与自定义 `year_days`；
  - 错误路径覆盖非有限起运/黄经/跨度/年长、零或负跨度/年长、非法
    `max_level` 与终点溢出；
  - 真实 DE440s 用本命福点作为显式起运黄经，核对起运星座、L1 长度与
    L2 首末段截断；`max_level=4` 时核对 L1/L2 与默认调用一致、四层
    嵌套且 L4 为叶子（ADR-0178）；
  - L3/L4 深层（ADR-0178）：桩盘核对水瓶 L2 的 21 个 L3、首个 L3 的
    21 个 L4、L3 在 527.5 天后的 LB 跳狮子、L4 在 211 个单位后的 LB
    跳狮子、末段截断、`max_level=3` 不生成 L4 与 `max_level=5` 报错。
  - LB 跳转目标（ADR-0304）：桩盘以处女 20 年对比默认 `Opposite` 与
    `Trine`；默认 L1 的 L2 子周期数 15、L2[12] 双鱼、L2[5] 的 L3[12]
    狮子；`Trine` 下 L1 的 L2 子周期数 14、L2[12] 摩羯且标记 LB、
    L2[13] 为截断水瓶，L2[5] 的 L3[12] 双子、L3[11] 摩羯、L3[13]
    巨蟹；名称表“对宫”“三角宫位”与非法枚举报错。
  - 自动起运（ADR-0179）：桩盘核对昼/夜与异宫/同宫四组（190/10、
    110/90 且精神点前移到 120、夜生 90/110 且前移到 140、夜生 10/190），
    与直接 `zodiacal_releasing` 一致；错误路径覆盖非 Fortune/Spirit 与
    未知枚举、缺太阳/月亮、非有限上升点、非法黄赤交角/地点/本命时间、
    零跨度与非法层级；真实 DE440s 核对福点/精神点自动起运与直接起运、
    镜像公式及同宫前移结果。
  - 峰值/角宫与分级（ADR-0180、ADR-0188）：桩盘在八组自动起运树中递归
    核对 `is_angular`/`is_peak`/`is_major`/`is_moderate`/`is_minor` 与
    福点锚点一致，并核对 `max_level=4` 时 L1..L4 均被标记；显式
    `zodiacal_releasing` 的这些字段保持 false；真实 DE440s 对福点/精神点
    自动起运树递归核对全部标记；
  - 任意黄经起运（ADR-0188）：桩盘以日异宫盘 100°、日同宫盘原始精神点
    90° 按盘显式起运，核对起运星座与直接 `zodiacal_releasing` 一致、
    各周期分级以福点为锚、同宫 90° 不被前移；错误路径覆盖非有限起运
    黄经、缺太阳、零跨度与非法层级；真实 DE440s 以原始精神点黄经核对
    按盘显式起运的星座与全部周期标记。
- 希腊十年（ADR-0170）：
  - 桩盘核对昼夜起算光体与七曜黄经排序（含跨越白羊 0°），L1 固定
    129 个月、L2 按小年月数与同一序列循环，以及末段截断；
  - 核对 `max_level=1`、自定义 `year_days` 与错误路径（非有限/非正
    跨度或年长、非法层数、终点溢出、周期过多、缺曜、非有限黄经、
    并列黄经与非法地点）；
  - 真实 DE440s 以法达的昼夜标志交叉核对起算光体，从真实黄经独立重算
    序列，并核对 L1/L2 边界、总和与末段截断。
  - 受克自动规则（ADR-0296）：桩盘核对日生火星刑相、夜生无受克、拱相
    不计数、冲相、火土两侧夹持（默认 12° 与收紧到 5°）、夜生月亮距太阳
    10° 光束下（默认 17° 与收紧/关闭）、开关关闭；容许度非法与
    `first_ruler` 冲突报错；名称表 6 项与默认规则 `sect_light_afflicted`
    为 false；真实 DE440s 独立重算三项受克判据后核对 `first_ruler` 与
    `sect_light_afflicted`。
  - 129 天周期细分（ADR-0300）：日生桩盘首个 L2（太阳 19 月 = 570 天）
    在 `DayCycle` 下为 4 个完整 129 天周期（28 个：19/20/8/15/12/25/30
    循环）加 19/20/8/7（末项火星截断），逐项核对主星/起止/长度与合计；
    默认 `Proportional` 仍为 7 个子周期且回显；`max_level=4` 时每个 L3
    恰有一个等于 L3 区间的 L4 子周期；非法 `subdivision` 报错与名称表；
    真实 DE440s 30 年、`max_level=3` 核对每个 L2 的 L3 循环/长度/
    截断/末尾等于 L2 终点且至少一个 L2 超过 7 个子周期。
  - L1/L2 日周期变体（ADR-0431）：`DayCycleFromL2` 40 年时首个 L1 仍
    3870 天、210 个 L2（30 个 129 天周期）逐项核对主星/起止/长度与合计，
    `max_level=4` 时 L2 太阳 19 天退化为单个同主同长的 L3/L4；
    `DayCycleFromL1` 2 年时 6 个 L1（5×129 天 + 75 天），首个 L1 的 L2
    七项合计 129 天、末个 L1（月亮 75 天）的 L2 为月亮 25/土星 30/太阳
    19/水星 1 天，`max_level=1` 只返回 3 个 L1 且无 `children`；两个新
    名称；真实 DE440s 30 年 `DayCycleFromL2` 首个 L1 210 个 L2、1 年
    `DayCycleFromL1` 首个 L1 129 天且 L2 7 项合计 129 天。
- 古典尊贵（ADR-0163）：
  - 桩盘核对 12 星座的庙、旺、陷、弱，七古典行星顺序、名称与未知
    枚举空名称；以太阳几何高度区分昼夜，核对两套三分主星体系、
    参与主星开关与四个元素在当前昼夜下的生效三分主星；
  - 逐一核对埃及界与托勒密界的 12×5 段中值、四个内部边界、起止度数
    与行星度数合计（埃及界与《Tetrabiblos》合计一致）；
  - 核对 36 个十度与 10°/20° 边界，以及混合星盘上的界、十度、庙旺
    陷弱标志；
  - 错误路径覆盖非法三分/界体系、缺古典行星、非有限黄经与太阳黄纬、
    非有限恒星时/黄赤交角、非法黄赤交角与非法地点；
  - 真实 DE440s 核对七曜顺序、结果与盘上位置/星座/度数一致、界区间
    覆盖、十度索引、各标志与主星一致、默认与替代选项，以及昼夜与
    法达一致。
- 太阳附近状态（ADR-0217）：
  - 桩测试覆盖 0°、17′、17′+ε、8°30′、8°30′+ε、17°、17°+ε、
    180° 与 359°/1° 回绕的分类、最短角距与归一化黄经；
  - 盘级核对九曜顺序、太阳与选项回显；修改角度、宫头、GMST、黄纬与
    速度不改变结果；核对自定义阈值（0.5°/3°/10°）与名称表；
  - 错误路径覆盖 Sun/Earth/未知 Body、非有限黄经、非法阈值顺序与
    缺曜/非有限盘位置；
  - 真实 DE440s 独立重算九曜与太阳的最短角距并分类，逐颗核对结果。
- 行星黄经相位（ADR-0222）：
  - 桩测试核对顺行角距 10°/350°/180°/0°、359°/1° 回绕、负黄经与
    超 360° 输入、归一化与边界容差（1e-13 为未定、1e-9 为确定）；
  - 盘级核对五曜顺序、太阳/行星黄经与顺行角距；修改角度/宫头/GMST/
    黄纬/速度、月亮或外行星黄经不改变结果；名称表与未知枚举；
  - 错误路径覆盖纯函数拒绝太阳/月亮/地球/外行星/未知 `Body`、非有限
    黄经，以及盘函数缺太阳/水星/土星、非有限太阳/水星/土星黄经；
  - 真实 DE440s 独立重算太阳与五曜的顺行角距并判定东出/西入/未定，
    逐颗核对顺序与归一化黄经。
- 偶然尊贵基础评分（ADR-0223）：
  - 桩盘覆盖宫位 1/4/6/7/9/10/12 与七曜顺逆、快慢、太阳附近状态、
    东出/西入的逐项权重和总分；第二盘覆盖四档太阳距离、月亏与合/冲/
    朔/望边界、日月不顺逆、留与恰等于平均日行；
  - 自定义太阳附近阈值会改变分项并回显选项；黄纬、角度、GMST、地点、
    逆行标志、缓存宫位与外行星不改变结果；
  - 名称表、未知枚举与缺星、非有限坐标/速度、宫头不覆盖/非有限、非法
    太阳选项等错误路径；
  - 真实 DE440s 独立重算宫位、速度、月盈亏并复用 `solar_proximities`、
    `planetary_phases` 核对每颗星的分项与总分。
- 偶然尊贵扩展（ADR-0224）：
  - 桩盘核对吉星（金、木）合/拱/六合与凶星（火、土）合/冲/刑的权重、
    见证星、自排除与多见证星；关闭 `include_aspects` 恢复基础 15 项；
  - 部分相边界 0.5°/1.0°/1.5° 与阈值 0；火土夹宫 5°/6° 间距与
    12°/5°/6° 阈值、关闭 `include_besiegement`；
  - 基础分项与非成相项的 `witness` 为空；非法部分相/夹宫阈值错误；
  - 真实 DE440s 对比基础与默认结果，独立重算部分相与夹宫并核对
    `kind`、`weight`、`witness` 与总分。
- 尊贵合计（ADR-0225）：
  - 桩盘核对庙互容（月水、金火各 +5）、旺互容（月金各 +4）与混合
    庙/旺（太阳巨蟹-月亮白羊）为 0；核对三项分解与总分；
  - `include_mutual_reception=false` 时互容为 0；自定义必然/偶然选项
    回显并传入各自评分；缺星、非有限速度/太阳黄纬、宫头不覆盖、非法
    地点与选项错误路径；
  - 真实 DE440s 以 `dignity_scores`、`accidental_dignities` 与
    `receptions` 独立核对三项与总分及关闭互容开关后的结果。
- 偶然尊贵星历扩展（ADR-0227）：
  - 核心测试核对五个新枚举名称；
  - 真实 DE440s 核对扩展结果的基础分项与 `accidental_dignities` 一致、
    节点与恒星黄经来自 provider、每颗行星的新增分项、顺序、权重与总分；
  - 构造行星黄经核对北/南交点严格边界、Regulus 6°、Spica 5°、Algol 5°
    的含边界、阈值覆盖、`MeanNode` 与多分项顺序；
  - 桩 provider 与构造盘核对非法容许度、非法节点取法、非有限 TDB、
    缺太阳/非有限行星黄经、交点失败、恒星位置失败与非有限节点。
- 星历层尊贵合计（ADR-0229）：
  - 真实 DE440s 以 `dignity_totals` 与
    `accidental_dignities_with_ephemeris` 独立核对必然/互容/偶然三项
    与总分、节点/恒星黄经、选项与星历偶然明细；
  - 关闭互容、自定义必然体系/基础偶然阈值/星历阈值与 `MeanNode` 路径；
  - 非法节点取法、负容许度、非法必然/偶然选项、缺太阳与 provider
    失败错误路径。
- 月空亡（ADR-0218）：
  - 桩盘核对月亮 10°、速度 13°/天时下一星座边界 20/13 天与传统/现代
    空亡；太阳相对差 65° 时 5/12 天后精确六合与非空亡；
  - 仅天王星相对差 65° 时传统空亡、现代返回天王；太阳当前恰在精确
    六合（分离中）为空亡；月亮 29° 边界仅 1/13 天时未来相位不计数；
  - 修改角度/宫头/GMST/相位表不改变结果；名称、范围非法、缺星、
    非有限黄经/速度、零或负月亮速度、非有限外行星在传统范围忽略与
    现代范围报错等路径；
  - 真实 DE440s 对传统与现代范围独立重算星座边界时间与最早未来精确
    相位，核对星体、相位种类、目标差、天数与返回时刻的实际黄经差。
- 月空亡 Lilly 容许度变体（ADR-0228）：
  - 桩盘核对默认模型在后 12° 的 12.5° 应用内仍为空亡、Lilly 模型
    非空亡且 `next_aspect_after_sign_exit` 为真；17.9° 两模型均空亡、
    18.0° Lilly 非空亡；
  - 应用容许度 11.9°/12.0°/0° 边界；目标星座内 9.9° 命中、10.0° 不
    命中；巨蟹 `sign_mitigation` 为真而白羊为假；名称与模型、阈值
    错误路径；
  - 真实 DE440s 对真实盘与月亮改到 27° 巨蟹的构造盘独立重算两种口径
    的最早相位、容许度弧距、首十度/另一星座条件与离开星座标记。
- 月空亡分离与半容许度模型（ADR-0249）：
  - 桩盘以月亮 20° 与远离相位的其余星体核对：太阳 11.5°（8.5° 分离）
    时 `LillySeparating`/`LillyMoiety` 由 `previous_aspect` 判非空亡；
    8.4° 分离容许度下 `LillySeparating` 为空亡；太阳 11.4°（8.6°）
    下 `LillySeparating` 空亡而 `LillyMoiety` 非空亡；太阳 6.5°/6.4°
    分别核对共同半容许度 13.5° 的包含与排除；
  - 太阳 34° 时旧模型与 `LillySeparating` 为空亡，`LillyMoiety` 由
    “离开星座前进入共同容许度”判非空亡且 `next_aspect_after_sign_exit`
    为真；`moon_applying_orb_deg=0` 不改该结果；太阳 43° 四模型均空亡；
  - 已有 Lilly 夹具上两个新模型沿用后 12° 应用规则；`LillySeparating`
    把应用容许度改为 11.9° 后转空亡；校验 8.5° 分离选项的负值/180°/
    非有限值错误与非法模型值 4；
  - 真实 DE440s 对真实盘与月亮 117° 构造盘、传统/现代两范围分别独立
    重算两个新模型的 `next_aspect`、`previous_aspect`、天数、离开星座
    标记与空亡判定。
  - 逐星容许度覆写（ADR-0305）：同一 8.5° 分离桩盘把太阳 Lilly 容许度
    改为 0（共同半容许度 6°）或月亮改为 1°（共同 8°）后
    `LillyMoiety` 判空亡且无 `previous_aspect`；只把水星改为 0 时结果
    不变；负值、180° 与 NaN 的逐星容许度返回错误。
- 喜乐宫与宗派（ADR-0219）：
  - 桩盘核对九宫表、七曜喜乐宫实际落宫、全部不喜乐与第 9 宫头边界；
    修改 GMST/地点/角度/速度/缓存宫位不改变喜乐结果；缺星、非有限
    黄经与宫头不覆盖错误；
  - 以太阳 0°、赤道、`GAST=0°` 构造昼盘，太阳 180° 构造夜盘，核对
    七曜宗派归属/状态与顺序；名字表与列表；修改角度/宫头/其他行星/
    速度不改变宗派；缺太阳、非有限太阳坐标/GAST、非法黄赤交角与地点
    错误；
  - 真实 DE440s 用 `house_of_longitude` 重算实际宫位，用
    `classical_dignities` 昼夜标志交叉核对宗派。
- 宗派半球与 hayz（ADR-0221）：
  - 桩盘以太阳 0°（昼）与 180°（夜）、赤道、`GAST=0°` 构造，核对
    七曜的顺序、宗派归属、自身性别、星座、高度、地平线上下与
    halb/hayz 状态；补月亮/火星同在阳性星座的对照，固定“行星自身
    性别”而非“昼/夜生→阳性/阴性星座”的口径；
  - 行星高度与 `local_space_lines` 交叉核对；验证 halb 要求行星位于
    按本命昼夜决定的半球（昼生星昼盘在上、夜盘在下；夜生星相反），
    hayz 再加星座性别；改变 GAST 会改变高度与昼夜；
  - 修改角度/宫头/速度/缓存宫位或外行星不改变结果；错误路径覆盖
    缺太阳/卫星、非有限太阳坐标/行星黄纬、非法 GAST/黄赤交角与地点；
  - 真实 DE440s 用 `local_space_lines` 的高度与独立几何计算交叉核对
    halb/hayz，并与 `planetary_sects` 的宗派交叉核对。
- 接纳（ADR-0166）：
  - 桩盘以日生 `GAST=0°` 与夜生 `GAST=180°` 核对庙、旺、三分、界、
    十度与全部七曜，默认 25 条有向接纳、4 对互惠接纳及排序；
  - 核对夜生三分切换、参与主星开关（新增 5 条与太阳—土星互惠对）、
    `require_aspect` 过滤（20 条与 3 对互惠）、自定义 sextile 容许度与
    显式 quintile 次相位；
  - 错误路径覆盖缺古典行星、非有限黄经/太阳黄纬/GAST/地点/容许度与
    非法尊贵选项；确认外行星黄经非有限不影响结果；
  - 真实 DE440s 以 `classical_dignities` 与 `Chart::aspects` 独立重建
    期望接纳表与互惠对并逐条核对，确认清空宫头或清空 `Chart::aspects`
    后结果不变。
- 定位星链（ADR-0183）：
  - 桩盘核对全部自庙、Moon→Mars→Sun 与 Mars→Sun 的最终定位星链、
    Mercury↔Jupiter 二元环、Sun→Moon→Saturn 三元环与 Mars 经 Moon
    入环的尾部链；核对 `final_dispositors` 不含环内星、`cycles` 去重
    与排序、`is_self_disposed`、`cycle_members` 从入口起；
  - 将外行星黄经、全部黄纬、角度与宫头设为 NaN 后结果不变；黄经
    `-10°` 归一化到双鱼→木星；七古典黄经非有限与缺失七曜之一返回
    错误；
  - 真实 DE440s 独立复核链内庙主转移、无重复、终止分类、环成员与
    汇总排序去重。
- 光线传递与收集（ADR-0185）：
  - 桩盘传递：月亮 5°（+13°/天）、土星 0°、木星 10° 时仅返回
    Moon 从 Saturn 分离并向 Jupiter 入相（均为合相，orb 5°）；
    月亮同时向土星 10° 与木星 12° 入相、以及木星从月亮分离并向土星
    入相（轻重不符）时均无事件；
  - 桩盘收集：土星 0°、水星 58°（+1.2°/天）、金星 92°（−1.5°/天）
    返回 Saturn 收集 Mercury（六合 orb 2°）与 Venus（刑 orb 2°）；
    两星同时向土星入相但彼此成合相时无收集；
  - 把外行星黄经/速度、角度、宫头设为 NaN 后结果不变；七古典速度
    非有限、缺七曜之一与非法容许度返回错误；
  - 真实 DE440s 独立枚举预期传递/收集事件并逐项比较数量、成员、相位
    类型与 orb。
- 夹宫/身体围攻（ADR-0187）：
  - 桩盘：火星 10°、金星 13°、土星 15° 返回金星为 target、Mars behind
    3°、Saturn ahead 2°；交换火星/土星位置时 behind/ahead 交换；跨 0°
    与跨星座（火星 27°、金星 29°、土星 31°）各 2°；容差边界（土星
    26°）默认 12° 不检出、放宽至 13° 检出；多目标（月亮 6°、金星 5°
    位于火星 0° 与土星 10° 之间）按 target 枚举序返回两条；目标与火星
    同经时不检出；
  - 速度、外行星黄经、角度、宫头设为 NaN 后结果不变；七古典黄经非有限、
    缺七曜之一、负/非有限/不小于 180° 的容差返回错误；
  - 真实 DE440s 独立枚举预期夹宫并逐项比较。
- 吉星围合（ADR-0230）：
  - 桩盘核对金星/木星顺序互换、黄经环绕、目标与吉星同经、中间行星
    不阻止（Moon 与 Mars 两条按枚举序）、默认 12° 与自定义 13° 边界；
  - 速度/角度/宫头/外行星非有限不影响结果；非有限黄经、缺古典行星、
    负/非有限/180° 容差返回错误；
  - 真实 DE440s 以七曜黄经独立重算并比较 target/behind/ahead/间隙。
- 光线围攻（ADR-0191）：
  - 桩盘：金星 10°（+1°/天）、火星 96°、土星 284° 时返回金星从火星
    以刑相分离（orb 4°）、向土星以刑相入相（orb 4°）；交换凶星位置
    方向反转；核对合相与冲相；
  - 六合/拱相不参与，精确相位与零相对速度不报告；`square_deg=3` 无
    结果、4 命中；多目标按 target 枚举序（月亮、金星）；
  - 外行星、宫头、角度与 `Chart::aspects` 设为 NaN 后结果不变；负/
    非有限选项、非有限黄经/速度、缺古典行星返回错误；
  - 真实 DE440s（TDB 2461001.5）独立枚举硬相位与入相/出相并逐项比较，
    并确认该夹具至少有一条事件。
- al-Biruni 围合（ADR-0233）：
  - 桩盘核对同星座居中、凶星顺序互换、同星座多目标按枚举序、相邻
    星座与互换、跨 0° 环绕、吉星对（相邻与同星座）、目标在夹持星之外、
    混合星座、同经与同侧不报告；
  - 速度/黄纬/角度/宫头/外行星非有限不影响结果；非有限七古典黄经、
    缺古典行星与非法 pair 返回错误；
  - 真实 DE440s 以七古典黄经独立重算凶星与吉星两对并逐字段比较。
- al-Biruni 光线围困（ADR-0234）：
  - 桩盘核对六合与刑围困、前后互换、53° 误差 7° 的默认 6° 不命中与
    放宽 7° 命中、同侧、一六合一刑、吉星对、六合与刑同时满足时取六合、
    非有限隔离；非有限黄经、缺古典行星、非法 pair、容许度 60°/90°/负值/
    非有限返回错误；
  - 真实 DE440s 以七古典黄经独立重算凶星与吉星两对（六合与刑、前后与
    误差选择），逐字段比较。
- 围困干预（ADR-0235）：
  - 桩盘核对六合（前方 +4°/后方 −4°）、刑、冲、合、精确边界与超出
    默认 7° 容差不报告；误差相同时按相位枚举序取六合；`pair=Benefics`
    与 `pair=Malefics` 的夹持星排除；速度/黄纬/角度/宫头/外行星非有限
    隔离；非有限黄经、缺古典行星、非法 `pair`、负/非有限/90° 容差错误；
  - 真实 DE440s 以七古典黄经独立重算凶星与吉星两对，逐字段比较
    `target`/`intervenor`/`aspect`/落点/有向偏移/绝对偏差。
- 遏制（ADR-0236）：
  - 桩盘核对 Porphyry 例（Moon 处女、Mars 白羊 → target=Virgo、
    behind=Leo/拱、ahead=Libra/冲）；Mars 改金牛、同星座合相、Moon 改
    天秤均不报告 `(Moon, Mars)`；排序与无自对、速度/黄纬/角度/宫头/
    外行星非有限隔离；非有限黄经与缺古典行星错误；
  - 真实 DE440s 以七古典黄经独立重算整宫遏制，逐字段比较。
- 未受干预的身体围困（ADR-0237）：
  - 桩盘核对火土围困无干预时保留（Moon 100°/Mars 94°/Saturn 107°，
    间距 6°/7°）；Mercury 163°（六合误差 3°）时过滤；Mercury 168°
    （误差 8°）默认 7° 保留、放宽 8° 过滤；Mars 88°（间距 12°）保留、
    87°（13°）不保留；pair=Benefics 的 Venus/Jupiter 围困 Moon 保留、
    默认 pair=Malefics 不报告该 Moon；非有限隔离；非法 pair/body_orb/
    intervention orb 与非有限黄经/缺古典错误；
  - 真实 DE440s 以 `besiegements`/`benefic_besiegements` 与
    `enclosure_interventions` 组合过滤结果核对凶星与吉星两对。
- 特殊度数（ADR-0190）：
  - 桩测试遍历 12 星座 × 30 个星座内度数，在 0°00'、中点与 59'59.4"
    三处分界核对三类标记、星座、0-based 度序号与归一化黄经；覆盖巨蟹
    Dg. 12（陷度+慢病）与 Dg. 15（慢病+增福）、360° 与负黄经归一化、
    非有限黄经错误；
  - 桩盘以多类标记的十二锚点黄经核对 `special_degree_positions` 与
    `special_degree_at` 一致、锚点顺序与 `ChartPoint`；覆盖缺曜、星体
    黄经非有限、上升/中天非有限；
  - 真实 DE440s 由本命盘核对十二锚点结果与纯函数一致。
- 尊贵评分与宫神星（ADR-0167）：
  - 桩 provider 核对出生前新月、满月、生日恰为满月、无朔望、慢速无
    朔望、provider 失败与非有限目标；
  - 桩盘核对日生/夜生、参与主星开关、游走与失势评分；核对宫神星五处
    位置、七行星分数、每处并列最高者、五处合计与总分并列最高者，并
    确认清空宫头不影响结果；
  - 错误路径覆盖非法尊贵选项、缺日月、非有限日/月/上升/太阳黄纬、
    provider 失败与无朔望；
  - 真实 DE440s 用 `classical_dignities` 标志重算评分，核对宫神星五处、
    每处赢家、合计与总分赢家，并复算朔望太阳/月亮黄经与合冲夹角。
- 任意度数、中天与宫头宫神星（ADR-0226）：
  - 桩盘核对白羊 0° 昼/夜分数与赢家、21° 太阳与火星并列、黄经归一化、
    GAST 翻转昼夜、与 `dignity_scores` 及自定义选项一致，验证修改其他
    行星/宫头/角度/缓存宫位不影响结果；
  - 核对十二宫宫头与 `almuten_of_degree` 逐一一致、中天取
    `angles.midheaven_deg`、缺太阳/非有限输入/非法地点/非法选项等错误；
  - 真实 DE440s 核对七曜黄经处分数与 `dignity_scores`、中天宫神星、
    十二宫宫头与并列顺序。
- 映点与赤纬（ADR-0164）：
  - 桩盘核对 12 个锚点名称、映点/对映点纯公式与对合关系、非有限输入，
    以及映点位置、源/反射星座与等宫宫头落宫；
  - 核对映点与对映点直接接触的精确命中、容许度边界、类别与锚点对顺序，
    并验证接触不依赖宫头；
  - 核对赤纬公式的公开算例、越界/非有限输入、十曜各自黄纬与上升/中天
    黄纬 0° 规则；
  - 核对平行/反平行的同号/异号判定、1°12′ 默认容许度、精确例与零赤纬
    的平行约定；
  - 错误路径覆盖缺星曜、非有限黄经/黄纬/上升/中天/宫头、非法黄赤交角
    与非法容许度，以及映点位置宫头不覆盖；
  - 真实 DE440s 核对 12 锚点映点/对映点位置与宫位、直接接触的结构、
    赤纬位置以及平行/反平行的类别与容许度约束。
- 宫头映点与对映点（ADR-0271）：
  - 等宫十二宫头核对源黄经/星座、映点与对映点纯公式、星座与按等宫
    公式独立算出的落宫，确认结果顺序为第 1..12 宫；
  - 错误路径覆盖非有限宫头与宫头未覆盖反射点。
- 映点/对映点相位（ADR-0272）：
  - 桩盘以独立相位表重算 12×11 有序锚点对 × 2 映点类别的最佳相位，
    比较默认与启用半六合/半刑/补八分相（各 1°）后的数量、排序、类别、
    精确角、实际角距与 `orb_deg`；
  - 核对默认不启用次相位、启用后次相位值保留；
  - 错误路径覆盖负/非有限容许度与非有限锚点黄经。
- 宫头映点/对映点相位（ADR-0275）：
  - 等宫十二宫头与桩盘 12 锚点以独立相位表重算 12×12×2 组默认与启用
    半六合/半刑/补八分相（各 1°）的最佳相位，比较排序、类别、精确角、
    实际角距与 `orb_deg`；
  - 错误路径覆盖负/非有限容许度、非有限宫头与非有限锚点黄经。
- 宫头赤纬与宫头赤纬相位（ADR-0276）：
  - 等宫十二宫头核对 house、归一黄经与按黄纬 0° 与真黄赤交角重算的
    赤纬；
  - 独立枚举十二宫头 × 十二锚点的赤纬平行/反平行，比较默认 1.2°、
    0.25°、3.0° 三组的数量、排序、house、point、kind、赤纬与偏差；
  - 核对宫头 1 对太阳平行（偏差 0）与宫头 4 对上升平行；
  - 错误路径覆盖负/非有限容许度、非有限宫头黄经、非法真黄赤交角与
    非有限锚点黄经。
- 本地时区与夏令时规则（ADR-0277，位于 `qizheng.local_time`）：
  - 固定偏移 +330 正逆换算与跨日；1582-10-15 与 1582-10-04 日界；
  - 北美 2024 年 3 月/11 月切换：重复（Reject/Earlier/Later）、缺失
    （Reject/ShiftForward）与正逆 UTC；
  - 南半球 2024 年跨年规则：夏季、秋季重复与春季缺失、正逆 UTC；
  - 错误路径覆盖偏移越界、夏令时偏移不大于标准、月周星期几分钟越界、
    相同切换点、非法日期、1582 空档、闰秒、年份 0 与结果年份越界。
- IANA TZif 时区（ADR-0295，位于 `qizheng.time`）：
  - 自构造 TZif v2 样本经 `IanaTimeZone::load` 加载：2024 年纽约春季/
    秋季的 UTC→本地、本地→UTC、重复（Reject/Earlier/Later）、缺失
    （Reject/ShiftForward）、复制句柄与非法 `CivilDateTime`；
  - 无转换表 LMT −17762 秒样本核对秒级偏移（本地 07:03:58）；
  - 不存在的文件返回错误；系统 tzdata 存在时与显式 `LocalTimeRule` 入口
    对照，缺失则跳过。
- 真太阳时（ADR-0273，位于 `qizheng.western`）：
  - 标量入口核对 λ=0→H=0/12h、λ=90→H=270/6h、东经 120→H=30/14h，以及
    λ=30/β=10 时独立赤经重算的时角与真太阳时；
  - `Chart` 入口核对太阳 λ=90、GAST 0、东经 120 的 H=30/14h；恒星盘与
    缺太阳返回错误；标量与 Chart 入口的非有限坐标/GAST/经度、黄纬越界
    与非法黄赤交角均报错。
- 平太阳时与均时差（ADR-0274，位于 `qizheng.western`）：
  - 平太阳时核对 UT1 12:00 东经 0→12h、东经 120→20h、UT1 0:00 东经
    −90→18h；
  - 均时差核对零值、12.0→11.5 得 −0.5h/−7.5°/−30min、23.5→0.0 得
    +0.5h/+7.5°/+30min 与差恰为 −12h 时归一到 +12h；
  - 以 `earth_orientation(2451545, 2451545)` 构盘核对 Chart 平太阳时 14h
    与均时差接线；错误路径覆盖非有限输入与恒星黄道盘。
- 固定恒星（ADR-0192）：
  - 星表核对 60 项、枚举与字典序、HR 唯一、坐标/自行/星等范围，
    以及 Sirius（HR 2491）、Regulus（HR 3982）、Vega（HR 7001）与
    Spica（HR 5056）的已知 J2000 值和名称/Bayer 缩写；
  - 真实 DE440s 核对 Regulus、Spica、Aldebaran、Antares、Fomalhaut
    在 J2000 的公开黄经/黄纬，Regulus J2000 赤道坐标在 BSC5 值附近，
    以及 kJd 时 Regulus、Spica、Sirius、Vega 的视黄经；
  - 以 Regulus 与 Spica 的星位构造锚点，核对默认 1°、2°、0.25° 三组
    合相接触与独立枚举一致；覆盖外行星（天王星）、上升/中天、排序与
    orb；错误路径覆盖非法恒星、非有限时间/provider、负/非有限 orb、
    缺曜、非有限黄经/上升/中天与 provider 失败。
- 固定恒星视位置太阳引力偏折（ADR-0286，位于 `chart_jpl_test`）：
  - 真实 DE440s 在 `kJd` 对 Sirius 比较默认选项、显式默认选项与关闭
    偏折：显式默认与默认位置一致；含偏折与不含偏折的球面角距大于 0 且
    小于 `1e-4°`（远离太阳时为毫角秒量级，使用 haversine 求角距）；
  - 用 `heliacal_conjunctions(Regulus, [kJd, kJd+366])` 的合相时刻
    （太阳与 Regulus 角距约 |β| ≈ 0.47°）比较含/不含偏折：含偏折的
    恒星—太阳角距更大（远离太阳），偏折前后位置差在 0.1″ 到 0.01° 之间
    （约 1″ 量级）；
  - 既有固定恒星汇编、相位、赤纬/黄纬、升落、偕日、入相出相与太阳
    偏折相关测试全部继续通过。
- 龙首盘与泛音盘（ADR-0194）：
  - 桩盘龙首盘用 `StubProvider` 真/平北交点核对节点、全部十曜/上升/
    中天/十二宫头的整体平移、星座度数、黄纬/速度/逆行/落宫与相位复制
    及 `request` 保留；错误路径覆盖非法节点模型、provider 失败、
    非有限节点、缺星曜、非有限黄经/角度/宫头；
  - 桩盘泛音盘核对 `harmonic=5` 与 `1` 的十二锚点变换、星座与锚点
    顺序，并用独立五项主相位枚举逐条核对 `aspects`；核对显式
    `semi_sextile_deg` 的六相位结果；覆盖非法谐波/容许度、缺星曜、
    非有限黄经/角度与忽略宫头（宫头 NaN）；
  - 真实 DE440s 核对真实交点龙首盘的平移/宫头/相位保留与泛音盘
    `harmonic=5` 的十二锚点变换。
- 月球交点、莉莉丝与近地点（ADR-0158、ADR-0220）：
  - 桩 provider 以固定真/平交点、平远地点与线性速度核对真/平两种模式，
    包括北/南交点、南交点加 180°、平/真莉莉丝、平/真近地点、速度、
    逆行、星座/度数与落宫，以及六个中文名称和未知枚举名的空值；
  - 错误路径覆盖非有限时间、非法交点取法、非有限宫头、中心/前后
    provider 失败、非有限虚点黄经、非有限真远地点与宫头不覆盖；
  - 真实 DE440s 在本命盘上核对真/平交点、南交点、平/真莉莉丝、平/真
    近地点与 provider 月球点一致，并核对速度、星座与落宫；`jpl_test`
    在 J2000 用地心月球状态独立计算偏心率向量与远地点黄经，与 provider
    的真远地点值对照。
- 返照与时间尺度：
  - 桩 provider 的线性太阳/太阴速度核对太阳返照、太阴返照、目标时刻
    恰在返照、区间内多个太阴返照的最近选择、无返照、非法体/非有限输入、
    跨度上下界与 provider 错误；
  - 真实 DE440s 在示例盘后约一年求太阳返照、约 27.3 天求太阴返照，
    再用 provider 取返照时刻黄经，核对回到本命黄经（阈值 `1e-6°`）；
  - `qizheng.time` 核对 TDB→UT1 与 UTC→UT1 的一致性（阈值 2e-9 天）
    和非有限输入。
- 流年叠盘：
  - 桩 provider 在流年时刻 `+10` 天核对 27 条流年→本命相位、相位顺序、
    边界容许度（恰好 8° 仍保留）、本命落宫与速度/逆行，并覆盖自定义
    容许度、全零容许度、非有限时刻、非法容许度、本命黄经非有限、本命
    宫头无覆盖和 provider 错误；
  - 真实 DE440s 在示例盘后 30 天核对流年十曜黄经与 provider 一致
    （阈值 `1e-9°`）、木星逆行与速度、本命落宫以及 40 条相位中
    太阳→海王刑相（误差约 0.119°）。
- 应用流年日期范围搜索（ADR-0054）：真实 LAP 在流年页打开搜索面板，
  太阳 2025-08-01 至 2025-09-01 得到 6 条精确事件，月亮同区间得到 90 条
  并分 8 页；翻页状态、错误提示与结果行格式在 `qizheng.app`/LAP 中核对；
- 应用推运日期范围搜索（ADR-0069）：真实 LAP 在推运页打开同一面板，
  按钮名为“推运搜索”；太阳 2025-08-01 至 2060-08-01 得到 5 条，摘要
  以“推运 太阳 · 共 5 条”开头，事件行含“ UT1  推日→”与年龄；
  `state.transit_search_mode` 为 `progression`；两张推运页与推运搜索截图
  已重拍；
- 应用太阳弧日期范围搜索（ADR-0071）：真实 LAP 在太阳弧页打开同一面板，
  按钮名为“太阳弧搜索”；太阳 2025-08-01T04:00:00 至
  2060-08-01T04:00:00 得到 5 条，摘要以“太阳弧 太阳 · 共 5 条”开头，
  事件行含“ UT1  弧日→”与“弧 …°”；`state.transit_search_mode` 为
  `solar_arc`；太阳弧页与太阳弧搜索截图已重拍；
- 流年相位范围搜索（ADR-0050）：
  - 桩 provider 核对 30 天太阳对本命十曜的 4 个精确相位事件（首事件为
    起点处太阳与本命太阳合相、随后海王六合/冥王拱/天王六合）、水星逆行
    的 3 个事件（含终点事件）、空区间、起止相同的单点查询、0.25 天步长，
    以及步长上限、`max_events`、不支持的流年体、倒置区间、非有限时间/
    本命黄经和 provider 失败；
  - 真实 DE440s 以 30 天太阳搜索核对事件时间在区间内且升序、流年黄经与
    provider 一致、`separation_deg`/`orb_deg` 与相位角自洽并满足根残差
    （阈值 `1e-4°`）。
- 流年角度相位范围搜索（ADR-0487）：
  - 桩 provider 核对 30 天太阳对本命上升（刑相）与中天（冲相）各一条
    事件、时间与线性黄经预测一致、0.25 天步长一致、零长度区间为空、
    启用半六合不改变该窗口事件数，以及步长上限、零步长、`max_events`、
    不支持的流年体、倒置区间、负容许度、非有限上升/中天与 provider
    失败；
  - 真实 DE440s 以 400 天太阳搜索逐事件独立重算流年黄经、与本命角黄经的
    角距和根残差（不超过 `1e-4°`），核对事件覆盖上升与中天、升序、
    同一时刻按 `angle`→`kind` 排序且无重复；启用 `semi_sextile_deg = 2.0`
    后出现半六合事件；零步长、步长超限、倒置区间、`Body::Earth`、负
    容许度、非有限上升与 `max_events = 1` 返回错误；`qizheng.western`
    2.16 秒、`qizheng.chart_jpl` 4.31 秒通过。
- 应用流年角度相位语义视图及只读 LAP 状态（ADR-0488）：
  - `app_test.cpp` 以测试本命盘、流年太阳与本命起 400 天独立调用
    `find_transit_angle_aspects`，按 UT1 民用时间、流年体中文名、相位中文名、
    `chart_point_name` 与三位小数拼装每条行与摘要，核对
    `aspects`/`aspects_text`/`summary`；启用 `semi_sextile_deg = 2.0` 后与
    领域一致并出现半六合，步长超限、负容许度、`Body::Earth` 与倒置区间
    返回错误；真实 LAP 读取 `state.transit_angle_aspects`（`流年 太阳 ·
    上升与中天 · 16 条黄经相位`）与 `state.transit_angle_aspects_list`
    （897 字符，首条 `2025-11-24 08:51:58 UT1 太阳 冲相 中天 分离
    180.000° 容许 0.000°`），启动 8.61 秒。
- 流年宫头相位范围搜索（ADR-0490）：
  - 桩 provider 以北京 2025 Placidus 宫头核对 30 天太阳的 10 个精确事件
    （按 `jd_tdb`→`house`→`kind` 依次为第 3 宫头合相、第 9 宫头冲相、第 6
    宫头六合、第 12 宫头拱相、第 1/7 宫头刑相、第 4 宫头合相、第 10 宫头
    冲相、第 2 宫头六合、第 8 宫头拱相），逐条核对时间、黄经、角距与残差，
    与 `find_transit_angle_aspects` 的上升/中天事件交叉一致；启用半六合
    后出现第 5 宫头半六合，0.25 天步长、零长度区间、步长超限、`max_events`、
    不支持的流年体、倒置区间、负容许度、非有限宫头与 provider 失败；
  - 真实 DE440s 以 400 天太阳搜索逐事件独立重算流年黄经与宫头黄经的
    角距和根残差（不超过 `1e-4°`），核对覆盖十二宫头、升序、同一时刻按
    `house`→`kind` 排序且无重复；启用 `semi_sextile_deg = 2.0` 后出现
    半六合事件；与角度搜索的上升/中天事件交叉一致；错误路径齐备；
    `qizheng.western` 2.17 秒、`qizheng.chart_jpl` 4.47 秒通过。
- 应用流年宫头相位语义视图及只读 LAP 状态（ADR-0491）：
  - `app_test.cpp` 以测试本命盘、流年太阳与本命起 400 天独立调用
    `find_transit_house_cusp_aspects`，按 UT1 民用时间、流年体中文名、相位
    中文名、`第N宫头` 与三位小数拼装每条行与摘要，核对
    `aspects`/`aspects_text`/`summary`；启用 `semi_sextile_deg = 2.0` 后与
    领域一致并出现半六合，步长超限、负容许度、`Body::Earth`、倒置区间与
    非有限宫头返回错误；真实 LAP 读取 `state.transit_house_cusp_aspects`
    （`流年 太阳 · 十二宫头 · 96 条黄经相位`）与
    `state.transit_house_cusp_aspects_list`（5613 字符，首条 `2025-11-22
    08:04:00 UT1 太阳 六合 第2宫头 分离 60.000° 容许 0.000°`），启动
    8.52 秒。
- 流年星体之间相位范围搜索（ADR-0492）：
  - 桩 provider 以太阳（42°、0.95°/日）与月亮（193°、13.2°/日）30 天核对
    8 个精确事件（按时间顺序为冲相、拱相、刑相、六合、合相、六合、刑相、
    拱相），逐条核对时间、双向黄经、角距与残差；启用半六合后 10 条并含
    2 条半六合；0.25 天步长一致、零长度区间为空，以及步长上限、零步长、
    `max_events`、倒置区间、不支持的星体、同体、负容许度与 provider
    失败；
  - 真实 DE440s 以太阳—月亮 60 天搜索逐事件独立重算双向黄经、角距与根
    残差（不超过 `1e-4°`），核对升序、同一时刻按 `kind` 排序且无重复；
    启用 `semi_sextile_deg = 2.0` 后出现半六合事件；零步长、步长超限、
    倒置区间、同体、`Body::Earth`、负容许度、`max_events = 1` 与 provider
    失败返回错误；`qizheng.western` 2.17 秒、`qizheng.chart_jpl` 4.32 秒
    通过。
- 应用流年星体之间相位语义视图及只读 LAP 状态（ADR-0493）：
  - `app_test.cpp` 以测试本命盘时刻起 400 天的流年太阳—月亮独立调用
    `find_transit_pair_aspects`，按 UT1 民用时间、两体中文名、相位中文名与
    三位小数拼装每条行与摘要，核对 `aspects`/`aspects_text`/`summary`；
    启用 `semi_sextile_deg = 2.0` 后与领域一致并出现半六合，步长超限、负
    容许度、同体、`Body::Earth` 与倒置区间返回错误；真实 LAP 读取
    `state.transit_pair_aspects`（`流年 太阳—月亮 · 99 条黄经相位`）与
    `state.transit_pair_aspects_list`（5566 字符，首条 `2025-11-25
    17:27:32 UT1 太阳 六合 月亮 分离 60.000° 容许 0.000°`），启动 8.57
    秒。
- 次限推运时间键：
  - 核对默认 30 年目标映射为推进 30 天、目标等于本命时零岁、自定义
    推进率/回归年长度、半岁映射，以及默认拒绝目标早于本命、非有限输入、
    零推进和非有限选项的错误；另核对 `allow_converse=true` 时目标早于
    本命 30 年得到负 30 岁与提前 30 天的推进 TDB；
  - 真实 DE440s 以 30 年目标得到推进 TDB，显式换算 UT1/TT 后在本命地点
    重建完整 `Chart`，核对请求 TDB、推运太阳黄经与 provider 一致，
    以及推运太阳相对本命前进约 30°（容差 5°）。
- 三限推运时间键（ADR-0175）：
  - 核对默认 12 个月映射为推进 12 天、目标等于本命零月、半回归月映射、
    自定义推进率/月长、恒星日与恒星月组合，以及默认拒绝目标早于本命、
    非有限输入、零/负/非有限选项与结果溢出的错误；另核对
    `allow_converse=true` 时目标早于本命 12 个月得到 -12 月与提前 12 天
    的推进 TDB；
  - 本轮只做纯时间键，不新增星历数据测试或应用页面。
- 三限推运相位范围搜索（ADR-0189）：
  - 真实 DE440s 在本命后 1–30 年搜索太阳三限相位，逐事件核对目标范围/
    升序、目标/推进 TDB、年龄月数、推进黄经、角距、精确角与残差；
  - 自定义推进率 0.5 天/回归月时核对年龄与推进时刻；逆向
    `allow_converse=true` 时在本命前 30–1 年返回结果，事件目标与年龄
    为负且满足 T I 反算关系；
  - 错误路径覆盖范围倒置、零采样步长、推进步长超过 1 天、零事件上限、
    非十曜推运体与默认拒绝逆向。
- T II/minor 推运相位范围搜索（ADR-0204）：
  - 桩盘以默认 `29.530588/365.2422` 核对太阳推进 11.578947 天与本命
    海王六合，目标 143.211514 天、年龄 0.392100 年；启用半六合后同一
    时刻增加本命火星半六合；逆向核对本命前太阳推进 -8.421053 天与本命
    金星六合；自定义 `month_days=30`、`year_days=360` 时核对目标
    138.947368 天与年龄 0.385965 年；
  - 错误路径覆盖范围倒置、非有限范围、零/过大采样步长、零事件上限、
    非法推运体、默认拒绝逆向、非有限本命时间/黄经、provider 失败、
    零月长/年长与负次相位容许度；
  - 真实 DE440s 在本命后 1–3 年搜索太阳默认与自定义 T II 相位，逐事件
    核对目标范围/升序、年龄年数、推进 TDB、推进黄经、角距、精确角与
    残差；逆向 `allow_converse=true` 时搜索本命前 3–1 年并核对负年龄，
    另覆盖非法选项、默认拒绝逆向与 provider 失败。
- 次限/三限推运盘（ADR-0193）：
  - 真实 DE440s 以本命盘（Equal 宫制、六合容许度 3°）核对次限盘：推进
    时刻/UT1/TT、本命地点与 `ChartOptions` 复制、与直接 `build_chart`
    相同；零岁沿用本命 UT1/TT 且与本命盘相同；默认拒绝逆向、
    `allow_converse=true` 得负年龄/更早盘；`days_per_year=0.5` 的
    `moment`/盘请求一致；
  - 三限盘同样核对 T I 时间键、零岁、逆向、`days_per_month=0.5`、
    非法 `month_days` 与错误路径；
  - 覆盖非有限目标、非法时间键选项与 provider 失败。
- T II/minor 推运时间键与推运盘（ADR-0203）：
  - 桩盘核对零年龄、默认 10 年目标映射推进 10 个朔望月、半年龄、
    自定义恒星月/恒星年、目标早于本命的默认错误与逆向负年龄；
  - 覆盖非有限本命/目标、零/负/非有限月长/年长与结果溢出；
  - 真实 DE440s 以北京盘核对默认 T II 盘的年龄、推进 TDB、UT1/TT
    反算、地点/宫制/容许度继承与直接 `build_chart` 完整一致；零年龄盘
    复现本命盘与 UT1/TT；逆向、自定义月长与错误路径也按同一时间键核对。
- 次限推运相位范围搜索（ADR-0068）：
  - 桩 provider 核对本命后 10–12 年的太阳→海王六合约 11.579 年、本命
    前 45–43 年（逆向）太阳→冥王六合约 -44.211 年、自定义推进率
    0.5 天/360 天的 23.158 年事件，以及日期倒置、非有限输入、采样
    步长/事件上限、非法体、本命时刻/黄经非有限与 provider 失败；
  - 真实 DE440s 在本命后 1–30 年搜索太阳推运相位，逐事件核对目标
    范围、目标/推进 TDB、年龄、推进黄经、角距、精确角与残差（阈值
    `1e-4°`）。
- 太阳弧相位范围搜索（ADR-0070）：
  - 桩 provider 核对方向太阳在本命后 10–12 年与本命海王六合（约
    11.579 年、弧 11°、方向黄经 53°）、方向月亮在 30–31 年与本命太阳
    冲相（约 30.526 年、弧 29°、方向黄经 222°），以及自定义压缩率
    0.5 天/360 天的约 23.158 年事件；覆盖目标早于本命、日期倒置、
    非有限输入、采样步长/事件上限、非法方向体和 provider 失败；
  - 真实 DE440s 在本命后 1–30 年搜索方向太阳相位，逐事件核对目标
    范围、目标/推进 TDB、年龄、太阳弧、方向黄经、角距、精确角与残差
    （阈值 `1e-4°`）。
- 太阳弧角方向领域（ADR-0047）：
  - 桩 provider 以 30 年目标核对推进日期、年龄 30、太阳弧 28.5°、方向
    十曜黄经/星座/本命宫位、23 条方向→本命相位与方向太阴→本命太阳冲相
    （角距 179.5°、容许度 0.5°）；零岁核对弧 0、星体与本命一致与太阳
    同曜合相；另核对自定义推进率/回归年长度、非法容许度、目标早于本命、
    非有限目标/本命黄经、本命宫头无覆盖与 provider 失败；
  - 真实 DE440s 在示例盘后 30 年核对年龄、推进 TDB、太阳弧与 provider
    推进太阳−本命太阳一致、全部方向十曜黄经/星座/本命宫位与相位非空；
- 关系盘领域：
  - 桩 provider 以示例本命盘为 base、伙伴盘十曜与宫头整体前移 30°，
    核对 25 条跨盘相位、顺序（首条太阳→太阴冲相，末条冥王→天王刑相）、
    太阳→木星 2° 合相、太阳→天王 8° 边界、双向互落宫位与源盘字段
    复制；全零容许度保留 4 条精确相位；非法容许度、非有限黄经、非有限
    宫头与宫头无覆盖返回错误；
  - 真实 DE440s 以示例盘与 10 年后同地点本命盘核对互落宫位、跨盘相位
    顺序单调与默认容许度上限。
- 组合中点盘领域：
  - 桩 provider 以示例盘与十曜/宫头整体前移 30° 的伙伴盘合成，核对
    星体与宫头为 base + 15°、上升/中天与合成宫头一致、宫位/星座与合成
    黄经一致、6 条内部相位与首尾顺序；全零容许度只保留 1 条精确刑相；
    同盘自合成恢复原星体与宫头；跨 0° 太阳中点 42°/350° → 16°、180°
    平分 42°/222° → 132°；非法容许度、非有限黄经、宫头无覆盖与重复
    宫头返回错误；
  - 真实 DE440s 以示例盘与 10 年后同地点本命盘核对星体宫位/星座/顺序、
    宫头按宫序完整覆盖、上升/中天一致及合成相位顺序与容许度上限；
  - 参考地点宫头法（ADR-0040）：桩 provider 以赤道为参考地点核对合成
    中天/上升/宫头与公开 `angles`/`house_cusps` 一致、星体与相位与中点法
    一致、宫头与中点法不同；整宫制宫头按上升星座起点排列且实际上升
    不同于第一宫宫头；同盘参考本命地点恢复本命角度/宫头；非法纬度、非
    有限经度、极区 Placidus、未知宫制与无效真黄赤交角报错；真实 DE440s
    以香港为参考地点核对 Placidus 中天/上升/宫头关系与整宫制宫头。
- 时间反算（ADR-0177，位于 `time_test`）：
  - 以 1972–2025 的 UTC 参考与 1312/2000/2025 的 UT1 参考核对
    `tt_jd_from_ut1`、`tdb_jd_from_ut1`，阈值按既有时间参考分别为
    `2e-9` 天与 0.1 秒；覆盖非有限输入、越界 JD 返回错误（不抛出内部
    `tyme` 异常）。
- 戴维森时空盘（ADR-0177，位于 `chart_jpl_test`）：
  - 固定十曜桩核对两人 UT1 平均、北京/纽约地点中点（纬度 40.3085、
    经度 201.2007）、TT/TDB 反算、自定义 Equal 宫制与六合容许度保持，
    结果与直接 `build_chart` 中点请求的完整星盘一致，且交换两方对称；
  - 核对跨 0°/360° 经度（350°/10°→0°）与恰差 180°（0°/180°→90°）的
    较短弧规则；错误路径覆盖非有限 UT1、非法纬度/经度、UT1 越界、
    provider 失败与中点地点极区 Placidus；
  - 真实 DE440s 以北京/纽约两方 UT1 2460889/2461889 复核戴维森盘与直接
    中点 `build_chart` 一致，并核对太阳位置与 provider 一致。
- 马盘（ADR-0181，位于 `chart_jpl_test`）：
  - 桩盘以北京/纽约两方构建关系盘，核对两方马盘的 UT1 2460896.85/
    2460912.55、地点中点（纬度 40.10635/40.51065、经度 158.80405/
    243.59735）、选项保持与直接 `build_chart` 完整一致；
  - 把输入非 UT1 时刻字段置 NaN 后结果不变；错误路径覆盖 UT1 非有限、
    非法地点、provider 失败与极区 Placidus；
  - 真实 DE440s 以 UT1 2460889.0/2461889.0 复核两方马盘 UT1
    2461139.0/2461639.0、地点中点与直接 `build_chart` 一致。
- 应用层：`qizheng.app` 用桩 provider 核对太阳返照视图（标题、返照盘
  副标题、四行返照信息、与目标相差 -0.500 天、返照时太阳黄经回到本命）、
  太阴默认下一返照（五行含说明、返照时太阴黄经回到本命）及目标窗口内
  无返照的失败；流年视图核对标题/副标题、空时刻取本命与说明、显式时刻
  的太阳位移与相位条数、本命/流年 UT1 民用时显示及非法时刻；推运视图
  核对标题/副标题、目标留空年龄 0、30 年目标推进 30 天与太阳位移、
  推运信息行、内圈本命十曜、显式目标推运→本命跨盘相位/连线与领域
  `build_relationship_chart` 一致、空目标与逆向目标、默认三参数调用对目标
  早于本命失败以及 `allow_converse=true` 时 `-30.000 年（逆向）`；组合盘
  视图核对标题/副标题、两盘 UT1/
  地点信息、合成星体与角度、速度“—”和相位条数，以及传入参考地点选项时
  的副标题、方法标记、参考地点文本、“说明”行与领域一致的宫头；组合盘
  宫头面板核对预填、方法分段、参考地点校验、Tab、应用/取消/Esc、预设
  按钮填第一/第二盘地点并选择参考地点法、与其它面板和盘种菜单互斥；
  关系盘视图核对标题/
  副标题、关系信息五行、互落宫位表、第二盘外圈十曜、跨盘相位与连线
  条数、第二盘升中与十二宫宫头文本同第二盘视图一致、第二盘宫头数值
  黄经同第二盘 `Chart` 相等及非法第二盘失败；关系盘筛选构建器核对默认
  标签为空、相位分组/单星体/组合筛选的标签与条数、互落宫位与第二盘升中
  不变；shell 面板测试核对预填、分段选择、应用/回车、取消/Esc、与其他
  面板互斥及切换盘种关闭；真实 LAP 核对筛选对象/状态、第二盘更新后
  筛选保留与清除；
  比较盘视图核对两盘各自与本命视图一致的星体、星座度数、宫位与盘内
  相位行文本、第一/第二盘时间与角度四行摘要、页脚和非法第二盘失败；
  太阳弧视图核对标题/副标题、空目标弧 0 与方向十曜等于本命、显式目标
  的年龄/太阳弧/方向十曜宫位与相位表对照领域、速度“—”、非法目标失败；
  流年视图另核对目标时刻重建的流年自身上升/中天、十二宫宫头、十曜自身
  宫位与星体间相位对照自身视图；真实 LAP 核对十盘种菜单、七字段 Tab、
  共享目标时刻填写/清空/格式错误、流年/推运/太阳弧/组合盘/关系盘
  `state`、比较盘第二盘提交/清空重建、`state.comparison_aspects` 的
  两盘首尾相位行与页面抓图，并复核返照目标流程。
- `qizheng.jpl` 增加 J2000 与 2025 的天王、海王、冥王地心视黄经/视纬度
  参考值（Skyfield 1.55 + DE440s，阈值 `2e-6°`）。

## 尚未实现

- 太阳/太阴返照已接入应用（目标必须位于返照前后 30 天内；留空取下一
  返照）；流年叠盘与双轮流年页已接入应用（目标时刻留空取星盘时刻）；
  流年相位范围搜索领域（`find_transit_aspects`）与应用层日期范围搜索面板
  已实现；流年自身角度/宫位与流年星体间相位已接入应用；流年星体对本命
  上升/中天的精确相位范围搜索由 `find_transit_angle_aspects`（ADR-0487）
  提供（领域 API，未接入应用/LAP）；流年星体对本命十二宫头的精确相位
  范围搜索由 `find_transit_house_cusp_aspects`（ADR-0490）提供（领域 API；
  应用视图与只读 LAP 状态由 ADR-0491 接入）；流年星体之间的精确相位
  范围搜索由 `find_transit_pair_aspects`（ADR-0492）提供（领域 API；应用
  视图与只读 LAP 状态由 ADR-0493 接入）；
  次限推运时间键与推运双轮页已接入应用（共享目标时刻，支持逆向次限推运
  与推运→本命相位）；次限推运相位范围搜索领域（`find_progression_aspects`）
  已实现，推运页搜索面板已由
  [ADR-0069](adr/0069-app-progression-range-search.md) 接入；
  关系盘领域与
  双轮关系盘页已接入（互落宫位、跨盘相位、两盘宫头/升中并列与圆盘蓝线
  叠加第二盘宫头），关系盘相位筛选由
  [ADR-0095](adr/0095-app-relationship-aspect-filter.md) 接入（只筛选
  跨盘相位表与连线，相位分组与单星体，互落宫位/两盘宫头升中不变）；
  组合中点盘领域与单轮组合盘页已
  接入（星体/宫头中点与合成盘内相位），第二盘支持启动参数与面板输入，
  宫头方法可由“参考地点”面板在中点与参考地点法之间切换；参考地点
  没有城市库或可搜索地点列表（取第一/第二盘地点的快捷预设已实现）；
  太阳弧角方向领域与双轮页已接入应用（目标早于本命不可用；不含方向
  自身速度/宫头/角度或方向星体间相位）；太阳弧相位范围搜索领域
  （`find_solar_arc_aspects`）与应用层搜索面板已实现；比较盘页面已由
  ADR-0076 接入；主限等西洋盘种页面尚未接入；
- 戴维森时空盘已有独立领域 API（ADR-0177，位于 `qizheng_ephemeris`）：
  两侧显式 UT1 时间中点、纬度算术平均与经度较短弧中点，按
  `ChartOptions` 重建真实星盘；尚未接入盘面或 LAP；不含大圆中点、校正
  中天、戴维森推运/流年/返照变体或解释文本；
- 马盘已有独立领域 API（ADR-0181，位于 `qizheng_ephemeris`）：由一方
  本命与戴维森关系盘的请求 UT1/地点再做戴维森中点，两方各得一张；
  尚未接入盘面、输入面板或 LAP；不包含两方一次返回两张马盘的高级封装、
  时区/DST/城市库、大圆中点、关系盘或马盘的推运/返照或解释文本；
- 重置盘领域 API 已实现（ADR-0176）：同出生时刻与选项、仅换地点重建
  上升/中天、宫头与落宫；尚未接入盘面、输入面板或 LAP；不含迁移地点的
  流年/推运/三限/返照或解释文本；
- 次限/三限/T II 推运时间键、T I/T II 相位范围搜索与推运盘领域构建
  已有独立 API（ADR-0033、ADR-0044、ADR-0175、ADR-0189、ADR-0193、
  ADR-0203、ADR-0204）：T I 默认 1 天 = 1 回归月（27.321582 天），
  T II/minor 默认 1 朔望月 = 1 回归年，均可覆盖月长/年长与推进率并
  支持逆向；相位范围搜索复用流年引擎，分别按 T I/T II 时间键反算目标
  日期与年龄；推运盘按推进时刻重算完整星盘；尚未接入盘面或 LAP；不含
  应用三限盘种、页面与更多时间键变体；
- 更多少见宫制（Sunshine/Treindl 已由 ADR-0514 提供领域 API、由 ADR-0515 接入 build_chart 自动求太阳视赤纬、由 ADR-0516 支持宫头入相/出相 provider 重载与固定恒星宫头相位；Sunshine/Makransky 已由 ADR-0517 提供；其余少见宫制等尚未实现）；
- 恒星黄道/ayanamsa 已有独立领域 API（ADR-0216、ADR-0467、ADR-0470、
  ADR-0473、ADR-0481、ADR-0486、ADR-0489、ADR-0494、ADR-0501、ADR-0502、
  ADR-0503、ADR-0504、ADR-0506：Fagan/Bradley、Lahiri、Krishnamurti、Raman、
  Yukteshwar、Usha/Shashi、De Luce、Hipparchos、Sassanian、
  Babylonian/Britton、Vettius Valens、Suryasiddhanta、Suryasiddhanta,
  mean Sun、Aryabhata、Aryabhata, mean Sun、SS Revati、SS Citra、
  Babylonian/Kugler 1/2/3、Babylonian/Huber、Babylonian/Eta Piscium、
  Babylonian/Aldebaran = 15 Tau、J2000、J1900、B1950、Aryabhata 522、
  Lahiri 1940、Lahiri VP285、Krishnamurti-Senthilathiban、Lahiri ICRC、
  Skydram (Mardyks) 与 Galactic Equator (Fiorenza) 的平/真 ayanamsa、
  双向黄经换算），并已提供
  `sidereal_chart` 将热带 `Chart` 转为恒星盘（ADR-0231：十曜黄经、
  星座、速度、上升/中天与宫头；相位/落宫保留），并已通过
  `ChartOptions::sidereal` 接入 `build_chart`（ADR-0232：默认热带，
  启用后输出恒星盘并记录请求标记）；自定义锚点（ADR-0430）已由
  ADR-0451 接入 `SiderealOptions::anchor` 与 `build_chart`；Spica 定义动态 ayanamsa 由 ADR-0442
  在星历层提供（`spica_ayanamsa_deg`/`spica_sidereal_chart`，不写入
  `ChartOptions::sidereal`）；通用恒星定义动态 ayanamsa 由 ADR-0448 在
  星历层提供（任意 `FixedStar` + 指定黄经）；尚未接入盘种选择器、应用
  界面或 LAP；
  其他 ayanamsa 体系仍未实现（动态星位口径的 True Citra 与 True Mula
  已由 ADR-0507 提供；True Revati 与 True Pushya 已由 ADR-0508 提供，
  使用内部 BSC5 记录而不扩充公开 60 颗目录；银心口径四个体系已由
  ADR-0509 提供（内部 Sgr A* 记录）；银道面/银极口径三个体系（IAU 1958、
  2010 银极、Ardra）已由 ADR-0510 提供；Djwhal Khul、J.N. Bhasin 与
  True Sheoran 已由 ADR-0511 提供——Swiss 公开表 0–46 号 47 个预定义体系
  均已在本库提供领域入口（35 个静态 + 12 个动态）；动态 12 个的统一枚举
  与整盘换算入口由 ADR-0512 提供（未接入应用或 LAP）；公开恒星目录扩充
  未做）；
- 应用输入面板的宫制选择器仍只有 Placidus/整宫制；新增宫制已由启动
  参数 `--house-system` 与 LAP 状态接入（ADR-0518），但尚未接入界面
  选择器或页面；
- 福点不进入相位、宫位或速度表；太阳弧方向层与组合盘两张源盘各自的
  福点尚未实现（流年自身/关系第二盘/推运本命福点已接入；比较盘两张
  轮盘各自显示本命福点，十曜表不单列福点行）；
- 七赫尔墨斯点已有独立领域 API（ADR-0159），不进入 `Chart`、现有相位表、
  现有宫位表或盘面；独立黄经相位由 ADR-0497 的 `hermetic_lot_aspects` 提供
  （应用视图与只读 LAP 状态由 ADR-0498 接入）；自定义 Lot 公式由 ADR-0437 提供（三项公式 + 昼夜
  翻转，可表达其他传统变体，不进入 `Chart`/相位/盘面/LAP）；固定其他
  传统变体表与 177 项阿拉伯点全表尚未实现；
- 独立中点表已有独立领域 API（ADR-0160）：十曜、上升、中天共 66 对，
  含较短弧中点与对点、星座与落宫；尚未进入 `Chart`、相位、现有宫位表、
  盘种视图或界面；含七赫尔墨斯点的 19 锚点扩展表由 ADR-0245 另行提供；
- 含七赫尔墨斯点的扩展中点表已有独立领域 API（ADR-0245）：19 个锚点
  （十曜、上升、中天与七赫尔墨斯点）共 171 对，较短弧规则与
  `chart_midpoints` 相同；需要 `hermetic_lots` 的输入；尚未进入 `Chart`、
  相位表、盘面或 LAP；不包含其他阿拉伯点、交点、虚点或中点相位搜索；
- 中点相位已有独立领域 API（ADR-0165、ADR-0211）：第三锚点对 66 个较短
  弧中点的五个主相位，默认 1.5° 且可覆盖；另有显式 `include_opposite`
  选项核对 opposite 对点独立相位，默认仍为 direct-only；尚未进入 `Chart`、
  相位表、盘面或 LAP；不包含对点次相位、按极向分别设置容许度、中点与
  中点相位、宫头触发、次相位、按星体容许度或相位搜索；90°盘与中点树由
  ADR-0199 另行提供，45°/22.5°折叠盘由 ADR-0210 另行提供；
- 扩展中点相位已有独立领域 API（ADR-0246）：以 ADR-0245 的 19 锚点
  171 个中点为被相位点，触发点取除组成锚点外的 17 个扩展锚点，五个
  主相位共用 `MidpointAspectOptions::orb_deg`（默认 1.5°），
  `include_opposite` 可选 direct/opposite；需要 `hermetic_lots` 的输入；
  尚未进入 `Chart`、相位表、盘面或 LAP；不包含中点间相位（另由
  ADR-0250 与 ADR-0252 提供）、宫头触发、次相位、按极向/星体分别设置
  容许度、入相/出相或相位搜索；
- 中点与中点相位已有独立领域 API（ADR-0250）：12 锚点 66 个中点的
  较短弧 direct 中点两两五主相位比较；`orb_deg` 默认 1.5°，默认包含
  共享组成锚点，`exclude_shared_anchors=true` 时排除；尚未进入
  `Chart`、相位表、盘面或 LAP；不包含 19 锚点扩展中点对（另由
  ADR-0252 提供）、opposite 极点独立行、次相位或宫头/虚点锚点；
- 扩展中点与中点相位已有独立领域 API（ADR-0252）：19 个扩展锚点
  （十曜、上升、中天与七赫尔墨斯点）的 171 个直接中点两两五主相位
  比较；复用 `MidpointToMidpointAspectOptions`（默认 1.5°、默认包含
  共享组成锚点，可排除）；需要 `hermetic_lots` 的输入；尚未进入
  `Chart`、相位表、盘面或 LAP；不包含次相位或宫头/虚点/交点锚点；
- 中点间相位的 opposite 极点由 ADR-0254 提供：12 与 19 锚点两函数
  的 `MidpointToMidpointAspectOptions::include_opposite` 默认 false，
  开启时另检查第一中点 direct 对第二中点 opposite 的独立相位，结果
  以 `MidpointPole` 的 `pole` 区分；默认结果不变；尚未进入 `Chart`、
  相位表、盘面或 LAP；
- 扩展 90°盘与中点树已有独立领域 API（ADR-0247）：19 个扩展锚点的
  90°盘位置、合/刑/冲硬相位接触与按焦点分组的中点树；复用
  `Dial90Options`（默认 1.0°）；需要 `hermetic_lots` 的输入；尚未进入
  `Chart`、相位表、盘面或 LAP；不包含 45°/22.5° 折叠盘、对点独立相位
  或中点间相位；
- 扩展 45°/22.5° 折叠盘已有独立领域 API（ADR-0248）：19 个扩展锚点的
  45°/22.5° 盘面位置、盘面倍数接触与按焦点分组的中点树；复用
  `MidpointDialKind` 与 `MidpointDialOptions`（默认 1.0°）；需要
  `hermetic_lots` 的输入；尚未进入 `Chart`、相位表、盘面或 LAP；
  不包含 360°/其他模数、对点独立相位或中点间相位；
- 相位格局已有独立领域 API（ADR-0171、ADR-0182、ADR-0184、ADR-0186、
  ADR-0288、ADR-0293、ADR-0297、ADR-0303、ADR-0307、ADR-0435）：十曜黄经上的大三角、
  T 三角、大十字、Yod、风筝、神秘矩形、同星座星群、摇篮、大六合、六合链、
  小三角、楔形、回旋镖 Yod、雷神之锤、大五分相（可选）、五分相三角与
  七分相三角（均可选）、Huber 格局族（`include_huber_patterns` 默认
  false；Eye、Irritation Triangle、Hard Wedge、Dominant Triangle、
  三种 Learning Triangle、Search Triangle、Irritation Rectangle、
  Trapeze）、含上升/中天的 12 点角点参与
  （`aspect_patterns_with_angles`）、含六个月球虚点的 16 点虚点参与
  （`aspect_patterns_with_lunar_points`）与含十二宫头的 22 点宫头参与
  （`aspect_patterns_with_house_cusps`）与含七赫尔墨斯点的 17 点参与
  （`aspect_patterns_with_hermetic_lots`，ADR-0444）与含四辅助点的 14 点
  参与（`aspect_patterns_with_auxiliary_points`，ADR-0446），各相位容许度独立（补八分相
  默认 2°；`quintile_orb_deg`、`biquintile_orb_deg`、`septile_orb_deg`
  默认空不检测对应格局；`semisextile_orb_deg`、`semisquare_orb_deg`
  默认 2° 仅在 Huber 开启时使用）；尚未进入 `Chart`、相位表、盘面或 LAP；
  不包含 Group、其余次相位/谐波格局、中点/恒星参与或解释文本；
- 太阳出没与行星时已有独立领域 API（ADR-0172）：太阳日出/日落/下一次
  日出/上中天与 24 行星时（含日主与当前时），位于 `qizheng_ephemeris`；
  尚未进入盘面或 LAP；月升落与其他星体升落/中天见 ADR-0174；不包含
  极区替代约定或逐时折射/太阳视半径/地形/视差；`weekday` 由调用方
  提供，领域层不处理时区/DST/日期线；
- 月相时刻已有独立领域 API（ADR-0173）：日月视黄经差的 0°/90°/180°/
  270° 新月、上弦、满月、下弦搜索，位于 `qizheng_core`；尚未进入盘面
  或 LAP；本函数不含食相或民用历换算；月相照明由 ADR-0409 提供（应用
  视图与只读 LAP 语义状态见 ADR-0410）；月食几何由 ADR-0411 提供（影锥
  模型选项见 ADR-0422）；月食接触时刻由 ADR-0413 提供；日食几何由
  ADR-0417 提供（全局接触见 ADR-0423）；月食地点
  可见性由 ADR-0419 提供（位于 `qizheng_ephemeris`）；日食本地见食由
  ADR-0420 提供（位于 `qizheng_ephemeris`）；升落见 ADR-0174；
- 星体升落与中天已有独立领域 API（ADR-0174，位于
  `qizheng_ephemeris`）：太阳、月球与水星至冥王星的升起/落下/上中天/
  下中天；尚未进入盘面或 LAP；不包含恒星、时区/民用日划分、地形/
  逐时折射或行星视半径/视差修正；
- 法达已有独立领域 API（ADR-0161、ADR-0212、ADR-0251、ADR-0258、
  ADR-0260、ADR-0320、ADR-0428）：主/子周期、昼夜序、节点位、是否含
  节点、可选两轮、显式 AB 比例子周期、默认关闭的节点主周期细分（经典
  七等分法从火星起循环；AB 比例法下按九位参与者比例细分），以及
  `max_level` 1..6 的第三至第六层细分（Equal 七等分、AB 九位比例，
  `firdaria_at` 的 `deeper_subperiods` 返回第五、六层）；尚未接入应用
  盘面或 LAP；仍无第七层及以上细分与其他可选变体；
- 小限已有独立领域 API（ADR-0162、ADR-0168、ADR-0205、ADR-0209、
  ADR-0278、ADR-0282、ADR-0302、ADR-0308）：年度/月度/每月份十二或十三等分日度、
  每等分日再等分的十二/十三等分时度、可选起点、顺/逆计数方向与固定
  回归年边界，以及独立的太阳返照年/太阳 30° 月入口（月制可选太阳
  30° 推进、实际返照年等分十二或十三月）、固定月长（28 天）
  连续月入口与固定日长（一日一宫）连续日入口；尚未接入应用盘面或
  LAP；其他历史日度法、其他年界/月制尚未实现；
  中世纪连续度数小限另由
  ADR-0198 提供（起点体系已由 ADR-0432 扩展为上升/中天/福点/精神点/
  太阳/月亮，默认上升；显式黄经起点保留），精确推进相位搜索由
  ADR-0238 提供，整盘旋转点列表由 ADR-0239 提供，上升/中天精确相位
  搜索由 ADR-0240 提供，福点/精神点精确相位搜索由 ADR-0243 提供，
  七赫尔墨斯点精确相位搜索由 ADR-0244 提供；六种命名起点之外的起点
  体系未实现；
- 中世纪小限精确相位搜索已有独立领域 API（ADR-0238）：按连续度数小限
  的 30°/年推进解析求与本命七古典行星五主相位的精确相位年龄与 TDB
  时刻；`max_age_years` 默认 100、`year_days` 默认 365.2422；只读取
  本命时刻、七古典黄经与（默认）上升点；不调用星历、不修改 `Chart`；
  尚未接入盘面或 LAP；不包含上升/中天或虚点相位、其他时间键、整宫
  序号或容许度非零的相位搜索；
- 中世纪小限整盘旋转点列表已有独立领域 API（ADR-0239）：复用
  `medieval_profection_at` 的 `shift_deg`，把本命十曜、上升与中天统一
  旋转并归一到 `[0, 360)`，返回按 `ChartPoint` 枚举序的 12 项；只读取
  本命时刻、十曜黄经、上升/中天与选项；不旋转宫头或其他虚点；尚未接入
  盘面或 LAP；不包含其他起点体系、其他时间键或解释文本；
- 中世纪小限上升/中天精确相位搜索已有独立领域 API（ADR-0240）：延续
  ADR-0238 的解析口径，把目标扩展到本命上升与中天；复用同一选项；只
  读取本命时刻与上升/中天；不要求七古典行星；尚未接入盘面或 LAP；不
  包含星体目标、其他虚点/中点、其他时间键或容许度非零的搜索；
- 中世纪小限福点/精神点精确相位搜索已有独立领域 API（ADR-0243）：复用
  `MedievalProfectionAspectOptions`，目标为 `part_of_fortune` 求得的
  福点与镜像精神点；需太阳/月亮、上升、地球定向、真黄赤交角与地点；
  尚未接入盘面或 LAP；不包含其他赫尔墨斯点、星体/角度目标、其他时间
  键或容许度非零的搜索；
- 中世纪小限七赫尔墨斯点精确相位搜索已有独立领域 API（ADR-0244）：
  目标取 `hermetic_lots` 的七个点；复用同一选项与
  `MedievalProfectionLotAspect` 事件结构；需要七古典行星、上升、宫头、
  地球定向、真黄赤交角与地点；尚未接入盘面或 LAP；不包含其他阿拉伯点、
  其他目标、其他时间键或容许度非零的搜索；
- 黄道释放已有独立领域 API（ADR-0169、ADR-0178、ADR-0179、ADR-0180、
  ADR-0188、ADR-0304）：显式起运时刻/黄经的 L1..L4、逐层 LB 与末段截断、
  LB 目标可选对宫（默认）或向三角宫位（父星座起第四宫）、福点/精神点
  自动起运与精神点同宫前移、福点锚点的峰值/角宫及 major/moderate/minor
  分级、按盘显式黄经起运、360 天或自定义年长；尚未接入 `Chart`、现有
  相位表、盘面或 LAP；不包含 lot 自动枚举、其他同宫变体、其他小年表
  或解释文本；
- 希腊十年已有独立领域 API（ADR-0170、ADR-0256、ADR-0259、ADR-0262、
  ADR-0296、ADR-0300、ADR-0431）：由本命七曜与太阳高度判定的昼夜/黄经
  序列、129 个月 L1、L2 小年月数、L3/L4 按小年比例递归再分（默认）或
  日周期族（`DayCycle` L3/L4、`DayCycleFromL2` L2–L4、`DayCycleFromL1`
  每个 L1 129 天且 L2–L4 日周期）、起算主星推导
  （`start_rule`：宗派光体、另一光体、上升之后行星、上升主星/首年小限
  主星、受克时改用另一光体）与显式 `first_ruler`、末段截断、360 天或
  自定义分配年；尚未接入盘面或 LAP；不包含其他起算规则、其他受克定义
  与连锁、超出上述三种日周期范围的变体、民用历月/太阳年换算、其他
  小年表或解释文本；
- 古典尊贵已有独立领域 API（ADR-0163）：七曜的庙、旺、三分、界、
  十度与陷、弱，三分/界体系可显式选择；太阳附近状态另有独立领域 API
  （ADR-0217：日核/焦伤/光束下/无，默认阈值 17′/8°30′/17°，可覆盖）；
  月空亡另有独立领域 API（ADR-0218：传统/现代范围，按黄经速度线性
  推算离开星座前的托勒密入相），并由 ADR-0228 追加 Lilly 容许度变体
  （后 12°、12.5° 应用容许度、另一星座首十度；四星座仅作标记）；
  ADR-0249 再追加 `LillySeparating`（8.5° 分离容许度）与 `LillyMoiety`
  （Lilly 共同半容许度）两个模型及 `previous_aspect`；ADR-0305 再为
  `LillyMoiety` 追加逐星容许度覆盖 `lilly_body_orbs_deg`（默认 Lilly 表）；喜乐宫与昼夜宗派另有独立领域 API
  （ADR-0219：常见喜乐表、按太阳高度判昼夜、水星为共）；宗派半球与
  hayz 另有独立领域 API（ADR-0221：al-Biruni 口径的 halb 与按行星
  自身性别的 hayz，水星中性不判定）；行星黄经相位（oriental/
  occidental）另有独立领域 API（ADR-0222：按黄经序判定东出/西入，
  合/冲边界未定，只含水、金、火、木、土）；偶然尊贵基础评分另有独立
  领域 API（ADR-0223：宫位、顺逆、快慢、太阳距离、月盈亏与东出/西入
  极性），并由 ADR-0224 追加吉/凶星部分相成相与火土夹宫；南北交点与
  Regulus、Spica、Algol 合相另有星历层独立 API（ADR-0227：显式节点
  取法、partile 节点与 6°/5°/5° 恒星阈值，追加到偶然尊贵分项与总分）；
  仍不含互容、光线围攻、宫位/日主/时主等其余项；尊贵合计另有独立领域
  API（ADR-0225：必然 + 同类型庙/旺互容 + 偶然，互容不要求成相）；
  星历层尊贵合计另有独立 API（ADR-0229：必然 + 互容 + 含节点/恒星
  偶然，核心合计仍只含核心偶然）；以上状态尚未接入 `Chart`、相位、
  盘面或 LAP；
- 古典特殊度数已有独立领域 API（ADR-0190）：Lilly 度表的陷度、慢病
  与增福三类；`special_degree_at` 按黄经查表（0-based 度序号），
  `special_degree_positions` 返回十曜、上升、中天的 12 个锚点；尚未
  接入盘面或 LAP；不包含现代 critical degrees、anaretic 29°、其他度表、
  其他点、解释/评分或落宫；
- 定位星链已有独立领域 API（ADR-0183）：七古典行星的传统庙主有向链，
  自庙终点与闭环（含二元互容）终止，仅读取七曜黄经；尚未接入盘面或
  LAP；不含外行星/交点参与、旺/三分/界/十度/宫位/现代守护定位、
  宫位/宫主定位或解释文本；
- 光线传递与收集已有独立领域 API（ADR-0185）：七古典行星按迦勒底轻重
  序、当前速度判入相/出相，求传递与收集事件；只读取七曜黄经与速度，
  不读取 `Chart::aspects`；尚未接入盘面或 LAP；不包含提问象征星/宫主
  判断、历史/未来入相搜索、外行星参与或解释文本；
- 夹宫/身体围攻已有独立领域 API（ADR-0187）：以火星、土星为凶星，
  目标位于二者黄经两侧且各自间距不超过 12° 默认容差；只读取七曜黄经；
  尚未接入盘面或 LAP；不包含光线围攻（见 ADR-0191）、吉星解救、同星座/最近邻限制、
  Bonatus 定义、外行星参与或解释文本；
- 吉星围合已有独立领域 API（ADR-0230）：以金星、木星为夹持星，复用
  身体夹宫的几何、`Besiegement` 结构、容差与边界；不评分、不并入
  偶然尊贵；尚未接入盘面或 LAP；不包含光线围攻、救应、Porphyry/
  al-Biruni 口径或解释文本；
- 光线围攻已有独立领域 API（ADR-0191）：Sahl 口径，目标从一颗凶星以
  合/刑/冲分离并向另一颗以合/刑/冲入相，两边均须在容许度内；只读取
  七曜黄经与速度；尚未接入盘面或 LAP；不包含身体夹宫、吉星围合、
  Porphyry/al-Biruni 口径、六合/拱相、历史/未来搜索或解释文本；
- al-Biruni 围合已有独立领域 API（ADR-0233）：按 al-Biruni §500 公开
  转述的星座层面身体围困（同星座居中与前后相邻星座），夹持星对可显式
  选凶星（火/土）或吉星（金/木）；只读取七曜黄经，不评分、不并入
  偶然尊贵；尚未接入盘面或 LAP；不包含六合/刑光线围困（另见 ADR-0234）、
  Porphyry 7° 距离、救应/解除或其他历史分支；
- al-Biruni 光线围困已有独立领域 API（ADR-0234）：按 al-Biruni §500
  公开转述，目标前方与后方各有一颗夹持星以同一六合或刑相位成相；
  夹持星对可选火/土或金/木；只读取七古典黄经，不读取速度或相位表，
  不评分；尚未接入盘面或 LAP；不包含入相/出相、合/冲相位、身体围困
  （见 ADR-0233）、Sahl 口径（见 ADR-0191）、救应/解除或解释文本；
- 围困干预已有独立领域 API（ADR-0235）：按 Porphyry 传统的“第三颗星
  向中间度数投射光线”规则，求除目标与夹持星之外的古典行星以五主要
  相位落入目标两侧 `orb_deg`（默认 7°）区间的光线落点；不判定围困
  本身、不限定干预星为吉星、不评分；只读取七古典黄经；尚未接入盘面
  或 LAP；不包含身体距离、其他相位、其他救应/解除变体或解释文本；
- 遏制已有独立领域 API（ADR-0236）：按 Porphyry/Antiochus 传统的整宫
  层面遏制，单颗包围星向目标星座前后相邻星座各发一条六合/刑/拱/冲
  光线；不检查干预、不评分；只读取七古典黄经；尚未接入盘面或 LAP；
  不包含逐度容许度、合相光线、第三星干预判定或解释文本；
- 未受干预的身体围困（围攻虐待）已有独立领域 API（ADR-0237）：按
  `pair` 调 `besiegements`/`benefic_besiegements` 求身体围困，再以同一
  `pair` 调 `enclosure_interventions`；目标在干预结果中出现则过滤，
  其余保留；`body_orb_deg` 默认 12°、`intervention_orb_deg` 默认 7°；
  不限定干预星为吉星，不处理光线围困/遏制或其他救应，不评分；只读取
  七古典黄经；尚未接入盘面或 LAP；不包含其他围攻口径、救应/解除变体
  或解释文本；
- 尊贵评分与宫神星已有独立领域 API（ADR-0167）：Lilly 评分、出生前
  朔望搜索与太阳/月亮/上升/福点/朔望五处宫神星；任意黄经、中天与
  十二宫宫头的宫神星另有独立 API（ADR-0226：`almuten_of_degree`、
  `midheaven_almuten`、`house_almutens`，复用同一必然尊贵权重）；尚未
  接入 `Chart`、现有相位表、盘面或 LAP；不包含偶然尊贵、宫位/日主/
  时主、特殊度或宫神星加重规则；
- 接纳已有独立领域 API（ADR-0166）：七古典行星之间按五类尊贵的有向
  接纳与互惠接纳，默认不要求相位，可显式开启并接受 `AspectOrbs`；
  尚未接入 `Chart`、现有相位表、盘面或 LAP；不包含外行星/交点/上升/
  中天接纳、强度评分、入相/出相、光线传递或定位星链；
- 映点与赤纬已有独立领域 API（ADR-0164）：映点/对映点位置与直接接触、
  赤纬位置、平行/反平行；宫头映点/对映点由 ADR-0271 追加，映点/对映点
  相位由 ADR-0272 追加，宫头映点/对映点相位由 ADR-0275 追加，宫头赤纬
  与宫头赤纬相位由 ADR-0276 追加；固定恒星
  与本命锚点、恒星之间的赤纬平行/反平行分别由 ADR-0269、ADR-0270 追加
  （星历层）；尚未接入 `Chart`、相位、盘面或 LAP；不包含宫头映点彼此
  相位、宫头之间赤纬关系、特殊度等；
- 固定恒星已有独立领域 API（ADR-0192、ADR-0206、ADR-0207、ADR-0208、
  ADR-0269、ADR-0270、ADR-0279、ADR-0283、ADR-0284、ADR-0285、ADR-0286、
  ADR-0289、ADR-0292、ADR-0294，位于 `qizheng_ephemeris`）：60 颗 BSC5
  子集的目录、名称/Bayer 缩写、视位置（自行运动+太阳引力偏折+周年光行差+
  岁差/章动）、十曜/上升/中天的黄经相位与合相接触、恒星之间黄经相位、
  恒星—十曜/上升/中天/十二宫宫头/恒星之间入相/出相、十曜/上升/中天赤纬
  平行/反平行、恒星之间赤纬平行/反平行、十曜/上升/中天与恒星之间及恒星
  之间的黄纬平行/反平行、每日升落/中天、偕日升/偕日没（显式太阳高度与
  时角判据）与偕日合；尚未接入盘面、恒星环或 LAP；不包含更多恒星、宫头
  之间入相/出相由 ADR-0453 提供（领域 API，未接入盘面/应用/LAP）；不包含
  更多恒星、视差、透视加速或页面；
- 本地真太阳时已有独立领域 API（ADR-0273）：`ApparentSolarTime` 与
  `apparent_solar_time` 标量/`Chart` 入口；时角与真太阳时按视太阳赤经、
  GAST 与东经求；恒星黄道盘拒绝；尚未接入界面或 LAP；不包含时区、
  夏令时、均时差、平均太阳时、城市库或页面；
- 平太阳时与均时差已有独立领域 API（ADR-0274）：`MeanSolarTime`、
  `EquationOfTime` 与 `mean_solar_time`/`equation_of_time` 标量/`Chart`
  入口；平太阳时由 UT1 与东经求，均时差为真太阳时 − 平太阳时
  （hours/degrees/minutes）；尚未接入界面或 LAP；不包含时区、夏令时、
  民用日期、城市库或页面；
- 龙首盘与泛音盘已有独立领域 API（ADR-0194）：龙首盘按真/平北交点
  整体平移十曜、上升/中天与十二宫头并保留相位/落宫；泛音盘变换
  十曜/上升/中天（谐波 1..360）并重算相位；尚未接入盘面或 LAP；
  不包含矫正、12/13 分盘、南交点起盘、显式节点黄经、泛音宫头或解释
  文本（主限另见 ADR-0202）；
- 占星地理线已有独立领域 API（ADR-0201）：十曜在给定本命时刻的
  中天/天底/上升/下降线；MC/IC 为解析经度，AC/DC 按纬度采样与极圈
  截断，默认纬度上限 89°、步长 1°，输出 40 条线；地方空间线另由
  ADR-0213 提供十曜的出生地方位/高度与球面大圆（默认整圈 360°）；
  本命时刻 Parans 角线交点另由 ADR-0214 提供（默认纬度上限 89°）；
  与经度无关的 Parans 纬度带由 ADR-0261 的 `paran_latitude_bands`
  提供（只读 RA/δ、不读 GAST、不返回经度），Parans 纬度带地点筛选由
  ADR-0263 的 `paran_latitude_proximities` 提供（按地点纬度差 <= 容差，
  默认 1°，边界包含）；地点到地理线的最近球面距离与最近点由 ADR-0253
  提供（调用方地点坐标列表，固定 40 条线采样折线）；通用地图投影由
  ADR-0257 提供（等距圆柱/墨卡托，点与折线，归一化坐标与跨日界线
  展开）；本地成角时间窗由 ADR-0299 的
  `astrocartography_time_windows(provider, location, start, end, options)`
  提供（星体到四角的精确时刻与 `orb_deg` 时间窗，需 `qizheng_ephemeris`）；
  尚未接入盘面或 LAP；仍不包含城市库/名称、地图底图与页面、极区角点
  替代、恒星/虚点/中点时间窗或时区/地形/折射修正；
- 主限已有独立领域 API（ADR-0202、ADR-0255、ADR-0264、ADR-0309、ADR-0310、ADR-0312、ADR-0313、ADR-0314、ADR-0315、ADR-0316、ADR-0317、ADR-0318、ADR-0321、ADR-0415、ADR-0426、ADR-0522、ADR-0523、ADR-0525、ADR-0526、ADR-0527、ADR-0528）：十曜至中天/
  天底/上升/下降的 in-mundo 与 in-zodiaco（黄道投影）直接/逆向弧，
  以及行星至行星的 Placidus 比例半日弧（正逆交换、90 个有序对、正逆
  弧 [0,180]、支持 InMundo/InZodiaco）、Regiomontanus 极球法星体间、十二宫头、七赫尔墨斯点、四辅助点、映点/对映点、宫头映点/对映点、月球虚点、本命中点、扩展中点、十曜至固定恒星、固定恒星至七赫尔墨斯点、固定恒星至四辅助点、固定恒星至映点/对映点、固定恒星至宫头映点/对映点、固定恒星至月球虚点、固定恒星至本命中点、固定恒星之间与固定恒星至十二宫头（带符号位置圈极与斜升坐标，星体间 90 个有序对、宫头 120 条、七点 70 条、四辅助点 40 条、映点/对映点 200 条、宫头映点/对映点 240 条、月球虚点 60 条、本命中点 1320 条、扩展中点 3420 条、固定恒星最多 600 条（跳过无定义恒星/星对）、固定恒星至七赫尔墨斯点最多 420 条（跳过无定义星对）、固定恒星至四辅助点最多 240 条（跳过无定义星对）、固定恒星至映点/对映点最多 1200 条（跳过无定义星对）、固定恒星至宫头映点/对映点最多 1440 条（跳过无定义星对）、固定恒星至月球虚点最多 360 条（跳过无定义星对）、固定恒星至本命中点最多 7920 条（跳过无定义星对）、固定恒星之间最多 3540 条（跳过无定义星对）、固定恒星至十二宫头最多 720 条（跳过无定义恒星/宫头），正逆弧 [0,360)、支持 InMundo/InZodiaco，ADR-0522/ADR-0523/ADR-0525/ADR-0526/ADR-0527/ADR-0528/ADR-0529/ADR-0530/ADR-0531/ADR-0539/ADR-0540/ADR-0541/ADR-0542/ADR-0543/ADR-0544/ADR-0545/ADR-0546/ADR-0547）与黄道平行/反平行族（等赤纬
  黄道点，十曜两两、正逆弧、InMundo/InZodiaco）以及十曜至十二宫头
  （四角沿用角点法、八个非角宫头按比例半日弧，固定 120 条）以及
  Placidian rapt parallel（十曜有序对 90 条、正逆弧）、Placidian
  mundane parallel（单动点，十曜有序对 90 条、正逆弧）、Placidian mundane
  contra-parallel（十曜有序对 90 条、正逆弧）、十曜至七赫尔
  墨斯点（固定 70 条、正逆弧）、十曜至四辅助点（固定 40 条、正逆弧）、
  十曜至映点与对映点（十曜自身映点/对映点，固定 200 条、正逆弧）、
  十曜至十二宫头映点与对映点（固定 240 条、正逆弧）、
  十曜至六月球虚点（固定 60 条、正逆弧，需星历目标）与十曜至六十固定
  恒星（最多 600 条、正逆弧，不可升落恒星跳过，需星历目标）、十曜至本命
  中点（66 对 × direct/opposite，固定 1320 条、正逆弧）与十曜至扩展中点
  （含七赫尔墨斯点的 19 锚点 171 对 × direct/opposite，固定 3420 条、
  正逆弧，继承扩展中点表前提），默认 1°/年
  （Ptolemy 键）并可用 Naibod、Cardan 或自定义速率；时间键具名枚举
  `PrimaryDirectionTimeKey`（Ptolemy/Naibod/Cardan）、
  `primary_direction_time_key_name`/`primary_direction_arc_deg_per_year`/
  `primary_direction_options_for_time_key` 由 ADR-0455 提供；应用主限
  汇总视图支持 `PrimaryDirectionOptions` 参数与选项回显，启动参数
  `--primary-direction-time-key` 与只读 LAP `state.primary_direction_options`
  见 ADR-0455；应用主限四角方向年数与符号 TDB 日期视图及只读 LAP
  `state.primary_angle_years` 由 ADR-0457 接入（不改变视觉）；固定恒星至
  四角点主限由 ADR-0458 提供（领域 API），应用语义视图与只读 LAP
  `state.fixed_star_angle_directions`/`state.fixed_star_angle_directions_list`
  由 ADR-0459 接入（不改变视觉）；固定恒星之间主限（
  `primary_directions_between_fixed_stars`，最多 3540 条、正逆弧）由
  ADR-0460 提供，应用视图与只读 LAP
  `state.fixed_star_pair_directions`/`state.fixed_star_pair_directions_list`
  由 ADR-0461 接入（不改变视觉）；固定恒星至十二宫头主限由 ADR-0462 提供
  （领域 API），应用视图与只读 LAP
  `state.fixed_star_cusp_directions`/`state.fixed_star_cusp_directions_list`
  由 ADR-0463 接入（不改变视觉）；固定恒星至七赫尔墨斯点主限由
  ADR-0464 提供（领域 API），应用视图与只读 LAP
  `state.fixed_star_lot_directions`/`state.fixed_star_lot_directions_list`
  由 ADR-0465 接入（不改变视觉）；固定恒星至四辅助点主限由 ADR-0468 提供
  （领域 API），应用视图与只读 LAP
  `state.fixed_star_auxiliary_point_directions`/
  `state.fixed_star_auxiliary_point_directions_list` 由 ADR-0469 接入（不改变
  视觉）；固定恒星至本命中点主限由 ADR-0471 提供（领域 API），应用视图与
  只读 LAP `state.fixed_star_midpoint_directions`/
  `state.fixed_star_midpoint_directions_list` 由 ADR-0472 接入（不改变
  视觉）；固定恒星至映点与对映点主限由 ADR-0474 提供（领域 API），应用
  视图与只读 LAP `state.fixed_star_antiscion_directions`/
  `state.fixed_star_antiscion_directions_list` 由 ADR-0475 接入（不改变
  视觉）；固定恒星至十二宫头映点与对映点主限由 ADR-0476 提供（领域 API），
  应用视图与只读 LAP `state.fixed_star_house_cusp_antiscion_directions`/
  `state.fixed_star_house_cusp_antiscion_directions_list` 由 ADR-0477 接入
  （不改变视觉）；固定恒星至六月球虚点主限由 ADR-0478 提供（领域 API），
  应用视图与只读 LAP `state.fixed_star_lunar_point_directions`/
  `state.fixed_star_lunar_point_directions_list` 由 ADR-0479 接入（不改变
  视觉）；尚未接入盘面；
  不包含恒星黄道主限的方向、其他半日弧体系（Regiomontanus 极球法星体间、十二宫头、七赫尔墨斯点、四辅助点、映点/对映点、宫头映点/对映点、月球虚点、本命中点、扩展中点、十曜至固定恒星、固定恒星至七赫尔墨斯点、固定恒星至四辅助点、固定恒星至映点/对映点、固定恒星至宫头映点/对映点、固定恒星至月球虚点、固定恒星至本命中点、固定恒星之间与固定恒星至十二宫头已由 ADR-0522/ADR-0523/ADR-0525/ADR-0526/ADR-0527/ADR-0528/ADR-0529/ADR-0530/ADR-0531/ADR-0539/ADR-0540/ADR-0541/ADR-0542/ADR-0543/ADR-0544/ADR-0545/ADR-0546/ADR-0547 提供）、
  其他方向点（十二宫头、七赫尔
  墨斯点、四辅助点、映点/对映点、十二宫头映点与对映点、六月球虚点、固定
  恒星、66 对本命中点与 171 对扩展中点之外）；
- 凯龙、谷神、智神、婚神、灶神；
- 月球交点、平/真莉莉丝与平/真近地点已有独立领域 API（ADR-0158、
  ADR-0220），并已由 ADR-0316 作为主限方向点接入，且已由 ADR-0495 的
  `lunar_point_aspects` 提供十曜与六虚点的独立黄经相位 API，但尚未进入
  `Chart`、现有相位表、现有宫位表、盘种页面或 LAP；
  宿命点、反宿命点、东升点与西降点已有独立领域 API（ADR-0215），并已由
  ADR-0315 作为主限方向点接入，同样尚未进入 `Chart`、现有相位表、宫位表、
  盘面或 LAP；独立黄经相位由 ADR-0499 的 `auxiliary_point_aspects` 提供
  （应用视图与只读 LAP 状态由 ADR-0500 接入）；凯龙与小行星等仍未实现；
- 天体视位置的 Topocentric 视差、观测者高程、IERS EOP/DUT1，以及本地
  时区/夏令时、真太阳时与城市库；
- 相位：`Chart::aspects` 只看星体黄经；`chart_point_aspects`（ADR-0482）
  已提供十曜、上升与中天 12 点的黄经相位，应用视图与只读 LAP
  `state.chart_point_aspects`/`state.chart_point_aspects_list` 由 ADR-0483
  接入（不改变视觉）；`house_cusp_aspects`（ADR-0484）已提供十曜与十二
  宫头 22 点的黄经相位，应用视图与只读 LAP `state.house_cusp_aspects`/
  `state.house_cusp_aspects_list` 由 ADR-0485 接入（不改变视觉）；仍不含
  恒星、中点等参与相位；四辅助点参与黄经相位见
  `auxiliary_point_aspects`（ADR-0499），应用视图与只读 LAP
  `state.auxiliary_point_aspects`/`state.auxiliary_point_aspects_list`
  由 ADR-0500 接入（不改变视觉）；七赫尔墨斯点
  参与黄经相位见
  `hermetic_lot_aspects`（ADR-0497），应用视图与只读 LAP
  `state.hermetic_lot_aspects`/`state.hermetic_lot_aspects_list` 由 ADR-0498
  接入（不改变视觉）；月球虚点参与黄经
  相位见 `lunar_point_aspects`（ADR-0495），应用视图与只读 LAP
  `state.lunar_point_aspects`/`state.lunar_point_aspects_list` 由 ADR-0496
  接入（不改变视觉）；流年相位只算流年
  十曜→本命
  十曜，不含流年星体之间的相位；流年星体之间的精确相位范围搜索由
  `find_transit_pair_aspects`（ADR-0492）提供，应用视图与只读 LAP
  `state.transit_pair_aspects`/`state.transit_pair_aspects_list` 由
  ADR-0493 接入（不改变视觉）；流年
  星体对本命上升/中天的精确相位范围
  搜索由 `find_transit_angle_aspects`（ADR-0487）提供，应用视图与只读 LAP
  `state.transit_angle_aspects`/`state.transit_angle_aspects_list` 由
  ADR-0488 接入（不改变视觉）；流年星体对本命十二宫头的精确相位范围搜索
  由 `find_transit_house_cusp_aspects`（ADR-0490）提供，应用视图与只读 LAP
  `state.transit_house_cusp_aspects`/`state.transit_house_cusp_aspects_list`
  由 ADR-0491 接入（不改变视觉）；
  `Chart::aspects` 尚未包含入相/出相；独立 `phased_aspects`（ADR-0200）
  已提供星体 moiety/sum 容许度与入相/出相，但尚未接入 `Chart`/盘面；
  仍不支持按相位分层容许度、orb 等级或三王默认容许度；
- 六种次相位目前只在领域层通过 `AspectOrbs` 显式启用；应用输入界面、
  盘面筛选与 LAP 仍只用五项主相位，界面与截图不变；
- 西洋本命盘已进入应用视图与单页；宫位、相位与逆行仍未进入七政四余的
  `Chart`。

## 标准与来源

- IERS Conventions (2010), chapter 5：ERA 与 ERA 型 GMST 表达式；
  <https://iers-conventions.obspm.fr/content/chapter5/additional_info/tab5.2e.txt>；
- 固定恒星目录使用 Yale Bright Star Catalogue, 5th Revised Ed.（BSC5，
  Hoffleit & Warren）的 60 颗传统明星 J2000 坐标、自行运动与视星等；
  镜像与字段说明见
  [HEASARC Bright Star Catalog](https://heasarc.gsfc.nasa.gov/W3Browse/star-catalog/bsc5p.html)；
  原表要求引用；派生 C++ 表为 `src/fixed_stars.inc`，来源与修改记录见
  [NOTICE.md](../NOTICE.md)；本仓库不复制第三方软件的 134 星表、代码或
  资源；恒星每日升落沿用该星表位置与
  [ADR-0174](adr/0174-western-rise-set-transits.md) 的公开升落几何，
  恒星相位与恒星之间相位沿用主盘公开相位定义与 `AspectOrbs`；主限十曜
  至固定恒星沿用该星表位置、`fixed_star_position` 口径与
  [ADR-0192](adr/0192-western-fixed-stars.md)、
  [ADR-0286](adr/0286-western-fixed-star-solar-deflection.md) 及
  [ADR-0317](adr/0317-western-primary-direction-fixed-stars.md)；
- 龙首盘“从所有热带黄经中减去北交点黄经、整体平移不改变相位与落宫
  编号”的公开说明参考
  [Draconic Chart Calculator](https://reguapp.com/tools/draconic-chart-calculator)
  与 [龙脉占星术简介](https://www.douban.com/note/216442939/)；
  泛音盘“绝对黄经乘以谐波数后对 360° 取模”的定义参考
  John Addey, *Harmonics in Astrology*（1977）公开文本与
  [Harmonic Chart Calculator](https://sirauysal.com/en/tools/harmonic-chart/)；
  宫头不随谐波变换的说明另参考
  [horoscop LaTeX 文档](https://ctan.math.utah.edu/ctan/tex-archive/macros/latex2e/contrib/horoscop/horoscop.dtx)；
  本仓库只按公开定义自行编码，不复制其代码、数据表、字符串表或资源；
- IAU 2006 岁差/黄赤交角与 IAU 2000B 章动：沿用现有
  `qizheng_ephemeris` 的同一套 tyme4cpp 章动实现；
- 参考验证：ERFA 2.0.1（pyerfa）、Swiss Ephemeris 2.10.03 与
  Skyfield 1.55 只用于开发期数值对照，不进入构建依赖、运行路径或数据；
- 六种次相位的角度名称参考
  [Astrological aspect](https://en.wikipedia.org/wiki/Astrological_aspect)、
  [Western astrology](https://en.wikipedia.org/wiki/Western_astrology)
  与 George Wharton 1683 年的公开文献；只采用几何角定义，公开资料对
  容许度并无统一值，本项目按调用方显式提供的值启用，不复制软件实现或
  数据表；
- 星体容许度与 moiety 参考 Skyscript 的
  [Traditional Orb Tables](https://web.archive.org/web/20051211101611/http://www.skyscript.co.uk/aspectorbs.html)
  与 [Considerations 关于 orbs/moiety 的讨论](http://www.archive.org/download/considerations-21-1/considerations-13-4_text.pdf)；
  七政表只采用 Lilly 的经典七政数值，三王默认不在本 API 内参与；
  入相/出相定义参考 [Astrological aspect](https://en.wikipedia.org/wiki/Astrological_aspect)
  与本仓库既有内部判定，不复制软件实现或数据表；
- 月空亡的 8.5° 分离容许度与 12.5° 应用容许度参考
  [VOID OF COURSE MOON](https://geocities.restorativland.org/Athens/Delphi/1601/void.html)；
  共同半容许度（joint moiety）的解释参考
  [Considerations Before Judgement - Void of Course](https://web.archive.org/web/20210615013350/http://www.horary.com/sward/Consids.html#2)
  与 [Void of Course, when is it actually VOC?](https://skyscript.co.uk/forums/viewtopic.php?t=7399)；
  本仓库按公开讨论独立实现两个可选模型，不把它们写成唯一的历史 Lilly 做法；
- 占星地理线的“星体与中天/天底/上升/下降重合时形成地理线”定义参考
  [Locational astrology](https://en.wikipedia.org/wiki/Locational_astrology)
  的 Astrocartography 段；地方视恒星时与经度、赤经关系参考
  [Sidereal time](https://en.wikipedia.org/wiki/Sidereal_time)；地平
  时角方程 `cos H = -tan φ tan δ` 的公开推导参考
  [Sunrise equation](https://en.wikipedia.org/wiki/Sunrise_equation) 与
  [Hour angle](https://en.wikipedia.org/wiki/Hour_angle)；本仓库只按公开
  定义与自身地球定向口径自行实现，不复制软件代码、城市表、地图投影或
  资源；地点到地理线的最近距离另按公开球面几何自行实现（ADR-0253）；
  地图投影的归一化坐标、经度回绕与折线最短弧展开口径由本仓库自行
  约定（ADR-0257），公式引用公开的等距圆柱/墨卡托定义，不复制任何地图
  库代码、底图或数据；
- 地方空间线的方位角（真北顺时针）、高度角与经过出生地的大圆说明参考
  [Locational astrology](https://en.wikipedia.org/wiki/Locational_astrology)
  与
  [Astrolocality Astrology](https://dn790007.ca.archive.org/0/items/Jyotish/Book.%20Astrolocality%20Astrology.pdf)；
  本仓库只按公开几何概念自行编码，不复制其代码、数据表、字符串表或
  软件资源；球面近似、方位退化约定与采样规则是本项目显式选择，不声称
  与所有商业软件的地方空间地图一致；
- 本命时刻 Parans 的“同时成角/角线交点”定义与两类求交参考
  [xalen-maps README](https://github.com/vedika-io/xalen-ephemeris/blob/fad8890ce7eeff32ab1a060bca8bf8ee89d3f1dd/crates/xalen-maps/README.md)
  与
  [Locational astrology](https://en.wikipedia.org/wiki/Locational_astrology)；
  RA/δ、地方视恒星时与球面交点公式采用 Meeus 标准球面天文学。本仓库按
  公开定义自行设计，不复制其代码、数据表、字符串表或软件资源；本命
  时刻交点之外的口径（与经度无关的纬度带由 ADR-0261 提供）、出生地
  邻域筛选与时间窗不在该 ADR 的范围内；
- 与经度无关的 Parans 纬度带（整条纬线、经度在条件中消去）定义参考
  [Paran Lines: Latitude-Based Planetary Connections](https://kerykeion.net/content/learn-astrology/astrocartography-paran-lines)
  与 [Astrocartography — Paran Lines](https://cosmosdaily.co/studies/parans-astrocartography)；
  本仓库只按公开定义自行设计接口与求法，不复制其代码、数据表、字符串表
  或软件资源；Parans 纬度带出生地筛选的 1° 默认容差参考上述资料中
  “约 1°–2° 纬度影响带”的说明，容差做成显式选项，不改变纬度带本身的
  精确几何；
- 宿命点的“主垂圈与黄道西侧交点”定义参考
  [Compendium of Astrology](https://archive.org/stream/Book1964LouisMacNeiceAstrology/Book_1984_Rose%20Lineman%20&%20Jan%20Popelka_Book_Compendium%20of%20astrology_djvu.txt)
  与 [Vertex (astrology)](https://en.wikipedia.org/wiki/Vertex#Other_uses)；
  东升点“赤道处上升点/equatorial ascendant”参考
  [Equatorial ascendant](https://en.wikipedia.org/wiki/Equatorial_ascendant)；
  地方视恒星时、黄赤交角转换与球面求交采用 Meeus 标准球面天文学。
  本仓库按公开定义自行设计向量求交与落宫计算，不复制其代码、数据表、
  字符串表或软件资源；其他软件对 Vertex 的口径差异不在本轮范围内；
- 主限由日周运动推动主星与象征星相遇的定义参考
  [Primary direction (astrology)](https://en.wikipedia.org/wiki/Primary_direction_%28astrology%29)；
  斜升差、斜升/斜降、四角点弧差与直接/逆向运动的公式参考 Alan Leo 的
  [Primary Directions](https://archive.org/download/alan-leo-primary-directions/Alan%20Leo%20Primary%20Directions.pdf)
  与 [The Progressed Horoscope](https://archive.org/stream/bub_gb_OY7ZLx4jQmcC/bub_gb_OY7ZLx4jQmcC_djvu.txt)；
  Ptolemy 键（1° = 1 年）与 Naibod 键（约 0.9856°/年；本仓库取太阳平均
  日运动 `360/365.2422` ≈ `0.9856473`°，59′08.33″，参考 Kerykeion
  primary_directions_factory 的 Naibod 0.98564°/年、Caelus MCP directions
  的 0.9856473°/年与 moira keys.py）以及 Cardan 键（1 年 = 59′12″ 弧，
  0.986666…°/年；参考 Moira wiki primary directions time-key doctrine、
  Alabe Rate for Primary Directions 与 Skyscript Astrology Forum）的公开说明参考
  [Considerations 的主限时间键讨论](http://www.archive.org/download/considerations-21-1/considerations-08-4_text.pdf)；
  黄道投影（in zodiaco）只把黄纬视为 0，沿用同一公开定义与公式。
  本仓库只按公开球面天文关系自行实现，不复制其表格、示例、数据或软件。
- 行星至行星主限的 Placidus 比例半日弧规则参考 Lilly/Zadkiel 系
  《An Introduction to Astrology》的“As the semi-arc of the significator
  is to its distance from the meridian, so is the semi-arc of the place
  of the aspect to its second distance”与 second/first distance 之差为
  arc of direction 的公开说明，以及 Alan Leo《Primary Directions》的
  对应规则；半日弧取星体所在半球的日/夜半弧、子午距取到该半球子午线
  的赤道距离、正向与逆向分别交换两星，是本仓库为消除资料差异采用的
  显式约定；本仓库自行实现，不复制其表格、示例、代码或软件。
- 主限黄道平行族（等赤纬黄道点）的公开定义参考
  [Directional Astrology](https://ia801408.us.archive.org/32/items/DirectionalAstrology/DirectionalAstrology.pdf)
  的 “Zodiacal and Mundane Parallels” 节与 Alan Leo
  [Primary Directions](https://archive.org/download/alan-leo-primary-directions/Alan%20Leo%20Primary%20Directions.pdf)；
  只采用“源星赤纬保留/反射 → 求等赤纬黄道度数 → 按 Placidus 比例
  半日弧度量”的公开数学关系，自行实现；本仓库未采用世界平行/rapt
  parallel 的公式分支。不复制其代码、表格、示例或字符串。
- 主限十二宫头的子法则分类（MC/IC 按 RA、ASC/DSC 按 OA/OD、非角点
  按比例半日弧）参考公开主限研究整理
  [Primary Directions Parallel Family Matrix](https://raw.githubusercontent.com/wiki/TheDaniel166/moira/primary_directions_parallel_family_matrix.md)
  与 Heaven Astrolabe 对 rapt parallel 的比例说明；本仓库只采用
  “非角点按比例半日弧”的公开数学关系并应用到宫头黄经（黄纬 0），
  自行实现与验证，不复制其代码、表格或字符串。
- 主限 Placidian rapt parallel 的“两星同时被日周运动推动、距离与半日弧
  成比例”以及“半日弧和 : 应用星半日弧 = 两组赤经差 : 第二距离”、
  分处地平线上下取 `significator` 赤经对宫与逆向相反半日弧/180°−MD/
  顺行赤经差，参考 Alan Leo《Primary Directions》、Placidus 表与
  [Heaven Astrolabe: Calculating rapt parallels, Placido method](https://heavenastrolabe.wordpress.com/2010/08/20/calculating-rapt-parallels-placido-method/)；
  本仓库只采用公开数学关系自行实现，不复制其代码、表格、示例或字符串。
- 主限 Placidian mundane parallel 的“一点固定、一点移动”与“到子午圈
  距离与各自半日弧成比例”，参考 Alan Leo《Primary Directions》的
  “Mundane Parallels and Rapt Parallels” 节、William Lilly《An
  Introduction to Astrology》关于 mundane parallels 的公开文本与
  [Heaven Astrolabe: Calculating rapt parallels, Placido method](https://heavenastrolabe.wordpress.com/2010/08/20/calculating-rapt-parallels-placido-method/)
  的 mundane/rapt 区分；带符号归一化子午比例、两个方位解与直接/逆向
  最小非负弧规则是本仓库为固定窄口径而显式写出的规则，只采用公开数学
  关系自行实现与验证，不复制其代码、表格、示例或字符串。
- Placidus 与整宫制的几何定义按上述半日弧/星座起点公式实现，不复制
  Swiss Ephemeris 或 Moira 的源码、数据或 GPL 资源。
- Porphyry、Equal、Alcabitius、Campanus、Regiomontanus 的几何定义参考
  公开宫制文献：William Leybourn《An Introduction to Astronomy and
  Geography》的 Campanus/Alcabitius 章节、Regiomontanus《Tabulae
  directionum profectionumque》及 [House (astrology)](https://en.wikipedia.org/wiki/House_(astrology))；
  本仓库按其定义的球面几何独立推导和实现，不复制软件代码或数据表。
- Koch、Equal(MC)、Morinus、Topocentric 的几何定义参考公开宫制文献：
  Holden《The Elements of House Division》（1977）；Walter Koch 与
  Elisabeth Knappich《Geburtsort-Häusertabellen》；Jean-Baptiste Morin
  《Astrologia Gallica》（1661）第十七卷；Wendel Polich 与
  A. P. Nelson Page《The Topocentric System of Houses》（1961），以及
  [公开宫制说明](https://github.com/g-battaglia/libephemeris/blob/8651f148d91f6a0aee0f3aefc0d9b50071376332/docs/reference/house-systems.md)
  的公式整理；本仓库按上述球面几何独立实现，不复制其代码、数据表或
  资源。
- Vehlow 的“上升点位于第一宫中间、宫头 1 = 上升 − 15°”定义与
  Meridian（Axial Rotation）的“天赤道十二等分、以时圈投影到黄道”定义
  参考
  [libephemeris-core Vehlow 文档](https://docs.rs/libephemeris-core/1.0.0-beta.1/libephemeris_core/houses/fn.houses_vehlow.html)、
  [公开宫位制说明](https://aminoapps.com/c/astrology42/page/item/house-systems/VoV3_K3FvI3jKY42aMlRwWmNJQqaVd8jEl#1)
  与 [Astrodienst 论坛存档](https://www.astro.com/forarch/pdf/1593564616.pdf)；
  本仓库按公开几何定义独立实现，不复制其代码、数据表或资源。
- Pullen SD/SR 的正弦宫宽律参考 Walter Pullen 的公开说明
  <https://www.astrolog.org/astrolog/astsine.htm>（本次获取受网络限制
  未成功，公式按其公开转述核对）；公开转述见
  [Moira Pullen Sinusoidal Admission Doctrine](https://github.com/TheDaniel166/moira/blob/main/wiki/01_doctrines/houses/pullen_sinusoidal_admission_doctrine.md)
  与 [Swiss Ephemeris 文档](https://sources.debian.org/src/libswe/2.10.03-3/doc/swisseph.md/)；
  本仓库按公开数学定义独立实现，不复制其代码、数据表或资源。
- 交点真/平口径与平莉莉丝（Mean Lilith，平月球远地点）沿用
  `qizheng_ephemeris` 的既有月球模型及其 Meeus 平均要素/真交点参考；
  Mean Lilith 与 true Lilith 的区分另参考
  [公开远地点说明](https://github.com/g-battaglia/libephemeris/blob/60cd8e52dad37c55788724612788175877d222f9/docs/methodology/interpolated-apogee.md)；
  本仓库只复用自身月球模型，不复制对应软件的代码、数据表或资源。
- 七赫尔墨斯点的传统归属与昼夜公式参考 Paulus Alexandrinus《Introductory
  Matters》（4 世纪）与公开条目 [Arabic parts](https://en.wikipedia.org/wiki/Arabic_parts)；
  本仓库只按七点的公开公式自行实现，不复制任何软件的阿拉伯点表、
  字符串表或数据。
- 独立中点表沿用组合中点盘的较短弧中点定义（[ADR-0036](adr/0036-western-composite-domain.md)）；
  公开的中点概念参考
  [Midpoint (astrology)](https://en.wikipedia.org/api/rest_v1/page/mobile-html/Midpoints_in_astrology)；
  本仓库只使用自身组合盘规则与公开概念，不复制任何软件实现或数据表。
- 含七赫尔墨斯点的扩展中点表沿用上述独立中点表与七赫尔墨斯点的公开
  来源；本仓库按既有规则独立计算 19 个锚点的 171 对，不复制任何软件
  代码、数据表、字符串表或资源。
- 法达的主周期年数、昼/夜序、子周期、节点长度与 75 年后重来参考
  [Firdaria](https://en.wikipedia.org/wiki/Firdaria)；夜生节点两派与
  “节点主周期不细分”的历史综述参考
  [Firdaria Node Placement](https://astrologynew.com/blog/tutorials/firdaria-node-placement/)；
  年长 `365.2422` 沿用本仓库次限推运的回归年常量
  （[ADR-0033](adr/0033-western-secondary-progression.md)）。本仓库只按
  公开规则自行实现，不复制其代码、数据表、字符串表或资源。AB 比例法
  的 75 年权重与七曜加南北交点九位参与者另参考
  [Modified Fardars or Firdariyyah](https://www.aswinsubramanyan.com/post/modified-fardars-or-firdaria)；
  节点参与与节点主周期不细分的历史综述参考
  [Firdaria: Sources, Values, and Contested Points](https://raw.githubusercontent.com/katelouie/stellium/refs/heads/main/docs/methodology/research/firdaria.md)；
  九位子周期的节点轮转位置与节点主周期不细分是本仓库的显式约定，不
  声称与所有公开 AB 资料或软件一致。节点主周期可选七等分细分与默认
  关闭行为参考
  [Moira `timelords.py`](https://raw.githubusercontent.com/TheDaniel166/moira/refs/heads/main/moira/timelords.py)
  （GPL 项目，仅作行为参考，不复制代码、表或字符串）；节点子周期从
  火星起沿迦勒底顺序循环是本仓库采用的约定，不声称所有公开资料都
  如此规定。
- T II/minor/quaternary 的“一月代表一年”时间键、朔望月默认值及恒星月/
  恒星年等变体参考
  [Astrological progression](https://en.wikipedia.org/wiki/Astrological_progression)、
  [AstroWiki: Tertiary Progression](https://www.astro.com/wiki/astrowiki-en/index.php?title=Tertiary_Progression)、
  [Progressions in Astrology](https://archive.org/download/ProgressionsInAstrology/Progressions%20in%20astrology.pdf)
  与
  [Considerations 的推运讨论](http://www.archive.org/download/considerations-21-1/considerations-11-4_text.pdf)；
  T II/minor 的相位日期映射与逆向推运沿用上述公开时间键概念，搜索
  结构沿用 [ADR-0189](adr/0189-western-tertiary-progression-range-search.md)；
  本仓库只按公开时间键关系自行实现，不复制表格、示例、数据或软件。
- 小限的年龄 0 起算、整宫进一宫、可选起点与年度/月度划分参考
  [Hellenistic timing techniques](https://github.com/zodiacs-org/engine/blob/main/docs/timing-hellenistic.md)
  对 Vettius Valens、al-Bīrūnī 与 Ptolemy 的整理，以及
  [Annual profections 说明](https://yourhearth.org/tag/timing-techniques/)；
  年界沿用 ADR-0033 的回归年常量，月度十二等分是本项目的算术约定，
  日度采用 [ADR-0168](adr/0168-western-profections-daily.md) 的每月份
  十二等分；[ADR-0205](adr/0205-western-profections-thirteen-divisions.md)
  增加固定回归年的十三等分月/日算术变体，其公开依据包括 Regiomontanus
  的 [Tabulae directionum profectionumque](https://sourcelibrary.org/book/ioannis-de-monteregio-tabulae-directionum-profectionumque-regiomontanus/page/69b64fac18b87551bfc96b33)、
  William Lilly 的 [Christian Astrology](https://sourcelibrary.org/book/christian-astrology-lilly/page/699060268cbcc9a4dba2d24d)
  与
  [Hellenistic timing techniques](https://github.com/zodiacs-org/engine/blob/main/docs/timing-hellenistic.md)
  对十三月制的整理；逆行计数是显式研究选项。其他日度法（一日一宫等）
  可参见公开讨论
  [Medieval Forecasting Methods](https://forum.jcremers.com/index.php/topic,399.msg3745.html)
  与 [Monthly and Daily Profections Based on the SR Month Length](https://forum.jcremers.com/index.php/topic,395.msg2805.html)；
  本仓库只按公开规则自行实现，不复制其代码、数据表、字符串表或资源，
  也不声称覆盖其他历史月度或日度口径。时度小限按同一固定回归年等分
  口径由 ADR-0302 自行实现，不声称与历史时制一致。太阳返照年与太阳
  30° 月的公开
  口径见 [ADR-0209](adr/0209-western-solar-profections.md) 及其引用的
  [Hellenistic timing techniques](https://github.com/zodiacs-org/engine/blob/main/docs/timing-hellenistic.md)；
  该接口以实际太阳返照与 30° 推进为界，不改变 `profection_at` 的固定
  回归年模型。
- 中世纪连续度数小限的 30°/年速率、岁主星保留与推进相位用途，参考
  [从星座小限到度数小限](https://sectastrology.com/degree_profections/)、
  [Profections API](https://astrology-api.io/p/profections) 与
  [Persian Degree-Based Profections](https://sevenstarsastrology.com/astrological-predictive-techniques-5-persian-degree-based-style-profections/)；
  本仓库只按上述公开规则实现连续推进位置与整年年主，不复制其代码、
  数据表、字符串表或资源。
- 中世纪小限精确相位搜索沿用上述连续度数小限的公开来源；本仓库按
  ADR-0198 的推进口径独立解析求解
  `origin ± 30 × age ≡ planet ± exact (mod 360)`，不复制其代码、数据表、
  字符串表或资源；不包含上升/中天或虚点相位、其他时间键或界面/LAP。
- 中世纪小限整盘旋转点列表沿用上述连续度数小限的公开来源；本仓库只把
  同一 `shift_deg` 逐点相加并归一到 `[0, 360)`，不复制其代码、数据表、
  字符串表或资源；不包含宫头旋转、其他锚点或界面/LAP 接入。
- 中世纪小限上升/中天精确相位搜索沿用上述连续度数小限的公开来源；本
  仓库按 ADR-0238 的解析口径独立求解到本命上升与中天，不复制其代码、
  数据表、字符串表或资源；不包含其他本命点、其他时间键或界面/LAP 接入。
- 中世纪小限福点/精神点精确相位搜索沿用上述连续度数小限的公开来源；
  福点与精神点公式沿用 ADR-0064 与 ADR-0179；本仓库按既有规则独立
  求解，不复制其代码、数据表、字符串表或资源；不包含其他赫尔墨斯点、
  其他目标或界面/LAP 接入。
- 中世纪小限七赫尔墨斯点精确相位搜索沿用上述连续度数小限与七赫尔墨斯点
  的公开来源；本仓库按既有规则独立求解，不复制其代码、数据表、字符串表
  或资源；不包含其他阿拉伯点、其他目标或界面/LAP 接入。
- 黄道释放的小年表、L1..L4、211 单位、各级 LB、360/365.2422 天年长
  变体与层级细分，参考
  [Zodiacal Releasing: The Chapters of Fortune and Spirit](https://astrobot.chat/en/library/knowledge/techniques/ancient/zodiacal_releasing)
  与 [Vettius Valens, Anthology Book IV](https://ia803105.us.archive.org/24/items/livingsignsii/Vettius%20Valens%20Book%20IV_text.pdf)，
  以及 [Zodiacal Releasing (Aphesis) 文档](https://github.com/g-battaglia/kerykeion/blob/b81527d689991f806f8ea991364b7c3fed4c4c41/site/docs/zodiacal_releasing_factory.md)；
  福点/精神点镜像与同宫前移另参考
  [The Lots of Fortune and Spirit in Vettius Valens](https://works.hcommons.org/records/qz3w6-4kr29/files/paper.pdf?download=1)
  与 [ZR: Sources, Reconstruction, and Contested Points](https://github.com/katelouie/stellium/blob/4df853d127b85f9689e0c384ac9c68448f9684f4/docs/methodology/research/zodiacal-releasing.md)；
  角宫四角、第十宫与 major/moderate/minor 的约定另参考
  [stellium CHANGELOG](https://github.com/katelouie/stellium/blob/main/CHANGELOG.md)
  与 [Major Peak Period](https://www.augurine.com/tools/major-peak-period)；
  任意 lot 起运与福点锚点另参考
  [Moira timelords](https://github.com/TheDaniel166/moira/blob/main/moira/timelords.py)；
  本仓库只按公开规则自行编码，不复制其代码、数据表、字符串表或资源，
  也不把解释层混入本结果。
- 希腊十年的 129 个月主周期、七主周期、光体起算、按本命黄经排序、
  L2 小年月数、第三层“按小年比例再分”以及“从另一光体/上升点之后
  行星/首年小限主星起算”等分歧说明参考
  [Decennials: Planetary Periods of Life](https://astrobot.chat/en/library/knowledge/techniques/ancient/decennials)
  （其“重复 129 天周期”变体未采用）与
  [Vettius Valens, Anthology（Mark T. Riley 译本整理）](https://github.com/janegca/latex-valens)；
  本仓库只按公开规则自行编码，不复制其代码、数据表、字符串表或资源。
- 古典尊贵的庙、旺、陷、弱、三分、界与十度参考公开传统的规则表：
  埃及界与托勒密界见 Ptolemy《Tetrabiblos》I.23–24 的公开英译
  [Terms](https://sacred-texts.com/book/ptolemy-s-tetrabiblos/reader/chapter-xxiii-the-disposition-of-the-terms)
  与 Oxford 星盘术语页
  [Astrolabe Glossary: Terms](https://www.mhs.ox.ac.uk/astrolabe/catalogue/Glossary/mainGlossary/Glossary_ID=49.html)；
  埃及界采用与《Tetrabiblos》行星度数合计一致的版本，公开整理中的
  天蝎/射手异文不采用。三分主星参考
  [Triplicity](https://en.wikipedia.org/wiki/Triplicity)，昼夜取主星
  与水象火星例外参考
  [Christian Astrology (1659), p. 127](https://en.wikisource.org/wiki/Page:Christian_Astrology_(Lilly,_1659).djvu/127)；
  十度参考 [Decan](https://en.wikipedia.org/wiki/Decan)。本仓库只按
  公开传统规则自行编码，不复制任何软件的代码、数据表、字符串表或
  资源，也不把其他来源的评分、宫神星、接纳或映点混入本结果。
- 古典特殊度数的三类（deep or pitted、lame or deficient/Azimene、
  increasing fortune）与 1-based “Dg.” 语义参考 William Lilly,
  *Christian Astrology* (1647/1659) 第一册“Two necessary tables of the
  signs”：[Wikisource 页面](https://en.wikisource.org/wiki/Page:Christian_Astrology_(Lilly,_1659).djvu/127)
  与 [Wellcome Collection 扫描](https://wellcomecollection.org/works/s7z7c46y/items?canvas=152)；
  数值与两份公开转录
  [Skyscript: Zodiac Degree Influences](https://www.skyscript.co.uk/deginf1.html)
  和 [Astronomicon: The qualities of the degrees](https://astronomicon.io/en/learn/degree-qualities/)
  交叉核对；本仓库只按公开历史度表自行编码，不复制现代软件的代码、
  数据表、字符串表或资源，也不把现代 critical degrees、anaretic 29° 或
  light/dark/smoky/void 等其他度表混入本结果。
- 定位星链的“庙主反复查询”、最终定位星与终止环（含二元互容）区分，
  以及只限七古典行星与传统庙主的政策参考
  [Dispositorship Doctrine](https://github.com/TheDaniel166/moira/blob/main/wiki/01_doctrines/dispositorship/dispositorship_doctrine.md)；
  本仓库按公开规则自行实现，不复制其代码、数据表、字符串表或资源。
- 光线传递的“轻星从较重星的身体或相位分离，随即向另一较重星入相”与
  收集的“两星不相位、共同向第三颗更重星入相”定义参考
  [John Middleton, Practical Astrology](https://quod.lib.umich.edu/e/eebo2/A50786.0001.001/1:8.8?print=1;rgn=div2;vid=61484;view=fulltext)、
  [William Ramesey, Astrologia Restaurata](https://quod.lib.umich.edu/e/eebo2/A57689.0001.001/1:15.43?rgn=div2;view=fulltext)
  与 [Lilly Digested, Volume 1](http://www.worldastrology.net/wp-content/uploads/2008/12/lilly-digested-volume-1-by-jane-griscti.pdf)；
  轻重所依据的迦勒底序参考 [Decan](https://en.wikipedia.org/wiki/Decan)；
  本仓库按公开规则自行实现，不复制其代码、数据表、字符串表或资源。
- 夹宫的 Lilly 定义与示例，以及“可由身体或相位”的说明参考
  [Skyscript Glossary: Besieged](https://www.skyscript.co.uk/glossary/besiegement-1/)；
  不同作者的差异与火星/土星凶星说明另参考
  [Moira Lexicon: Besiegement](https://moira-astro.com/lexicon/besiegement)
  与 [Malefic planet](https://en.wikipedia.org/wiki/Malefic_planet)；
  本仓库只按公开描述自行实现黄经判断与容差选项，不复制其代码、数据表、
  字符串表或资源；12° 是项目入口约定。
- 光线围攻的 Sahl 口径（从一颗凶星分离、以合/刑/冲向另一颗入相）与
  硬相位范围参考
  [Şira Nur Uysal: Besiegement in Classical Sources](https://sirauysal.com/en/blog/besiegement-classical-sources)
  与 [Moira Lexicon: Besiegement](https://moira-astro.com/lexicon/besiegement)；
  Bonatus 的分离—入相定义与“可由相位”说明另参考
  [Skyscript Glossary: Besieged](https://www.skyscript.co.uk/glossary/besiegement-1/)；
  本仓库只按公开描述自行编码，不复制其代码、数据表、字符串表或资源；
  8°/7°/8° 是项目 `AspectOrbs` 默认值，不是传统统一常数。
- al-Biruni 围合的星座层面身体围困（相邻星座与同星座居中、双凶/双吉）
  参考 [Moira Lexicon: Besiegement](https://moira-astro.com/lexicon/besiegement)
  与 [Skyscript Astrology Forum](https://skyscript.co.uk/forums/viewtopic.php?t=156)
  中引述的 al-Biruni《占星学入门》§500（trans. R. Ramsay Wright,
  Luzac, 1934）段落；本仓库只按公开描述自行实现星座与黄经判断，不复制
  其代码、数据表、字符串表或资源；不实现其 Porphyry 7° 距离分支。
- al-Biruni 光线围困（“besieged by the rays”）的前后六合/刑公开转述
  参考 [Skyscript Astrology Forum](https://skyscript.co.uk/forums/viewtopic.php?t=156)
  与 [Moira Lexicon: Besiegement](https://moira-astro.com/lexicon/besiegement)；
  本仓库只按公开描述自行实现有向黄经差与容许度判断，不复制其代码、
  数据表、字符串表或资源；不包含合/冲相位、Porphyry 7° 距离等分支。
- 围困干预（intervention）的“第三颗星向中间度数投射光线”规则参考
  [Porphyry/Antiochus 摘录](https://www.hellenisticastrology.com/translations/porphyry-antiochus-excerpts.pdf)
  的公开引文，以及
  [古典占星技法｜光线围攻](https://sectastrology.com/enclosure/)
  对 Demetra George《Ancient Astrology in Theory and Practice》第 49
  章的介绍；7° 为项目入口默认值，不是所有传统统一常数；不复制其代码、
  数据表、字符串表或资源。
- 遏制的“单星向目标两侧发两条光线”与月亮处女、火星白羊的 Porphyry
  例子参考 [古典占星技法｜光线围攻](https://sectastrology.com/enclosure/)
  对 Demetra George《Ancient Astrology in Theory and Practice》第 49 章
  的介绍；本仓库按公开描述自行实现整宫星座判断，不复制其代码、数据表、
  字符串表或资源；不实现逐度容许度版本与合相光线等分支。
- 围攻虐待（Maltreatment by enclosure）“没有第三星光线干涉才成立”的
  说明参考
  [古典占星技法｜光线围攻](https://sectastrology.com/enclosure/)
  对 Demetra George《Ancient Astrology in Theory and Practice》第 49 章
  的介绍；本仓库只按公开描述做身体围困与干预结果的组合过滤，不复制
  其代码、数据表、字符串表或资源。
- 映点、对映点的至点轴镜像定义及其与赤纬平行的区别参考
  [The Classical Basis of Antiscia and Contra-antiscia](https://www.skyscript.co.uk/antiscia.html)；
  赤纬平行/反平行的概念与常用容许度说明参考
  [Astrological aspect](https://en.wikipedia.org/wiki/Astrological_aspect)；
  黄道坐标到赤道赤纬的转换采用 Meeus《Astronomical Algorithms》中的
  标准球面公式。本仓库只按公开规则与公式自行实现；映点直接接触的
  入口默认容许度、赤纬平行的入口默认容许度均已在代码与文档中显式标注，
  不声称是各传统作者统一的唯一数值，也不复制任何软件的代码、数据表、
  字符串表或资源。
- 接纳与互惠接纳的定义参考 William Lilly《Christian Astrology》(1659)
  与 [Mutual reception](https://en.wikipedia.org/wiki/Mutual_reception)；
  是否把两星成相作为接纳成立条件在不同传统中并不一致，因此由
  `ReceptionOptions::require_aspect` 显式选择，不把任一附加条件写成
  唯一做法，也不复制其代码、数据表或字符串表。
- 尊贵计分 5/4/3/2/1 与陷/弱/游走参考 William Lilly《Christian
  Astrology》(1659)；宫神星五处与出生前朔望取月亮黄经的说明参考
  [How to Calculate the Almuten Figuris by Hand](https://traditional-astrology.com/blog/calculate-almuten-figuris.html)
  与 [Almuten figuris: five places and dignity points](https://www.sidusvita.com/almuten)；
  不同传统对太阳度/月亮度、宫位、日主/时主与偶然加权的差异，本项目
  只采用本 ADR 列出的五处与固定基础权重，不把这些变体写成唯一做法，
  也不复制其代码、数据表或字符串表。
- 中点相位沿用 [ADR-0160](adr/0160-western-chart-midpoints.md) 与
  组合中点盘的较短弧中点定义；公开中点概念参考
  [Midpoint (astrology)](https://en.wikipedia.org/wiki/Midpoint_(astrology))，
  中点接触与容许度的讨论参考
  [Midpoints: Calculation, Dials and Planetary Pictures](https://astrobot.chat/en/library/knowledge/techniques/modern/midpoint_techniques)
  与 [Astrological Association Journal](https://www.astrologicalassociation.com/wp-content/uploads/2021/05/c20203202-1.pdf)；
  本仓库只使用公开概念与自身统一相位引擎，不复制其代码、数据表、
  字符串表或资源。1.5° 是本项目的中点入口默认值，可显式覆盖。
- 扩展中点相位沿用上述中点相位与扩展中点表的公开来源；本仓库按既有
  规则独立计算 19 锚点的 171 个中点相位，不复制任何软件代码、数据表、
  字符串表或资源。
- 中点与中点相位沿用上述中点表、中点相位与公开中点概念的来源；本仓库
  按较短弧规则与统一五主相位独立计算 12 锚点 66 个中点的两两相位，
  不复制任何软件代码、数据表、字符串表或资源。扩展中点与中点相位沿用
  扩展中点表、七赫尔墨斯点与上述中点概念的来源，按同一规则独立计算
  19 锚点 171 个中点的两两相位。中点间相位的 opposite 极点沿用 direct/
  opposite 极点与 `MidpointPole` 的公开中点口径，由本仓库以显式
  `include_opposite` 选项独立实现（ADR-0254）。
- 90°盘与中点树参考 90°盘将黄道折成四份、合/刑/冲盘面位置重合的
  公开说明
  [Midpoint dial Lexicon](https://moira-astro.com/lexicon/midpoint-dial)
  与 [Midpoints: Calculation, Dials and Planetary Pictures](https://astrobot.chat/en/library/knowledge/techniques/modern/midpoint_techniques)；
  本仓库只按公开概念与自身十二锚点/较短弧中点定义自行编码，不复制其
  代码、数据表、字符串表或资源。
- 扩展 90°盘与中点树沿用上述 90°盘与扩展锚点的公开来源；本仓库按既有
  规则独立计算 19 个锚点的盘面位置、接触与中点树，不复制任何软件代码、
  数据表、字符串表或资源。
- 45°/22.5°盘把黄道折成八份/十六份、盘面倍数接触与中点树的公开说明
  参考
  [Midpoint dial Lexicon](https://moira-astro.com/lexicon/midpoint-dial)
  与
  [Midpoints: Calculation, Dials and Planetary Pictures](https://astrobot.chat/en/library/knowledge/techniques/modern/midpoint_techniques)；
  本仓库只按公开模数与自身较短弧中点规则自行编码，不复制其代码、数据表
  或字符串表。
- 扩展 45°/22.5° 折叠盘沿用上述折叠盘与扩展锚点的公开来源；本仓库按
  既有规则独立计算 19 个锚点的盘面位置、接触与中点树，不复制任何软件
  代码、数据表、字符串表或资源。
- 相位格局的几何、闭合条件与工作容许度参考
  [Aspect Configurations: Geometry, Orbs and Practical Interpretation](https://astrobot.chat/en/library/knowledge/reference/configurations/aspect_configurations)；
  默认容许度取该文工作范围的项目中值（六合 5°、刑/拱/冲 6°、梅花 3°），
  星群采用同星座口径，子格局报告与成员顺序是本项目显式约定；本仓库只按
  公开规则自行实现，不复制其代码、数据表、字符串表或资源。
- 摇篮的 1 冲 + 2 拱 + 3 六合与四点约每 60° 排列、大六合的六条闭合
  六合与约每 60° 的六曜结构参考
  [Cradle Aspect Pattern](https://astrologist.com/learn/aspects/cradle)、
  [Grand sextile (astrology) 定义](http://alexandria.sensagent.com/alexandria-workstation-2011/v2.1/search.main.jsp?w=Grand+sextile+(astrology)&sl=en&tl1=en&dl=en)
  与公开仓库
  [moira patterns](https://github.com/TheDaniel166/moira/blob/main/moira/patterns.py)；
  本仓库只按公开结构规则自行实现检测与排序，不复制其代码、数据表、
  字符串表或资源。
- 六合链的三条连续六合与两端对冲结构参考
  [moira patterns](https://github.com/TheDaniel166/moira/blob/main/moira/patterns.py)、
  [Cradle Aspect Pattern](https://astrologist.com/learn/aspects/cradle) 与
  [An Astrologer's Guide To Aspect Patterns](https://www.nylon.com/life/aspect-patterns-in-astrology-explained)；
  本仓库保留独立 `SextileChain`，并按 ADR-0307 另设 Huber `Trapeze`
  （60/90/90/120/150/150），与摇篮/六合链不同。
- 小三角、楔形、回旋镖 Yod 与雷神之锤的几何边及补八分相工作容许度参考
  [moira patterns](https://github.com/TheDaniel166/moira/blob/main/moira/patterns.py)
  的结构说明与
  [Aspect Configurations: Geometry, Orbs and Practical Interpretation](https://astrobot.chat/en/library/knowledge/reference/configurations/aspect_configurations)；
  本仓库只按公开结构规则实现检测、成员顺序与排序，不复制其代码、数据表、
  字符串表或资源。
- 五分相三角的 72°/144°/144° 与七分相三角的 1/7、2/7、3/7 周闭合几何，
  参考公开格局后端标准
  [Moira Patterns Backend Standard](https://raw.githubusercontent.com/wiki/TheDaniel166/moira/PATTERNS_BACKEND_STANDARD.md)
  的格局清单；本仓库只采用该公开几何定义并自行编写检测，不复制其代码、
  数据表、字符串或资源。
- Huber 格局族（Eye、Irritation Triangle、Hard Wedge、Dominant Triangle、
  三种 Learning Triangle、Search Triangle、Irritation Rectangle、
  Trapeze）的 30° 刻度几何参考
  [APA Diploma Course 图 2.3.41](https://astrologicalpsychology.org/wp-content/uploads/2023/12/33ea1-figures_2.3.40-43_aspect_figures.pdf)
  与
  [Moira Patterns Backend Standard](https://raw.githubusercontent.com/wiki/TheDaniel166/moira/PATTERNS_BACKEND_STANDARD.md)
  的格局清单；本仓库只采用公开几何定义、自行编写检测并以
  `include_huber_patterns` 默认关闭，不复制其代码、数据表、字符串或资源。
- 行星时的日主、迦勒底顺序、日出起算行星日与 24 时不等时参考
  [Planetary Hours: Chaldean Order, Calculation for a Date and Place, and Electional Use](https://astrobot.chat/en/library/knowledge/reference/techniques/planetary_hours)；
  日出/日落太阳高度 -0.8333° 的上缘与标准折射约定参考
  [Approximating the upper limb elevation](https://docs.api.met.no/doc/assets/UpperLimbElevation.pdf)；
  UT1/TT/TDB 与地球定向沿用 [ADR-0013](adr/0013-utc-ut1-delta-t-and-civil-time-input.md)；
  本仓库按公开规则自行实现，不复制其代码、数据表、字符串表或资源。
- 月相时刻的黄经差定义参考
  [USNO: Phases of the Moon and Percent of the Moon Illuminated](https://aa.usno.navy.mil/faq/moon_phases)
  与 [Sky & Telescope: How is the time of new (or full) Moon defined?](https://skyandtelescope.org/astronomy-resources/astronomy-questions-answers/how-is-the-time-of-new-or-full-moon-defined/)；
  本仓库只按公开定义自行实现搜索与二分，不复制其代码、数据表、字符串表
  或资源。
- 星体升落与中天的定义参考
  [Rise, Set, and Twilight Definitions](https://aa.usno.navy.mil/faq/RST_defs)
  与 [AstroRiseSet](https://reference.wolfram.com/language/ref/AstroRiseSet.html)；
  太阳 -0.8333°、月球 `0.7275π − 0.5667°` 与其他星体 -0.5667° 的阈值
  说明参考
  [CAARiseTransitSet_Calculate（skycalc，AA+ 文档）](https://rdrr.io/github/helixcn/skycalc/man/CAARiseTransitSet_Calculate.html)
  与 Meeus *Astronomical Algorithms* 第 15 章；本仓库按公开约定自行实现
  采样、二分与中天补查，不复制其代码或数据表。

详见 [ADR-0016](adr/0016-western-astrology-and-chart-menu.md) 的范围与
推进顺序。
