# ADR-0250：西洋中点与中点相位

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `MidpointToMidpointAspectOptions`、
  `MidpointToMidpointAspect`、`MidpointToMidpointAspectSet` 与
  `midpoint_to_midpoint_aspects`；位于 `qizheng::western` 核心库；不修改
  `chart_midpoints`、`midpoint_aspects`、`midpoint_aspects_extended`、
  `chart_midpoints_extended`、`Chart`、星历、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0165](0165-western-midpoint-aspects.md) 与
  [ADR-0246](0246-western-extended-midpoint-aspects.md) 的后续说明；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0160](0160-western-chart-midpoints.md) 的 12 锚点独立中点
  表、[ADR-0165](0165-western-midpoint-aspects.md) 与
  [ADR-0211](0211-western-midpoint-opposite-aspects.md) 的中点相位，以及
  [ADR-0245](0245-western-extended-midpoints-with-hermetic-lots.md) 至
  [ADR-0248](0248-western-extended-folded-midpoint-dials.md) 的 19 锚点
  扩展
- 决定：新增独立的 12 锚点中点对中点相位 API，把两个不同中点的较短弧
  （direct）黄经按五主相位比较；共享组成锚点的中点对默认保留，可显式
  排除

## 背景

[ADR-0165](0165-western-midpoint-aspects.md) 的 `midpoint_aspects` 比较
的是“第三锚点”与一个中点（中点与星体/点），
[ADR-0246](0246-western-extended-midpoint-aspects.md) 只在 19 个扩展
锚点上延续同一结构。项目现有的中点接口都不比较两个中点彼此之间的关系，
文档与缺口第 21 域仍记录“中点与中点相位”未做。

公开中点/宇宙生物学资料通常以 `X = Y/Z` 形式给出中点图像，并讨论
两个中点轴之间的关系；本仓库此前保持中点为独立几何点，不把
`X` 限定为本命锚点。本轮把该缺口明确为一个独立领域 API：比较两个
不同中点的 direct 中点黄经；因为中点轴相差 180° 对点，两个轴的
关系由 direct 对 direct 的五主相位完整表达，不另列 opposite 极点。

## 决定

1. 新增 `MidpointToMidpointAspectOptions`：
   - `orb_deg` 默认 1.5°，须有限且非负；
   - `exclude_shared_anchors` 默认 false：保留共享组成锚点的中点对；
     设为 true 时仅保留四个组成锚点互不相同的两个中点。
2. 新增 `MidpointToMidpointAspect`：保存第一个中点的锚点
   `first`/`second`（枚举序 `first < second`）、第二个中点的锚点
   `third`/`fourth`（枚举序 `third < fourth`）、主相位
   `kind`、两个中点黄经 `first_midpoint_longitude_deg`/
   `second_midpoint_longitude_deg`、精确角、两中点黄道间隔与偏差。
3. 新增 `MidpointToMidpointAspectSet`：`allowed_orb_deg`、
   `exclude_shared_anchors` 与 `aspects`；`aspects` 按第一个中点对顺序、
   再按第二个中点对顺序排列，中点对顺序与 `chart_midpoints` 的 66 对
   顺序一致。
4. 新增 `midpoint_to_midpoint_aspects(chart, options)`：
   - 取十曜、上升与中天共 12 个锚点的黄经，按与 `chart_midpoints`
     相同的较短弧规则求 66 个中点；
   - 对每两个不同中点（按中点对顺序 left < right）以
     `options.orb_deg` 匹配合 0°、六合 60°、刑 90°、拱 120°、冲 180°
     五主相位中误差最小的一条；每对中点至多一条结果；
   - 不单独检查任一中点的 opposite 极点，不把中点与 another 锚点的
     关系混入；不包含次相位、宫头/交点/虚点锚点、19 锚点扩展或
     中点-锚点相位；
   - 只读取十曜、上升与中天黄经；不要求宫头、速度、黄纬、地点或
     地球定向，不调用星历、不写入 `Chart`、不修改既有中点表/中点
     相位/扩展中点 API、盘种、界面或 LAP。
5. 不包含 19 锚点扩展中点对、其他锚点（交点、莉莉丝、宫头等）的中点
   对、opposite 极点独立行、按极向分别设置容许度、入相/出相、相位
   搜索、解释文本或页面/LAP。

## 验证

- 桩测试（十曜 0/190.4/10/20/30/40/50/180/70/350，上升 100°、中天
  15°，12 个锚点）：默认选项返回 148 条，首条为 Sun/Moon 对
  Sun/Mercury 的 275.2°/5.0° 刑相（精确角 90°、间隔 89.8°、偏差
  0.2°），末条为 Uranus/Pluto 对 Neptune/Ascendant 的 265°/85° 冲相；
  `exclude_shared_anchors=true` 返回 118 条，首条为 Sun/Moon 对
  Mercury/Uranus 的 275.2°/95.0° 冲相（间隔 179.8°、偏差 0.2°），
  且全部结果四个组成锚点互不相同；
  - `orb_deg=0.2` 时为 121 条（含共享）/101 条（排除共享），
    `orb_deg=0.1` 时为 87 条（含共享）/77 条（排除共享）；0.1° 时首条
    共享项与 0.2° 排除共享项均被排除；
  - 修改宫头、地球定向、速度与非太阳黄纬不改变结果；错误路径覆盖
    非法/非有限容许度、缺十曜、非有限十曜黄经、非有限上升/中天；
  - 真实 DE440s 对真实本命盘重建 12 锚点与 66 个中点，独立重算默认、
    `exclude_shared_anchors=true` 与 `orb_deg=0.5` 三种选项的全部结果，
    逐字段比较。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；本轮未改动应用代码，界面与截图未改动；本地 Markdown 链接
  无缺失。

## 来源

- 中点定义与较短弧规则沿用
  [ADR-0160](0160-western-chart-midpoints.md)；中点相位与对点规则沿用
  [ADR-0165](0165-western-midpoint-aspects.md) 与
  [ADR-0211](0211-western-midpoint-opposite-aspects.md)；扩展锚点沿用
  [ADR-0245](0245-western-extended-midpoints-with-hermetic-lots.md) 至
  [ADR-0248](0248-western-extended-folded-midpoint-dials.md)；
- 公开中点概念参考
  [Midpoint (astrology)](https://en.wikipedia.org/wiki/Midpoint_(astrology))；
  中点图像与容许度讨论参考
  [Midpoints: Calculation, Dials and Planetary Pictures](https://astrobot.chat/en/library/knowledge/techniques/modern/midpoint_techniques)
  与 [Astrological Association Journal](https://www.astrologicalassociation.com/wp-content/uploads/2021/05/c20203202-1.pdf)；
- 本仓库按既有较短弧中点规则、自身 `Chart` 与统一五主相位匹配独立
  实现，不复制软件代码、数据表、字符串表或资源；本 ADR 明确“两个不同
  中点的 direct 黄经之间的五主相位，默认包含共享锚点、可选排除”是本
  项目的独立接口定义，不把它写成唯一的历史做法。

## 后续

- 19 个扩展锚点的中点与中点相位由
  [ADR-0252](0252-western-extended-midpoint-to-midpoint-aspects.md) 的
  `midpoint_to_midpoint_aspects_extended` 提供；本 ADR 的 12 锚点口径
  不变。
- 中点对中点的 opposite 极点选项由
  [ADR-0254](0254-western-midpoint-to-midpoint-opposite-pole.md) 的
  `include_opposite` 与 `MidpointPole pole` 提供；默认关闭，本 ADR 的
  direct 对 direct 口径不变。
