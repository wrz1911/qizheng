# ADR-0280：西洋 APC 宫制（Ascendant Parallel Circle）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`HouseSystem` 末尾追加 `Apc`；`house_cusps`
  新增 APC 分支；应用视图模型仅补名称映射 `"APC"`；不修改 `Chart`、
  既有宫制结果、输入面板选择器、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `app/src/western_view_model.cpp`、`tests/western_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0267](0267-western-savard-a-house-system.md) 的地平点
  位置圈投影做法、[ADR-0268](0268-western-carter-poli-equatorial-house-system.md)
  的宫制追加流程，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md)
  宫制列表中的罕见宫制缺口
- 决定：新增 `HouseSystem::Apc`：把上升点赤纬的平行圈分成地平以上、
  以下各六段，取十二等分时角锚点，经地平南/北位置圈投影到黄道；
  角点 1/4/7/10 取既有上升/天底/下降/中天；几何退化时返回错误

## 背景

宫制领域已有 Placidus、整宫、Porphyry、Equal、Alcabitius、Campanus、
Regiomontanus、Koch、Equal(MC)、Morinus、Topocentric、Vehlow、Meridian、
Pullen SD/SR、Sripati、Krusinski、Savard-A、Carter Poli-Equatorial
共 19 种（ADR-0155、ADR-0157、ADR-0241、ADR-0242、ADR-0265、ADR-0266、
ADR-0267、ADR-0268）。缺口清单仍记录“仍有更多少见宫制”。

APC（Ascendant Parallel Circle）有公开的几何定义：通过上升点的赤纬
平行圈在地平以上、以下各分六段；每个分点经地平南/北点所在的位置圈
（大圆）投影到黄道，所得交点即宫头；上升点位于自身平行圈的升起时角，
因此第一宫头重现上升点，第十宫头的位置圈为子午圈。本决定按此公开
几何自研向量实现，与既有 Savard-A 的地平点位置圈做法并列，不复制
第三方代码或表格。

## 决定

1. `HouseSystem` 枚举末尾追加 `Apc`（不改变既有枚举值），`house_cusps`
   新增对应的 `case`；应用 `house_system_name` 仅补 `"APC"` 名称映射，
   输入面板与 LAP 仍只提供 Placidus/整宫制。
2. 计算口径（`house_cusps(HouseSystem::Apc, LAST, ε, φ)`）：
   - 由 `angles`/`degree_angles` 取上升点与中天，并取上升点黄经 `λ_A`
     在真黄赤交角下的赤纬 `δ_A = asin(sin ε sin λ_A)`；
   - 日半弧 `H0 = acos(−tan φ tan δ_A)`（`night = π − H0`）；若
     `|tan φ tan δ_A| >= 1` 则返回错误；
   - 各宫头时角（西正）：第 1 宫 `−H0`、第 7 宫 `+H0`、第 10 宫 `0`、
     第 4 宫 `π`；第 11/12 宫 `−H0/3`、`−2H0/3`；第 2/3 宫
     `−H0 − night/3`、`−H0 − 2night/3`；第 9/8 宫 `+H0/3`、`+2H0/3`；
     第 6/5 宫 `+H0 + night/3`、`+H0 + 2night/3`；
   - 每个中间宫头在 `δ = δ_A` 的平行圈上取 `RA = LAST − H` 的锚点；
     过锚点与地平北/南点的大圆（法向量 `north × anchor`）与黄道平面
     求交，取与锚点点积为正的那个交点，换算为黄经；
   - 角点 1/4/7/10 直接取上升点/上升+180°/中天/中天+180°（与构造
     一致，且避免高纬时的数值病态）；
   - 若锚点与地平北点共线（位置圈无定义）、位置圈与黄道平面重合或
     平行圈不能升落，返回错误，不静默退化；`house_cusps` 的公共校验
     （LAST 有限、ε ∈ (0,90)、φ ∈ (−90,90)）继续适用。
3. 测试（`qizheng.western`）：
   - 对 LAST 0/123.456、纬度 0/40/60/−30 及 `kHouseReference` 的
     J2000/2025 真实参考盘，核对 12 宫头有限且在 [0,360)、1/4/7/10
     等于上升/天底/下降/中天；
   - 对 8 个中间宫头逐项独立做几何验证：按各自时角重算锚点、地平
     框架与位置圈法向量，验证返回黄道点在该大圆上（法向点积 ≈ 0，
     1e-9）且与锚点同侧（点积 > 0）；
   - 错误路径覆盖 LAST 非有限、真黄赤交角为 0 与纬度 90°。
4. 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档链接
   扫描无缺失，`git diff --check` 通过。

## 后果

- 宫制增至 20 种（`HouseSystem` 末尾追加，既有枚举值与结果不变）；
  应用输入面板与 LAP 的宫制选择器仍只提供 Placidus/整宫制。
- 仍未实现 Horizontal/Azimuthal、Sunshine（Treindl/Makransky）、
  Gauquelin 36 分区、Natural Gradient 等少见宫制；不包含极区/高纬
  翻转约定（按几何退化报错）。

## 来源与边界

APC 的“上升点赤纬平行圈分六段、经地平南/北点位置圈投影到黄道”
来自公开几何定义（Ascendant Parallel Circle）；本实现使用独立的向量
推导，未复制第三方代码、数据表或字符串；地平框架与位置圈投影沿用
[ADR-0267](0267-western-savard-a-house-system.md) 的内部约定。
