# ADR-0157：西洋宫制补齐（Koch、Equal(MC)、Morinus、Topocentric）

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：`HouseSystem` 追加 Koch、Equal(MC)、Morinus、
  Topocentric 四种；领域 `house_cusps` 按公开球面几何独立实现；应用只
  增补宫制名称映射；默认宫制、输入面板、LAP 与截图不变
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`app/src/western_view_model.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不改星历、依赖、数据、盘种结构或界面选择器
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0155](0155-western-house-systems-extension.md) 与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“多宫制”条目
- 决定：只采用公开宫制定义与本仓库球面几何；不复制任何软件的源码、
  数据表或资源；不新增星历调用或第三方依赖

## 背景

ADR-0155 已加入 Porphyry、Equal、Alcabitius、Campanus、Regiomontanus，
连同原有 Placidus、整宫制共七种。第三方缺口对照列出的主要宫制还缺
Koch、Morinus、Topocentric 与 Equal(MC)；本仓库现有 LAST、真黄赤交角、
纬度与上升/中天即可完成它们，不需要新的星历数据。本轮补齐后，常见
宫制已覆盖，应用输入面板仍只在后续 UI 阶段接入。

## 决定

`HouseSystem` 在现有七个枚举值之后追加 `Koch`、`EqualMC`、`Morinus`、
`Topocentric`；原有枚举值与默认宫制（Placidus）不变。所有宫制仍共用
LAST、真黄赤交角与纬度的有限性/范围校验；不静默改用其他宫制。记
`θ` 为地方视恒星时、`ε` 为真黄赤交角、`φ` 为地理纬度、`MC` 为精确
中天黄经、`Asc(θ)` 为对应恒星时的上升黄经。

1. **Koch**：中天点赤纬 `δ_MC = asin(sin MC·sin ε)`，中天点半日弧
   `SA = acos(−tan φ·tan δ_MC)`。11、12、2、3 宫头分别取
   `Asc(θ−2SA/3)`、`Asc(θ−SA/3)`、`Asc(θ+SA/3)`、`Asc(θ+2SA/3)`；
   1/4/7/10 宫头取上升、天底、下降、中天，5/6/8/9 取对应宫头的 180°
   对宫。`|φ| ≥ 90°−ε` 或 `SA` 的余弦自变量超出 `[−1, 1]` 时返回
   `Koch house cusps are undefined at this latitude`，不做 Porphyry
   回退。这延续 Placidus 只报错、不静默替代的边界策略。
2. **Equal(MC)**：第 10 宫头取精确中天，第 n 宫头为
   `MC + (n−10)·30°` 模 360°。第 1 宫头为 `MC+90°`，不保证与上升重合。
   在合法纬度内均可计算。
3. **Morinus**：以 `θ+(n−10)·30°` 为天赤道分点的赤经 `α_n`，按
   `λ_n = atan2(sin α_n·cos ε, cos α_n)` 投影到黄道。宫头不依赖地理
   纬度或上升；第 10 宫头一般不等于精确中天。该式是把赤道点沿黄道
   纬度圈投影到黄道的坐标转换，与“求黄道上有指定赤经的点”的
   `atan2(sin α, cos α·cos ε)` 不是同一个函数。
4. **Topocentric**：11/12/2/3 宫头分别用 `H=30°/60°/120°/150°` 与极
   因子 `1/3、2/3、2/3、1/3`；令 `tan P = tan φ·factor`、
   `R = θ+H−90°`，宫头为
   `atan2(cos R, −(sin R·cos ε + tan P·sin ε))`；1/4/7/10 宫头取上升、
   天底、下降、中天，5/6/8/9 取对应宫头的 180° 对宫。极因子与 H 的
   对应按公开的 Polich–Page 定义固定。
5. 应用层只补 `house_system_name` 的四个名称映射：`"Koch"`、
   `"Equal(MC)"`、`"Morinus"`、`"Topocentric"`。输入面板、CLI、LAP
   与盘面文案仍只提供 Placidus/整宫制，因此不改界面、截图或 LAP
   场景。

## 兼容性

- 枚举值只追加在末尾，原有七个值和默认 Placidus 不变；新增宫制只有
  调用方显式选择时才生效。
- 不改变 `Angles`、`HouseCusps`、`house_of_longitude`、`ChartRequest`
  或 `ChartOptions` 的默认值；所有调用方仍需显式提供 LAST、交角与纬度。
- 不新增运行期星历查询；`house_cusps` 只做球面几何运算，结果可离线复现。
- 应用层 switch 映射补齐后，严格构建无未覆盖枚举警告。

## 验证

- 以同一组六个地点（J2000 51.5°N、2025 北京、赤道、60°N 10°W、
  悉尼南纬 33.9°、65°N）核对 Koch、Equal(MC)、Morinus、Topocentric
  每种全部 12 宫头，阈值 `1e-4°`；参考值为开发期数值对照，不进入构建
  依赖或运行时。
- Koch 在 66°N 可计算，在 67°N 返回错误；与 Placidus 的极区错误路径
  分开测试。
- 既有 Placidus/Porphyry/Equal/Alcabitius/Campanus/Regiomontanus 参考
  与整宫制测试保持通过；三套构建零警告、CTest（18/18、19/19、19/19）
  与既有 29 条 LAP 全部通过。
- 不改应用界面；截图不变；Markdown 链接与 `git diff --check` 通过。

## 来源与边界

- Walter Koch 与 Elisabeth Knappich《Geburtsort-Häusertabellen》；
  Holden《The Elements of House Division》（1977）的 Koch 章节（以上
  历史与公式归属转引自公开宫制说明）；
- Jean-Baptiste Morin《Astrologia Gallica》（1661）第十七卷；
- Wendel Polich 与 A. P. Nelson Page《The Topocentric System of
  Houses》（1961）；
- 公开说明性整理：
  [libephemeris house-systems.md](https://github.com/g-battaglia/libephemeris/blob/8651f148d91f6a0aee0f3aefc0d9b50071376332/docs/reference/house-systems.md)
  与 [House (astrology)](https://en.wikipedia.org/wiki/House_(astrology))；
- 数值对照只用于开发期核对（与前述 ADR-0016/0155 相同的开发期工具），
  不复制任何实现代码、数据表或资源；本仓库公式按上述定义独立实现。

## 后续

- 应用宫制选择器、LAP 选项与盘面说明的接入留到 UI 阶段；
- 更多少见宫制、恒星黄道/ayanamsa、交点/虚点与其余长期目标不在本轮；
- 本轮不改变相位、宫位落宫、返照、流年、推运、组合、关系、比较盘
  结构或默认行为。
- Vehlow 与 Meridian 两套较少见宫制由
  [ADR-0241](0241-western-vehlow-meridian-house-systems.md) 追加；本 ADR
  的十一种宫制与错误策略不变。
