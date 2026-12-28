# ADR-0507：西洋恒星黄道命名动态 ayanamsa（真 Citra 与真 Mula）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western_stars.hpp` 新增
  `true_citra_ayanamsa_deg(provider, jd_tdb)` 与
  `true_mula_ayanamsa_deg(provider, jd_tdb)`；
  `src/ephemeris/western_stars.cpp` 实现；`tests/chart_jpl_test.cpp` 增加
  真实 DE440s 测试；不改 `AyanamsaSystem`、核心 `ayanamsa` 函数、`Chart`、
  应用视图/LAP 格式、页面或盘种
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`docs/APP.md`、
  `docs/LAP.md`、`README.md`、`AGENTS.md`；不新增星历、数据文件、依赖或
  页面
- 承接：[ADR-0442](0442-western-spica-defined-ayanamsa.md) 的 Spica 特例、
  [ADR-0448](0448-western-star-defined-ayanamsa.md) 的通用恒星定义
  （`star_ayanamsa_deg`/`star_sidereal_chart`）、
  [ADR-0449](0449-app-star-defined-sidereal-view.md) 与
  [ADR-0450](0450-app-star-defined-ayanamsa-option-lap-state.md) 的参数化
  应用视图/启动选项/只读 LAP 状态

## 背景

ADR-0448 已提供任意固定恒星的动态 ayanamsa（`normalize(star 视黄经 −
指定恒星黄经)`），Spica 另有专门入口。Swiss Ephemeris 公开文档还列出
“True Citra（Spica 恰在天秤 0° = 180°）”与 “True Mula（K. Chandra Hari）：
Mula（λ Scorpionis）位于射手 0° = 240°”两个命名动态口径。本库固定恒星
目录（BSC5 子集）已含 Spica 与 Shaula（λ Sco），因此无需新增星表数据即可
按既有视位置链给出命名入口。True Revati（ζ Psc 在双鱼 29°50′）与
True Pushya（δ Cnc 在巨蟹 16°）需要先在固定星表中补入 ζ Psc 与 δ Cnc，
不在本轮范围。

## 决定

1. 新增 `true_citra_ayanamsa_deg(provider, jd_tdb)`：
   `normalize(Spica 视黄经 − 180°)`，使 Spica 的恒星黄经恒为 180°；
   与 `spica_ayanamsa_deg` 等价。
2. 新增 `true_mula_ayanamsa_deg(provider, jd_tdb)`：
   `normalize(Shaula 视黄经 − 240°)`，使 Shaula 的恒星黄经恒为 240°；
   与 `star_ayanamsa_deg(provider, FixedStar::Shaula, 240.0, jd_tdb)`
   等价。视黄经由 `fixed_star_position` 给出，含自行、太阳引力偏折、
   周年光行差、岁差与章动，因此随星位逐日变化。
3. 两个函数要求 `jd_tdb` 有限且 `fixed_star_position` 成功；错误分别带
   `true citra ayanamsa` 与 `true mula ayanamsa` 上下文；不调用
   `ChartOptions::sidereal`、不修改 `Chart`、不新增应用视图或 LAP 状态。
4. 整盘换算沿用通用入口：`star_sidereal_chart(provider,
   FixedStar::Spica, 180.0, chart)` 与 `star_sidereal_chart(provider,
   FixedStar::Shaula, 240.0, chart)`；应用沿用
   `--star-defined-ayanamsa Spica:180` / `Shaula:240` 与只读
   `state.star_defined_sidereal_chart`（格式不变）。

## 边界

不新增 True Revati/True Pushya（缺星表项；需先补 ζ Psc 与 δ Cnc，属另行
里程碑）；不实现 Galactic Center/Equator 等需银心/银极数据的体系；
`AyanamsaSystem` 的静态锚点枚举与核心 `ayanamsa` 函数保持不变。

## 验证

- `tests/chart_jpl_test.cpp` 真实 DE440s：真 Citra 与 `spica_ayanamsa_deg`
  逐位一致（1e-12）；真 Mula 等于 `normalize(Shaula 视黄经 − 240°)`、
  与 `star_ayanamsa_deg(...Shaula, 240°)` 及 `star_sidereal_chart` 的
  ayanamsa 一致、Shaula 恒星黄经为 240°、速度与 TDB ±0.5 天中心差分一致、
  整盘未标记恒星黄道；错误路径覆盖 NaN TDB；`qizheng.chart_jpl` 4.32 秒
  通过。
- 真实 LAP：`--star-defined-ayanamsa Shaula:240` 启动 8.00 秒，摘要
  `恒星黄道 · Shaula 定义 240.000° · 黄经偏移 24.943° · 12 锚点`，首条
  `太阳 本命 238.922° 恒星 213.979°`，12 条锚点完整。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
