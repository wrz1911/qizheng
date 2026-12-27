# ADR-0409：西洋月相照明（相位角、照亮比例与日月距离）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `MoonIllumination` 与 `moon_illumination(provider, jd_tdb)` 声明；
  `src/western.cpp` 从 provider 取太阳/月球地心视位置（经度、黄纬、
  距离），校验输入有限且距离为正，按日月视黄经差求 `elongation_deg`，
  以含黄纬的球面角距求 `phase_angle_deg` 与 `illuminated_fraction`，
  返回日月地心距离与 `waxing`；位于 `qizheng_core`，不修改 `Chart`、
  既有相位表、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历数据、
  依赖、数据文件、应用视图或 LAP 状态
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0173](0173-western-lunar-phase-times.md)（月相时刻；其事件不含
  照明/食相）与 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 22 域
  “行星时/升落”中的月相照度条目

## 背景

`lunar_phase_times` 只按日月视黄经差求主要月相时刻，不读取黄纬与距离，
也不输出月面照亮比例；第三方功能对照第 22 域把“月相照度、食相”列为
未做。公开天文定义（USNO、Meeus）把月面照亮比例定义为月面圆盘被直接
阳光照亮的面积比例；对球形月球，比例 `k = (1 + cos i) / 2`，其中 `i`
是从月球看太阳与地球方向的夹角（相位角），0° 对应满月、180° 对应新月。
Meeus《Astronomical Algorithms》第 48 章由地球视角的日月角距 `ψ` 与
日月距离求 `i`：`i = atan2(R sin ψ, Δ − R cos ψ)`，其中 `R` 为太阳地心
距离、`Δ` 为月球地心距离。本仓库的 provider 已提供日月地心视黄经、
黄纬与距离，无需新增星历、观测地点、地球定向或时间尺度换算；因此可在
`qizheng_core` 内作为纯 provider 函数实现。

## 决定

1. 新增 `MoonIllumination`：
   - `elongation_deg`：日月视黄经差（moon − sun）归一到 `[0, 360)`，
     与 `lunar_phase_times` 使用同一口径，用于 `waxing` 判断；它不是
     含黄纬的球面角距。
   - `phase_angle_deg`：月球相位角，`[0, 180]`；0° 满月、90° 上/下弦、
     180° 新月。
   - `illuminated_fraction`：`(1 + cos i) / 2`，`[0, 1]`。
   - `moon_distance_km`、`sun_distance_km`：provider 给出的地心视距离。
   - `waxing`：`elongation_deg > 0 && elongation_deg < 180`；精确的 0°、
     180° 与 `[180, 360)` 为 false。
2. 新增 `moon_illumination(provider, jd_tdb)`：
   - `jd_tdb` 须有限；日月视黄经、黄纬与距离须有限且距离为正，否则返回
     带 `moon illumination Sun/Moon` 上下文的错误；
   - `elongation = normalize_degrees(λm − λs)`；由
     `cos ψ = cos βs cos βm cos(λm − λs) + sin βs sin βm` 求地心日月
     角距（含黄纬），并以 `i = atan2(R sin ψ, Δ − R cos ψ)` 求月球
     相位角，`R`、`Δ` 为 provider 返回的太阳/月球地心视距离（km）；
     照亮比例取 `(1 + cos i) / 2`；
   - 不调用其他领域路径、不修改 `Chart`、不读 `Chart::aspects`、不依赖
     地点、宫头、地球定向或 UT1/TT 换算；不输出解释文本；
   - 计算中 `cos ψ` 夹到 `[-1, 1]`、`sin ψ` 取非负平方根，避免浮点
     越界产生 NaN。
3. 只做领域 API；不新增应用视图模型、LAP 状态、页面、盘种或视觉变化；
   不处理食相、月升落、地方视差/视半径修正、时区/民用历换算或数据表。

## 测试

- `tests/western_test.cpp`（桩；`StubProvider` 新增黄纬与距离数组，默认
  仍为黄纬 0°、距离 1.0 以保持既有测试不变，并新增 `fail_moon`）：
  - 新月（差 0°、黄纬 0°）：`phase=180°`、照亮 0、`waxing=false`；
  - 满月（差 180°）：`phase=0°`、照亮 1、`waxing=false`；
  - 上弦（差 90°）：`phase=atan2(R, Δ)`（太阳 149597870.7 km、月球
    384400 km 时约 89.85°）、照亮约 0.5013、`waxing=true`；下弦
    （差 270°）同相位角、`waxing=false`；
  - 黄经差归一（太阳 270°、月球 0° 得 90° 且 `waxing=true`）；
  - 黄纬差异（差 0°、月黄纬 30° → 相位角约 150°、照亮约 0.067）与
    距离比（`R = Δ = 1`、差 90° → 相位角 45°）确实影响照明；
  - `jd_tdb` 为 NaN/∞、Sun 或 Moon provider 失败、非有限黄纬、非有限
    距离、零/负距离均返回错误。
- `tests/chart_jpl_test.cpp`（真实 DE440s；`kJd = 2461000.5` 起 70 天）：
  在 `lunar_phase_times` 的每个事件时刻调用照明，核对照亮比例：新月
  < 0.01（示例 TDB 2461029.572569：相位角 175.1881°、照亮 0.001762）、
  满月 > 0.99（示例 2461014.468908：相位角 4.9838°、照亮 0.998110）、
  上/下弦与 0.5 差 < 0.01（上弦 2461007.791633：相位角 89.8513°、
  照亮 0.501298；下弦 2461021.370029：相位角 89.8476°、照亮 0.501330）；
  `elongation_deg` 与事件相位角一致、距离与 provider 一致；`kJd` 处
  `elongation=7.778957°`、`phase=170.764364°`、照亮 0.006482、月距
  406444.5 km、日距 147803536.1 km、`waxing=true`；新月/满月前后
  1 天的 `waxing` 翻转，上弦为 true、下弦为 false。
- 结果：三套构建零告警，CTest 19/19、20/20、20/20；文档相对链接扫描与
  `git diff --check` 通过；本轮未改应用，LAP 冒烟通过。

## 来源与边界

- [USNO：Phases of the Moon and Percent of the Moon Illuminated](https://www.svsu.edu/library/archives/public/Follett/documents/136_143/KFP136_01.pdf)：
  月面照亮比例按月面圆盘被直接阳光照亮的面积比定义；新月 0%、满月
  100%；
- [Meeus《Astronomical Algorithms》第 48 章“Illuminated Fraction of the
  Moon's Disk”公开整理](https://celestialprogramming.com/meeus-illuminated_fraction_of_the_moon.html)：
  `i = atan2(R sin ψ, Δ − R cos ψ)`、`k = (1 + cos i) / 2`；本仓库按公开
  公式自行编码，不复制第三方代码、数据表或字符串；
- [Lunar Calculations Deep Dive](https://github.com/funkite/solunatus/blob/322e945bbe1dfd6e06dfc931d87e64295360ab48/docs/development/lunar-calculations.md)：
  对 `k = (1 + cos i) / 2` 与相位角 0°/180° 约定的说明；
- 命名说明：部分资料把“相位角”写成日月地心角距（0° 对应新月）。本仓库
  的 `phase_angle_deg` 明确采用“从月球看太阳与地球方向的夹角”（0° 满月、
  180° 新月），`elongation_deg` 则是地心视黄经差；二者不混用；
- 不包含食相（无黄白交点/影锥计算）、月升落、地方视差、视半径、时区/
  民用历换算、解释文本或星历数据；不改既有月相时刻、`Chart`、相位表、
  应用视图、LAP、页面或视觉。
