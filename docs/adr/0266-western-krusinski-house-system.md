# ADR-0266：西洋宫制 Krusinski（Krusinski-Pisa）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`HouseSystem` 末尾追加 `Krusinski`；
  `house_cusps` 新增 Krusinski 分支：以通过上升点与天顶的大圆
  （垂直圈）从上升点起每 30° 分点，沿时圈投影到黄道求宫头；
  应用 `house_system_name` 追加 "Krusinski"；不修改 `Chart`、既有
  宫制结果、应用选择器、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`app/src/western_view_model.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0155](0155-western-house-systems-extension.md)、
  [ADR-0157](0157-western-house-systems-completion.md)、
  [ADR-0241](0241-western-vehlow-meridian-house-systems.md)、
  [ADR-0242](0242-western-pullen-sinusoidal-house-systems.md)、
  [ADR-0265](0265-western-sripati-house-system.md) 的宫制序列，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md)“更多少见宫制”缺口
- 决定：按公开几何定义实现 Krusinski-Pisa 宫制：
  上升点与天顶确定的垂直大圆自上升点起每 30° 分十二段（朝北天顶为
  正、90° 为天顶），各分点沿时圈投到黄道；上升点为宫头 1、天顶投影
  为中天/宫头 10，宫头 12/11 取 +30°/+60°、宫头 2/3 取 −30°/−60°，
  其余对宫加 180°

## 背景

`HouseSystem` 已有 16 种宫制，缺口清单仍记录“更多少见宫制未实现”。
Krusinski（Krusinski-Pisa，有的资料称 Krusinski-Pisa-Goelzer）是一种
以垂直大圆等分再按赤经/时圈投影到黄道的宫制。公开资料给出明确的构造
步骤：

1. 求过上升点 A 与天顶 Z 的大圆（因上升点在地平圈上、天顶垂直于地平，
   该大圆即垂直圈）；
2. 自上升点起沿该圆每 30° 取分点，朝北天顶方向为正：
   0°（A）、+30°、+60°、+90°（Z）、−30°、−60°；
3. 每个分点沿其时圈（等赤经圈）投到黄道；上升点保留为宫头 1，
   天顶投影为中天/宫头 10；
4. 其余宫头由对宫加 180° 得到。

该宫制不使用半日弧，也不依赖极圈外的迭代；但它依赖四角点在天球上的
顺序。本仓库既有的 Pullen/Sripati 宫制在黄道象限顺序退化时明确报错，
本轮为 Krusinski 采用同一策略，不静默回退。

## 决定

1. 在 `HouseSystem` 末尾追加 `Krusinski`（既有枚举值不变）。
2. 以 `angles` 求上升 `A` 与中天 `M`（`M` 由地方视恒星时 `θ` 与该时刻
   真黄赤交角得到），令 `I = M + 180°`、`D = A + 180°`；先检查
   `normalize(I − A) + normalize(D − I) = 180°`（1e-9° 容差）。不满足时
   返回错误 `Krusinski house cusps require ordered ecliptic quadrants`
   （与 Pullen/Sripati 一致）。
3. 在日期真赤道的直角坐标中：
   - 上升点向量
     `a = (cos A, sin A cos ε, sin A sin ε)`；
   - 天顶向量
     `z = (cos φ cos θ, cos φ sin θ, sin φ)`；
   - 与 `a` 正交的单位向量
     `u = normalize(z − (z·a) a)`；`z·a` 在球面几何中应为 0，数值上
     只做正交化；
   - 对 `t = 30°、60°、−30°、−60°` 取
     `p(t) = cos(t) a + sin(t) u`，沿其赤经投影到黄道：
     `λ(t) = normalize(atan2(p_y, p_x cos ε))`（等价于保留 `RA` 后
     用 `tan λ = tan RA · cos ε` 反解）。
4. 宫头分配：`cusp1 = A`、`cusp12 = λ(+30°)`、`cusp11 = λ(+60°)`、
   `cusp10 = M`、`cusp2 = λ(−30°)`、`cusp3 = λ(−60°)`；
   `cusp4 = M + 180°`、`cusp5 = cusp11 + 180°`、
   `cusp6 = cusp12 + 180°`、`cusp7 = A + 180°`、
   `cusp8 = cusp2 + 180°`、`cusp9 = cusp3 + 180°`，全部模 360°。
   `cusp10` 直接取 `M`，与 `angles` 的中天逐位一致；天顶投影在数学上
   就是 `M`。
5. 若 `|u| ≤ 1e-12`（上升方向与天顶方向重合，正常纬度不会出现）返回
   `Krusinski house cusps require distinct ascendant and zenith directions`；
   若某个分点的 `|p_x| + |p_y| ≤ 1e-15`（分点落在天球极，时圈无定义）
   返回 `Krusinski house cusps cannot project a polar division point onto
   the ecliptic`。
6. 既有 16 种宫制、Porphyry 辅助、`angles`、`house_of_longitude` 与
   `Chart` 不变；应用仅增加 "Krusinski" 名称映射，输入面板与 LAP 选择器
   仍只提供 Placidus/整宫制，不新增页面或视觉效果。不包含 Horizontal、
   Savard、Sunshine、Gauquelin sectors、APC 等其他少见宫制或盘面/LAP
   选择器。

## 验证

- 桩盘属性测试（`tests/western_test.cpp`）：
  - 对六个 `kHouseReference` 参考盘，以及 `θ=0°/φ=0°`、`θ=240°/φ=60°`、
    `θ=0°/φ=89°`，在测试内用独立的向量公式重算
    `cusp2/cusp3/cusp11/cusp12`，逐宫头核对（1e-9° 容差）；
  - 核对 `cusp1 = A`、`cusp4 = M + 180°`、`cusp7 = A + 180°`、
    `cusp10 = M`、对宫加 180°、十二宫宽之和 360°、`house_of_longitude(A)
    = 1` 与 `house_of_longitude(M) = 10`；
  - `θ=240°/φ=70°` 四角点顺序退化时返回错误；
  - 既有 Pullen/Sripati 与所有参考宫制测试保持通过。
- 三套构建零警告、CTest（18/18、19/19、19/19）与 LAP 冒烟通过；
  Markdown 链接与 `git diff --check` 通过；应用界面与截图未改动。

## 后果

- 宫制由 16 种增加到 17 种；Krusinski 可在领域层使用，应用选择器仍只
  提供 Placidus/整宫制，更多少见宫制（Horizontal、Savard、Sunshine、
  Gauquelin sectors、APC 等）尚未实现；
- 既有 `HouseSystem` 枚举值、Porphyry、`Chart` 与默认调用不变；应用仅
  增加名称映射，不改变界面布局。

## 来源与边界

Krusinski-Pisa 宫的公开几何定义（上升点—天顶垂直大圆、十二等分与
时圈投影）参考
[libephemeris house_constructions.py](https://github.com/g-battaglia/libephemeris/blob/31a1b6d004d5f2c4d62795296e878a12d640f4b0/libephemeris/house_constructions.py)
的算法说明；该文件为 AGPL-3.0，本仓库只依据公开几何定义独立推导向量
实现，不复制其代码、数据表、字符串或资源；球面天文坐标与投影公式
沿用本仓库既有 Meeus 标准关系。
