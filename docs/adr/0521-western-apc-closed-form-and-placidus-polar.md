# ADR-0521：西洋 APC 闭式实现与 Placidus 极圈拒绝

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`src/western.cpp` 的 APC 宫制改用公开
  `apc_sector` 闭式（内部 `apc_sector_deg`）：由纬度 φ、真黄赤交角 ε 与
  LAST θ 求上升差 `κ` 与上升赤纬 `δ_A`，按宫号取 `k` 与平行圈赤经锚点
  `a`，再经黄道投影公式求 12 宫头；宫头 4/10 取天底/中天；极区
  （`|φ| ≥ 90° − ε`）且原始 `AC − MC` 为负时 12 宫头整体加 180°；同时
  Placidus 在同极圈显式返回错误；`tests/western_test.cpp` 新增 Placidus
  南极圈拒绝测试；`docs/WESTERN.md` 更新 APC 定义与验证；不改公开 API、
  `HouseSystem`、`Chart`、应用或 LAP
- 范围：`src/western.cpp`、`tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改头文件、星历、
  数据、应用或页面
- 承接：[ADR-0520](0520-western-polar-house-flips.md) 与
  [ADR-0519](0519-western-polar-ascendant-correction.md)

## 背景

ADR-0520 让 Campanus/Regiomontanus/Topocentric 与 Swiss 对齐，并把 APC
改为原始轴计算与极区整体翻转，但 APC 仍使用“半日弧 + 交点几何”实现，
开发期 22 宫制高纬网格中 APC 仍有 86/160 例与 Swiss 2.10.03 不一致；
Placidus 另有 1 例在 `|φ| + ε > 90°` 时我们的迭代仍能算出而 Swiss 直接
报极圈错误。APC 的公开定义是 `apc_sector` 闭式，而不是交点几何；改用
该闭式可以一次消除这些差异。

## 决定

1. APC 改用公开 APC sector 闭式，内部函数 `apc_sector_deg(house, φ, ε, θ)`
   按 `κ = atan(tan φ tan ε cos θ / (1 + tan φ tan ε sin θ))`、
   `δ_A = atan(sin κ / tan φ)`（赤道与极点按极限处理）、
   `a = κ + θ + 90° + k(90° ∓ κ)/3`（地平下 `k = n − 1`，地平上
   `k = n − 13`）及黄道投影公式求宫头；宫头 4/10 取中天/天底；极区
   条件成立时把 12 宫头整体加 180°。算法依据公开定义自行实现，不复制
   Swiss 源码。
2. Placidus 在 `|φ| ≥ 90° − ε` 时显式返回错误（与 Swiss 极圈策略一致），
   不再依赖迭代收敛与否。
3. 不改动其他宫制、`HouseSystem`、`HouseCusps`、应用或 LAP；APC 的
   原有独立几何测试保留（闭式与几何定义在常规纬度等价），并继续保留
   APC 高纬 Swiss 参考测试。
4. APC 的公开闭式不再需要旧实现中的 `|tan φ tan δ_A| ≥ 1` 与交点正负
   分支错误；输入校验仍走公共 LAST/交角/纬度校验。

## 验证

- `tests/western_test.cpp`：现有 APC 独立几何核对（LAST 0/123.456、纬度
  0/40/60/−30 与六个参考地点）继续通过；APC 高纬 Swiss 参考（ADR-0520）
  继续通过；新增 Placidus 在 LAST 240°/ε 23.4/φ −67° 的极圈拒绝测试。
- 开发期 APC 网格（LAST 0..345 步长 15、纬度 −89..89 的 21 档、
  ε {23.44, 15}）与 pyswisseph 2.10.03 `Y` 的 1008 例全部一致，最大差
  约 2.6e-11°。
- 开发期 22 宫制高纬网格（LAST 10 档 × 纬度 8 档 × ε 2 档 = 160 例/宫制，
  共 3520 例）与 pyswisseph 2.10.03 对照：所有宫制在所有双方可算的样例上
  12 宫头一致，双方报错样例一致（Placidus 极圈、Koch 极区等），无单方
  计算差异。
- 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.17 秒、
  `qizheng.chart_jpl` 4.32 秒、`qizheng.app` 8.51 秒）；文档相对链接
  6548 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
- 兼容性：APC 高纬（及极区整体翻转）结果按公开闭式对齐；Placidus 在
  极圈内由可算改为显式错误；其他宫制与非极区 APC 结果不变；未新增公开
  符号。
