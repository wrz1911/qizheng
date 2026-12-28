# ADR-0495：西洋月球虚点参与黄经相位

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `LunarPointAspect`、`LunarPointAspectSet` 与
  `lunar_point_aspects(provider, chart, node_model, orbs = {})`；
  `src/western.cpp` 实现；`tests/western_test.cpp` 与
  `tests/chart_jpl_test.cpp` 增加测试；不改 `Chart`、`Chart::aspects`、既有
  相位/格局 API、盘种、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、数据
  文件、依赖或页面
- 承接：[ADR-0158](0158-western-lunar-points.md)/[ADR-0220](0220-western-true-lilith-and-perigee.md)
  的月球虚点位置、[ADR-0297](0297-western-aspect-patterns-with-lunar-points.md)
  的虚点参与格局（共用 `AspectPatternMember` 16 点枚举）、
  [ADR-0484](0484-western-house-cusp-aspects.md) 的宫头黄经相位（同样的
  “逐对取最佳相位”模式），以及 [ADR-0156](0156-western-secondary-aspects.md)
  的相位与容许度

## 背景

`Chart::aspects` 只看星体；`chart_point_aspects`（十曜、上升与中天 12 点）
与 `house_cusp_aspects`（十曜与十二宫头 22 点）均不含月球虚点；状态与
缺口清单仍列“月球虚点等参与相位”未做。虚点参与格局已使用 16 点
`AspectPatternMember`（十曜 + 六月球虚点：北交点、南交点、平莉莉丝、
真莉莉丝、平近地点、真近地点），虚点位置已有 `lunar_point_positions`。
本轮补齐十曜与六月球虚点的黄经相位列表，不把虚点写入 `Chart`。

## 决定

1. 新增 `LunarPointAspect`：`first`/`second`（`AspectPatternMember`，
   与虚点参与格局相同的 16 点枚举，按枚举顺序且 `first < second`）、
   `kind`、`exact_angle_deg`、`separation_deg`、`orb_deg`；
   `LunarPointAspectSet` 保存回显的 `aspect_orbs`、`node_model` 与按
   `first`、`second` 升序排列的 `aspects`。
2. 新增 `lunar_point_aspects(provider, chart, node_model, orbs = {})`：
   锚点为十曜（`chart.bodies[0..9]`，`kBodyOrder`）与六个月球虚点
   （`lunar_point_positions(provider, chart.request.jd_tdb, chart.houses,
   node_model)`，顺序同 `LunarPointKind`），共 16 点；对每对 `first <
   second` 以 `orbs`（默认五项主相位，次相位字段显式启用、可逐项覆盖）
   调用 `match_aspect` 取最佳相位；每对至多一条，按枚举序排列。
3. 只按黄经最短角距匹配，不判断入相/出相；不额外加入上升/中天、十二宫
   头、恒星、中点或七赫尔墨斯点；不读取 `Chart::aspects` 或速度；不调用
   `build_chart`、不修改 `Chart`；交点取法由 `node_model` 显式选择。
4. 需要十曜与六虚点黄经有限、容许度合法、`node_model` 合法、
   `chart.request.jd_tdb` 与十二宫头满足 `lunar_point_positions` 的前提且
   provider 成功；错误带 `lunar point aspects` 上下文。
5. 不含应用视图或 LAP（本轮仅领域 API）；不改既有相位/格局 API 行为。

## 边界

不新增星历、数据或依赖；不含入相/出相、按容许度筛选或解释文本；不含
恒星、中点、七赫尔墨斯点、十二宫头或角点参与。

## 验证

- `tests/western_test.cpp` 桩盘（十曜 42°..300°；真交点 345.27°/165.27°、
  平莉莉丝 236.66°、真莉莉丝 250°、平近地点 56.66°、真近地点 70°）：
  默认 31 条；逐条核对成员顺序、分离与 `|separation − exact|` 残差，首条
  太阳—水星拱相（119°、残差 1°）与北交点—南交点冲相（180°）；启用
  半六合（2°）后 37 条且含 6 条 `SemiSextile`；平交点回显；负容许度、
  NaN 十曜/宫头/时刻、非法 `NodeModel` 与 provider 失败报错；
  `qizheng.western` 2.17 秒通过。
- `tests/chart_jpl_test.cpp` 真实 DE440s（本命盘、`NodeModel::TrueNode`）：
  逐事件独立重算分离与残差、按枚举序无重复；启用半六合（8°）出现
  `SemiSextile`；负容许度、NaN 十曜/宫头/时刻、非法 `NodeModel` 与
  provider 失败报错；`qizheng.chart_jpl` 4.26 秒通过。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
