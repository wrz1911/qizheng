# ADR-0435：西洋相位格局的十二宫头参与

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `AspectPatternHouseMember`、`AspectPatternWithHouseCusps`、
  `AspectPatternWithHouseCuspsSet` 与
  `aspect_patterns_with_house_cusps(chart, options)`；`src/western.cpp`
  用 307 个 10 点子集的覆盖设计复用 `aspect_patterns` 后映射成员并去重，
  星群在 22 点上单独计算；`tests/western_test.cpp` 与
  `tests/chart_jpl_test.cpp` 增加桩盘/真实 DE440s 验证；不修改既有
  `aspect_patterns`、`aspect_patterns_with_angles`/
  `aspect_patterns_with_lunar_points`、`Chart`、星历、盘种、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0171](0171-western-aspect-patterns.md) 的相位格局基础、
  [ADR-0293](0293-western-aspect-patterns-with-angles.md) 的角点参与与
  覆盖设计做法、[ADR-0297](0297-western-aspect-patterns-with-lunar-points.md)
  的虚点参与、[ADR-0182](0182-western-aspect-pattern-variants.md) 等格局
  变体，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 19 域
  “中点/宫头/恒星参与未实现”

## 背景

相位格局已支持十曜（ADR-0171 及后续变体）、含上升/中天的 12 点角点参与
（ADR-0293）与含六个月球虚点的 16 点参与（ADR-0297）。缺口第 19 域仍记
“中点/宫头/恒星参与未实现”。十二宫头黄经已由 `Chart::houses` 提供，
作为额外 12 个点即可得到 22 点（十曜 + 第 1..12 宫头）的宫头参与格局；
几何、容许度与星群规则沿用既有 `AspectPatternOptions`，不需要新天文量或
第三方数据。

## 决定

1. 新增 `AspectPatternHouseMember`（十曜按 `kBodyOrder`，随后
   `House1`..`House12`，共 22 值）、`AspectPatternWithHouseCusps`、
   `AspectPatternWithHouseCuspsSet`（`point_count` 固定 22）与
   `aspect_patterns_with_house_cusps(chart, options)`。
2. 点位 = 十曜（`chart.bodies[0..9]`）+ 十二宫头
   （`chart.houses.cusp_longitudes_deg[0..11]`）；不读取 `Chart::angles`；
   宫头 1/10 通常为上升/中天，但本入口的 22 点与
   `aspect_patterns_with_angles` 的 12 点来源独立，结果不要求一致。
3. 几何与 `AspectPatternOptions` 沿用 `aspect_patterns`（可选大五分相/
   五分相三角/七分相三角与 Huber 族同规则）；
   `min_stellium_bodies` 允许 3..22（默认 3），星群在全部 22 点上按归一化
   黄经每 30° 分组；非星群格局至多 5 个成员。
4. 实现以 307 个 10 点子集的覆盖设计（全部 C(22,5)=26334 个 5 点子集均
   被覆盖，覆盖集由本仓库离线枚举验证）对每个子集构造十曜合成盘调用
   `aspect_patterns`（`min_stellium_bodies=10`），映射为
   `AspectPatternHouseMember` 后去重；星群在 22 点上单独计算；结果按
   `AspectPatternKind` 枚举序、星群按星座、其余按 `points` 字典序排列。
5. 校验：十曜与十二宫头黄经须有限、容许度有限且非负、
   `min_stellium_bodies` 在 3..22；错误带
   `aspect patterns with house cusps` 上下文；不调用星历、不修改
   `Chart`；不包含 Group、其他次相位/谐波格局、中点/恒星参与、宫头与
   上升/中天的额外关系、解释文本或页面/LAP。

## 验证

- 桩盘（`tests/western_test.cpp`）：十曜 0°/120°/其余 10°、第一宫头
  240°、其余宫头 10° 的 22 点盘检出 `{Sun, Moon, House1}` 大三角；
  十曜 0°/5°/…、第一宫头 10° 等 22 点盘中白羊星群检出
  `{Sun, Moon, House1}`；`point_count=22`；错误路径覆盖最小星群 2/23、
  负容许度、NaN 宫头与 NaN 星体。
- 真实 DE440s（`tests/chart_jpl_test.cpp`）：`point_count=22`；十曜单独
  可成的非星群格局与 `aspect_patterns` 双向映射一致且纯十曜条数相同；
  结果无重复、成员下标合法；`min_stellium_bodies=22` 可接受、23 报错、
  NaN 宫头报错。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 相位格局支持十曜 + 十二宫头的 22 点参与；每次调用会做 307 次
  10 点子集检测，属可接受的测试/离线成本，应用界面与 LAP 尚未接入。
- 中点/恒星参与、Group、其他次相位/谐波格局仍未实现；盘面视觉不变。

## 来源与边界

- 相位格局的几何、枚举、容许度与星群规则沿用
  [ADR-0171](0171-western-aspect-patterns.md) 及其变体 ADR；
- 覆盖设计复用 `aspect_patterns` 的做法沿用
  [ADR-0293](0293-western-aspect-patterns-with-angles.md) 与
  [ADR-0297](0297-western-aspect-patterns-with-lunar-points.md)；
- 307 个 10 点覆盖掩码为本仓库离线枚举并验证的纯组合数据，不复制任何
  第三方代码、表格、示例数据或字符串。
