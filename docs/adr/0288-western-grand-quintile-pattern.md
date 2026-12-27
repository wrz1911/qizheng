# ADR-0288：西洋相位格局之大五分相（Grand Quintile）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`AspectPatternKind` 末尾追加 `GrandQuintile`；
  `AspectPatternOptions` 追加可选 `quintile_orb_deg`（默认空，不检测）；
  `aspect_patterns` 新增该检测；名称表追加“大五分相”；不修改 `Chart`、
  既有格局输出（默认）、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0171](0171-western-aspect-patterns.md) 的格局框架与
  十曜黄经输入、[ADR-0186](0186-western-aspect-pattern-supplement.md)
  的次相位格局扩展（补八分相与雷神之锤），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 格局“其他次相位/谐波格局”
  中的未实现项
- 决定：新增可选检测的“大五分相”格局：五颗星曜按黄经排序后，相邻
  （含首尾回绕 360°）正向黄经差都落在 `72° ± quintile_orb_deg` 内，
  即闭合五条五分相；`quintile_orb_deg` 为空时不检测，赋非负有限值后
  启用

## 背景

相位格局领域已实现十曜黄经上的大三角、T 三角、大十字、Yod、风筝、
神秘矩形、同星座星群、摇篮、大六合、六合链、小三角、楔形、回旋镖 Yod
与雷神之锤（ADR-0171、ADR-0182、ADR-0184、ADR-0186），及其容许度与
星群阈值选项。缺口清单仍记录“Group、其他次相位/谐波格局与角点/虚点/
中点参与未实现”。

“大五分相”（Grand Quintile，也见于公开格局资料中的 quintile star /
grand quintile）由五颗星曜构成闭合的五分相环：五曜沿黄经大约每 72°
一颗，相邻五条边都是 72° 的五分相。本决定把它作为显式可选项加入
既有格局入口，而不是默认开启：缺省结果与既有 14 类格局完全一致；
调用方显式给出五分相容许度后才检测、返回新类别。

## 决定

1. 在 `AspectPatternKind` 末尾追加 `GrandQuintile`；`aspect_pattern_name`
   在名称表末尾追加“大五分相”，未知枚举仍返回空。
2. 在 `AspectPatternOptions` 追加：
   - `std::optional<double> quintile_orb_deg;`（默认空，不检测大五分相；
     有值时须有限且非负，否则 `aspect_patterns` 返回错误）。
3. 检测口径：
   - 对十曜中每个五曜组合，按当前归一化黄经升序排列（黄经相同按
     成员顺序）；
   - 检查五个正向相邻黄经差（首尾含 `+360°` 回绕）都在
     `72° ± quintile_orb_deg`（含边界）内；
   - 满足时报告一条 `GrandQuintile`，成员按 `Body` 枚举升序排列；
     不填写 `sign`；
   - 只由 `quintile_orb_deg` 控制启用与容许度；不受六合/刑/拱/冲/
     梅花/补八分相容许度影响；与既有既定类型一样，所有可行子格局都
     列出，不抑制子格局。
4. 既有行为不变：`quintile_orb_deg` 为空时检测流程不进入该分支，
   结果与 ADR-0186 的 14 类格局一致；结果仍按 `AspectPatternKind`
   枚举序排序（`GrandQuintile` 在末尾）。
5. 测试（`tests/western_test.cpp`）：
   - 桩盘以十曜黄经 `Sun 0°、Moon 72°、Mercury 144°、Venus 216°、
     Mars 288°`、其余 45° 构造；默认选项（`quintile_orb_deg` 为空）不报
     `GrandQuintile`；`quintile_orb_deg = 1.0` 时恰 1 条，成员为
     `{Sun, Moon, Mercury, Venus, Mars}`（Body 枚举序）；
   - 偏移盘 `0°/73°/144°/216°/288°` 在 `quintile_orb_deg = 0.5` 时不报
     （相邻差偏 1° 超过容许度）；
   - 负值与 NaN 的 `quintile_orb_deg` 返回错误；
   - 格局名称表扩展为 15 项并逐项核对（含“大五分相”），未知枚举仍为空；
   - 既有格局测试全部继续通过。
6. 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档相对
   链接扫描无缺失，`git diff --check` 通过。

## 后果

- 格局领域在“其他次相位/谐波格局”方向上补上“大五分相”，并保持
  默认输出与既有 14 类一致；`AspectPatternOptions` 的布局与
  `AspectPatternKind` 的枚举尾部值随之扩展（源码调用不变）。
- 仍未实现：Group、其他次相位/谐波格局（如其他五分相/七分相格局）、
  角点/虚点/中点参与、变体容许度体系、入相/出相与解释层、页面/LAP。
- 大五分相只判断 72° 闭合环；不额外要求其他五分相（144°）或普通相位
  关系，也不对成员数量以外的条件作门槛。

## 来源与边界

格局框架、`AspectPattern`/`AspectPatternOptions` 与既有检测沿用
[ADR-0171](0171-western-aspect-patterns.md) 与其后追加决定；五分相
（72°）角值沿用本仓库既有的次相位定义（ADR-0156）；“五曜约每 72°
一颗的闭合五分相环”是公开格局资料中的 Grand Quintile 几何描述，本
决定只采用该几何条件并自写检测，不复制第三方代码、数据表或字符串。
