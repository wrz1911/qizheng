# ADR-0182：西洋相位格局变体（摇篮与大六合）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`AspectPatternKind` 末尾追加 `Cradle` 与
  `GrandSextile`；`aspect_patterns` 在原有七类之外新增摇篮与大六合检测，
  `aspect_pattern_name` 追加“摇篮”“大六合”；不修改 `Chart`、既有相位
  表、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0171](0171-western-aspect-patterns.md)；不引入星历、
  依赖、数据文件、盘种结构或 UI 选择器
- 承接：[ADR-0171](0171-western-aspect-patterns.md)（相位格局基础）、
  [ADR-0156](0156-western-secondary-aspects.md)（相位与容许度）与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“格局”条目
- 决定：只追加摇篮与大六合两类；沿用既有六合/拱/冲容许度选项，不新增
  选项字段；不实现梯形/六合链、Group、次相位格局或角点/虚点/中点参与

> 后续扩展：[ADR-0184](0184-western-aspect-sextile-chain.md) 增加六合链
> （Sextile Chain）；本 ADR 的摇篮与大六合语义不变。

## 背景

[ADR-0171](0171-western-aspect-patterns.md) 交付了十曜黄经上的基础七类
格局（大三角、T 三角、大十字、Yod、风筝、神秘矩形、同星座星群），并在
边界中明确未做摇篮/梯形、Group 与大六合。公开格局资料把以下两类列为
常见变体：

- **摇篮（Cradle，也常称 Trapeze）**：四颗星曜组成 1 个对冲、2 个拱相
  与 3 个六合，四点沿半圆约每 60° 排列，形如梯形；两曜为对冲轴，另两曜
  位于轴同侧并分别与轴的两端成拱/六合，支撑两曜互相六合；
- **大六合（Grand Sextile，也称 Star of David）**：六颗星曜约每 60° 一颗，
  构成闭合的六条六合环，视觉上为六芒星；几何上同时含两个大三角与三条
  对冲。

两者的相位闭合条件与既有格局一样，依赖黄经差和容许度；各公开资料的
容许度与附加解释并不统一。本仓库只实现可单测的几何判定，不把隐含的
解释层、附加门槛或别派口径当唯一传统。

## 决定

1. 在 `AspectPatternKind` 末尾追加 `Cradle` 与 `GrandSextile`，保留原有
   七个枚举值与顺序；`aspect_pattern_name` 在名称表末尾追加“摇篮”
   “大六合”，未知枚举仍返回空。
2. 摇篮判定：对每个四曜组合，找到一对成对冲的星曜作为轴，检查另两曜
   的两种排列是否满足公开的 1 冲 + 2 拱 + 3 六合：轴两曜成冲；一支撑与
   轴首成拱、另一支撑与轴尾成拱；两支撑互相六合；轴首与另一支撑、轴尾
   与前一支撑各成六合。各边使用既有 `opposition_orb_deg`、
   `trine_orb_deg`、`sextile_orb_deg`。同一四曜最多返回一条摇篮。
3. 大六合判定：对每个六曜组合，按黄经升序排列后检查相邻（含首尾回绕）
   正向黄经差都在 `60° ± sextile_orb_deg` 内，即构成闭合六条六合。
   几何上自动带来的两个大三角与三条对冲只作为结构含义，不作为额外
   admission 门槛（公开结构定义以六条六合为闭合条件）；同一六曜最多
   返回一条大六合。
4. 成员顺序：摇篮先列对冲轴两曜（按 `Body` 枚举升序），再列两支撑
   （按 `Body` 枚举升序）；大六合按 `Body` 枚举升序。两者都不填写
   `sign`（仅星群使用共同星座）。
5. 沿用 [ADR-0171](0171-western-aspect-patterns.md) 的输入契约：只读取
   `Chart::bodies` 的十曜黄经，不读取 `Chart::aspects`、宫头、角度、
   虚点、阿拉伯点或中点，不需要地球定向或纬度，不调用星历；结果仍按
   类型枚举序、同类型按星座与 `bodies` 字典序排列，并保留所有可行子
   格局（例如大六合同时会列出其中的大三角、神秘矩形与摇篮）。
6. 不实现：梯形/六合链（Trapeze/Sextile Chain）、Group、次相位或其他
   谐波格局、角点/虚点/中点参与、解释文本、盘面或 LAP；也不新增格局
   选项字段或允许自定义成员角色。

## 边界

黄经非有限、任一格局容许度非有限或为负、`min_stellium_bodies` 不在
3..10 时仍返回错误。摇篮在以既有容许度分别核对六条边时，若某边超出
对应容许度则不成立；大六合只以六合容许度检查六条环边，拱与冲的隐含
关系不被单独门控。不修改 `Chart`、既有相位表、盘种、界面、LAP 或
截图。

## 验证

1. 桩盘：四曜 0°/60°/120°/180° 检出且仅检出一条摇篮，成员顺序为
   `{Sun, Venus}`（轴）+ `{Moon, Mercury}`（支撑）；六曜
   0°/60°/120°/180°/240°/300° 检出且仅检出一条大六合，成员为按
   `Body` 枚举升序的六曜。
2. 容许度：摇篮某边超出默认拱/六合容许度时默认不检出，放宽对应容许度
   后检出；大六合第六曜偏移 6°（相邻两段为 66°/54°）时默认六合 5° 不
   检出，放宽六合容许度至 6° 后检出；既有七类格局结果不变。
3. 真实 DE440s：对每条返回格局独立复核几何、成员顺序、结果排序、
   去重与星群阈值（含新增两类的结构分支）。
4. 三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
   Markdown 链接与 `git diff --check` 通过。

## 来源

- 摇篮的 1 冲 + 2 拱 + 3 六合与四点约每 60° 排列参考
  [Cradle Aspect Pattern: One Opposition, Two Trines, Three Sextiles](https://astrologist.com/learn/aspects/cradle)
  与公开仓库
  [moira patterns](https://github.com/TheDaniel166/moira/blob/main/moira/patterns.py)
  的结构说明；
- 大六合由六曜约每 60° 构成六条六合、几何上含两个大三角与三条对冲参考
  [Grand sextile (astrology) 定义](http://alexandria.sensagent.com/alexandria-workstation-2011/v2.1/search.main.jsp?w=Grand+sextile+(astrology)&sl=en&tl1=en&dl=en)
  与
  [moira patterns](https://github.com/TheDaniel166/moira/blob/main/moira/patterns.py)
  的公开结构说明；
- 基础七类的容许度与几何约定沿用
  [ADR-0171](0171-western-aspect-patterns.md) 及其
  [Aspect Configurations](https://astrobot.chat/en/library/knowledge/reference/configurations/aspect_configurations)
  来源。

本仓库只按上述公开结构规则自行实现检测与排序，未复制任何第三方代码、
数据表、字符串表或资源。
