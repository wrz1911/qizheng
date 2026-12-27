# ADR-0199：西洋 90°盘与中点树

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：新增 `Dial90Options`、`Dial90Position`、
  `Dial90Contact`、`Dial90MidpointPicture`、`Dial90TreeEntry`、
  `Dial90Set` 与 `dial90`；实现位于 `qizheng::western` 核心库；
  不修改 `Chart`、既有中点表/中点相位、盘种、应用界面、LAP 或截图
- 后续扩展：[ADR-0210](0210-western-midpoint-dials-45-225.md) 增加
  45°/22.5°折叠盘与数值精确角中点树；本 ADR 的 90°盘不变
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`docs/adr/0165-western-midpoint-aspects.md`、
  `README.md`、`AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0160](0160-western-chart-midpoints.md) 的十二锚点与较短弧
  中点、[ADR-0165](0165-western-midpoint-aspects.md) 的中点相位，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 21 域“中点”
- 决定：新增 90°盘位置、硬相位接触和按焦点分组的中点树；不做 45°/22.5°
  盘、对点独立相位或界面

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 21 域“中点”原为部分：
已有独立中点表（66 对较短弧中点与对点）和中点相位（第三锚点对中点的
五个主相位），但没有中点树与 90°盘。

公开的 90°盘口径把黄道折成四份：黄经对 90°取模；黄道合、刑、冲在盘上
落到同一位置。汉堡学派的中点点图像还要求焦点星落在另两颗星中点的盘上
合相容许度内，且焦点星不能是组成中点的两颗星之一。

本仓库已有统一的十二锚点（十曜、上升、中天）、较短弧中点与硬相位判定
所需的全部黄经；因此可独立实现 90°盘与焦点分组的中点树，而不需要星历、
宫头或星体黄纬。

## 决定

1. 新增 `Dial90Options { orb_deg = 1.0; }`、`Dial90Position`、
   `Dial90Contact`、`Dial90MidpointPicture`、`Dial90TreeEntry`、
   `Dial90Set` 与 `dial90(chart, options = {})`。
2. `Dial90Position` 保存十二锚点的归一化黄经与盘面位置：
   `dial_position_deg = normalize(longitude) mod 90`；距 90°不足 `1e-9°`
   时按 0°处理，以吸收浮点边界误差。顺序与 `ChartPoint` 枚举一致。
3. `Dial90Contact` 对 `first < second` 的锚点对记录黄道合/刑/冲接触：
   在合（0°）、刑（90°）、冲（180°）中取误差最小者；若误差不超过
   `orb_deg` 则列入，保存 `kind`、`exact_angle_deg`、黄道间隔
   `separation_deg`（0..180）与偏差。同一锚点对至多一条接触。
4. `Dial90Set::midpoint_tree` 按 `ChartPoint` 顺序保存 12 个焦点节点；
   每个节点检查不含该焦点的两两锚点对，以 `midpoint_aspects` 相同的
   较短弧中点为被合相点：焦点与中点在合/刑/冲中取最近者，若误差不超过
   `orb_deg` 则生成 `Dial90MidpointPicture`。焦点不会出现在生成中点的
   两个锚点中；同一焦点/锚点对至多一条图像。图像按 `first < second`
   排列，保存中点黄经、盘面位置、焦点与中点的黄道间隔、相位类型与
   偏差。
5. `Dial90Set::allowed_orb_deg` 保存采用的容许度；`contacts` 与
   `midpoint_tree` 分别保存盘上接触与中点树。
6. 只读取十曜、上升、中天的黄经；不要求宫头、黄纬、GAST、地点或星体
   速度，不调用星历，不修改 `Chart`，不写入相位表、盘种、界面或 LAP。
   无效容许度、缺曜或黄经非有限时返回错误，错误带 `dial 90` 上下文。
7. 本轮不实现：45°/22.5°/360°盘、45°/135°半刑与补八分相在盘上的单独
   处理、对点独立相位、中点与中点相位、宫头/虚点/中点参与、按星体
   容许度、相位搜索、页面/LAP 或解释文本。

## 依据

- 90°盘将黄道折成四份、合/刑/冲落到同一盘面位置，以及中点方程的
  公开说明，见
  [Midpoint dial Lexicon](https://moira-astro.com/lexicon/midpoint-dial)；
  中点接触、盘与行星图像的公开介绍见
  [Midpoints: Calculation, Dials and Planetary Pictures](https://astrobot.chat/en/library/knowledge/techniques/modern/midpoint_techniques)；
- 十二锚点、较短弧中点与对点定义沿用
  [ADR-0160](0160-western-chart-midpoints.md)；中点相位与第三锚点排除
  组成中点的规则沿用 [ADR-0165](0165-western-midpoint-aspects.md)；
- 本仓库只按公开概念与自身中点/相位定义自行编码，不复制第三方的
  代码、数据表、字符串表或资源。

## 验证

- `qizheng.western` 桩盘以 12 个确定黄经核对：
  - 十二锚点的黄经、盘面位置与默认 1.0°容许度；
  - 合/刑/冲接触的锚点顺序、`kind`、精确角、黄道间隔与偏差，确保
    六合 60°等非硬相位不进入接触；
  - 太阳/月亮中点的三相位图像：水星位于中点（合）、金星相距 90°
    （刑）、火星相距 180°（冲）；木星距中点 75°不出现默认容许度内图像；
  - 焦点排除自身、`first < second`、焦点/锚点对顺序、图像中点黄经与
    盘面位置、`orb_deg` 界限；
  - 自定义 30°容许度下太阳/月亮（黄道间隔 30°）按最近硬相位合相进入
    接触；
  - 89.9999999995° 的锚点在盘上归零；拒绝负/非有限容许度，拒绝缺曜
    或非有限黄经，并确认不依赖黄纬与宫头。
- `qizheng.chart_jpl` 用真实 DE440s 本命盘核对盘位置、接触的间隔/偏差
  界限、焦点排除与树的顺序；
- 不调用星历、不改变 `Chart` 或既有点相位；三套构建零警告、CTest
  （18/18、19/19、19/19）与全部 29 条 LAP 通过，本地 Markdown 链接
  无缺失，应用界面与截图未改动。

## 后续

- 扩展 90°盘与中点树由
  [ADR-0247](0247-western-extended-dial90-midpoint-tree.md) 的
  `dial90_extended` 提供；本 ADR 的 12 锚点 `dial90` 不变。
