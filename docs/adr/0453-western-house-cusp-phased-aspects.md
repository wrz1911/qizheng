# ADR-0453：西洋十二宫头之间的入相/出相相位

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `HouseCuspPhasedAspect`、`HouseCuspPhasedAspectSet` 与
  `house_cusp_phased_aspects(chart, orbs = {})`；`src/western.cpp` 以
  `earth_orientation` 与 `house_cusps` 在 UT1/TT ±0.001 天重算宫头求速度
  （恒星黄道时减 ayanamsa 速度、`anchor` 优先），对 66 对宫头做
  `match_aspect` 与 `aspect_application`；`tests/western_test.cpp` 与
  `tests/chart_jpl_test.cpp` 增加桩盘/真实 DE440s 验证；不修改既有
  `phased_aspects`、`fixed_star_cusp_phased_aspects`、`Chart`、星历、
  盘种、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、数据
  文件、依赖或页面
- 承接：[ADR-0200](0200-western-phased-aspects-body-orbs.md) 的入相/出相
  判定与容许度校验、[ADR-0292](0292-western-fixed-star-cusp-phased-aspects.md)
  的宫头速度求法、[ADR-0155](0155-western-house-systems-extension.md) 的宫制、
  [ADR-0430](0430-ayanamsa-custom-anchor.md) 与
  [ADR-0451](0451-western-sidereal-anchor-chart-options.md) 的 ayanamsa
  锚点，以及恒星条目的“宫头之间入相出相未实现”

## 背景

已有 `phased_aspects`（十曜之间，按星体速度判入相/出相）与
`fixed_star_cusp_phased_aspects`（恒星与十二宫头，按宫头速度判入相/出相），
但十二宫头彼此之间没有入相/出相 API；AGENTS 总述也记恒星条目“不含宫头
之间入相出相”。宫头速度可由 `earth_orientation` + `house_cusps` 在相邻
时刻重算得到（已有恒星—宫头实现采用 ±0.001 天中心差分）。本轮补充
宫头之间的独立领域 API，不依赖星历 provider，不改变既有相位 API。

## 决定

1. 新增 `HouseCuspPhasedAspect`（`first`/`second` 宫头 1..12、
   `kind`、`exact_angle_deg`、`separation_deg`、`orb_deg`、
   `application`）与 `HouseCuspPhasedAspectSet`（`aspect_orbs`、
   `aspects`）；新增 `house_cusp_phased_aspects(chart, orbs = {})`。
2. 对每对 `first < second`（1..12）宫头，以 `orbs`（`AspectOrbs`，默认
   五主相位、容许度逐项覆盖）调用 `match_aspect` 取最佳相位；每对至多
   一条；结果按 `first`、`second` 升序排列。
3. 宫头黄经取 `chart.houses.cusp_longitudes_deg[0..11]`；宫头速度用
   `chart.request.jd_ut1 ± 0.001` 天与 `jd_tt ± 0.001` 天调用
   `earth_orientation`、地方视恒星时、`house_cusps`（本命 `house_system`、
   地点、真黄赤交角）重算，取中心差分（`remainder(..., 360) / 0.002`）。
   若 `chart.request.options.sidereal.enabled`，再减去所用 ayanamsa 的
   ±0.001 天速率（`anchor` 有值时用锚点，否则 `system`/`kind`）。
4. 以 `aspect_core::aspect_application` 按两宫头黄经与速度判定
   `Applying`/`Separating`/`Neither`；误差/速度为零或相等时为 `Neither`。
   校验 `AspectOrbs`、UT1/TT 有限、地点经度有限且纬度在 `(-90, 90)`、
   十二宫头有限、宫制合法；错误带 `house cusp phased aspects` 上下文；
   不读取 `Chart::aspects`、不调用星历、不修改 `Chart`；不包含星体/
   恒星与宫头相位、次相位、其他时间键、盘面或 LAP。

## 验证

- 桩盘（`western_test`，J2000、地点 0/0、由 `house_cusps` 算出的 Placidus
  宫头）：核对结果成员 1..12、`first < second`、按对升序且无重复对、
  `exact_angle_deg` 属五主相位、`orb_deg = |separation_deg −
  exact_angle_deg|`（1e-9）、`application` 为三值之一；自定义
  `conjunction_deg=30` 可调用；负刑容许度、NaN 宫头、非法纬度、NaN UT1、
  非法宫制报错；`sidereal.enabled=true`（Lahiri）与相同值的
  `SiderealOptions::anchor` 模式结果一致（条数、成员、相位、入相/出相与
  角距）。
- 真实 DE440s（`chart_jpl_test`）：核对 `house_cusp_phased_aspects(*natal)`
  成员合法、按对无重复、`orb_deg = |separation_deg − exact_angle_deg|`。
- 验证结果：三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接
  0 缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 十二宫头之间的入相/出相相位有独立领域 API，可与既有十曜/恒星入相出相
  并列；既有 `phased_aspects`、恒星—宫头 API 与 `Chart` 不变。
- 未接入 `Chart`、应用视图、只读 LAP、页面或盘面；图形展示留待人工配合。
- 宫头速度依赖地球定向与 `house_cusps`，不依赖星历 provider；所需宫制
  必须支持该时刻（现有宫制遇极区/退化时会返回错误）。

## 来源与边界

- 相位匹配、容许度与入相/出相判定沿用
  [ADR-0200](0200-western-phased-aspects-body-orbs.md) 及本仓库
  `aspect_core`；
- 宫头速度中心差分与宫头重算方式沿用
  [ADR-0292](0292-western-fixed-star-cusp-phased-aspects.md)；
- ayanamsa 速度/锚点处理沿用 [ADR-0430](0430-ayanamsa-custom-anchor.md)
  与 [ADR-0451](0451-western-sidereal-anchor-chart-options.md)；
- 本轮不新增领域表、星历、数据或第三方资源，不改界面视觉。
