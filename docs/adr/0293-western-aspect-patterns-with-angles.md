# ADR-0293：西洋相位格局的角点参与（十曜 + 上升/中天）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `AspectPatternWithAngles`、
  `AspectPatternWithAnglesSet` 与
  `aspect_patterns_with_angles(chart, options)`；复用既有
  `aspect_patterns` 检测，不修改 `Chart`、既有 `AspectPattern` 结构、
  `aspect_patterns` 行为、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0171](0171-western-aspect-patterns.md) 的十曜格局框架、
  [ADR-0182](0182-western-aspect-pattern-variants.md)、
  [ADR-0184](0184-western-aspect-sextile-chain.md)、
  [ADR-0186](0186-western-aspect-pattern-supplement.md) 与
  [ADR-0288](0288-western-grand-quintile-pattern.md) 的格局扩展，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 格局“角点/虚点/中点参与
  未实现”
- 决定：新增 `aspect_patterns_with_angles`：把 `Chart::angles` 的上升与
  中天作为额外两个点加入十曜（共 12 个 `ChartPoint`），沿用
  `AspectPatternOptions` 与既有格局几何；`min_stellium_bodies` 对本入口
  允许 3..12，星群按全部 12 点分组

## 背景

相位格局领域已有十曜黄经上的 15 类格局（含可选大五分相），成员以
`Body` 标识，`aspect_patterns` 不读取上升/中天、虚点、阿拉伯点或中点
（ADR-0171 及其后续）。缺口清单仍列“角点/虚点/中点参与未实现”。

本决定先补齐其中的“角点参与”：把本命上升点与中天作为额外两个点加入
格局检测，使用 12 个 `ChartPoint`（十曜 + Ascendant + Midheaven）作为
成员标识；虚点、阿拉伯点、中点、宫头或恒星参与留待后续，不在此入口中
承诺。

## 决定

1. 在 `qizheng/western.hpp` 新增：
   - `AspectPatternWithAngles { AspectPatternKind kind;
     std::vector<ChartPoint> points; std::optional<ZodiacSign> sign; }`；
   - `AspectPatternWithAnglesSet { AspectPatternOptions options;
     std::size_t point_count; std::vector<AspectPatternWithAngles> patterns; }`，
     `point_count` 固定为 12；
   - `aspect_patterns_with_angles(chart, options)`。
2. 输入与几何：
   - 点位为 `chart.bodies[0..9].ecliptic.longitude_deg`（十曜顺序沿用
     `kBodyOrder`）加 `chart.angles.ascendant_deg` 与
     `chart.angles.midheaven_deg`，黄经均归一到 `[0, 360)`；
   - 格局几何、相位容许度语义与 `aspect_patterns` 相同（`AspectOrbits`
     各字段、`quintile_orb_deg` 默认空不检测大五分相、默认各相位容许度）；
   - 成员以 `ChartPoint` 表示，枚举顺序为十曜（与 `Body` 同序）再
     `Ascendant`、`Midheaven`；成员顺序沿用 `aspect_patterns` 的各格局
     语义（由十曜原有的 `Body` 序与角点排在十曜之后统一）；
   - 结果仍报告所有可行子格局、同组成员去重；按 `AspectPatternKind`
     枚举序、同类型中星群按星座、其余按 `points` 字典序排列；
   - 星群在所有 12 点上按归一化黄经每 30° 一宫分组；`min_stellium_bodies`
     对本入口允许 3..12，默认 3；`point_count = 12`。
3. 实现方式（不改变公开语义）：复用既有 `aspect_patterns` 检测——枚举
   12 点中取 10 点的所有子集（66 个），以所选点在 `ChartPoint` 顺序下
   构造 10 个合成 `Chart::bodies`，调用 `aspect_patterns` 并对非星群
   结果做 `Body` 槽位到 `ChartPoint` 的映射与去重；星群在全部 12 点上
   单独计算后合并。此子集枚举覆盖所有成员数 ≤10 的格局（本库格局最多
   6 成员），保证十曜单独可成的格局与 `aspect_patterns` 一致。
4. 校验与错误：
   - 任一十曜黄经、上升或中天非有限，`min_stellium_bodies` 不在 3..12，
     或任一相位/大五分相容许度非有限、为负时返回错误，错误带
     `aspect patterns with angles` 上下文；
   - 不调用星历、不读取 `Chart::aspects`、宫头、虚点、阿拉伯点、中点或
     恒星；不修改 `Chart`、既有格局、盘种、界面或 LAP。
5. 测试（`tests/western_test.cpp`，非星历桩盘）：
   - 十曜单独造盘的 10 条子集结果与 `aspect_patterns` 一致（映射到
     `ChartPoint` 后每条均存在，纯十曜条目数相同），`point_count = 12`；
   - `Ascendant` 参与的 0°/120°/240° 大三角检出
     `{Sun, Moon, Ascendant}`；
   - `Ascendant` 参与的 Aries 星群检出 `{Sun, Moon, Ascendant}`；
   - 12 点同星座、`min_stellium_bodies = 12` 时检出 12 成员星群；
   - 错误路径覆盖 `min_stellium_bodies = 2/13`、负/非有限容许度、非有限
     星体/上升/中天黄经；既有格局测试全部通过。
6. 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档相对
   链接扫描无缺失，`git diff --check` 通过。

## 后果

- 格局领域现在覆盖十曜与上升/中天的角点参与；`aspect_patterns` 与既有
  `AspectPattern`/`AspectPatternSet` 的输出、布局与行为不变；新增 12 点
  入口独立返回 `AspectPatternWithAnglesSet`。
- 仍不包含：虚点（交点/莉莉丝/近地点）、阿拉伯点/七赫尔墨斯点、中点、
  宫头或恒星参与，Group 与其他次相位/谐波格局，解释文本、页面或 LAP
  接入。
- 复用 `aspect_patterns` 的子集枚举属于实现细节；公开保证来自几何定义
  与测试，调用方只需依赖 `aspect_patterns_with_angles` 的结果语义。

## 来源与边界

格局几何与 `AspectPatternOptions` 沿用
[ADR-0171](0171-western-aspect-patterns.md)、[ADR-0182](0182-western-aspect-pattern-variants.md)、
[ADR-0184](0184-western-aspect-sextile-chain.md)、
[ADR-0186](0186-western-aspect-pattern-supplement.md) 与
[ADR-0288](0288-western-grand-quintile-pattern.md)；`ChartPoint` 的
十二锚点序沿用既有 `MidpointAnchor`/`ChartPoint` 枚举；不引入第三方
代码、数据表或字符串。
