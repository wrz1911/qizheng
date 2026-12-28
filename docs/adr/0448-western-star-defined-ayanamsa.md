# ADR-0448：恒星黄道通用恒星定义动态 ayanamsa

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western_stars.hpp` 新增
  `star_ayanamsa_deg(provider, star, sidereal_longitude_deg, jd_tdb)`、
  `StarDefinedSiderealChart` 与
  `star_sidereal_chart(provider, star, sidereal_longitude_deg, chart)`；
  `src/ephemeris/western_stars.cpp` 以任意固定恒星的视黄经减指定星表黄经
  定义动态 ayanamsa，并仿照 `sidereal_chart`/Spica 盘换算十曜、上升/中天
  与宫头；`tests/chart_jpl_test.cpp` 增加真实 DE440s 验证；不修改 Spica
  特例、`AyanamsaSystem`/`SiderealOptions`、`Chart` 布局、固定恒星表、
  既有恒星 API、应用视图或 LAP
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增数据文件、星历、依赖或页面
- 承接：[ADR-0442](0442-western-spica-defined-ayanamsa.md) 的 Spica 定义
  动态 ayanamsa、[ADR-0192](0192-western-fixed-stars.md) 的固定恒星表与
  视位置、[ADR-0231](0231-western-sidereal-chart.md) 的整盘恒星黄道换算
  规则，以及缺口第 25 域“其他 ayanamsa 体系与星位定义动态 ayanamsa”

## 背景

ADR-0442 以固定恒星表的 Spica 定义动态 ayanamsa（`normalize(Spica 视
黄经 − 180°)`，Spica 恒星黄经恒为 180°），但只支持 Spica 这一个星位。
其他“以某星固定在某恒星黄经”的定义（如以其他亮星的黄经作为参考）无法由
现有入口表达。本仓库固定恒星表已有 60 颗星的统一视位置实现（自行、太阳
引力偏折、周年光行差、岁差与章动）；把 Spica 特例泛化为「任意固定恒星 +
指定星表黄经」，即可在不新增数据、不复制第三方体系表的前提下表达其他
星位定义黄道，同时保留既有 Spica API 语义。

## 决定

1. 新增 `star_ayanamsa_deg(provider, star, sidereal_longitude_deg,
   jd_tdb)`：要求 `star` 在 `FixedStar` 目录内、`jd_tdb` 与
   `sidereal_longitude_deg` 有限；调用既有
   `fixed_star_position(provider, star, jd_tdb)`，返回
   `normalize(star 视黄经 − sidereal_longitude_deg)`。因此该星在目标时刻
   的恒星黄经恒等于 `sidereal_longitude_deg`。错误带 `star ayanamsa`
   上下文。`star_ayanamsa_deg(provider, FixedStar::Spica, 180.0, jd_tdb)`
   与既有 `spica_ayanamsa_deg(provider, jd_tdb)` 数值一致（1e-12°）。
2. 新增 `StarDefinedSiderealChart { Chart chart;

   FixedStar star; double sidereal_longitude_deg; double ayanamsa_deg;
   double ayanamsa_speed_deg_per_day; }` 与
   `star_sidereal_chart(provider, star, sidereal_longitude_deg, chart)`：
   在 `chart.request.jd_tdb` 求 ayanamsa，并以与 `sidereal_chart` 相同
   规则换算十曜黄经、星座/度数、视黄经速度（减 ayanamsa 的 ±0.5 天中心
   差分速率并重设逆行）、上升/中天与十二宫宫头；黄纬、落宫、
   `Chart::orientation`、`ChartRequest` 与 `Chart::aspects` 保留，并回显
   `star` 与 `sidereal_longitude_deg`。
3. 输入 `Chart` 的 `request.options.sidereal.enabled` 必须为假；结果不
   以 `ChartOptions::sidereal` 标记该模式（`enabled` 保持关闭）；需要
   十曜黄经/速度、上升/中天与十二宫宫头有限；错误带
   `star sidereal chart` 上下文。只位于星历目标（与固定恒星视位置同一
   目标），只链接 `Qizheng::Core` 时不可用。
4. 不修改 `spica_ayanamsa_deg`/`spica_sidereal_chart`（保持既有 Spica API
   与错误前缀）、不新增 `AyanamsaSystem` 枚举、不新增 `ChartOptions`
   字段、不改变 `build_chart`、不新增星表数据；调用方用通用入口自行提供
   恒星与目标黄经。

## 验证

- 真实 DE440s（`chart_jpl_test`）：
  - `star_ayanamsa_deg(provider, Spica, 180, jd_tdb)` 与
    `spica_ayanamsa_deg(provider, jd_tdb)` 一致（1e-12°）；
    `star_sidereal_chart(provider, Spica, 180, chart)` 的 ayanamsa、速度、
    十曜黄经与速度、`request.options.sidereal.enabled=false` 与既有 Spica
    盘一致；Spica 视黄经减 ayanamsa 归一到 180°（1e-12°）；
  - 以 `Regulus` 与 `150°` 定义：`star_ayanamsa_deg` 等于
    `normalize(Regulus 视黄经 − 150°)`；Regulus 视黄经减结果 ayanamsa 归一到
    150°；整盘十曜、上升/中天与宫头按同一 ayanamsa 换算（1e-12°）；
    `star`/`sidereal_longitude_deg` 回显；
  - 错误路径：非法 `FixedStar`、NaN 指定黄经、NaN TDB、NaN 体黄经、
    已标记恒星黄道的 `Chart`。
- 验证结果：三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接
  0 缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 任意固定恒星 + 指定黄经可定义动态 ayanamsa 与整盘恒星黄道化，可表达
  Spica 之外的其他星位定义黄道；Spica 特例 API 不变。
- 核心 `ayanamsa` 函数、`SiderealOptions` 与应用/LAP 不变；通用入口仅
  星历层可用，仍依赖固定恒星表与 provider。
- 不提供内置的其他传统 ayanamsa 体系数值表；调用方按公开来源自行给出
  恒星与黄经定义。

## 来源与边界

- 星位定义 ayanamsa 的公式（恒星视黄经减定义黄经）与 Spica 特例沿用
  [ADR-0442](0442-western-spica-defined-ayanamsa.md)；
- 固定恒星表、视位置归约与整盘换算沿用
  [ADR-0192](0192-western-fixed-stars.md) 与
  [ADR-0231](0231-western-sidereal-chart.md)；
- 本轮不新增领域表、星历、数据或第三方资源，不改界面视觉。
