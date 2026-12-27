# ADR-0273：西洋真太阳时（Apparent Solar Time）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `ApparentSolarTime` 与两个
  `apparent_solar_time` 入口（标量输入与 `Chart` 输入）；
  不修改 `Chart`、既有时间/赤纬/映点 API、应用选择器、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0018](0018-in-app-time-location-input.md) 的显式时间输入
  边界、[第三方功能缺口对照](../THIRD-PARTY-GAP.md) P0 输入基础中的
  “真太阳时”；与既有 `angles`/`house_cusps` 共用 GAST、真黄赤交角与
  经度口径
- 决定：新增本地真太阳时（apparent solar time）领域 API：视太阳赤经由
  视黄经、视黄纬与真黄赤交角求，地方时角
  `H = normalize(GAST + 东经 − 视太阳赤经)`，真太阳时
  `hours = (12 + H/15) mod 24`；`Chart` 入口在恒星黄道盘上返回错误

## 背景

缺口清单的 P0“输入基础”记录：本地时区、夏令时、真太阳时、城市库/
可搜索地点均未实现；应用当前以显式 UTC/UT1（或 TDB/UT1）与经纬度
输入，四柱也不做真太阳时换算（ADR-0018、ADR-0019）。

真太阳时（apparent solar time）由视太阳的地方时角定义：太阳在本地
子午线上时为 12:00，时角随周日运动增加。它有明确的球面天文定义，
不需要时区数据库或城市库；先把领域层入口补齐，可为后续输入层与
界面显示提供可单测的基础。

已有基础：`EarthOrientation` 提供 GAST 与真黄赤交角
（`qizheng/sidereal.hpp`），`Chart` 保存太阳的视黄经/黄纬与请求
地点；本决定只做坐标换算与时角，不引入均时差、平均太阳时或民用
日期换算。

## 决定

1. 在 `qizheng/western.hpp` 新增：
   - `ApparentSolarTime { double hour_angle_deg; double hours; }`；
     `hour_angle_deg` 归一到 `[0, 360)`，`hours` 归一到 `[0, 24)`；
   - 标量入口
     `apparent_solar_time(sun_longitude_deg, sun_latitude_deg,
     true_obliquity_deg, gast_deg, longitude_deg)`；
   - `Chart` 入口 `apparent_solar_time(const Chart& chart)`。
2. 计算规则：
   - 视太阳赤经 `α = atan2(cos β sin λ cos ε − sin β sin ε,
     cos β cos λ)`（日期真黄道/真赤道，视黄经/视黄纬）；
   - 地方时角 `H = normalize(GAST + 东经 − α)`（`[0, 360)`）；
   - 真太阳时 `hours = (12 + H / 15) mod 24`（`[0, 24)`）；
   - 黄纬须在 `[-90, 90]`，真黄赤交角须在 `(0, 90)`，所有输入须有限。
3. `Chart` 入口读取太阳视黄经/黄纬、`EarthOrientation::gast_deg`、
   `true_obliquity_deg` 与 `request.location.longitude_deg` 后调用标量
   入口；恒星黄道盘（`ChartOptions::sidereal.enabled`）的太阳黄经已
   转换到恒星黄道，与热带赤道坐标不一致，返回错误；缺太阳、非有限
   坐标/GAST/经度或非法黄赤交角时返回错误。
4. 不调用星历、不修改 `Chart`、不写入相位/盘种或界面；不包含时区、
   夏令时、均时差、平均太阳时、民用日期、城市库或应用/ LAP 接入；
   四柱输入仍按 ADR-0019 不做真太阳时换算。

## 验证

- `tests/western_test.cpp`：
  - 标量入口核对 `λ=0, β=0, GAST=0, 东经 0 → H=0、12h`；`λ=90 →
    H=270、6h`；`λ=90, 东经 120 → H=30、14h`；
  - `λ=30, β=10, GAST=15, 东经 40` 以独立赤经公式重算时角与真太阳时；
  - `Chart` 入口以太阳 `λ=90`、GAST 0、东经 120 核对 H=30、14h；
  - `sidereal.enabled=true` 的恒星盘与缺太阳返回错误；标量入口的
    非有限黄经/黄纬/GAST/东经、黄纬越界、非法黄赤交角，以及
    `Chart` 入口的非有限 GAST/太阳黄经/地点经度均返回错误；
- 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档链接
  扫描无缺失，`git diff --check` 通过。

## 后果

- P0 输入基础中的“真太阳时”在领域层补齐；时区、夏令时、城市库与
  可搜索地点仍未实现；应用与四柱输入口径不变。
- 后续可在输入层/界面显示真太阳时，或在此口径上补均时差、平均太阳时
  等；本次不引入新的时间数据、星历依赖或页面。

## 来源与边界

视黄道坐标到视赤道坐标的换算与地方时角关系沿用公开球面天文标准
（Meeus、Smart 等的标准关系）；GAST 与真黄赤交角由既有
`qizheng::earth_orientation` 提供；不复制第三方代码、表格或数据。
