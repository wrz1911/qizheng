# ADR-0184：西洋相位格局六合链（Sextile Chain）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`AspectPatternKind` 末尾追加 `SextileChain`；
  `aspect_patterns` 新增六合链检测，`aspect_pattern_name` 追加“六合链”；
  不修改 `Chart`、既有相位表、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0171](0171-western-aspect-patterns.md)、
  [ADR-0182](0182-western-aspect-pattern-variants.md)；不引入星历、依赖、
  数据文件、盘种结构或 UI 选择器
- 承接：[ADR-0171](0171-western-aspect-patterns.md)（相位格局基础）、
  [ADR-0182](0182-western-aspect-pattern-variants.md)（摇篮与大六合）与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“格局”条目
- 决定：只追加六合链（三六合链 + 两端对冲）；沿用六合/冲容许度，
  不新增选项字段；不实现 Group、次相位格局或角点/虚点/中点参与

## 背景

[ADR-0182](0182-western-aspect-pattern-variants.md) 之后，缺口第 19 域的
“梯形/六合链”仍列未实现。公开格局资料把“六合链”（Sextile Chain，部分
资料称为 legacy Trapeze）定义为四颗星曜组成三条连续六合、且两端成冲：
A 六合 B、B 六合 C、C 六合 D、A 冲 D。

它与摇篮（Cradle）不同：摇篮要求 1 个对冲 + 2 个拱相 + 3 个六合共
六条边；六合链只要求三条六合与两端对冲，不检查两条对角线拱相。完整
60° 排列时两者同时成立，因此应作为不同的可行子格局分别报告。部分
资料把 Trapeze 当作摇篮的同义词；为避免名称歧义，本库不单独新增
`Trapeze` 枚举，而以 `SextileChain` 表示这条较弱的链。

## 决定

1. 在 `AspectPatternKind` 末尾追加 `SextileChain`，保留既有十个枚举值
   与顺序；`aspect_pattern_name` 在名称表末尾追加“六合链”，未知枚举
   仍返回空。
2. 检测：对每个四曜组合，寻找一组成对冲的端星，并把其余两曜按两种
   顺序尝试，检查 端→中→中→端 的三条六合是否都满足；各边使用既有
   `sextile_orb_deg` 与 `opposition_orb_deg`。不检查两条对角线拱相；
   同一四曜最多返回一条六合链。
3. 成员顺序：按链序列出 `{较小端, 与较小端相邻的中间星, 另一中间星,
   较大端}`，其中“较小端”按 `Body` 枚举序。若两种中间顺序在容差内
   都成立，取中间两曜中枚举较小者先邻接较小端的那一种。
4. 沿用 [ADR-0171](0171-western-aspect-patterns.md) 的输入与排序约定：
   只读取 `Chart::bodies` 的十曜黄经，不读取 `Chart::aspects`、宫头、
   角度、虚点、阿拉伯点或中点，不调用星历；结果按类型枚举序、同类型
   按 `bodies` 字典序排列；保留所有可行子格局，因此摇篮的完整排列会
   同时返回摇篮与六合链。
5. 不实现：Group、次相位或其他谐波格局、与角点/虚点/中点相关的格局、
   `Trapeze` 作为独立枚举或别名、解释文本、盘面或 LAP；也不新增选项
   字段或允许自定义成员角色。

## 边界

黄经非有限、任一格局容许度非有限或为负、`min_stellium_bodies` 不在
3..10 时仍返回错误。六合链以六合/冲容许度分别核对四条边；它不要求
任何拱相。只修改 `AspectPatternKind`、名称表与 `aspect_patterns` 输出，
不修改 `Chart`、既有相位表、盘种、界面、LAP 或截图。

## 验证

1. 桩盘 0°/65°/130°/185°：六合链 1 条、摇篮 0 条，成员为
   `{Sun, Moon, Mercury, Venus}`；0°/60°/120°/180° 完整排列时摇篮与
   六合链各 1 条，核对同时报告。
2. 0°/66°/131°/185°：默认六合 5° 不检出，放宽六合容许度至 6° 后检出
   1 条六合链；既有格局结果不变。
3. 真实 DE440s：独立复核每条返回格局的几何、成员顺序、排序、去重与
   星群阈值（含六合链结构分支）。
4. 三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
   Markdown 链接与 `git diff --check` 通过。

## 来源

- 六合链“三条连续六合 + 两端对冲”的结构参考公开仓库
  [moira patterns](https://github.com/TheDaniel166/moira/blob/main/moira/patterns.py)
  的 `Sextile Chain (legacy Trapeze)` 结构说明；
- 摇篮与六合链的结构区别参考
  [Cradle Aspect Pattern](https://astrologist.com/learn/aspects/cradle)；
- Trapeze/Cradle 名称混用的公开讨论参考
  [An Astrologer's Guide To Aspect Patterns](https://www.nylon.com/life/aspect-patterns-in-astrology-explained)；
  本仓库只按公开结构规则自行实现检测与排序，不复制其代码、数据表、
  字符串表或资源。
