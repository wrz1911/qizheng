# ADR-0299：占星地理线（ACG）本地成角时间窗

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `AstrocartographyTimingOptions`、
  `AstrocartographyTimeWindow`、`AstrocartographyTimeWindowSet` 与
  `astrocartography_time_windows(provider, location, start_jd_tdb,
  end_jd_tdb, options)`；声明位于 `qizheng/western.hpp`，实现位于
  `src/ephemeris/acg_timing.cpp`（`qizheng_ephemeris`）；新增测试目标
  `qizheng.acg_timing`（`tests/acg_timing_test.cpp`）与真实星历测试；
  不修改既有 ACG、Parans、盘种、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/ephemeris/acg_timing.cpp`、
  `CMakeLists.txt`、`tests/CMakeLists.txt`、`tests/acg_timing_test.cpp`、
  `tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历数据、
  依赖或页面
- 承接：[ADR-0201](0201-western-astrocartography-lines.md) 的地理线定义、
  [ADR-0214](0214-western-parans.md) 的角点口径、[ADR-0253](0253-western-astrocartography-place-proximities.md)
  的地点输入，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 23 域
  “无城市库/名称、地图底图/页面、时间窗”
- 决定：新增“本地成角时间窗”：对给定地点与 TDB 时间范围，扫描十曜
  到达中天/天底/上升/下降的时刻，并用 `orb_deg` 与角距函数给出每个
  成角时刻两侧的时间区间；只做领域计算，不读城市库、不接入界面

## 背景

占星地理线（ACG）已有本命时刻的 40 条地理线、地点到地理线的最近距离、
地图投影、地方空间线、Parans 与纬度带（ADR-0201、0253、0257、0213、
0214、0261、0263），但缺口清单第 23 域仍记“时间窗”未实现。本库已有
EphemerisProvider、TDB↔UT1/TT 换算（tyme4cpp `tyme::time`）、
`earth_orientation` 与日期真赤道 RA/δ 换算，可将“某星体在某地点到达
某角点的时刻与该角点的容许度时间窗”作为独立领域 API 提供。

## 决定

1. 在 `qizheng/western.hpp` 新增（实现位于 `qizheng_ephemeris`）：
   - `AstrocartographyTimingOptions { double orb_deg = 1.0;
     double scan_step_days = 0.02; }`：`orb_deg` 为角距容许度（度，
     `[0, 90)`）；`scan_step_days` 为扫描步长（TDB 天，有限且大于 0）；
   - `AstrocartographyTimeWindow { Body body; AstrocartographyLineKind
     angle; double exact_jd_tdb; double start_jd_tdb; double end_jd_tdb; }`；
   - `AstrocartographyTimeWindowSet { GeoLocation location;
     double start_jd_tdb; double end_jd_tdb; double orb_deg;
     double scan_step_days; std::vector<AstrocartographyTimeWindow>
     windows; }`；
   - `astrocartography_time_windows(provider, location, start_jd_tdb,
     end_jd_tdb, options)`。
2. 角点与角距定义（复用 `AstrocartographyLineKind`）：
   - 每刻由 `tt_jd_from_tdb`/`ut1_jd_from_tdb` 得 TT/UT1，
     `earth_orientation` 得 GAST 与真黄赤交角；十曜由 provider 的
     `apparent_geocentric_ecliptic` 取视黄经/黄纬并转为日期真赤道 RA/δ
     （含黄纬）；地方时角 `H = GAST + 东经 − RA`（[0,360)），
     几何高度 `h = asin(sinφ sinδ + cosφ cosδ cos H)`（不修正折射）；
   - 中天：`H = 0°`；天底：`H = 180°`；上升：高度由负到正穿越 0°；
     下降：由正到负穿越 0°；
   - 角距：中天 `|wrap(H)|`、天底 `|wrap(H − 180°)|`、上升/下降
     `|h|`；`exact_jd_tdb` 为角距 0 的精确时刻。
3. 算法：在请求范围按 `scan_step_days` 均匀扫描（末点固定为
   `end_jd_tdb`），对时角（目标 0°/180°）与高度（0°）的符号变化检测
   穿越，再用 60 次二分求精确时刻；对每个精确时刻，用角距函数从
   `orb_deg / 360` 天起倍增试探找到 `>= orb_deg` 的外侧括号，再用 50 次
   二分求左右边界，并裁剪到 `[start, end]`；`orb_deg = 0` 时窗口为
   `[exact, exact]`。
4. 排序与回显：`windows` 先按 `kBodyOrder` 排列星体，同星体内按
   `exact_jd_tdb` 升序、同刻按角点枚举序（中天/天底/上升/下降）；
   结果回显地点、时间范围、容许度与扫描步长。
5. 校验：地点经度有限、纬度 `(-90, 90)`；起止时刻有限且 `end > start`；
   `orb_deg` 有限且在 `[0, 90)`；`scan_step_days` 有限且大于 0；每颗
   星体采样数 `ceil((end - start) / scan_step_days) <= 50000`；provider、
   地球定向、星体位置或 TDB↔UT1/TT 失败时返回错误，错误带
   `astrocartography time windows` 上下文。
6. 只读 provider 与地点/时间；不读 `Chart`、宫头、相位、速度、城市库，
   不修改任何既有对象；不包含极区角点退化替代、恒星/虚点地理线、
   Parans、页面或 LAP。实现放置于 `qizheng_ephemeris`
   （`build` 依赖 Earth orientation 与 `tyme::time` 换算），仅链接
   `Qizheng::Core` 时不可用。

## 验证

- `tests/acg_timing_test.cpp`（`qizheng.acg_timing`，桩 provider 线性
  黄经运动、赤道地点、1 天窗口、默认 1° 容许度与 0.02 天步长）：
  - 独立重算每个窗口的精确时刻角距（< 1e-5°）、上升/下降穿越方向、
    窗口起止角距约等于 1°（未裁剪时）、起止在请求范围内、排序；
  - 用 0.002 天细扫描独立计数每颗星体每角点的穿越次数，与结果一致；
  - `orb_deg = 0` 时所有窗口零宽；
  - 错误路径：纬度 ±90/非法、地点经度 NaN、起止 NaN、空/反向范围、
    容许度负数/90/NaN、步长 0/负/NaN、样本数超过 50000、provider 失败；
- `tests/chart_jpl_test.cpp` 真实 DE440s：以本命地点求本命后 1 天窗口，
  核对非空且 ≥40 个窗口、每个精确时刻角距 < 1e-4°、窗口边界角距约为
  1°（1e-3°）、范围与排序。

## 后果

- ACG 领域新增“本地成角时间窗”；测试目标由 18 个增加到 19 个（应用构建
  20 个），相关文档同步更新。
- 未实现：城市库/名称、地图底图/页面、时区/民用日、极区角点退化替代、
  地形/折射、恒星/虚点/中点时间窗、解释文本、页面或 LAP。

## 来源与边界

ACG 角点与 RA/δ 口径沿用 [ADR-0201](0201-western-astrocartography-lines.md)；
“时间窗”由本仓库自行定义为“星体到角点的角距不超过 `orb_deg` 的区间”，
算法（扫描 + 二分）自行实现，不复制第三方代码、数据表或字符串。
