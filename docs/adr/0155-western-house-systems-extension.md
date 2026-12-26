# ADR-0155：西洋宫制扩展（Porphyry、Equal、Alcabitius、Campanus、Regiomontanus）

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：领域 `HouseSystem` 新增 Porphyry、Equal、
  Alcabitius、Campanus、Regiomontanus 五种；应用只增加宫制名称映射，
  输入面板与 LAP 的宫制选择器仍只提供 Placidus/整宫制；领域测试以六组
  地点核对全部十二宫头，三套构建、CTest 与 29 条 LAP 通过；不改截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`app/src/western_view_model.cpp`（名称映射）、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不改本命/返照/流年/推运/组合/关系/比较盘结构，不改
  `ChartOptions` 默认宫制，不改界面布局、LAP 命令或截图
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md) 的西洋本命盘
  与宫制范围、既有 `Placidus`/`WholeSign` 实现，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 中“多宫制”条目
- 决定：按公开宫制几何定义独立推导实现；不复制任何软件代码、表或数据；
  不引入新星历或运行时依赖

## 背景

现有西洋领域只有 Placidus 与整宫制两种宫制。第三方缺口对照把
“Koch、Porphyry、Regiomontanus、Campanus、Equal 等其他宫制”列为
P0 基础缺口；本轮先补齐其中不依赖新数据、可用现有
LAST/真黄赤交角/纬度直接完成的五种。Koch、Morinus、Topocentric、
Equal(MC) 以及应用宫制选择器留到后续里程碑。

按当前长期目标，界面与交互视觉细节最后处理；因此本轮不修改输入面板、
LAP 选项、盘面说明或截图，只扩展领域接口与测试，并保留应用标签映射，
以便后续接入。

## 决定

1. `HouseSystem` 在现有 `Placidus`、`WholeSign` 之后追加
   `Porphyry`、`Equal`、`Alcabitius`、`Campanus`、`Regiomontanus`；
   现有枚举值与默认宫制不变。
2. 五种宫制按以下公开定义实现，所有角度先归一到 `[0, 360)`：
   - **Porphyry**：令 `A=Asc`、`M=MC`、`I=M+180°`、`D=A+180°`；
     对 `A→I`、`I→D`、`D→M`、`M→A` 四个前向黄道弧各三等分，
     1/4/7/10 宫头为 `A/I/D/M`，其余宫头取对应象限的两分点。
   - **Equal**：1 宫头取精确 `Asc`，第 `n` 宫头为
     `Asc+30°(n−1)`；中天不强制等于第 10 宫头。
   - **Alcabitius**：以黄经到赤经换算求 `α_A=RA(Asc)`；把
     `α_A−RAMC` 三等分得到 11/12 宫头赤经，把
     `(RAMC+180°)−α_A` 三等分得到 2/3 宫头赤经；再用
     `λ=atan2(sin α, cos α cos ε)` 投影回黄道。4/7/10 宫头分别为
     天底/下降/中天。
   - **Campanus**：把卯酉圈按 30° 分段的点与地平圈南北点确定位置圈；
     12/11 宫头取地平线上方 `+30°/+60°` 分点，2/3 宫头取下方
     `−30°/−60°` 分点，求位置圈与黄道的前向交点；5/6 与 11/12、
     8/9 与 2/3 互为 180° 对宫。
   - **Regiomontanus**：把天赤道按 30° 分段的点与地平圈南北点确定
     位置圈；11/12 宫头取 `RAMC+30°/+60°` 赤道分点，2/3 宫头取
     `RAMC+120°/+150°`，求与黄道的交点；5/6/8/9 为对应 180° 对宫。
3. Porphyry/Equal/Alcabitius 的角度、天底、下降与中天由现有
   `angle_radians` 与赤经互化得到；Campanus/Regiomontanus 以一个闭式
   交点方程求得两根，按宫头所在的半球弧（`Asc→Desc` 或
   `Desc→Asc`）选取；候选根不能落入对应半弧时返回错误，不静默改用
   其他宫制。所有系统继续共用现有的 LAST、真黄赤交角与纬度校验。
4. 应用层只增加 `house_system_name` 的新值映射；输入面板仍只有
   `Placidus`/整宫制两个分段，`parse_house_system`、LAP 状态与页面
   说明保持原行为。新增宫制暂不作为应用可见选项，也不改变
   `ChartOptions` 默认值。
5. 不新增星历、数据表、依赖或测试 oracle 到运行时；开发期数值核对
   只保存在测试参考常量中。

## 依据

- Porphyry 的象限三分、Equal 的等宫、Alcabitius 的上升点半日弧三分、
  Campanus 的卯酉圈分点位置圈、Regiomontanus 的天赤道分点位置圈，
  均为公开宫制文献中可直接由球面几何描述的构造；
- 五种宫制只需现有 LAST、真黄赤交角与纬度，不需要额外星历、地点库或
  第三方数据，适合作为 P0 基础先落地；
- 保留 Placidus 的“极区不可定义即报错”策略，并让新宫制只在自身
  构造无法定位时返回错误，符合本仓库“显式边界、不静默换算”的原则；
- 按用户要求，本轮优先领域算法与实现，界面选择器、盘面说明与交互
  视觉细节后置；因此不增加 UI 状态或截图改动。

## 验证

- `qizheng.western` 新增六组参考地点（J2000 51.5°N、北京、赤道、
  60°N 10°W、悉尼南纬 33.8688°、65°N 0°E），对每种新宫制核对十二
  宫头；阈值 `1e-4°`；既有 Placidus 与整宫制参考不变；
- 参考值由独立开发期计算取得，运行时实现只依赖本仓库几何函数；
  实现公式在 Python 原型与 C++ 之间以同一组输入交叉验证；
- 三套构建（含 `-Wall -Wextra -Wpedantic` 严格警告构建）、CTest
  （18/18、19/19、19/19）与应用测试通过；本轮不改界面，截图不变；
- 未新增 LAP 场景；现有 29 条真实 LAP 全部通过。

## 后续

- Koch、Morinus、Topocentric、Equal(MC) 等宫制；
- 应用输入面板的宫制选择器、CLI 名称解析、LAP 宫制状态与页面说明；
- 在界面阶段统一处理盘面环层、说明文字与截图。

## 参考

- [WESTERN.md](../WESTERN.md)、[THIRD-PARTY-GAP.md](../THIRD-PARTY-GAP.md)、
  [README.md](../../README.md)、[AGENTS.md](../../AGENTS.md)；
- [western.hpp](../../include/qizheng/western.hpp)、
  [western.cpp](../../src/western.cpp)、
  [western_test.cpp](../../tests/western_test.cpp)、
  [western_view_model.cpp](../../app/src/western_view_model.cpp)；
- [ADR-0016](0016-western-astrology-and-chart-menu.md)；
- William Leybourn, *An Introduction to Astronomy and Geography*
  （Campanus、Alcabitius 章节）；Regiomontanus, *Tabulae directionum
  profectionumque*（1490）；[House (astrology)](https://en.wikipedia.org/wiki/House_(astrology))。
