# ADR-0186：西洋相位格局补遗（小三角、楔形、回旋镖 Yod、雷神之锤）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`AspectPatternKind` 末尾追加
  `MinorGrandTrine`、`Wedge`、`BoomerangYod`、`ThorHammer`；
  `AspectPatternOptions` 末尾追加 `sesquiquadrate_orb_deg`（默认 2°）；
  `aspect_patterns` 检测四类，`aspect_pattern_name` 追加中文名；不修改
  `Chart`、既有相位表、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0171](0171-western-aspect-patterns.md)、
  [ADR-0182](0182-western-aspect-pattern-variants.md)、
  [ADR-0184](0184-western-aspect-sextile-chain.md)；不引入星历、依赖、
  数据文件、盘种结构或 UI 选择器
- 承接：[ADR-0171](0171-western-aspect-patterns.md)（格局基础）、
  [ADR-0182](0182-western-aspect-pattern-variants.md)（摇篮与大六合）、
  [ADR-0184](0184-western-aspect-sextile-chain.md)（六合链）与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“格局”条目
- 决定：追加四类可由既有十曜黄经与容许度检测的口径明确的格局；只新增
  补八分相容许度；不实现 Group、其他未列出的次相位/谐波格局或角点/
  虚点/中点参与

## 背景

[ADR-0171](0171-western-aspect-patterns.md)、
[ADR-0182](0182-western-aspect-pattern-variants.md) 与
[ADR-0184](0184-western-aspect-sextile-chain.md) 已实现大三角、T 三角、
大十字、Yod、风筝、神秘矩形、同星座星群、摇篮、大六合与六合链。
公开格局资料还列出以下四类常用或变体格局：

- **小三角（Minor Grand Trine）**：两曜拱相，第三曜与二者皆六合；
- **楔形（Wedge / Arrowhead）**：两曜对冲，第三曜与其中一曜拱相、与
  另一曜六合；
- **回旋镖 Yod（Boomerang Yod）**：标准 Yod（两曜六合、第三曜与二者皆
  梅花相）再加第四曜对冲该 Yod 顶点；
- **雷神之锤（Thor's Hammer / God's Fist）**：两曜刑相，第三曜与二者
  皆补八分相（135°）。

这些定义的几何边清晰，且都只依赖十曜黄经差与容许度。只有雷神之锤需要
补八分相（135°）容许度；其余三类复用既有六合、刑、拱、冲与梅花相
容许度。本库把“补八分相”默认设为 2°，沿用公开格局资料给出的较紧工作
范围，并允许调用方覆盖。

## 决定

1. 在 `AspectPatternKind` 末尾追加 `MinorGrandTrine`、`Wedge`、
   `BoomerangYod`、`ThorHammer`；名称表末尾追加“小三角”“楔形”
   “回旋镖 Yod”“雷神之锤”。
2. 在 `AspectPatternOptions` 末尾追加 `double sesquiquadrate_orb_deg =
   2.0`。旧有字段及顺序不变；它只用于雷神之锤与未来同类格局。负值或
   非有限值与其他格局容许度一样返回错误。
3. 检测与成员顺序（均只读 `Chart::bodies` 十曜黄经）：
   - 小三角：两曜成拱、第三曜与二者皆六合；先列拱相两曜（`Body` 枚举
     升序），再列顶点；同一三曜最多一条；
   - 楔形：两曜对冲、第三曜与一曜拱相并与另一曜六合；先列对冲两曜
     （枚举升序），再列顶点；同一三曜最多一条；
   - 回旋镖 Yod：先列六合两曜（枚举升序），再列与二者皆梅花相的顶点，
     最后列与顶点对冲的第四曜；同一四曜最多一条；
   - 雷神之锤：两曜刑相、第三曜与二者皆补八分相；先列刑相两曜（枚举
     升序），再列顶点；同一三曜最多一条。
4. 沿用 [ADR-0171](0171-western-aspect-patterns.md) 的输入与排序约定：
   不读取 `Chart::aspects`、宫头、角度、虚点、阿拉伯点或中点，不调用
   星历；结果按类型枚举序、同类型按 `bodies` 字典序排列；所有可行子
   格局都会报告，例如回旋镖 Yod 同时会报告其 Yod。
5. 不实现：Group、未列出的次相位或谐波格局（例如五分相/七分相相关
   图形）、与角点/虚点/中点相关的格局、`AspectPatternOptions` 未提供
   的容许度细分、解释文本、盘面或 LAP；也不新增星群阈值之外的其他
   成员限制。

## 边界

黄经非有限、任一格局容许度非有限或为负、`min_stellium_bodies` 不在
3..10 时仍返回错误。小三角、楔形、雷神之锤的成员只要求成员位置与上述
几何关系成立，不排除同一组星曜同时构成其他格局；回旋镖 Yod 的 Yod 与
第四曜也按同样规则报告。只修改 `AspectPatternKind`、名称表、
`AspectPatternOptions` 与 `aspect_patterns` 输出，不修改 `Chart`、既有
相位表、盘种、界面、LAP 或截图。

## 验证

1. 桩盘：0°/120°/60° 检出小三角（成员 `{Sun, Moon, Mercury}`）；
   0°/180°/60° 检出楔形（同成员）；0°/60°/210°/30° 检出回旋镖 Yod
   （`{Sun, Moon, Mercury, Venus}`）；0°/90°/225° 检出雷神之锤
   （`{Sun, Moon, Mercury}`）。
2. 容许度：雷神之锤顶点 228° 时默认补八分相 2° 不检出，放宽至 3° 后
   检出；默认选项核对 `sesquiquadrate_orb_deg == 2.0`；负补八分相
   容许度返回错误；名称表扩为 14 项。
3. 真实 DE440s：独立复核每条返回格局的几何、成员顺序、去重、排序与
   星群阈值，switch 覆盖四类新局结构分支。
4. 三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
   Markdown 链接与 `git diff --check` 通过。

## 来源

- 小三角、楔形、回旋镖 Yod 与雷神之锤的几何边参考公开仓库
  [moira patterns](https://github.com/TheDaniel166/moira/blob/main/moira/patterns.py)
  中的 `find_minor_grand_trines`、`find_wedges`、`find_boomerang_yods`
  与 `find_thors_hammers` 结构说明；格局基础与容许度参考
  [Aspect Configurations: Geometry, Orbs and Practical Interpretation](https://astrobot.chat/en/library/knowledge/reference/configurations/aspect_configurations)；
- 本仓库只按公开结构规则自行实现检测、成员顺序与排序，不复制其代码、
  数据表、字符串表或资源。
