# ADR-0482：西洋角度参与黄经相位

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `ChartPointAspect`、`ChartPointAspectSet` 与
  `chart_point_aspects(chart, orbs = {})`；`src/western.cpp` 实现；
  `tests/western_test.cpp` 与 `tests/chart_jpl_test.cpp` 增加测试；不修改
  `Chart`、`Chart::aspects`、既有相位/格局 API、盘种、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0156](0156-western-secondary-aspects.md) 的相位与容许度、
  [ADR-0200](0200-western-phased-aspects-body-orbs.md) 的星体容许度/入相
  出相，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 中“相位只看星体
  黄经，不含上升/中天/宫头”的缺口

## 背景

`Chart::aspects` 与 `phased_aspects` 只处理十曜黄经；相位格局已有含
上升/中天的 12 点参与（`aspect_patterns_with_angles`），但缺少一个通用的
“十曜、上升与中天之间全部黄经相位”列表 API。`collect_point_longitudes`
已提供这 12 个 `ChartPoint` 的黄经收集；本轮沿用 `match_aspect` 与
`AspectOrbs` 的匹配规则补齐该相位查询。

## 决定

1. 新增 `ChartPointAspect`：`first`/`second`（`ChartPoint`，按枚举顺序
   且 `first < second`）、`kind`（`AspectKind`）、`exact_angle_deg`、
   `separation_deg`、`orb_deg`；`ChartPointAspectSet` 保存回显的
   `aspect_orbs` 与按 `first`、`second` 升序排列的 `aspects`。
2. 新增 `chart_point_aspects(chart, orbs = {})`：对每对 `first < second`
   的 12 个锚点（十曜 `kBodyOrder`、上升、中天），以 `orbs`
   （`AspectOrbs{}` 默认五个主相位，允许逐项覆盖，次相位字段显式启用后
   参与）调用 `match_aspect` 取最佳相位；每对至多一条，只按黄经最短角距
   匹配，不判断入相/出相。
3. 需要 `orbs` 各项有限且非负、十曜黄经及上升/中天黄经有限；错误带
   `chart point aspects` 上下文。不读取 `Chart::aspects`、星体黄纬或速度，
   不调用星历、不修改 `Chart`。
4. 不含十二宫头（上升/中天之外的其余宫头）、恒星、月球虚点、中点、
   七赫尔墨斯点、入相/出相、其他时间键、页面或 LAP。
5. 测试在 `tests/western_test.cpp` 以桩盘核对角度参与、对映/次相位开关
   与错误路径；`tests/chart_jpl_test.cpp` 以真实 DE440s 独立重算 12 个锚点
   的全部相位并核对体-体条数与角度条目。

## 边界

非有限黄经、非法容许度、缺少十曜之一或上升/中天非有限时返回错误；
本 API 不写回 `Chart::aspects` 或 `phased_aspects`，不计算十二宫头其余
宫头之间的相位，也不提供盘面或 LAP 文本。

## 验证

- `tests/western_test.cpp`：桩盘核对 `太阳 0° 与上升 90°`、`太阳 0° 与
  中天 270°` 的刑相，上升与中天冲相，默认不匹配半六合、启用
  `semi_sextile_deg` 后匹配 `月亮 60° 与上升 90°`，`first < second` 顺序、
  角度条目存在、负容许度/NaN 上升/缺少星体报错；`qizheng.western` 2.17 秒。
- `tests/chart_jpl_test.cpp`：真实 DE440s 独立重算 12 个锚点（十曜、上升、
  中天）的全部启用相位，逐条核对 `first`/`second`/`kind`/精确角/角距/
  容许度与顺序；体-体条数等于 `natal->aspects.size()`，角度条目存在；
  负容许度与 NaN 中天报错；`qizheng.chart_jpl` 4.24 秒。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
