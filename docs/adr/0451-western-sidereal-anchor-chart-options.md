# ADR-0451：恒星黄道自定义锚点接入 SiderealOptions 与 Chart 构建

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 的
  `SiderealOptions` 追加 `std::optional<AyanamsaAnchor> anchor`；
  `include/qizheng/ayanamsa.hpp` 新增 `AnchoredSiderealChart` 与
  `sidereal_chart(chart, anchor, kind)` 重载；`src/ayanamsa.cpp` 实现锚点
  重载；`src/western.cpp` 的 `build_chart` 恒星分支在有锚点时优先使用锚点
  重载；`tests/western_test.cpp` 增加桩盘/构建验证；不修改既有
  `sidereal_chart(chart, system, kind)`、`SiderealChart`、`Chart` 布局、
  `AyanamsaSystem`、应用或 LAP
- 范围：`include/qizheng/western.hpp`、`include/qizheng/ayanamsa.hpp`、
  `src/ayanamsa.cpp`、`src/western.cpp`、`tests/western_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0430](0430-ayanamsa-custom-anchor.md) 的 `AyanamsaAnchor` 与
  三个锚点重载、[ADR-0216](0216-ayanamsa-sidereal-zodiac.md) 的 ayanamsa、
  [ADR-0231](0231-western-sidereal-chart.md) 的整盘换算规则与
  [ADR-0232](0232-western-chart-options-sidereal-mode.md) 的
  `ChartOptions::sidereal`，以及缺口第 25 域“自定义锚点未接入
  `ChartOptions`”

## 背景

ADR-0430 提供用户自定义 ayanamsa 锚点（`AyanamsaAnchor{jd_tt,
ayanamsa_deg}`）与 `ayanamsa_deg`/`sidereal_longitude_deg`/
`tropical_longitude_deg` 锚点重载，但 `ChartOptions::sidereal`
（`SiderealOptions`）只有 `system`/`kind`，自定义锚点无法进入
`build_chart`，应用视图也无法请求。本轮把自定义锚点接入
`SiderealOptions` 与 `build_chart`，并提供整盘锚点重载，补充该缺口；
不改内置 Fagan/Bradley、Lahiri 与默认热带行为。

## 决定

1. `SiderealOptions` 追加 `std::optional<AyanamsaAnchor> anchor`
   （默认空）。`enabled=true` 且 `anchor` 有值时优先使用锚点重载；`kind`
   仍生效；`system` 保留输入值但被锚点覆盖；`enabled=false` 时忽略
   `anchor`（不验证、返回热带盘，保持既有行为）。
2. 新增 `AnchoredSiderealChart { Chart chart; AyanamsaAnchor anchor;
   AyanamsaKind kind; double ayanamsa_deg;
   double ayanamsa_speed_deg_per_day; }` 与
   `sidereal_chart(chart, anchor, kind)` 重载：以
   `ayanamsa_deg(jd_tt, anchor, kind)` 求偏移（TT ±0.5 天中心差分速度），
   按既有 `sidereal_chart` 相同规则换算十曜黄经/星座/速度、上升/中天与
   十二宫宫头；黄纬、落宫、`Chart::orientation`、`ChartRequest` 其他字段
   与 `Chart::aspects` 保留；结果
   `chart.request.options.sidereal` 置 `enabled=true`、`kind=kind`、
   `anchor=anchor`（`system` 保留输入值）。
3. `build_chart` 的恒星分支：若 `request.options.sidereal.anchor` 有值，
   调用 `sidereal_chart(tropical, *anchor, kind)` 并返回其 `chart`；否则
   保持现有 `sidereal_chart(tropical, system, kind)` 路径与
   `build chart sidereal` 错误上下文。不改变默认热带与内置体系结果。
4. 锚点重载与既有 system 重载相同校验：`jd_tt` 有限、输入未标记恒星
   黄道、锚点两项有限且 `kind` 合法、十曜黄经/速度、上升/中天与宫头有限；
   错误带 `sidereal chart` 上下文；不调用星历、不修改传入 `Chart`。

## 验证

- 桩盘（`western_test`，与既有 Lahiri/Mean 测试盘相同）：
  - 用 Lahiri 锚点值构造 `AyanamsaAnchor{J2000, 23°51′25″.53}` 调用锚点
    重载，与 `sidereal_chart(source, Lahiri, Mean)` 的 ayanamsa、速度、
    十曜黄经/逆行、上升/中天等一致（1e-12）；`anchor`/`kind` 回显与
    `chart.request.options.sidereal.anchor` 记录正确；NaN 锚点值、已标记
    恒星输入报错；
  - `build_chart` 带 `options.sidereal = {enabled=true, anchor=…}` 与直接
    调用锚点重载的结果一致（十曜黄经、上升、相位条数）；回显 anchor；
    `enabled=false` 且保留 anchor 时仍返回热带盘（与无恒星选项的 `chart`
    一致）。
- 验证结果：三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接
  0 缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 调用方可在 `ChartOptions::sidereal.anchor` 指定自定义锚点，经
  `build_chart` 直接得到锚点定义的恒星盘；`SiderealOptions` 默认空时所有
  既有行为不变。
- `SiderealChart` 与内置 `system` 枚举不变；锚点结果用新
  `AnchoredSiderealChart` 表示。应用视图、LAP、启动参数或盘面未接入锚点
  模式（页面视觉留待人工配合）。
- 自定义锚点在公共 `SiderealOptions` 中增加字段，属源兼容的聚合追加；
  `enabled=false` 时不验证锚点。

## 来源与边界

- 锚点定义与传播公式沿用
  [ADR-0430](0430-ayanamsa-custom-anchor.md)；
- 整盘换算规则沿用
  [ADR-0231](0231-western-sidereal-chart.md)，构建入口沿用
  [ADR-0232](0232-western-chart-options-sidereal-mode.md)；
- 本轮不新增领域算法表、星历、数据或第三方资源，不改界面视觉。
