# ADR-0444：西洋相位格局的七赫尔墨斯点参与

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `AspectPatternLotMember`、`AspectPatternWithHermeticLots`、
  `AspectPatternWithHermeticLotsSet` 与
  `aspect_patterns_with_hermetic_lots(chart, options = {})`；
  `src/western.cpp` 用 66 个 10 点子集的覆盖设计复用 `aspect_patterns`
  后映射成员并去重，星群在 17 点上单独计算；`tests/western_test.cpp` 与
  `tests/chart_jpl_test.cpp` 增加桩盘/真实 DE440s 验证；不修改既有
  `aspect_patterns`、角点/虚点/宫头参与、`Chart`、星历、盘种、界面或
  LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、数据
  文件、依赖或页面
- 承接：[ADR-0171](0171-western-aspect-patterns.md) 的相位格局基础、
  [ADR-0293](0293-western-aspect-patterns-with-angles.md) 的角点参与与
  覆盖设计做法、[ADR-0297](0297-western-aspect-patterns-with-lunar-points.md)
  的虚点参与、[ADR-0435](0435-western-aspect-patterns-with-house-cusps.md)
  的 22 点宫头参与、[ADR-0159](0159-western-hermetic-lots.md) 的七赫尔
  墨斯点，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 19 域
  “中点/宫头/恒星参与未实现”

## 背景

相位格局已支持十曜（ADR-0171 及变体）、含上升/中天的 12 点角点参与
（ADR-0293）、含六个月球虚点的 16 点虚点参与（ADR-0297）与含十二宫头
的 22 点宫头参与（ADR-0435）。缺口第 19 域仍记“中点/宫头/恒星参与未
实现”：宫头参与已补，中点与恒星参与尚待。七赫尔墨斯点（ADR-0159）
已有独立黄经/星座/落宫，可像宫头一样作为额外点集参与格局；几何、容许
度与星群规则沿用既有 `AspectPatternOptions`，不需要新天文量或第三方
数据。本轮提供“七赫尔墨斯点参与”，作为角点/虚点/宫头之外的第 4 个
额外点集参与入口，不改变既有三入口。

## 决定

1. 新增 `AspectPatternLotMember`（十曜按 `kBodyOrder`，随后福点、精神点、
   爱欲点、必然点、勇气点、胜利点、复仇点，共 17 值）、
   `AspectPatternWithHermeticLots`（`kind`/`points`/`sign`）与
   `AspectPatternWithHermeticLotsSet`（`options`/`point_count`/
   `day_chart`/`patterns`）；新增
   `aspect_patterns_with_hermetic_lots(chart, options = {})`。
2. 点位 = 十曜（`chart.bodies[0..9]`）+ `hermetic_lots(chart)` 的七个
   点（`LotKind` 顺序）；继承 `hermetic_lots` 全部前提（七古典行星、
   上升/宫头、地球定向、真黄赤交角与地点），错误带
   `aspect patterns with hermetic lots` 上下文；`day_chart` 回显七点昼夜。
3. 几何与 `AspectPatternOptions` 与 `aspect_patterns` 相同（各相位容许度
   独立，可选大五分相/五分相三角/七分相三角与 Huber 族规则同类）；
   `min_stellium_bodies` 允许 3..17（默认 3），星群在全部 17 点上按归一化
   黄经每 30° 分组；结果按类型枚举序、星群按星座、其余按 `points` 字典
   序；同一组点不重复报告。
4. 实现用 66 个 10 点子集的覆盖设计（离线生成并验证覆盖全部
   C(17,5)=6188 个 5 点子集，去除冗余后为 66 个）复用
   `aspect_patterns` 后映射成员并去重，星群在 17 点上单独计算；不读取
   `Chart::aspects`、角点、虚点、中点或恒星，不调用星历、不修改 `Chart`；
   不包含其他阿拉伯点、宫头/辅助点/恒星/中点参与或解释文本。

## 验证

- 桩盘（`western_test`，十曜 0°/120°/240° 与 10°，`lot_chart` 的七点）：
  - 检出 `{Sun, Moon, Mercury}` 大三角与同星座星群、`point_count=17`、
    `day_chart` 与 `hermetic_lots` 一致；
  - 纯十曜非星群格局与 `aspect_patterns` 双向一致（映射 `AspectPatternLotMember`），
    纯十曜非星群条数相同；
  - `min_stellium_bodies=16/17` 可接受，2/18 报错；负拱相位容许度、
    NaN 体黄经、缺星曜（`hermetic_lots` 失败）报错。
- 真实 DE440s（`chart_jpl_test`）：十曜非星群与 `aspect_patterns` 双向
  一致、纯十曜条数相同、`point_count=17` 与 `day_chart` 回显；
  `min_stellium_bodies=17` 可接受、18 报错；NaN 体黄经与缺星曜报错。
- 验证结果：三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接
  0 缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 七赫尔墨斯点成为格局的第 4 个额外点集入口（角点、虚点、宫头、七赫尔
  墨斯点），调用方可检查阿拉伯点参与的格局；既有三入口与 `Chart` 不变。
- 中点/恒星参与仍未实现；Group、其他次相位/谐波格局未做；页面/盘种/
  应用语义视图/LAP 尚未接入，图形展示留待人工配合。
- 计算成本与宫头参与类似（66 个子集复用 `aspect_patterns`），可接受；
  星群阈值 3..17。

## 来源与边界

- 相位格局的几何、枚举、容许度与星群规则沿用
  [ADR-0171](0171-western-aspect-patterns.md) 及其变体 ADR；
- 覆盖设计复用 `aspect_patterns` 的做法沿用
  [ADR-0293](0293-western-aspect-patterns-with-angles.md)、
  [ADR-0297](0297-western-aspect-patterns-with-lunar-points.md) 与
  [ADR-0435](0435-western-aspect-patterns-with-house-cusps.md)；
- 七赫尔墨斯点沿用 [ADR-0159](0159-western-hermetic-lots.md) 的公开公式；
- 66 个 10 点覆盖掩码为本仓库离线枚举并验证的纯组合数据，不复制任何
  第三方代码、表格、示例数据或字符串。
