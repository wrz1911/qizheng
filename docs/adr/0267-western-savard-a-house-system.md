# ADR-0267：西洋宫制 Savard-A

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`HouseSystem` 末尾追加 `SavardA`；
  `house_cusps` 新增 Savard-A 分支：以卯酉圈上赤纬为纬度 2/3、1/3 的
  分点为锚点，过锚点与地平圈南北点的位置圈投到黄道求宫头；
  应用 `house_system_name` 追加 "Savard-A"；不修改 `Chart`、既有
  宫制结果、应用选择器、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`app/src/western_view_model.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0155](0155-western-house-systems-extension.md)、
  [ADR-0157](0157-western-house-systems-completion.md)、
  [ADR-0241](0241-western-vehlow-meridian-house-systems.md)、
  [ADR-0242](0242-western-pullen-sinusoidal-house-systems.md)、
  [ADR-0265](0265-western-sripati-house-system.md)、
  [ADR-0266](0266-western-krusinski-house-system.md) 的宫制序列，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md)“更多少见宫制”缺口
- 决定：按公开几何定义实现 Savard-A 宫制：卯酉圈自东点（赤纬 0）
  到天顶（赤纬 = 纬度），赤纬为纬度 1/3、2/3 的两条赤纬圈与卯酉圈
  交点作为锚点；过锚点与地平圈南北点的位置圈与黄道相交得宫头
  11/12（东侧）与 3/2（西侧镜像），其余对宫加 180°，宫头 1/10 取
  上升与中天；四角点顺序退化时报错

## 背景

`HouseSystem` 已有 17 种宫制，缺口清单仍记录“更多少见宫制未实现”。
Savard-A（Savard 的 A 型）是一种以卯酉圈和位置圈构造的宫制。公开
几何定义如下：

1. 卯酉圈（prime vertical）自东点（赤纬 0）经天顶（赤纬等于地理
   纬度）延伸；把纬度 `φ` 的赤纬区间沿赤纬方向三等分，在
   `φ/3`、`2φ/3` 处取两条赤纬圈，它们与卯酉圈的交点即锚点；
2. 过每个锚点与地平圈南北点作位置圈（position circle）；
3. `2φ/3` 锚点所在位置圈给宫头 11，其西侧镜像给宫头 3；`φ/3` 锚点
   给宫头 12，西侧镜像给宫头 2；
4. 宫头 1/10 取上升与中天，宫头 5/6/8/9 分别为 11/12/2/3 的对宫
   加 180°。

卯酉圈上自东点起弧长 `t` 的点满足 `sin δ = sin t sin φ`，故锚点的
`sin t = sin(kφ/3)/sin φ`（`k=1,2`）；赤道处取极限 `sin t = k/3`。
该宫制不使用半日弧，也不需要迭代；但依赖四角点的黄道顺序。本仓库
既有的 Pullen、Sripati、Krusinski 宫制在四角点顺序退化时报错，本
决定沿用该约定，不静默切换分支或回退到其他宫制。

## 决定

1. 在 `HouseSystem` 末尾追加 `SavardA`（保持既有枚举值不变）。
2. `house_cusps` 新增 Savard-A 分支：
   - 设地方视恒星时 `θ`、真黄赤交角 `ε`、纬度 `φ`，东点
     `E=(−sin θ, cos θ, 0)`、天顶 `Z=(cos φ cos θ, cos φ sin θ,
     sin φ)`、北点 `N=Z×E`（单位向量，与 `E`、`Z` 正交）。
   - 对 `k=2,1`，令 `sin t = sin(kφ/3)/sin φ`（`|sin φ| ≤ 1e-12` 时
     取 `k/3`），`t=asin(clamp(sin t, −1, 1))`，东/西锚点为
     `a± = ±cos t·E + sin t·Z`。
   - 过 `N` 与锚点的位置圈法向量 `m=N×a`；其与黄道
     `v(λ)=(cos λ, sin λ cos ε, sin λ sin ε)` 的交点满足
     `P cos λ + Q sin λ = 0`，其中 `P=m_x`、`Q=m_y cos ε + m_z sin ε`；
     取 `λ0=atan2(−P, Q)`，再在 `λ0` 与 `λ0+180°` 中选出位于锚点
     所在（东侧）或对半（西侧镜像）半圆上的交点（按
     `v·a` 的正负判断）。
   - 宫头映射：东侧 `k=2→11`、`k=1→12`；西侧 `k=2→3`、`k=1→2`；
     宫头 1 = 上升、4 = 天底、7 = 下降、10 = 中天；5 = 11+180°、
     6 = 12+180°、8 = 2+180°、9 = 3+180°。
   - 先校验有序黄道象限
     `normalize(IC−ASC) + normalize(DESC−IC) = 180°`（1e-9° 容差）；
     不满足时返回错误
     `Savard-A house cusps require ordered ecliptic quadrants`。
     位置圈与黄道重合的退化情形（`|P|+|Q| ≤ 1e-15`）返回错误
     `Savard-A house cusps cannot project a position circle
     coincident with the ecliptic`，不静默回退。
3. 应用 `house_system_name` 追加 `"Savard-A"`；输入面板/LAP 宫制选择器
   仍只提供 Placidus/整宫制，不新增页面、LAP 状态或截图。

## 验证

- `tests/western_test.cpp`：以测试内独立向量公式重算宫头，核对六个
  `kHouseReference` 参考盘以及 0°/60°N/89°N：逐宫头 1e-9°、宫宽总和
  360°、1/4/7/10 宫头等于上升/天底/下降/中天、对宫 +180°、
  `house_of_longitude(ASC)=1`、`house_of_longitude(MC)=10`；
- `expect_error("Savard-A unordered quadrants",
  house_cusps(HouseSystem::SavardA, 240.0, 23.4, 70.0))`；
- 开发期以公开几何定义的独立实现互相对照：六个参考盘与 0°/60°N/89°N
  的宫头一致（0），赤道极限 `sin t = k/3` 按约定实现；
- 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档链接
  扫描无缺失，`git diff --check` 通过。

## 后果

- 领域宫制增至 18 种；既有 `HouseSystem` 枚举值、其他宫制结果、
  `Chart`、`angles` 与 `house_of_longitude` 不变。
- 仍不包含 Horizontal/Azimuthal、Sunshine（Treindl 与 Makransky）、
  Gauquelin 36 分区、APC、Carter Poli-Equatorial、Natural Gradient 等
  少见宫制；界面/LAP 宫制选择器与恒星模式选择后补。
- Savard-A 在有序黄道象限下自洽；四角点顺序退化时明确报错，不静默
  改用其他宫制。

## 来源与边界

Savard-A 宫的公开几何定义（卯酉圈、赤纬三等分锚点、位置圈与黄道
交点）参考
[libephemeris house_constructions.py](https://github.com/g-battaglia/libephemeris/blob/31a1b6d004d5f2c4d62795296e878a12d640f4b0/libephemeris/house_constructions.py)
的算法说明；该文件为 AGPL-3.0，本仓库只依据公开几何定义独立推导
向量实现，不复制其代码、数据表、字符串或资源；球面天文坐标与
投影公式沿用本仓库既有标准关系。
