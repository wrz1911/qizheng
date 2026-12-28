# ADR-0484：西洋宫头参与黄经相位

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `HouseCuspAspect`、`HouseCuspAspectSet` 与
  `house_cusp_aspects(chart, orbs = {})`；`src/western.cpp` 实现；
  `tests/western_test.cpp` 与 `tests/chart_jpl_test.cpp` 增加测试；不修改
  `Chart`、`Chart::aspects`、既有相位/格局 API、盘种、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0156](0156-western-secondary-aspects.md) 的相位与容许度、
  [ADR-0482](0482-western-chart-point-aspects.md) 的角度参与相位、
  [ADR-0453](0453-western-house-cusp-phased-aspects.md) 的宫头之间入相
  出相，以及宫头参与格局所用的 `AspectPatternHouseMember` 22 点成员枚举

## 背景

`Chart::aspects` 与 `chart_point_aspects` 覆盖十曜及上升/中天；`house_cusp_phased_aspects`
只覆盖十二宫头彼此之间的入相/出相；缺少一个通用的“十曜与十二宫头”黄经
相位列表（如星体合宫头、宫头相位），宫头参与格局已使用 22 点
`AspectPatternHouseMember` 枚举。本轮补齐该相位查询，不额外把 `Chart::angles`
的上升/中天混入。

## 决定

1. 新增 `HouseCuspAspect`：`first`/`second`（`AspectPatternHouseMember`，
   与宫头参与格局相同的十曜 + 十二宫头 22 点枚举，按枚举顺序且
   `first < second`）、`kind`（`AspectKind`）、`exact_angle_deg`、
   `separation_deg`、`orb_deg`；`HouseCuspAspectSet` 保存回显的
   `aspect_orbs` 与按 `first`、`second` 升序排列的 `aspects`。
2. 新增 `house_cusp_aspects(chart, orbs = {})`：锚点为十曜（`kBodyOrder`）
   与十二宫头（`chart.houses.cusp_longitudes_deg` 第 1..12 宫），共 22 点；
   对每对 `first < second` 以 `orbs`（`AspectOrbs{}` 默认五个主相位，允许
   逐项覆盖，次相位字段显式启用后参与）调用 `match_aspect` 取最佳相位，
   每对至多一条，只按黄经最短角距匹配，不判断入相/出相。
3. 不额外加入 `Chart::angles` 的上升/中天（通常与第 1/10 宫头相同，但整宫
   制等宫制可能不同）。需要 `orbs` 各项有限且非负、十曜黄经与十二宫头
   有限；错误带 `house cusp aspects` 上下文。不读取 `Chart::aspects`、
   星体黄纬或速度、不调用星历、不修改 `Chart`。
4. 不含 `Chart::angles` 的上升/中天、恒星、月球虚点、中点、七赫尔墨斯点、
   入相/出相、其他时间键、页面或 LAP。
5. 测试在 `tests/western_test.cpp` 以桩盘核对星体-宫头/宫头-宫头相位、
   半六合开关、NaN 角度不影响、非法容许度/NaN 宫头/缺星体报错；
   `tests/chart_jpl_test.cpp` 以真实 DE440s 独立重算 22 点全部启用相位并
   核对体-体条数与宫头条目。

## 边界

非有限黄经、非法容许度、缺少十曜之一或宫头非有限时返回错误；本 API 不
写回 `Chart::aspects` 或 `house_cusp_phased_aspects`，不计算宫头速度/入相
出相，不提供盘面或 LAP 文本。

## 验证

- `tests/western_test.cpp`：桩盘核对 `太阳 0° 与第1宫头 0°` 合相、
  `太阳 0° 与第4宫头 90°` 刑相、`第1宫头 与第4宫头` 刑相、`第1宫头与
  第7宫头` 冲相；默认不匹配 `太阳与第12宫头` 半六合、启用
  `semi_sextile_deg = 2.0` 后匹配；`Chart::angles` 上升/中天为 NaN 时仍
  成功；`first < second` 顺序；负容许度/NaN 宫头/缺星体报错；
  `qizheng.western` 2.17 秒。
- `tests/chart_jpl_test.cpp`：真实 DE440s 独立重算十曜与十二宫头 22 点
  全部启用相位，逐条核对 `first`/`second`/`kind`/精确角/角距/容许度与
  顺序；体-体条数等于 `natal->aspects.size()`，宫头条目存在；负容许度与
  NaN 宫头报错；`qizheng.chart_jpl` 4.23 秒。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
