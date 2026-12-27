# ADR-0307：西洋相位格局的 Huber 格局族（可选）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`AspectPatternKind` 末尾追加 `Eye`、
  `IrritationTriangle`、`HardWedge`、`DominantTriangle`、
  `SmallLearningTriangle`、`MediumLearningTriangle`、
  `LargeLearningTriangle`、`SearchTriangle`、`IrritationRectangle`、
  `Trapeze`；`AspectPatternOptions` 末尾追加
  `include_huber_patterns`（默认 false）、`semisextile_orb_deg`（默认
  2°）与 `semisquare_orb_deg`（默认 2°）；`aspect_patterns` 在显式开启
  时按两两角距多重集检测该族；名称表追加英文规范名；默认与既有格局
  输出不变；不修改 `Chart`、星历、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0171](0171-western-aspect-patterns.md) 的格局框架、
  [ADR-0288](0288-western-grand-quintile-pattern.md)、
  [ADR-0303](0303-western-quintile-septile-triangles.md) 的可选格局
  做法，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 19 域
  “其他次相位/谐波格局未实现”
- 决定：新增一组默认关闭、需显式开启的 Huber 几何格局族，按三曜或
  四曜的两两最小角距多重集匹配；开启时 `aspect_patterns` 以及复用它的
 角点/虚点入口同时支持这些类别；默认输出、成员顺序与既有 17 类格局不变

## 背景

相位格局领域已有 17 类：大三角、T 三角、大十字、Yod、风筝、神秘矩形、
星群、摇篮、大六合、六合链、小三角、楔形、回旋镖 Yod、雷神之锤、
大五分相、五分相三角与七分相三角（ADR-0171、0182、0184、0186、0288、
0303）。缺口清单第 19 域仍记“Group、其他次相位/谐波格局未实现”。

公开的 Huber 格局资料（Bruno & Louise Huber 的 *Aspect Pattern
Astrology* 及其 30° 刻度几何图，亦见公开整理的格局清单）列出以下
几何图形：Eye（30/30/60）、Irritation Triangle（30/150/180）、
Hard Wedge（45/135/180）、Dominant Triangle（90/120/150）、小/中/大
Learning Triangle（30/60/90、30/90/120、60/90/150）、Search Triangle
（30/120/150）、Irritation Rectangle（四曜六对中各有两条 30、150、
180）与 Trapeze（四曜六对为 60/90/90/120/150/150）。它们属于特定的
格局体系，且会改变默认查找结果；本仓库以显式开关提供，默认不启用，
避免既有 17 类结果漂移。

## 决定

1. 在 `AspectPatternKind` 末尾追加十个枚举（顺序即名称/结果排序）：
   `Eye`、`IrritationTriangle`、`HardWedge`、`DominantTriangle`、
   `SmallLearningTriangle`、`MediumLearningTriangle`、
   `LargeLearningTriangle`、`SearchTriangle`、`IrritationRectangle`、
   `Trapeze`；`aspect_pattern_name` 返回其英文规范名（“Eye”、
   “Irritation Triangle”、…、“Trapeze”）。
2. 在 `AspectPatternOptions` 末尾追加：
   - `bool include_huber_patterns = false`（默认不检测该族）；
   - `double semisextile_orb_deg = 2.0`（半六合 30° 容许度）；
   - `double semisquare_orb_deg = 2.0`（半刑 45° 容许度）。
   两项新容许度须有限、非负，否则入口返回错误（校验始终进行）。
3. 开启时检测口径：对十曜的每个三曜/四曜组合，计算全部两两最小角距
   （3 条或 6 条），判断它们能否与目标角多重集一一对应且每条差值不超过
   对应容许度（含边界）；30° 用 `semisextile_orb_deg`，45° 用
   `semisquare_orb_deg`，60/90/120/135/150/180 分别用六合、刑、拱、
   补八分相、梅花、冲的既有容许度。
   - 三曜目标角多重集：Eye {30,30,60}、IrritationTriangle
     {30,150,180}、HardWedge {45,135,180}、DominantTriangle
     {90,120,150}、SmallLearningTriangle {30,60,90}、
     MediumLearningTriangle {30,90,120}、LargeLearningTriangle
     {60,90,150}、SearchTriangle {30,120,150}；
   - 四曜目标角多重集：IrritationRectangle {30,30,150,150,180,180}、
     Trapeze {60,90,90,120,150,150}。
4. 成员与重复：该族全部没有顶点，成员按 `Body` 枚举升序排列、不填
   `sign`；同一三曜对每个三曜类别最多一条，同一四曜对每个四曜类别最多
   一条；结果仍按 `AspectPatternKind` 枚举序排序。
5. `include_huber_patterns=false` 时不进入该族检测，既有 17 类结果、
   顺序与默认测试不变；开启时角点参与（`aspect_patterns_with_angles`）
   与虚点参与（`aspect_patterns_with_lunar_points`）经既有 10 点子集复用
   自动获得该族，无需新增接口。
6. 不修改 `Chart`、既有相位表、盘种、应用界面或 LAP；不增加依赖。

## 测试

- `tests/western_test.cpp`（`qizheng.western`）：名称表扩展为 27 项；
  十个桩盘逐一构造上述几何（余曜置 7° 以免干扰），默认选项下不报、
  开启 `include_huber_patterns` 后各恰 1 条且成员为预期星曜；半六合
  容许度 1.0° 下 32° 偏移的 Eye 不报、2.5° 下报；半刑/补八分相 4.0°
  下 48° 偏移的 HardWedge 报、默认 2° 不报；负半六合与 NaN 半刑
  容许度报错；既有 17 类格局与角点/虚点入口测试继续通过。
- `tests/chart_jpl_test.cpp`：真实 DE440s 的格局逐条复核 switch 为新增
  的十个枚举增加分支（真实盘测试使用默认选项，该族不应出现）；
  既有真实盘格局检查不变。
- 验证：三套构建零告警；CTest 19/19、20/20、20/20；LAP 冒烟通过；
  文档相对链接扫描无缺失；`git diff --check` 通过。

## 后果

- 格局领域在既有 17 类之外新增一组默认关闭的 Huber 几何格局族；开启
  后可与既有类别共存；默认结果完全不变。
- 未实现：Group、其他未列出的次相位/谐波格局、Huber 格局的解释层或
  行星资格/容许度体系、中点/宫头/恒星参与、页面或 LAP。

## 来源与边界

格局框架、成员顺序与 `AspectPatternOptions` 沿用 [ADR-0171](0171-western-aspect-patterns.md)
等既有决定；Huber 各图形的角度定义参考公开的 Huber 格局教科书几何图
（[APA Diploma Course 图 2.3.41](https://astrologicalpsychology.org/wp-content/uploads/2023/12/33ea1-figures_2.3.40-43_aspect_figures.pdf)）
与公开格局后端标准
[Moira Patterns Backend Standard](https://raw.githubusercontent.com/wiki/TheDaniel166/moira/PATTERNS_BACKEND_STANDARD.md)
的格局清单；本仓库只采用这些公开几何定义并自行编写检测，不复制其
代码、数据表、字符串或资源。
