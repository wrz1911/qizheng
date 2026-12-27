# ADR-0210：西洋 45°/22.5° 折叠中点盘

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `MidpointDialKind`、
  `MidpointDialOptions`、`MidpointDialPosition`、
  `MidpointDialContact`、`MidpointDialPicture`、
  `MidpointDialTreeEntry`、`MidpointDialSet` 与 `midpoint_dial`；位于
  `qizheng::western` 核心库；不修改 `Chart`、既有 `dial90`、中点表/
  相位、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0199](0199-western-dial90-midpoint-tree.md) 的 90°盘与
  中点树、[ADR-0160](0160-western-chart-midpoints.md) 的十二锚点与较短弧
  中点，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 21 域
  “中点”的 45°/22.5°盘缺口
- 决定：新增 45° 与 22.5° 折叠盘位置、盘上接触与中点树；以数值精确角
  表达盘面倍数，不改动既有 90°盘的 `AspectKind` 接口

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 21 域已有独立中点表、
中点相位与 90°盘/中点树，但明确尚无 45°/22.5°盘。公开的汉堡学派盘族
把黄道按模数折叠：90°盘折成四份，45°盘折成八份，22.5°盘折成十六份；
两个锚点在盘上接触，等价于其黄道间隔落在盘面模数的倍数内。

90°盘只涉及 0°/90°/180°，与 `AspectKind` 的合/刑/冲一一对应；22.5°盘
还涉及 22.5°/67.5°/112.5°/157.5° 等并非现有 `AspectKind` 的角度。
为了避免为了盘面角度扩张相位枚举，本轮新增独立的数值精确角接口；既有
`dial90` 保持原样。

## 决定

1. 新增 `MidpointDialKind { FortyFive, TwentyTwoPointFive }`，模数分别
   为 45° 与 22.5°。新增 `MidpointDialOptions { orb_deg = 1.0; }`。
2. 新增 `MidpointDialPosition`：黄经归一化后对模数取模，
   `dial_position_deg` 保存在 `[0, modulus)`；距模数不足 `1e-9°` 时按
   0° 处理。顺序与 `ChartPoint` 枚举一致。
3. 新增 `MidpointDialContact`：对 `first < second` 的锚点对，取黄道间隔
   （0..180）最近的盘面倍数作为 `exact_angle_deg`；同差时偏好较小的
   精确角。`orb_deg = |separation − exact_angle|`，不超过容许度时列入。
   `separation_deg` 保存在 `[0, 180]`；不使用 `AspectKind`。
4. 新增 `MidpointDialPicture`、`MidpointDialTreeEntry` 与
   `MidpointDialSet::midpoint_tree`：对每个焦点，检查不含该焦点的两两
   锚点对，以较短弧中点为被合相点，再用同一盘面倍数匹配焦点与中点；
   焦点不参与生成中点的两个锚点。结果按焦点顺序、锚点对
   `first < second` 排序，每对至多一条。
5. `MidpointDialSet` 保存盘种、模数、容许度、十二个
   `MidpointDialPosition`、`contacts` 与 `midpoint_tree`；容许度默认
   1.0°，可显式覆盖。
6. 只读取十曜、上升、中天的黄经；不要求宫头、黄纬、GAST、地点或速度，
   不调用星历、不修改 `Chart`，不写入相位表、盘种、界面或 LAP。缺曜、
   黄经非有限、盘种非法或容许度非有限/为负时返回错误，错误带
   `midpoint dial` 上下文。
7. 不实现 360°/其他模数、既有 `AspectKind` 映射、对点独立相位、中点与
   中点相位、更多锚点、宫头/虚点参与、页面或 LAP；不改变 `dial90` 的
   90°盘与中点树语义。

## 依据

- 45°盘将黄道折成八份、22.5°盘折成十六份，以及盘面倍数接触与中点树
  的公开说明，参考
  [Midpoint dial Lexicon](https://moira-astro.com/lexicon/midpoint-dial)
  与
  [Midpoints: Calculation, Dials and Planetary Pictures](https://astrobot.chat/en/library/knowledge/techniques/modern/midpoint_techniques)；
- 十二锚点与较短弧中点沿用
  [ADR-0160](0160-western-chart-midpoints.md)；90°盘的 12 锚点顺序、
  焦点排除与结果排序沿用
  [ADR-0199](0199-western-dial90-midpoint-tree.md)；
- 本仓库只按公开的模数折叠/倍数接触概念与自身中点规则自行编码，不复制
  任何第三方代码、数据表或字符串表；数值精确角是本项目为 22.5° 倍数
  选择的显式边界，不是第三方输出 schema。

## 验证

- `qizheng.western` 以 12 个 22.5° 等差锚点核对：
  - 45°盘：12 个盘面位置交替为 0°/22.5°；因为间隔为 45° 倍数的锚点对
    共 30 对，接触数应为 30；核对 Sun–Mercury 45°、Sun–Mars 90°、
    Sun–Saturn 135°、Sun–Neptune 180° 的精确角，并确认 Sun–Moon 22.5°
    在默认 1° 下不接触；
  - 45°盘中点树：Moon 焦点以 Sun/Mercury 为组成对时，其中点为 22.5°，
    焦点与中点精确合；焦点排除、`first < second` 与接触顺序均被核对；
  - 22.5°盘：全部盘面位置归 0；由于任意两锚点间隔均为 22.5° 的倍数，
    接触数应为 66，且每条 `exact_angle_deg == separation_deg`、
    `orb_deg == 0`；核对同一精确中点图像；
  - 错误路径覆盖非法盘种、负/非有限容许度、缺曜、非有限黄经/上升点；
    确认不依赖黄纬与宫头。
- `qizheng.chart_jpl` 以真实 DE440s 本命盘核对 45°/22.5°盘的盘面位置、
  接触间隔/精确角/偏差、容许度上限、焦点排除、中点树顺序，以及接触
  精确角为盘面模数倍数。
- 三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
  本地 Markdown 链接无缺失，应用界面与截图未改动。

## 后果

- 第 21 域“中点”在 90°盘之外新增 45°/22.5°折叠盘与中点树；仍为“部分”，
  因为 360°/其他模数、对点独立相位、更多中点锚点与页面尚未实现；
  25 域总体计数保持**完整 8、部分 17、缺 0**；
- 既有 `dial90`、`midpoint_aspects`、独立中点表与其他领域 API 不受影响；
- 22.5°盘使用数值精确角，调用方不应把 `exact_angle_deg` 强行映射到现有
  `AspectKind`；后续若新增相位名称，应另行设计映射而非改变本接口。

## 来源与边界

本 ADR 只使用公开的汉堡学派盘族折叠/倍数概念与本仓库既有点几何。
没有引入新的星历、数据表、依赖或页面；不声称与任何商业软件的 45°/
22.5°盘中点密度、容许度、排序或界面一致。

## 后续

- 扩展 45°/22.5° 折叠盘由
  [ADR-0248](0248-western-extended-folded-midpoint-dials.md) 的
  `midpoint_dial_extended` 提供；本 ADR 的 12 锚点 `midpoint_dial`
  不变。
