# ADR-0497：西洋七赫尔墨斯点参与黄经相位

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `HermeticLotAspect`、`HermeticLotAspectSet` 与
  `hermetic_lot_aspects(chart, orbs = {})`；`src/western.cpp` 实现；
  `tests/western_test.cpp` 与 `tests/chart_jpl_test.cpp` 增加测试；不改
  `Chart`、`Chart::aspects`、既有相位/格局 API、盘种、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、数据
  文件、依赖或页面
- 承接：[ADR-0159](0159-western-hermetic-lots.md) 的七赫尔墨斯点、
  [ADR-0444](0444-western-aspect-patterns-with-hermetic-lots.md) 的赫尔墨斯
  点参与格局（共用 `AspectPatternLotMember` 17 点枚举）、
  [ADR-0495](0495-western-lunar-point-aspects.md) 的月球虚点黄经相位（同类
  “逐对取最佳相位”模式），以及 [ADR-0156](0156-western-secondary-aspects.md)
  的相位与容许度

## 背景

`Chart::aspects` 只看星体；`chart_point_aspects`（12 点）、
`house_cusp_aspects`（22 点）与 `lunar_point_aspects`（16 点）均不含七赫尔
墨斯点；缺口清单仍列“七赫尔墨斯点等参与相位”未做。赫尔墨斯点参与格局
已使用 17 点 `AspectPatternLotMember`（十曜 + 福点、精神点、爱欲点、
必然点、勇气点、胜利点、复仇点），位置已有 `hermetic_lots(chart)`。本轮
补齐十曜与七赫尔墨斯点的黄经相位列表，不把七点写入 `Chart`。

## 决定

1. 新增 `HermeticLotAspect`：`first`/`second`（`AspectPatternLotMember`，
   与赫尔墨斯点参与格局相同的 17 点枚举，按枚举顺序且 `first < second`）、
   `kind`、`exact_angle_deg`、`separation_deg`、`orb_deg`；
   `HermeticLotAspectSet` 保存回显的 `aspect_orbs`、`day_chart` 与按
   `first`、`second` 升序排列的 `aspects`。
2. 新增 `hermetic_lot_aspects(chart, orbs = {})`：锚点为十曜
   （`chart.bodies[0..9]`，`kBodyOrder`）与 `hermetic_lots(chart)` 的七个
   点，共 17 点；对每对 `first < second` 以 `orbs`（默认五项主相位，次相位
   字段显式启用、可逐项覆盖）调用 `match_aspect` 取最佳相位；每对至多
   一条，按枚举序排列。
3. 只按黄经最短角距匹配，不判断入相/出相；不额外加入上升/中天、十二宫
   头、月球虚点、恒星或中点；不读取 `Chart::aspects` 或速度；不调用星历、
   不修改 `Chart`。
4. 需要容许度合法并满足 `hermetic_lots` 的全部前提（七古典行星、上升、
   宫头覆盖七点、地球定向、真黄赤交角与地点等）；`hermetic_lots` 的错误
   以 `hermetic lot aspects` 上下文传播；错误还含十曜黄经非有限等。
5. 不含入相/出相、应用视图或 LAP（本轮仅领域 API）；不改既有相位/格局
   API 行为；自定义阿拉伯点公式（ADR-0437）不在本 API 范围内。

## 边界

不新增星历、数据或依赖；不含入相/出相、按容许度筛选或解释文本；不含
恒星、中点、月球虚点、十二宫头、辅助点或角点参与。

## 验证

- `tests/western_test.cpp` 桩盘：以 `hermetic_lots(*chart)` 独立取七点，
  与十曜组成 17 点逐条核对成员顺序、角距与残差、升序无重复、`day_chart`
  回显；启用半六合（8°）后条数增加并出现半六合；负容许度、NaN 十曜、
  NaN 上升、NaN 宫头与 NaN 太阳黄纬报错；`qizheng.western` 2.17 秒通过。
- `tests/chart_jpl_test.cpp` 真实 DE440s：以 `hermetic_lots(*natal)` 独立
  重算 17 点，逐事件核对角距与残差、枚举序无重复、`day_chart` 回显；
  启用半六合（8°）后条数增加并出现半六合；负容许度、NaN 十曜/上升/宫头/
  太阳黄纬报错；`qizheng.chart_jpl` 4.32 秒通过。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
