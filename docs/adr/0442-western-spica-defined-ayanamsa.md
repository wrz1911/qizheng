# ADR-0442：恒星黄道角宿一（Spica）定义动态 ayanamsa 与 Spica 恒星黄道盘

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western_stars.hpp` 新增
  `spica_ayanamsa_deg(provider, jd_tdb)`、`SpicaSiderealChart` 与
  `spica_sidereal_chart(provider, chart)`；`src/ephemeris/western_stars.cpp`
  以固定恒星表 Spica 的视黄经减 180° 定义 ayanamsa 并仿照
  `sidereal_chart` 换算十曜/上升/中天/宫头与速度；`tests/chart_jpl_test.cpp`
  增加真实 DE440s 验证；不修改 `AyanamsaSystem`/`SiderealOptions`、
  `Chart` 布局、Fagan/Bradley 与 Lahiri 体系、ADR-0430 自定义锚点、既有
  恒星 API、应用视图或 LAP
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增数据文件、星历、依赖或页面
- 承接：[ADR-0216](0216-ayanamsa-sidereal-zodiac.md) 的 ayanamsa 与
  恒星黄经换算、[ADR-0430](0430-ayanamsa-custom-anchor.md) 的自定义锚点、
  [ADR-0231](0231-western-sidereal-chart.md) 的 `sidereal_chart` 换算
  规则、[ADR-0192](0192-western-fixed-stars.md) 已建立的
  固定恒星表与视位置（BSC5 子集 + 自行/偏折/光行差/岁差/章动），以及缺口
  第 25 域“其他 ayanamsa 体系与星位定义动态 ayanamsa 未实现”

## 背景

恒星黄道已提供 Fagan/Bradley 与 Lahiri 固定锚点（ADR-0216）以及用户
自定义锚点（ADR-0430），但缺口仍记“星位定义动态 ayanamsa 未实现”。
本仓库固定恒星表（BSC5 公开子集）已有 Spica，且其视位置已有统一、
可核查的归约实现（自行、太阳引力偏折、周年光行差、岁差与章动）。经典
Chitrapaksha 口径以角宿一固定在天秤 0°（恒星黄经 180°）定义恒星黄道：
`ayanamsa = normalize(Spica 视黄经 − 180°)`。本轮按该口径在星历层新增
Spica 定义动态 ayanamsa 与整盘换算，不需要新星表、第三方数据或核心库
布局改动。

## 决定

1. 新增 `spica_ayanamsa_deg(provider, jd_tdb)`：调用既有
   `fixed_star_position(provider, FixedStar::Spica, jd_tdb)`（默认开启
   太阳引力偏折），返回 `normalize(Spica 视黄经 − 180°)`。因此 Spica 在
   目标时刻的恒星黄经恒为 180°（天秤 0°）。`jd_tdb` 须有限、provider
   失败或黄经非有限返回带 `spica ayanamsa` 上下文的错误。
2. 新增 `SpicaSiderealChart { Chart chart; double ayanamsa_deg;
   double ayanamsa_speed_deg_per_day; }` 与
   `spica_sidereal_chart(provider, chart)`：在
   `chart.request.jd_tdb` 求 ayanamsa，并按 `sidereal_chart`（ADR-0231）
   相同规则换算十曜视黄经、星座/度数、视黄经速度（减 ayanamsa 的 ±0.5 天
   中心差分速率并重设逆行）、上升/中天与十二宫宫头；黄纬、落宫、
   `Chart::orientation`、`ChartRequest`、`Chart::aspects` 保留；ayanamsa
   速度用 TDB ±0.5 天两次求值的 `remainder(diff, 360)`。
3. 输入 `Chart` 的 `request.options.sidereal.enabled` 必须为假（已标记
   恒星黄道时返回错误，避免重复扣除）；`Chart` 其他字段、黄经须有限；
   错误带 `spica sidereal chart` 上下文。成功结果不以
   `ChartOptions::sidereal` 标记 Spica 模式（核心 `SiderealOptions` 仍只
   表示 Fagan/Bradley 与 Lahiri），`enabled` 保持关闭；调用方不应把该
   结果再送入 `sidereal_chart`。本函数只读取 `Chart` 与 provider 的
   Spica 视位置，不修改传入 `Chart`、核心 `ayanamsa` 函数或 `Chart`
   布局。
4. 不新增枚举值到 `AyanamsaSystem`、不新增核心函数接受 provider、不改变
   `build_chart` 的恒星黄道分支；Spica 定义动态 ayanamsa 仅位于
   `qizheng_ephemeris` 目标（与固定恒星视位置同一目标），只链接
   `Qizheng::Core` 时不可用。

## 验证

- 真实 DE440s（`chart_jpl_test`）：
  - `spica_ayanamsa_deg` 与 `normalize(fixed_star_position(Spica).
    ecliptic_longitude_deg − 180°)` 在 1e-12° 内一致；Spica 视黄经减
    结果 ayanamsa 归一到 180°（1e-12°）；
  - `spica_sidereal_chart` 的 `ayanamsa_deg` 与独立调用一致，速度与
    TDB ±0.5 天两次调用之差（`remainder` 360°）一致（1e-12）；十曜黄经、
    星座/度数、速度（减 ayanamsa 速度）、逆行标志、黄纬与落宫、上升/
    中天与十二宫宫头、相位条数与既有构造一致；`request.options.sidereal.
    enabled` 保持关闭；
  - 错误路径：输入标记为恒星黄道、NaN 体黄经、NaN `jd_tdb`。
- 验证结果：三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接
  0 缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 调用方可在星历层使用 Spica 定义的动态 ayanamsa 与整盘恒星黄道化，
  与固定锚点体系和自定义锚点并列，无需第三方数据或新星表。
- 核心库 `ayanamsa_deg`/`sidereal_chart` 与 `ChartOptions` 不变，应用
  视图、LAP、盘种选择器未接入；Spica 模式的恒星黄道盘为独立结果类型，
  不以 `ChartOptions::sidereal` 记录。
- 依赖固定恒星表与 provider，因此不满足“纯核心库可用”。

## 来源与边界

- Spica 固定天秤 0° 的 Chitrapaksha 定义是公开的传统口径；本轮只按
  Spica 视黄经减 180° 自行实现，不复制任何第三方代码、表或输出；
- 固定恒星表沿用本仓库既有 BSC5 公开子集（来源、版本与许可见
  [THIRD-PARTY-GAP](../THIRD-PARTY-GAP.md) 与 `NOTICE.md`）；不新增
  数据或第三方资源；
- 视位置归约、岁差/章动、恒星黄经换算沿用 ADR-0192、ADR-0216、ADR-0231；
- 不改变恒星黄道应用视图、LAP 或盘种选择器，不改界面视觉。
