# ADR-0512：命名动态 ayanamsa 统一入口与整盘换算

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western_stars.hpp` 新增
  `NamedDynamicAyanamsa` 枚举（12 值）、`named_dynamic_ayanamsa_name`、
  `named_dynamic_ayanamsa_deg(provider, ayanamsa, jd_tdb)`、
  `NamedDynamicSiderealChart` 与
  `named_dynamic_sidereal_chart(provider, chart, ayanamsa)`；
  `src/ephemeris/western_stars.cpp` 实现分发与共享整盘换算辅助
  `convert_sidereal_chart`（`spica_sidereal_chart` 与
  `star_sidereal_chart` 的内部换算同时改用该辅助，行为与错误文本不变）；
  `tests/chart_jpl_test.cpp` 增加测试；不改 `AyanamsaSystem`、核心
  `ayanamsa` 函数、`Chart`、公开 60 颗固定恒星目录、应用视图/LAP 或页面
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增星历、公开数据表、依赖或页面
- 承接：[ADR-0507](0507-western-named-true-ayanamsas.md)、
  [ADR-0508](0508-western-true-revati-pushya-ayanamsas.md)、
  [ADR-0509](0509-western-galactic-center-ayanamsas.md)、
  [ADR-0510](0510-western-galactic-equator-ayanamsas.md) 与
  [ADR-0511](0511-western-ayanamsa-final-three.md) 的 12 个命名动态
  ayanamsa 函数，以及 [ADR-0442](0442-western-spica-defined-ayanamsa.md)、
  [ADR-0448](0448-western-star-defined-ayanamsa.md) 的整盘换算模式

## 背景

前几轮已为 Swiss 公开表 0–46 号的 47 个预定义体系提供领域入口，其中静态
35 个在 `AyanamsaSystem`，动态 12 个为独立的命名函数（True
Citra/Revati/Pushya/Mula/Sheoran；银心 0 Sag/0 Cap/Gil Brand/Dhruva；
银道面 IAU 1958/2010 银极/mid-Mula）。调用方若要对动态体系做完整恒星盘
换算，需自行拼接函数并重复 `star_sidereal_chart` 的换算流程。本轮提供
统一的命名动态枚举、名称、求值与整盘换算入口。

## 决定

1. 新增 `NamedDynamicAyanamsa`（12 值，顺序：True Citra、True Revati、
   True Pushya、True Mula、True Sheoran、Galactic Center 0 Sagittarius、
   Galactic Center 0 Capricorn、Galactic Center (Gil Brand)、Dhruva
   Galactic Center、Galactic Equator IAU 1958、Galactic Equator、
   Galactic Equator mid-Mula）；`named_dynamic_ayanamsa_name` 返回对应
   显示名（枚举顺序与名称一一对应）。
2. `named_dynamic_ayanamsa_deg(provider, ayanamsa, jd_tdb)` 转发到对应
   独立函数（保留其错误上下文）；未知枚举返回
   `named dynamic ayanamsa: invalid ayanamsa`。
3. `named_dynamic_sidereal_chart(provider, chart, ayanamsa)`：在
   `chart.request.jd_tdb` 求 ayanamsa，并以 TDB ±0.5 天中心差分求速率；
   按既有恒星黄道规则换算十曜黄经/星座/度数/视黄经速度/逆行、上升/中天
   与十二宫宫头；`request.options.sidereal` 保持关闭（不写入
   `ChartOptions::sidereal`），黄纬、落宫、`Chart::orientation` 与
   `Chart::aspects` 不变；输入已标记恒星黄道、jd_tdb 非有限、星位失败、
   十曜黄经/速度、上升/中天或宫头非有限时返回错误，错误带
   `named dynamic sidereal chart` 上下文。
4. 内部提取 `convert_sidereal_chart(chart, ayanamsa, speed, context)` 供
   `spica_sidereal_chart`、`star_sidereal_chart` 与新入口共用；既有两函数
   的换算结果与错误文本不变（原有测试通过）。
5. 不修改 `AyanamsaSystem`、核心 `ayanamsa` 函数、`Chart` 或公开星表；
   未接入应用或 LAP（后续可在应用层增加 `--dynamic-ayanamsa` 与只读
   状态）。

## 边界

不新增命名动态体系的算法（转发既有 12 个函数）；不把动态体系写入
`ChartOptions::sidereal`（仍由静态 `AyanamsaSystem` 或自定义锚点表达）；
不实现整盘换算的 `sidereal_chart` 枚举重载。

## 验证

- `tests/chart_jpl_test.cpp` 真实 DE440s：对 12 个枚举逐一核对
  `named_dynamic_ayanamsa_deg` 与对应独立函数逐位一致（1e-12）、名称为空
  检查与两个代表名（`True Citra`、`Galactic Equator mid-Mula`）；
  `named_dynamic_sidereal_chart` 的 ayanamsa、TDB ±0.5 天速度、十曜黄经/
  速度/逆行/星座、上升/中天与十二宫头与独立换算一致（1e-12），
  `request.options.sidereal.enabled=false`、`aspects` 条数不变；非法枚举、
  NaN TDB、NaN 体黄经与已标记输入报错；`qizheng.chart_jpl` 4.34 秒通过。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过；LAP 冒烟通过。
