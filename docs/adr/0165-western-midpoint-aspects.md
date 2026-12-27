# ADR-0165：西洋中点相位领域

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增 `MidpointAspectOptions`、`MidpointAspect`、
  `MidpointAspectSet` 与 `midpoint_aspects`；实现对 66 个独立中点的五个
  主相位判定；不修改 `Chart`、既有相位表、应用界面、LAP 或截图
- 后续扩展：[ADR-0199](0199-western-dial90-midpoint-tree.md) 增加 90°盘
  与中点树；[ADR-0210](0210-western-midpoint-dials-45-225.md) 增加
  45°/22.5°折叠盘；[ADR-0211](0211-western-midpoint-opposite-aspects.md)
  增加显式 opposite 独立相位（默认 direct-only 不变）；本 ADR 的默认
  1.5°与 Direct 行为不变
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不引入星历、依赖、数据文件、盘种结构或 UI 选择器
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0160](0160-western-chart-midpoints.md)（独立中点表与
  十二锚点）与 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“中点”
  条目
- 决定：只计算“第三锚点对既有 66 个较短弧中点的五个主相位”，使用
  显式且可覆盖的统一容许度；不引入中点树、盘面显示或应用层接入

## 背景

[ADR-0160](0160-western-chart-midpoints.md) 已提供独立中点表：十曜、
上升与中天共 12 个锚点两两组成 66 个中点，每个中点有较短弧中点
`direct` 与其 180° 对点。缺口对照把“中点相位或中点树的其他变体”列为
尚缺。公开中点资料把中点视为敏感点，并说明其他行星或角度可以对其形成
相位；常用中点容许度远小于普通本命相位，传统实践中常见 1.5°（个别作者
建议 1.5°–3°），而现代实现通常把 1.5° 作为中点相位的入口默认值。
这些数值并非所有作者统一的硬规则，因此本 ADR 将其作为可覆盖的入口
默认值，并在结果中记录实际采用的容许度。

既有 `chart_midpoints` 需要宫头来给出中点落宫，同时返回 `direct`/
`opposite` 两个极点。中点相位本身只依赖黄经，不需要宫头；因此本轮
不直接复用需要宫头的 `MidpointSet` 作为唯一输入，而是在同一个 12 锚点
集合和较短弧中点公式上计算相位。这样调用方可在没有有效宫头时单独求
中点相位，且不会为相位判定重复要求宫位数据。

## 决定

1. 新增 `MidpointAspectOptions`（`orb_deg = 1.5`）、`MidpointAspect`、
   `MidpointAspectSet` 与 `midpoint_aspects`。结果保存组成中点的
   `first`/`second`、形成相位的第三锚点 `trigger`、相位类型、direct
   中点黄经、精确角度、角距、相对精确相位的偏差，以及整批采用的
   容许度。
2. 中点固定使用与 `chart_midpoints`、组合中点盘相同的较短弧中点公式：
   先归一化取算术平均，差值超过 180° 时减 180°，再归一到 `[0, 360)`。
   `first < second` 按 `MidpointAnchor` 枚举顺序排列。
3. 对每一对锚点，检查除组成锚点外的其余十个锚点作为 `trigger`。
   不把组成中点本身的锚点作为触发点，避免把中点与自身成员的邻接误记为
   第三点相位。
4. 只以 `direct` 较短弧中点为被相位点。位于对点附近的第三锚点会在
   `direct` 上表现为冲相，而不是另记一条对点的合相；因此不会同时输出
   “对点合相 + direct 冲相”的重复结果。不计算对点的独立相位表。
5. 相位集合固定为五个主相位：合 0°、六合 60°、刑 90°、拱 120°、
   冲 180°。五个主相位共用 `orb_deg`，默认 1.5°，可由调用方覆盖；次相位
   不参与。每一对 midpoint/trigger 至多返回一条最佳匹配（沿用
   `match_aspect` 的“误差最小者”规则）。`orb_deg` 须为非负有限值。
   结果按 `first`/`second` 枚举对顺序、再按 `trigger` 枚举顺序排列。
