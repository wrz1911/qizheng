# ADR-0268：西洋宫制 Carter Poli-Equatorial

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`HouseSystem` 末尾追加 `Carter`；
  `house_cusps` 新增 Carter 分支：以上升点赤经为起点按赤经每 30° 等分
  并沿时圈投影到黄道；应用 `house_system_name` 追加
  "Carter Poli-Equatorial"；不修改 `Chart`、既有宫制结果、应用选择器、
  LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`app/src/western_view_model.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0155](0155-western-house-systems-extension.md)、
  [ADR-0157](0157-western-house-systems-completion.md)、
  [ADR-0241](0241-western-vehlow-meridian-house-systems.md)、
  [ADR-0242](0242-western-pullen-sinusoidal-house-systems.md)、
  [ADR-0265](0265-western-sripati-house-system.md)、
  [ADR-0266](0266-western-krusinski-house-system.md)、
  [ADR-0267](0267-western-savard-a-house-system.md) 的宫制序列，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md)“更多少见宫制”缺口
- 决定：按公开定义实现 Charles E. O. Carter 的 Poly/Poli-Equatorial 宫制：
  以上升点赤经为起点，在天赤道按赤经每 30° 分十二宫头，再沿时圈投影
  到黄道；宫头 1 取上升、宫头 7 为其对宫，宫头 10 不一定与中天重合

## 背景

`HouseSystem` 已有 18 种宫制，缺口清单仍记录“更多少见宫制未实现”。
Carter Poli-Equatorial 宫制由英国占星家 Charles E. O. Carter
（1887–1968）在 *Essays on the Foundations of Astrology* 中描述。
公开定义（如 Wikipedia“House (astrology)”与 libephemeris 的算法说明）：

1. 求上升点的赤经 `RA_A = atan2(sin A·cos ε, cos A)`；
2. 每个宫头从 `RA_A` 起沿赤经每 30° 取一点：
   `RA_i = RA_A + 30°·(i−1)`（模 360°）；
3. 每个赤经点沿时圈（保持赤经）投影到黄道：
   `λ_i = atan2(sin RA_i, cos RA_i·cos ε)`（模 360°）。

宫头 1 的赤经即上升点的赤经，因此宫头 1 等于上升点；宫头 7 为其对宫。
宫头 10 是 `RA_A + 270°` 的投影，不一定等于中天。该宫制不使用半日弧
或迭代，只依赖上升点与真黄赤交角，可在高纬度计算。

## 决定

1. 在 `HouseSystem` 末尾追加 `Carter`（保持既有枚举值不变）。
2. `house_cusps` 新增 Carter 分支：
   - 由 `angles` 求上升点 `A` 与真黄赤交角 `ε`（纬度只通过上升点进入）；
   - `RA_A = right_ascension_deg(A, ε)`；
   - 宫头 1 直接取上升点 `A`（数学上等于 `RA_A` 投影，直接取上升避免
     往返投影在 1e-14° 量级产生的边界误差，使 `house_of_longitude`
     在上升点恰落在宫头 1 时稳定返回第 1 宫）；
   - 其余宫头 `i=2..12`：`RA_i = normalize(RA_A + 30°·(i−1))`，
     `λ_i = normalize(atan2(sin RA_i, cos RA_i·cos ε))`；
   - 不新增错误分支；LAST/真黄赤交角/纬度输入校验沿用 `house_cusps`
     共用逻辑。
3. 应用 `house_system_name` 追加 `"Carter Poli-Equatorial"`；输入面板/
   LAP 宫制选择器仍只提供 Placidus/整宫制，不新增页面、LAP 状态或截图。

## 验证

- `tests/western_test.cpp`：以测试内独立赤经投影公式重算宫头，核对六个
  `kHouseReference` 参考盘以及 0°/60°N/89°N/240°/70°N：逐宫头 1e-9°、
  宫宽总和 360°、宫头 1 等于上升点、宫头与对宫相差 180°、
  `house_of_longitude(ASC)=1`；
- 开发期以独立 Python 实现与公开定义对照：宫头 1 = 上升，六个参考地点
  与高纬度均得宫宽和 360°、对宫 +180°；
- 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档链接
  扫描无缺失，`git diff --check` 通过。

## 后果

- 领域宫制增至 19 种；既有 `HouseSystem` 枚举值、其他宫制结果、
  `Chart`、`angles` 与 `house_of_longitude` 不变。
- 仍不包含 Horizontal/Azimuthal、Sunshine（Treindl 与 Makransky）、
  Gauquelin 36 分区、APC、Natural Gradient 等少见宫制；界面/LAP 宫制
  选择器与恒星模式选择后补。
- Carter 与以 `RAMC` 起算的 Meridian 不同：前者以上升点赤经为起点、
  宫头 1 为上升；后者以本地恒星时为起点、宫头 1 为赤道上升点。

## 来源与边界

Carter Poli-Equatorial 宫的公开定义（上升点赤经起算、赤经每 30° 分宫、
时圈投影）参考 Charles E. O. Carter, *Essays on the Foundations of
Astrology*（Theosophical Publishing House, London）与 Wikipedia
[“House (astrology)”](https://en.wikipedia.org/wiki/House_(astrology))的公开描述；算法实现说明另参考
[libephemeris houses.py](https://github.com/g-battaglia/libephemeris/blob/31a1b6d004d5f2c4d62795296e878a12d640f4b0/libephemeris/houses.py)
（AGPL-3.0）。本仓库只依据公开数学定义独立实现，不复制其代码、数据表、
字符串或资源。
