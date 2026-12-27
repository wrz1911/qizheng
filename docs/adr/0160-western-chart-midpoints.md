# ADR-0160：独立中点表领域

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增 `MidpointAnchor`、`MidpointPosition`、
  `MidpointSet`、`chart_midpoints` 与 `midpoint_anchor_name`；十曜、上升
  与中天两两组合共 66 对；不修改 `Chart`、相位、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不改星历、依赖、数据、盘种结构或 UI 选择器
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0036](0036-western-composite-domain.md) 与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“中点”条目
- 决定：只实现由已建 `Chart` 派生的独立中点表；复用组合中点盘既有的
  较短弧中点规则，不调用星历，不新增数据文件或第三方代码

## 背景

组合中点盘（ADR-0036）已经在领域内使用较短弧中点合成两张本命盘，
但此前只有组合盘内部的中点，没有把单张盘内星曜与角度两两组合的独立
中点表。缺口对照把“中点”列为缺失领域，并指出第三方提供独立中点表
与中点相位。

本仓库已有完备的十曜、上升、中天与宫头数据，独立中点表只需要在单张
`Chart` 上做黄经算术与宫位判定。为保持与组合盘一致、避免出现两套定义，
本轮把组合盘中的较短弧中点逻辑抽为内部共用函数，再在其上新增中点表
API；本轮不计算中点相位，也不把中点写回 `Chart`。

## 决定

1. 新增 `MidpointAnchor`，顺序固定为十曜（太阳、月亮、水星、金星、
   火星、木星、土星、天王星、海王星、冥王星）再加 `Ascendant` 与
   `Midheaven`。`MidpointPosition` 保存 `first`、`second`、两个极点的
   黄经、星座/度数与落宫；`MidpointSet` 保存全部 `positions`。
   `midpoint_anchor_name` 返回“太阳”至“中天”的 12 个中文名，未知枚举
   值为空。
2. `chart_midpoints(const Chart&)` 按 `first < second` 的锚点枚举顺序
   枚举十曜、上升、中天的全部两两组合，共 66 对；`positions` 的顺序
   固定。每对的 `direct_longitude_deg` 为较短弧中点，
   `opposite_longitude_deg` 为其加 180° 后的对点，两者都归一到
   `[0, 360)`。
3. 较短弧中点沿用组合中点盘（ADR-0036）的定义：先归一化两黄经 `a`、`b`，
   取 `value = (a + b) / 2`；当 `|a − b| > 180°` 时 `value` 减 180°，
   最后归一到 `[0, 360)`；`|a − b|` 恰为 180° 时保留归一化算术平均。
   恰为 180° 时两个中点本身就是一条相隔 180° 的轴，`direct` 与
   `opposite` 两个极点共同表达该轴，因此该平分约定不改变中点轴。组合盘
   原先内联的同一公式改为调用该共用函数，组合盘计算结果不变。
4. `direct` 与 `opposite` 各自用 `zodiac_position` 求星座/度数，用
   `house_of_longitude` 按本命宫头判定落宫；中点没有独立速度、逆行或
   相位字段。
5. 输入校验：十曜必须全部存在且黄经有限；上升与中天必须有限；十二宫头
   必须有限；对每一对的两个极点都必须能用 `house_of_longitude` 判定宫位，
   否则返回错误。函数只读取调用方给出的 `Chart`，不调用 provider、不
   重新求星历、不静默选择宫位或替换缺失星曜。
6. 中点表是独立领域 API：不修改 `Chart`、`BodyPosition`、`Aspect`、
   既有组合中点盘、应用盘种、盘面、LAP 或截图；不计算中点相位、中点与
   星曜的相位或更多中点锚点，也不提供中点树 UI。
7. 测试：
   - 桩盘：`Angles{100°, 15°}`，十曜黄经包含 0°/190°、0°/180°、
     0°/350°，等宫宫头从 100° 起每 30°；核对 66 对与首尾顺序，
     核对 `Sun/Moon`、`Sun/Mercury`、`Sun/Uranus`、`Sun/Pluto`、
     `Mercury/Midheaven`、`Moon/Midheaven`、`Ascendant/Midheaven`、
     `Pluto/Ascendant` 的较短弧中点、对点、星座/度数与落宫，覆盖跨 0°、
     恰 180° 与跨 180°；核对 12 个中文锚点名与未知枚举空值；
   - 错误路径：缺十曜之一、星体黄经非有限、上升/中天非有限、宫头非有限、
     宫头不覆盖中点；
   - 真实 DE440s：在本命盘上核对 66 对、首尾顺序、对点为
     `direct + 180°`、星座与落宫字段一致，以及日月中点与盘上太阳/月亮
     黄经按同一较短弧规则求得的结果一致。
8. 不改应用界面；截图不变。
9. 验证：三套构建零警告；CTest（18/18、19/19、19/19）与全部 29 条 LAP
   通过；Markdown 链接与 `git diff --check` 通过。

## 后果

- 领域层现在可以直接从单张本命盘取得独立中点表，且与组合中点盘共用
  同一较短弧中点规则，不会因两处公式各自演化而分叉。
- 中点表仍与相位、盘面、LAP 分离；后续若要显示中点相位或中点树，
  需要单独设计参与者和界面，而不是改变本 ADR 的“只算位置”语义。

## 来源与边界

- 较短弧中点规则来自本仓库组合中点盘（[ADR-0036](0036-western-composite-domain.md)），
  该规则也是公开占星中点概念的算术定义；公开说明参考
  [Midpoint (astrology)](https://en.wikipedia.org/api/rest_v1/page/mobile-html/Midpoints_in_astrology)。
  本仓库只使用自身的公式与类型化实现，不复制任何软件的代码、数据表、
  字符串表或资源。
- 中点仅由已建 `Chart` 的黄经、角度与宫头派生，不引入新的星历、数据或
  依赖，也不改变组合盘、相位或现有盘种的结果。

## 后续

- 含七赫尔墨斯点的 19 锚点 171 对扩展中点表由
  [ADR-0245](0245-western-extended-midpoints-with-hermetic-lots.md) 的
  `chart_midpoints_extended` 提供；本 ADR 的 12 锚点 66 对表与
  较短弧规则不变。
