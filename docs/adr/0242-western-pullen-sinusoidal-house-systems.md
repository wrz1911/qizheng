# ADR-0242：西洋宫制 Pullen Sinusoidal Delta 与 Sinusoidal Ratio

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`HouseSystem` 末尾追加 `PullenSD` 与
  `PullenSR`，并在 `house_cusps` 中实现两套宫制；
  `app/src/western_view_model.cpp` 仅补宫制名称映射；不修改其余宫制、
  `Chart`、星历、盘种、应用输入选择器、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `app/src/western_view_model.cpp`、`tests/western_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0157](0157-western-house-systems-completion.md) 与
  [ADR-0241](0241-western-vehlow-meridian-house-systems.md) 的后续说明；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0155](0155-western-house-systems-extension.md)、
  [ADR-0157](0157-western-house-systems-completion.md) 与
  [ADR-0241](0241-western-vehlow-meridian-house-systems.md)
- 决定：按 Walter Pullen 公开描述的两套正弦宫宽律，在上升/中天的黄道
  象限内按较小象限压缩、较大象限扩张分配三宫宽度；SD 使用等差宫宽，
  SR 使用等比宫宽并数值解 `r`

## 背景

第三方功能缺口对照在第 25 域记录“更多少见宫制”仍缺。ADR-0155 与
ADR-0157 已实现 11 种，ADR-0241 追加 Vehlow 与 Meridian；本轮再按
公开说明补两套较少见宫制：

- **Pullen SD（Sinusoidal Delta）**：由公开的“正弦变差”宫宽律定义；
  较小象限的三宫宽度为 `x+n, x, x+n`，较大象限为 `x+3n, x+4n, x+3n`；
- **Pullen SR（Sinusoidal Ratio）**：由公开的“正弦比例”宫宽律定义；
  较小象限为 `rx, x, rx`，较大象限为 `xr³, xr⁴, xr³`，`r ≥ 1` 数值求解。

两套系统都是**黄道象限上的宫宽律**：上升与中天由既有球面几何求得，
宫宽在各自象限内累计得到其余宫头，不引入星历或新数据。

## 决定

1. `HouseSystem` 末尾追加 `PullenSD` 与 `PullenSR`（保持既有枚举值）。
2. 两套宫制共用黄道象限划分：
   - `A` 为上升、`M` 为中天、`I = M + 180°` 为天底、`D = A + 180°`
     为下降；
   - 象限大小 `q₁ = normalize(I − A)`（宫 1–3）与
     `q₂ = normalize(D − I)`（宫 4–6）；
   - 要求 `q₁ + q₂ = 180°`（即上升、天底、下降、中天按黄道顺序）；
     否则返回错误 `pullen house cusps require ordered ecliptic
     quadrants`，不静默产生重叠宫头；
   - 令 `q = min(q₁, q₂)`；较小象限的一对（宫 1–3 与 7–9，或宫 4–6
     与 10–12）使用压缩宫宽，另一对使用扩张宫宽；每象限三宫宽按
     `（侧翼, 中间, 侧翼）` 排列，宫 1 从上升起累加。
3. Sinusoidal Delta（`PullenSD`）：
   - `n = (90° − q)/4`，`x = (q − 30°)/2`；
   - `q ≥ 30°` 时压缩象限宽 `x+n, x, x+n`，扩张象限宽
     `x+3n, x+4n, x+3n`；
   - `q < 30°` 时压缩象限宽改为 `q/2, 0, q/2`（Pullen/Astrolog 6.10
     的零宽修正）；扩张象限仍按原公式。
4. Sinusoidal Ratio（`PullenSR`）：
   - 令 `x = q/(2r+1)`，在 `r ≥ 1` 上数值求解
     `q·r³(2+r)/(2r+1) = 180° − q`（本实现用倍增上界与二分）；
   - 压缩象限宽 `rx, x, rx`，扩张象限宽 `xr³, xr⁴, xr³`；
   - `q ≤ 1e-12` 时取极限：压缩 `0, 0, 0`、扩张 `0, 180°, 0`。
5. 宫头 1/4/7/10 分别等于上升、天底、下降与中天；不依赖星历、不修改
   `Chart`/相位/落宫/盘种或默认宫制；未知宫制与公共输入校验沿用原有
   行为。
6. 应用侧只在 `house_system_name` 增加两个名称映射；输入选择器仍只提供
   Placidus/整宫制，LAP 与截图不变。

## 验证

- 等宫退化：地方恒星时 `0°`、真黄赤交角 `23.4°`、纬度 `0°` 时上升
  `90°`、中天 `0°`，`q₁=q₂=90°`；`PullenSD` 与 `PullenSR` 的 12 宫头
  逐项等于 `90°,120°,…,60°`。
- 宽度不变量：在 65°N、66°N 与 89°N 的样例上核对
  - 宫头 1/3/6/9（索引 0/3/6/9）分别等于上升、天底、下降、中天；
  - 12 宫宽之和为 `360°`，对宫宫宽相等；
  - 压缩/扩张象限宽之和分别为 `q` 与 `180°−q`，每象限侧翼宫宽相等；
  - SD `q ≥ 30°` 时压缩 `w₁−w₂ = n`、扩张 `w₂−w₁ = n`；`q < 30°`
    时压缩中宫宽为 `0`、侧翼为 `q/2`，扩张仍满足差值 `n`；
  - SR 时压缩与扩张比值相等且满足
    `q·r³(2+r)/(2r+1) = 180°−q`。
- 89°N 样例（`q < 30°`）验证 SD 零宽修正与 SR 的求解仍可计算。
- 上升/天底/下降/中天不按黄道顺序时（70°N、恒星时 `240°`），两套宫制
  均返回错误。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用仅补宫位制名称映射、界面与截图未改动；本地 Markdown
  链接无缺失。

## 来源

- Walter D. Pullen 的 Sinusoidal House Systems 公开说明
  <https://www.astrolog.org/astrolog/astsine.htm>（本次获取受网络限制
  未成功，公式按其公开转述核对）；公开转述另见
  [Moira Pullen Sinusoidal Admission Doctrine](https://github.com/TheDaniel166/moira/blob/main/wiki/01_doctrines/houses/pullen_sinusoidal_admission_doctrine.md)
  以及 [Swiss Ephemeris 文档](https://sources.debian.org/src/libswe/2.10.03-3/doc/swisseph.md/)；
- 本仓库按上述公开数学定义独立实现宫宽律与求解器，不复制任何软件代码、
  数据表、字符串表或资源；不包含 Pullen SD/SR 之外的新宫制或盘种/界面
  选择器。