6. 输入校验：十曜、上升、中天须齐全且黄经有限；不调用星历，不要求
   宫头、GAST、地点或星体黄纬。缺锚点、非有限黄经或非法容许度时返回
   错误。本函数不修改 `Chart`、不写入既有相位表、角点、盘种、LAP 或
   应用界面。
7. 本 ADR 不实现：对点的独立相位表、中点与中点之间的相位、中点树、
   90° 盘/宇宙生物学谐波盘、宫头触发、次相位、按星体/相位分别配置的
   容许度、入相/出相、中点相位搜索或盘面显示。后续若需要这些规则，
   应另行设计并保持本 ADR 的已有一对一语义。
8. 测试：
   - 桩盘覆盖十曜、上升、中天组成的 12 锚点；核对 66 个中点上的
     合/六合/刑/拱/冲、direct 对点以冲相出现、排除组成锚点、结果顺序、
     精确角、角距与偏差，以及默认 1.5° 和自定义 1.0° 的包含/排除；
   - 核对中点相位不依赖宫头与黄纬，错误路径覆盖缺星曜、非有限黄经/
     上升/中天、非法容许度；
   - 真实 DE440s 核对结果与 `chart_midpoints` 的 direct 黄经一致、锚点
     顺序与排除规则、五个主相位类型、角距/偏差/容许度一致性，以及
     默认 1.5°。
9. 不改应用界面；截图不变。三套构建零警告、CTest（18/18、19/19、19/19）
   与全部 29 条 LAP 通过；Markdown 链接与 `git diff --check` 通过。

## 后果

- 领域层现在可以在不需要宫头的情况下计算 66 个独立中点对第三锚点的
  五个主相位；结果仍不写入 `Chart`，不改变已有相位表或盘面，也不提供
  中点树或相位搜索。
- 缺口表中的“中点”仍为“部分”：独立中点表与中点相位已有领域 API，
  更多中点锚点、宫头触发及中点相位搜索等尚未实现；中点树与 90°盘
  已由 [ADR-0199](0199-western-dial90-midpoint-tree.md) 追加。本 ADR
  不改变 25 域的总体计数。

## 来源与边界

- 中点、direct/opposite 极点与较短弧中点规则沿用
  [ADR-0160](0160-western-chart-midpoints.md)；公开中点概念参考
  [Midpoint (astrology)](https://en.wikipedia.org/wiki/Midpoint_(astrology))。
- “其他星体/锚点可对中点形成相位”以及中点联系可按合/冲/刑等主要相位
  检查，参考 [Midpoints: Calculation, Dials and Planetary Pictures](https://astrobot.chat/en/library/knowledge/techniques/modern/midpoint_techniques)
  与公开中点说明；中点容许度常见 1.5° 的讨论可参考
  [Astrological Association Journal](https://www.astrologicalassociation.com/wp-content/uploads/2021/05/c20203202-1.pdf)。
  本仓库只按公开概念与自身统一相位引擎实现，不复制其代码、数据表、
  字符串表或资源。
- 1.5° 是本项目针对中点相位的入口默认值，不是所有作者统一的传统
  硬规则；调用方可按需要覆盖。主相位工程与 1.5° 的组合是本 ADR 的明确
  口径，不把它描述为所有中点体系的唯一做法。

## 后续

- 扩展锚点的中点相位由
  [ADR-0246](0246-western-extended-midpoint-aspects.md) 的
  `midpoint_aspects_extended` 提供；本 ADR 的 12 锚点结果不变。
- 中点与中点相位由
  [ADR-0250](0250-western-midpoint-to-midpoint-aspects.md) 的
  `midpoint_to_midpoint_aspects` 提供；本 ADR 的第三锚点对中点口径不变。
