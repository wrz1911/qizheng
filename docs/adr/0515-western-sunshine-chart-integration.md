# ADR-0515：西洋 Sunshine 宫制接入 build_chart（自动求太阳视赤纬）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`src/western.cpp` 新增内部辅助
  `sun_declination_for_chart(provider, jd_tdb, true_obliquity_deg)`，以
  `provider.apparent_geocentric_ecliptic(Body::Sun, jd_tdb)` 的视黄经/黄纬
  与真黄赤交角按 `δ = asin(sinβ cosε + cosβ sinε sinλ)` 求太阳视赤纬；
  `build_chart` 在 `request.options.house_system ==
  HouseSystem::SunshineTreindl` 时调用五参 `house_cusps` 传入该赤纬，
  其他宫制仍走四参且不增加星历调用；`include/qizheng/western.hpp` 更新
  `build_chart` 文档；`tests/western_test.cpp` 增加桩测试，
  `tests/chart_jpl_test.cpp` 增加真实 DE440s 测试；不改 `Chart` 布局、
  `ChartOptions`、应用、LAP、页面或既有宫制行为
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增公开 API、
  星历、数据文件、依赖或页面
- 承接：[ADR-0514](0514-western-sunshine-treindl-house-system.md) 与
  [ADR-0232](0232-western-chart-options-sidereal-mode.md)

## 背景

ADR-0514 给出 Sunshine（Treindl）的五参 `house_cusps` 与领域几何，但
`build_chart` 仍调用四参 `house_cusps`，所以把 `ChartOptions::house_system`
设为 `SunshineTreindl` 会直接得到“需要太阳赤纬”的错误。Sunshine 只多需要
一个太阳视赤纬，而 `build_chart` 已持有 `EphemerisProvider`，可以在不改变
其他宫制调用路径的前提下补齐：以 provider 的太阳视黄经/黄纬和建盘时的
真黄赤交角换算赤纬，再调用五参重载。

## 决定

1. 新增内部辅助 `sun_declination_for_chart(provider, jd_tdb,
   true_obliquity_deg)`：
   - 调用 `provider.apparent_geocentric_ecliptic(Body::Sun, jd_tdb)`；
   - 要求太阳视黄经与黄纬有限、真黄赤交角在 (0, 90)；
   - 以 `δ = asin(sinβ cosε + cosβ sinε sinλ)` 求并返回太阳视赤纬；
   - 错误带 `sun declination:` 前缀，由 `build_chart` 包装为
     `houses: sun declination:`；不静默回退到其他宫制或忽略太阳赤纬。
2. `build_chart` 仅当 `request.options.house_system ==
   HouseSystem::SunshineTreindl` 时调用上述辅助并走五参 `house_cusps`；
   其他宫制保持原四参调用，不增加星历调用，行为与错误文本不变。
3. 因所有透传 `ChartOptions` 并调用 `build_chart` 的盘构建（重置盘、
   流年、返照、推运等）自动获得该能力；但 `house_cusp_phased_aspects`
   （无 provider）、`fixed_star_cusp_phased_aspects` 与组合盘参考地点仍
   以四参重算宫头，遇到 Sunshine 返回明确错误，不静默回退；本轮不增加
   这些函数的 provider 参数或新重载。
4. 应用 `--house-system`、LAP、页面保持只提供 Placidus/整宫制；不改变
   `Chart`、`ChartOptions`、既有宫制结果或视觉。

## 验证

- `tests/western_test.cpp` 桩 provider：
  - `build_chart`（北京，宫制 `SunshineTreindl`）成功，逐项核对 12 宫头
    与“由 provider 太阳视位置与真黄赤交角求赤纬后直接调用五参
    `house_cusps`”一致（1e-9°）；
  - Sun 失败与 Sun 黄经非有限均返回 `houses: sun declination:` 错误；
  - `house_cusp_phased_aspects` 对 Sunshine 盘返回带
    `sunshine house cusps require solar declination` 的上下文错误。
- `tests/chart_jpl_test.cpp` 真实 DE440s（kJd = 2461000.5、北京）：
  - `build_chart` 的 Sunshine 盘太阳视赤纬 `-19.917688722°`，对 Swiss
    Ephemeris 2.10.03 `swe_calc(kJd, SE_SUN,
    SEFLG_SWIEPH|SEFLG_EQUATORIAL)` 的 `-19.917688698°` 差约 2.4e-8°
    （阈值 1e-7°）；
  - 盘宫头与直接五参 `house_cusps` 一致（1e-12°）。
- 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.17 秒、
  `qizheng.chart_jpl` 4.31 秒、`qizheng.app` 8.58 秒）；文档相对链接
  6502 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
- 兼容性：仅 `SunshineTreindl` 的建盘路径新增一次 provider 太阳视位置
  调用；既有宫制不增加星历调用；`Chart`、`ChartOptions`、应用/LAP 未变。
