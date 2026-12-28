# ADR-0446：西洋相位格局的四辅助点参与

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `AspectPatternAuxiliaryPointMember`、`AspectPatternWithAuxiliaryPoints`、
  `AspectPatternWithAuxiliaryPointsSet` 与
  `aspect_patterns_with_auxiliary_points(chart, options = {})`；
  `src/western.cpp` 用 22 个 10 点子集的覆盖设计复用 `aspect_patterns`
  后映射成员并去重，星群在 14 点上单独计算；`tests/western_test.cpp` 与
  `tests/chart_jpl_test.cpp` 增加桩盘/真实 DE440s 验证；不修改既有
  `aspect_patterns`、角点/虚点/宫头/七赫尔墨斯点参与、`Chart`、星历、
  盘种、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、数据
  文件、依赖或页面
- 承接：[ADR-0171](0171-western-aspect-patterns.md) 的相位格局基础、
  [ADR-0215](0215-western-auxiliary-points.md) 的四辅助点、
  [ADR-0293](0293-western-aspect-patterns-with-angles.md)、
  [ADR-0297](0297-western-aspect-patterns-with-lunar-points.md)、
  [ADR-0435](0435-western-aspect-patterns-with-house-cusps.md) 与
  [ADR-0444](0444-western-aspect-patterns-with-hermetic-lots.md) 的覆盖
  设计与额外点集参与做法，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md)
  第 19 域“中点/宫头/恒星参与未实现”

## 背景

相位格局已支持十曜（ADR-0171 及变体）、12 点角点参与（ADR-0293）、16
点月球虚点参与（ADR-0297）、22 点宫头参与（ADR-0435）与 17 点七赫尔墨斯
点参与（ADR-0444）。四辅助点（宿命点、反宿命点、东升点、西降点，ADR-0215）
已有独立黄经/星座/落宫，可像宫头与七赫尔墨斯点一样作为额外点集参与格局；
几何、容许度与星群规则沿用 `AspectPatternOptions`，不需要新天文量或第三方
数据。本轮提供“四辅助点参与”，作为角点/虚点/宫头/七赫尔墨斯点之外的
第 5 个额外点集参与入口，不改变既有四入口。

## 决定

1. 新增 `AspectPatternAuxiliaryPointMember`（十曜按 `kBodyOrder`，随后
   宿命点、反宿命点、东升点、西降点，共 14 值）、
   `AspectPatternWithAuxiliaryPoints`（`kind`/`points`/`sign`）与
   `AspectPatternWithAuxiliaryPointsSet`（`options`/`point_count`/
   `local_sidereal_deg`/`true_obliquity_deg`/`latitude_deg`/`patterns`）；
   新增 `aspect_patterns_with_auxiliary_points(chart, options = {})`。
2. 点位 = 十曜（`chart.bodies[0..9]`）+ `auxiliary_points(chart)` 的四个点
   （`AuxiliaryPointKind` 顺序：宿命点、反宿命点、东升点、西降点），共
   14 点；继承 `auxiliary_points` 全部前提（GAST、真黄赤交角、地点与
   十二宫头有限）；回显 `local_sidereal_deg`/`true_obliquity_deg`/
   `latitude_deg`；错误带 `aspect patterns with auxiliary points` 上下文。
3. 几何与 `AspectPatternOptions` 与 `aspect_patterns` 相同（各相位容许度
   独立，可选大五分相/五分相三角/七分相三角与 Huber 族规则同类）；
   `min_stellium_bodies` 允许 3..14（默认 3），星群在全部 14 点上按归一化
   黄经每 30° 分组；结果按类型枚举序、星群按星座、其余按 `points` 字典
   序；同一组点不重复报告。
4. 实现用 22 个 10 点子集的覆盖设计（离线生成并验证覆盖全部
   C(14,5)=2002 个 5 点子集，去除冗余后为 22 个）复用 `aspect_patterns`
   后映射成员并去重，星群在 14 点上单独计算；不读取 `Chart::aspects`、
   角点、虚点、阿拉伯点、中点或恒星，不调用星历、不修改 `Chart`；不包含
   其他点集、宫头参与或解释文本。

## 验证

- 桩盘（`western_test`，辅助点测试盘：十曜 0°/30°/…/270°、GAST 100°、
  真黄赤交角 23.4392911°、地点 40N/30E、等宫宫头）：
  - 检出 `{Sun, Mars, Neptune}` 大三角、`point_count=14`、回显与
    `auxiliary_points` 的当地恒星时/真黄赤交角/纬度一致；
  - 纯十曜非星群格局与 `aspect_patterns` 双向一致（映射
    `AspectPatternAuxiliaryPointMember`），纯十曜非星群条数相同；
  - `min_stellium_bodies=14` 可接受、15/2 报错；负拱容许度、NaN 体黄经、
    NaN GAST（辅助点失败）报错。
- 真实 DE440s（`chart_jpl_test`）：纯十曜非星群与 `aspect_patterns` 双向
  一致、纯十曜条数相同、`point_count=14` 与辅助点回显一致；
  `min_stellium_bodies=14` 可接受、15 报错；NaN 体黄经与 NaN GAST 报错。
- 验证结果：三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接
  0 缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 四辅助点成为格局的第 5 个额外点集入口（角点、虚点、宫头、七赫尔墨斯
  点、辅助点）；既有四入口与 `Chart` 不变。
- 中点/恒星参与仍未实现；Group、其他次相位/谐波格局未做；页面/盘种/
  应用语义视图/LAP 尚未接入，图形展示留待人工配合。
- 计算成本与七赫尔墨斯点参与类似（22 个子集复用 `aspect_patterns`），
  可接受；星群阈值 3..14。

## 来源与边界

- 相位格局的几何、枚举、容许度与星群规则沿用
  [ADR-0171](0171-western-aspect-patterns.md) 及其变体 ADR；
- 四辅助点的定义与前提沿用 [ADR-0215](0215-western-auxiliary-points.md)；
- 覆盖设计复用 `aspect_patterns` 的做法沿用
  [ADR-0293](0293-western-aspect-patterns-with-angles.md)、
  [ADR-0297](0297-western-aspect-patterns-with-lunar-points.md)、
  [ADR-0435](0435-western-aspect-patterns-with-house-cusps.md) 与
  [ADR-0444](0444-western-aspect-patterns-with-hermetic-lots.md)；
- 22 个 10 点覆盖掩码为本仓库离线枚举并验证的纯组合数据，不复制任何
  第三方代码、表格、示例数据或字符串。
