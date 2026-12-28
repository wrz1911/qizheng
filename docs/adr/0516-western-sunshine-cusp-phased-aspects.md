# ADR-0516：西洋 Sunshine 宫头入相/出相（provider 重载与固定恒星）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增带 provider
  重载 `house_cusp_phased_aspects(provider, chart, orbs = {})`；
  `src/western.cpp` 抽取共享内部模板辅助
  `house_cusp_phased_aspects_with`，无 provider 重载行为与错误文本不变，
  provider 重载只在 `SunshineTreindl` 时于 `jd_tdb ± 0.001` 天以 provider
  太阳视黄经/黄纬与该时刻真黄赤交角求太阳视赤纬并调用五参 `house_cusps`
  （其他宫制不调用 provider）；`src/ephemeris/western_stars.cpp` 的
  `fixed_star_cusp_phased_aspects` 在宫头速度重算中对 Sunshine 使用同一
  provider 太阳赤纬路径；`include/qizheng/western_stars.hpp` 更新文档；
  `tests/western_test.cpp` 与 `tests/chart_jpl_test.cpp` 增加测试；不改
  `Chart`、应用选择器、LAP、页面或既有宫制结果，组合盘参考地点仍对
  Sunshine 返回明确错误
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `include/qizheng/western_stars.hpp`、`src/ephemeris/western_stars.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改星历数据、
  依赖、页面或 LAP
- 承接：[ADR-0515](0515-western-sunshine-chart-integration.md)、
  [ADR-0453](0453-western-house-cusp-phased-aspects.md) 与
  [ADR-0292](0292-western-fixed-star-cusp-phased-aspects.md)

## 背景

ADR-0515 把 Sunshine 接入 `build_chart`，但两个宫头速度 API 仍使用四参
`house_cusps`：`house_cusp_phased_aspects` 不持有 provider，遇到
Sunshine 会报错；`fixed_star_cusp_phased_aspects` 持有 provider，却仍只
用四参重算 ±0.001 天的宫头。本轮补齐这两处，使 Sunshine 的宫头入相/出相
与固定恒星宫头相位可用，同时保证其他宫制不增加星历调用、既有结果与错误
文本不变。

## 决定

1. `house_cusp_phased_aspects` 新增带 provider 重载；原无 provider 重载
   保留，继续对 Sunshine 报错。两者共享内部模板
   `house_cusp_phased_aspects_with`，校验、错误上下文与排序规则不变。
2. provider 重载只在 `house_system == SunshineTreindl` 时调用
   `sun_declination_for_chart(provider, jd_tdb ± 0.001,
   orientation->true_obliquity_deg)` 求太阳视赤纬，再调用五参
   `house_cusps`；其他宫制不调用 provider，结果与错误文本与无 provider
   重载一致。
3. `fixed_star_cusp_phased_aspects` 的宫头速度重算对 Sunshine 使用
   `src/ephemeris/western_stars.cpp` 内部
   `sun_declination_for_cusps(provider, jd_tdb ± 0.001, ε)` 与五参
   `house_cusps`；其他宫制保持四参调用。
4. 宫头速度中心差分包含太阳视赤纬随时间的变化（与库内其他宫制完整重算
   的口径一致）；Swiss Ephemeris 的 Sunshine 速度说明中保持太阳赤纬固定，
   因此两者的宫头速度可能略有不同，仅作实现口径说明。
5. 组合盘参考地点（以及任何仍只用四参 `house_cusps` 重算宫头且无
   provider 的路径）对 Sunshine 返回明确错误，不静默回退；本轮不为合成
   参考地点选择太阳赤纬。
6. 应用 `--house-system`、LAP、页面不变；不修改 `Chart`、`ChartOptions`
   或既有宫制结果。

## 验证

- `tests/western_test.cpp` 桩 provider：
  - 无 provider 重载对 Sunshine 盘报错；带 provider 重载成功，逐条核对
    `application` 与“用 provider 太阳位置在 `jd_tdb ± 0.001` 天求赤纬后
    调用五参 `house_cusps` 的独立宫头速度”一致；
  - 非 Sunshine（Placidus）盘带 provider（即使 provider Sun 失败）与无
    provider 重载的 aspects 完全一致（字段 1e-12、枚举相等），说明未增加
    provider 调用；
  - provider Sun 失败对 Sunshine 盘返回带 `sun declination` 上下文的错误。
- `tests/chart_jpl_test.cpp` 真实 DE440s（kJd、北京）：Sunshine 盘的
  `fixed_star_cusp_phased_aspects` 成功且非空；首条相位 `application` 与
  独立计算的恒星速度（`fixed_star_position` 的 ±0.5 天中心差分）和
  ±0.001 天五参宫头速度一致。
- 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.18 秒、
  `qizheng.chart_jpl` 4.39 秒、`qizheng.app` 8.59 秒）；文档相对链接
  6512 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
- 兼容性：无 provider 重载与 `fixed_star_cusp_phased_aspects` 对其他宫制
  的行为不变；新增 provider 重载是追加符号；只有 Sunshine 路径增加星历调用。
