# ADR-0430：恒星黄道用户自定义 ayanamsa 锚点

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/ayanamsa_types.hpp` 新增
  `AyanamsaAnchor`；`include/qizheng/ayanamsa.hpp` 与
  `src/ayanamsa.cpp` 新增 `ayanamsa_deg(jd_tt, anchor, kind)`、
  `sidereal_longitude_deg(tropical, jd_tt, anchor, kind)` 与
  `tropical_longitude_deg(sidereal, jd_tt, anchor, kind)` 三个锚点重载，
  复用既有 P03 总进动黄经与 IAU 2000B 黄经章动；
  `tests/western_test.cpp` 与 `tests/chart_jpl_test.cpp` 增加桩盘/真实
  DE440s 验证；不修改既有系统重载、`Chart`、`ChartOptions`、星历、盘种、
  界面或 LAP
- 范围：`include/qizheng/ayanamsa_types.hpp`、`include/qizheng/ayanamsa.hpp`、
  `src/ayanamsa.cpp`、`tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0216](0216-ayanamsa-sidereal-zodiac.md) 的 Fagan/Bradley 与
  Lahiri 锚点、P03 传播与平/真 ayanamsa、[ADR-0231](0231-western-sidereal-chart.md)
  的 `sidereal_chart`，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md)
  第 25 域“其他 ayanamsa 体系、星位定义动态 ayanamsa 与用户自定义锚点
  未实现”

## 背景

`ayanamsa_deg`、`sidereal_longitude_deg`、`tropical_longitude_deg` 目前只
接受 `AyanamsaSystem::FaganBradley` 与 `AyanamsaSystem::Lahiri` 两个固定
锚点；调用方无法用自己的参考时刻与平 ayanamsa 值传播。缺口第 25 域明确
记“用户自定义锚点未实现”。P03 总进动黄经与 IAU 2000B 黄经章动已由
ADR-0216 引入，只需把锚点从固定枚举改为调用方给出，即可支持任意公开
来源的 ayanamsa 锚点而不新增数据表。

## 决定

1. `ayanamsa_types.hpp` 新增 `AyanamsaAnchor { double jd_tt = 2451545.0;
   double ayanamsa_deg = 0.0; }`：参考 TT 儒略日与参考时刻的平 ayanamsa
   （度）；两项都须有限，`ayanamsa_deg` 不限制到 [0,360)。
2. `ayanamsa.hpp` 新增三个重载（与系统枚举重载并存，不修改既有签名）：
   - `ayanamsa_deg(double jd_tt, const AyanamsaAnchor& anchor,
     AyanamsaKind kind)`；
   - `sidereal_longitude_deg(double tropical_longitude_deg, double jd_tt,
     const AyanamsaAnchor& anchor, AyanamsaKind kind)`；
   - `tropical_longitude_deg(double sidereal_longitude_deg, double jd_tt,
     const AyanamsaAnchor& anchor, AyanamsaKind kind)`。
3. 计算沿用同一传播模型：
   `normalize(anchor.ayanamsa_deg + P03(jd_tt) − P03(anchor.jd_tt) +
   (kind == True ? Δψ(jd_tt) : 0))`。锚点值视为参考时刻的**平** ayanamsa；
   `True` 只在目标日期加 IAU 2000B 黄经章动，不把锚点值当“真”值。
   恒星/热带换算分别为 `normalize(tropical − ayanamsa)` 与
   `normalize(sidereal + ayanamsa)`。
4. 校验：`jd_tt`、`anchor.jd_tt`、`anchor.ayanamsa_deg` 有限，`kind` 为
   已定义枚举值，否则返回带 `ayanamsa` 上下文的错误；黄经重载的输入
   黄经须有限，错误带 `sidereal longitude`/`tropical longitude` 上下文。
5. 不调用星历、不依赖 UT1/ΔT、不修改 `Chart`/`ChartOptions`/`sidereal_chart`；
   不新增枚举值、其他 ayanamsa 体系、星位定义动态 ayanamsa、界面或 LAP。

## 验证

- 桩盘（`tests/western_test.cpp`）：以 Lahiri 的 J2000 锚点
  `23°51′25″.53` 与 Fagan/Bradley 的 B1950 锚点 `24°02′31″.36` 构造
  `AyanamsaAnchor`，核对自定义重载的 Mean/True 值与系统重载逐位一致；
  任意锚点（J2000 取 12.5°）到 J2100 的自定义值等于 `12.5 + (Lahiri
  J2100 Mean − Lahiri J2000)`；自定义恒星/热带双向换算、回绕与往返；
  错误路径（NaN 锚点 TT、NaN 锚点值、非法 kind、NaN TT、NaN 黄经）。
- 真实 DE440s（`tests/chart_jpl_test.cpp`）：以 Lahiri 与 Fagan/Bradley
  锚点在本命 TT 求自定义 Mean/True，与系统重载差 ≤ 1e-12。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 调用方可按任意公开锚点（参考 TT + 平 ayanamsa）计算平/真 ayanamsa 与
  双向黄经换算；不改变既有系统重载结果与 `Chart` 恒星黄道化路径
  （仍只接受 Fagan/Bradley 与 Lahiri）。
- 其他 ayanamsa 体系、星位定义动态 ayanamsa、`ChartOptions` 自定义锚点
  与界面/LAP 开关仍未实现，留待后续里程碑。

## 来源与边界

- P03 总进动黄经、IAU 2000B 黄经章动、平/真判定与既有锚点来自
  [ADR-0216](0216-ayanamsa-sidereal-zodiac.md)；`sidereal_chart` 前提与
  边界见 [ADR-0231](0231-western-sidereal-chart.md)；
- 本轮不新增外部数据、星表或第三方资源，只新增公开数学关系的自定义
  锚点接口与测试。
