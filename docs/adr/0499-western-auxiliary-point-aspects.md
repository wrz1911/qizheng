# ADR-0499：西洋四辅助点参与黄经相位

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `AuxiliaryPointAspect`、`AuxiliaryPointAspectSet` 与
  `auxiliary_point_aspects(chart, orbs = {})`；`src/western.cpp` 实现；
  `tests/western_test.cpp` 与 `tests/chart_jpl_test.cpp` 增加测试；不改
  `Chart`、`Chart::aspects`、既有相位/格局 API、盘种、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、数据
  文件、依赖或页面
- 承接：[ADR-0215](0215-western-auxiliary-points.md) 的宿命点、反宿命点、
  东升点与西降点位置、[ADR-0446](0446-western-aspect-patterns-with-auxiliary-points.md)
  的辅助点参与格局（共用 `AspectPatternAuxiliaryPointMember` 14 点枚举）、
  [ADR-0497](0497-western-hermetic-lot-aspects.md) 的赫尔墨斯点黄经相位
  （同类逐对匹配模式），以及 [ADR-0156](0156-western-secondary-aspects.md)
  的相位与容许度

## 背景

`Chart::aspects` 只看星体；`chart_point_aspects`（12 点）、
`house_cusp_aspects`（22 点）、`lunar_point_aspects`（16 点）与
`hermetic_lot_aspects`（17 点）均不含四辅助点；缺口清单仍列“辅助点等
参与相位”未做。辅助点参与格局已使用 14 点
`AspectPatternAuxiliaryPointMember`（十曜 + 宿命点、反宿命点、东升点、
西降点），位置已有 `auxiliary_points(chart)`。本轮补齐十曜与四辅助点的
黄经相位列表，不把辅助点写入 `Chart`。

## 决定

1. 新增 `AuxiliaryPointAspect`：`first`/`second`
   （`AspectPatternAuxiliaryPointMember`，与辅助点参与格局相同的 14 点
   枚举，按枚举顺序且 `first < second`）、`kind`、`exact_angle_deg`、
   `separation_deg`、`orb_deg`；`AuxiliaryPointAspectSet` 保存回显的
   `aspect_orbs`、`local_sidereal_deg`、`true_obliquity_deg`、
   `latitude_deg` 与按 `first`、`second` 升序排列的 `aspects`。
2. 新增 `auxiliary_point_aspects(chart, orbs = {})`：锚点为十曜
   （`chart.bodies[0..9]`，`kBodyOrder`）与 `auxiliary_points(chart)` 的
   四个点（宿命点、反宿命点、东升点、西降点），共 14 点；对每对
   `first < second` 以 `orbs`（默认五项主相位，次相位字段显式启用、可逐项
   覆盖）调用 `match_aspect` 取最佳相位；每对至多一条，按枚举序排列。
3. 只按黄经最短角距匹配，不判断入相/出相；不额外加入上升/中天、十二宫
   头、月球虚点、七赫尔墨斯点、恒星或中点；不读取 `Chart::aspects` 或
   速度；不调用星历、不修改 `Chart`。
4. 需要容许度合法并满足 `auxiliary_points` 的全部前提（GAST 有限、真黄赤
   交角在 `(0, 90)`、地点纬度在 `(-90, 90)`、经度有限、宫头覆盖四点等）；
   `auxiliary_points` 的错误以 `auxiliary point aspects` 上下文传播；错误
   还含十曜黄经非有限等。
5. 不含入相/出相、应用视图或 LAP（本轮仅领域 API）；不改既有相位/格局
   API 行为。

## 边界

不新增星历、数据或依赖；不含入相/出相、按容许度筛选或解释文本；不含
恒星、中点、月球虚点、赫尔墨斯点、十二宫头或角点参与。

## 验证

- `tests/western_test.cpp` 桩盘：以 `auxiliary_points(*chart)` 独立取四点，
  与十曜组成 14 点逐条核对成员顺序、角距与残差、升序无重复、GAST/交角/
  纬度回显；启用半六合（8°）后条数增加并出现半六合；负容许度、NaN 十曜、
  NaN GAST、交角 0、纬度 91、NaN 宫头报错；`qizheng.western` 2.12 秒通过。
- `tests/chart_jpl_test.cpp` 真实 DE440s：以 `auxiliary_points(*natal)` 独立
  重算 14 点，逐事件核对角距与残差、枚举序无重复、回显字段；启用半六合
  （8°）后条数增加并出现半六合；错误路径齐备；`qizheng.chart_jpl` 4.26 秒
  通过。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
