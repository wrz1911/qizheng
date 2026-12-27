# ADR-0274：西洋平太阳时与均时差

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `MeanSolarTime`、`EquationOfTime` 与
  `mean_solar_time`/`equation_of_time` 的标量与 `Chart` 入口；
  不修改 `Chart`、既有真太阳时/赤纬/映点 API、应用选择器、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0273](0273-western-apparent-solar-time.md) 的真太阳时
  领域接口与 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) P0 输入基础
  的本地时间口径
- 决定：新增本地平太阳时 `mean_solar_time`（UT1 视作格林尼治平太阳时，
  `hours = (frac(jd_ut1 + 0.5)·24 + 东经/15) mod 24`）与均时差
  `equation_of_time`（真太阳时 − 平太阳时，`hours` 归一到 `(−12, 12]`，
  `degrees = hours·15`）；`Chart` 入口分别读取显式 UT1/经度与真太阳时

## 背景

[ADR-0273](0273-western-apparent-solar-time.md) 已提供本地真太阳时
（`apparent_solar_time`），缺口清单 P0“输入基础”仍记录本地时区、
夏令时、城市库等未实现。真太阳时与平太阳时之差即均时差（equation of
time）；平太阳时由 UT1 与东经直接确定，不需要星历或太阳位置。补齐
平太阳时与均时差后，调用方可在同一领域层比较真实太阳时与平太阳时，
为后续输入层显示或时区/民用日期换算提供基础。

本决定沿用既有时间输入边界（ADR-0018）：使用显式 UT1 儒略日与东经，
不读取系统时钟、时区数据库或隐藏的 ΔT 状态；均时差的正负号约定明确为
“真太阳时减平太阳时”。

## 决定

1. 在 `qizheng/western.hpp` 新增：
   - `MeanSolarTime { double hours; }`（`[0, 24)`）；
   - `mean_solar_time(double jd_ut1, double longitude_deg)` 与
     `mean_solar_time(const Chart& chart)`；
   - `EquationOfTime { double hours; double degrees; double minutes; }`；
   - `equation_of_time(double mean_solar_time_hours,
     double apparent_solar_time_hours)` 与
     `equation_of_time(const Chart& chart)`。
2. 计算规则：
   - 平太阳时：`ut1_hours = frac(jd_ut1 + 0.5) · 24`，
     `hours = (ut1_hours + 东经/15) mod 24`；`jd_ut1` 与东经须有限；
     `Chart` 入口读取 `ChartRequest::jd_ut1` 与请求地点东经；
   - 均时差：`d = apparent_hours − mean_hours`，按 24 小时取主值并归一到
     `(−12, 12]`（恰为 `−12` 时取 `+12`）；`degrees = d·15`、
     `minutes = d·60`；
   - `equation_of_time(const Chart&)` 分别调用 `apparent_solar_time(chart)`
     与 `mean_solar_time(chart)` 再求差；恒星黄道盘或太阳/GAST/交角/经度
     非法时传播错误。
3. 输入须有限；不调用星历、不修改 `Chart`、不写入相位/盘种或界面；
   不包含时区、夏令时、民用日期、城市库、均时差的其他符号约定或
   应用/ LAP 接入；四柱仍按 ADR-0019 不做真太阳时换算。

## 验证

- `tests/western_test.cpp`：
  - 平太阳时核对 `jd_ut1=2451545.0, 东经 0 → 12h`；`东经 120 → 20h`；
    `jd_ut1=2451544.5, 东经 −90 → 18h`（跨日回绕）；
  - 均时差核对零值、`12.0 → 11.5` 得 `−0.5h/−7.5°/−30min`、
    `23.5 → 0.0` 得 `+0.5h/+7.5°/+30min`，以及差恰为 `−12h` 时归一到
    `+12h`；
  - `Chart` 入口以 `earth_orientation(2451545.0, 2451545.0)` 构盘，
    太阳 `λ=280°`、东经 30°：平太阳时 14h，均时差与先算真太阳时再
    调用标量入口一致；
  - 错误路径：标量入口非有限 UT1/东经/两小时数，`Chart` 入口非有限
    UT1/东经与恒星黄道盘；
- 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档链接
  扫描无缺失，`git diff --check` 通过。

## 后果

- 本地平太阳时与均时差进入领域层，与 ADR-0273 的真太阳时配套；
  时区、夏令时、城市库/可搜索地点与民用日期换算仍未实现；应用与
  四柱输入口径不变。
- 后续可把真/平太阳时与均时差接入输入层显示，或在明确的均时差符号
  约定下提供其他变体；本次不引入新的数据或页面。

## 来源与边界

平太阳时按 UT1 格林尼治平太阳时的标准关系与本地经度换算；均时差为
“真太阳时减平太阳时”的小时/度/分钟换算；GAST 与真黄赤交角由既有
`qizheng::earth_orientation` 与 `western::apparent_solar_time` 提供；
不复制第三方代码、表格或数据。
