# ADR-0297：西洋相位格局的月球虚点参与

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `AspectPatternMember`、
  `AspectPatternWithLunarPoints`、`AspectPatternWithLunarPointsSet` 与
  `aspect_patterns_with_lunar_points(provider, chart, node_model, options)`；
  不修改 `Chart`、既有 `aspect_patterns`/`aspect_patterns_with_angles`、
  应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历数据、
  依赖或页面
- 承接：[ADR-0171](0171-western-aspect-patterns.md) 的十曜格局框架、
  [ADR-0293](0293-western-aspect-patterns-with-angles.md) 的角点参与、
  [ADR-0220](0220-western-true-lilith-and-perigee.md) 的月球虚点，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 19 域“虚点/中点参与未
  实现”
- 决定：新增 16 点（十曜 + 六个月球虚点）的格局入口，成员用
  `AspectPatternMember` 标识；虚点位置由 `lunar_point_positions` 求得；
  非星群格局用 47 个 10 点子集覆盖设计复用 `aspect_patterns` 后映射
  成员并去重，星群在全部 16 点上按同星座分组

## 背景

相位格局已覆盖十曜（ADR-0171 等）与含上升/中天的 12 点角点参与
（ADR-0293）。缺口清单仍记“虚点/中点参与未实现”。虚点（北/南交点、
平/真莉莉丝、平/真近地点）已有本命 API（ADR-0220），可作为额外点位
加入格局；中点数量大（66 对以上），本轮不做。

## 决定

1. 在 `qizheng/western.hpp` 新增（实现位于 `qizheng_core`，与既有格局
   API 同处）：
   - `enum class AspectPatternMember : std::uint8_t`：Sun、Moon、Mercury、
     Venus、Mars、Jupiter、Saturn、Uranus、Neptune、Pluto、NorthNode、
     SouthNode、MeanLilith、TrueLilith、MeanPerigee、TruePerigee；前 10 项
     与 `kBodyOrder` 同序，后 6 项与 `LunarPointKind` 同序；
   - `AspectPatternWithLunarPoints { kind; std::vector<AspectPatternMember>
     points; std::optional<ZodiacSign> sign; }`；
   - `AspectPatternWithLunarPointsSet { options; node_model; point_count;
     patterns; }`，`point_count` 固定 16；
   - `aspect_patterns_with_lunar_points(provider, chart, node_model,
     options)`。
2. 点位 = 十曜（`chart.bodies[0..9]`）+ `lunar_point_positions(provider,
   chart.request.jd_tdb, chart.houses, node_model)` 的六个虚点黄经。
   几何与 `AspectPatternOptions` 沿用 `aspect_patterns`；
   `min_stellium_bodies` 允许 3..16（默认 3），星群在全部 16 点上按归一化
   黄经每 30° 分组；结果去重并按类型枚举序、星群按星座、其余按 `points`
   升序；仍报告所有可行子格局；十曜单独可成的格局与 `aspect_patterns`
   一致（非星群映射后集合相同）。
3. 实现：除星群外既有格局最多 5 个成员，故在 16 点的全部
   C(16,5)=4368 个 5 点子集中取 47 个 10 点子集作为覆盖设计（每个 5 点
   子集至少落在一个 10 点子集内），逐个调用 `aspect_patterns`
   （`min_stellium_bodies=10`、忽略星群结果），把 `Body` 成员映射回
   所选 16 点成员并去重；星群单独在 16 点上计算。避免穷举全部 8008 个
   10 点子集（约 1.4 s/次 → 约 10 ms/次）。
4. 校验与边界：容许度须有限且非负、`min_stellium_bodies` 3..16；十曜
   黄经须有限；虚点位置沿用 `lunar_point_positions` 的校验（本命 TDB
   有限、十二宫头有限覆盖六虚点、`node_model` 合法、provider 在
   `jd_tdb ± 0.5` 天返回有限黄经）。不读取 `Chart::aspects`、角点、
   阿拉伯点、中点、宫头或恒星参与；不修改 `Chart`；错误带
   `aspect patterns with lunar points` 上下文。

## 验证

- `tests/western_test.cpp`（`qizheng.western`）新增块：
  - 十曜非星群格局与 `aspect_patterns` 双向一致（映射为
    `AspectPatternMember`、`point_count=16`、`node_model` 回显、排序）；
  - 真交点 240° 与太阳 0°、月亮 120° 成大三角；平交点 180° 不检出该
    三成员大三角（节点模型切换）；
  - 十曜 10 点 + 北交 + 平莉莉丝同落白羊构成 12 成员星群、
    `min_stellium_bodies=13` 时排除；
  - 北交 288° 参与的大五分相（太阳 0/月 72/水 144/金 216/北交 288，
    `quintile_orb_deg=1.0`）检出；并用全部 8008 个 10 点子集暴力枚举
    对照，结果集合完全一致（验证覆盖设计不遗漏）；
  - 错误路径：负容许度、最小值 2/17、非法 `node_model`、非有限十曜
    黄经、provider 失败、非有限宫头；
- `tests/chart_jpl_test.cpp` 真实 DE440s：以真/平交点调用，核对
  `point_count=16`、`node_model` 回显与十曜非星群格局与
  `aspect_patterns` 一致。

## 后果

- 相位格局可从十曜延伸到六个虚点；角点（ADR-0293）与虚点是两个独立
  入口，不自动合并 18 点。
- 未实现：中点、阿拉伯点、宫头、恒星参与，Group、其他次相位/谐波
  格局，18 点合并入口，`Chart`/相位表中的格局、解释文本、盘面或 LAP。
- 新增公共类型与函数只追加，不改变既有格局 API 的输出与选项语义。

## 来源与边界

虚点定义与月球点模型沿用 [ADR-0220](0220-western-true-lilith-and-perigee.md)
与既有 `lunar_point_positions`；格局几何与选项沿用
[ADR-0171](0171-western-aspect-patterns.md)、
[ADR-0182](0182-western-aspect-pattern-variants.md)、
[ADR-0184](0184-western-aspect-sextile-chain.md)、
[ADR-0186](0186-western-aspect-pattern-supplement.md)、
[ADR-0288](0288-western-grand-quintile-pattern.md) 与
[ADR-0293](0293-western-aspect-patterns-with-angles.md)；覆盖设计由本仓库
自行计算，不复制第三方代码、数据表或字符串。
