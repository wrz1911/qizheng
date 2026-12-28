# ADR-0505：西洋 Horizontal（Azimuthal）宫制

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`HouseSystem` 末尾追加 `Horizontal`；
  `house_cusps` 新增该分支；应用视图模型仅补名称映射 `"Horizontal"`；
  不修改 `Chart`、既有宫制结果、应用输入面板选择器、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `app/src/western_view_model.cpp`、`tests/western_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0268](0268-western-carter-poli-equatorial-house-system.md)、
  [ADR-0280](0280-western-apc-house-system.md) 与
  [ADR-0281](0281-western-natural-gradient-house-system.md) 的宫制追加
  流程，以及第三方功能缺口对照中的少见宫制缺口

## 背景

宫制领域在 ADR-0281 后已实现 21 种；缺口清单仍列 Horizontal/Azimuthal
等少见宫制。公开定义为：把地平圈分成十二个 30° 方向（从东点起），第 1
宫头位于正东的 East Point（不是上升点），各方向过天顶/天底的垂直圈与
黄道交点为宫头（Swiss Ephemeris 文档 5.2.9；Ralph William Holden,
"The Elements of House Division", 1977, ch.10）。本轮按该几何定义自行
推导向量算法，不复制第三方代码或数据表。

## 决定

1. `HouseSystem` 枚举末尾追加 `Horizontal`（既有枚举值与结果不变）；
   应用 `house_system_name` 仅补名称映射 `"Horizontal"`；输入面板选择器
   与 LAP 的宫制选项仍只提供 Placidus/整宫制。
2. 由 LAST `θ`、真黄赤交角 `ε` 与纬度 `φ` 构造本地地平框架：
   `zenith=(cosφ cosθ, cosφ sinθ, sinφ)`、
   `east=(−sinθ, cosθ, 0)`、`north=zenith×east`；黄道极
   `k=(0, −sinε, cosε)`。
3. 第 1..6 宫头（h = 1..6）取方位角
   `A_h = 90° − 30°(h−1)`（`φ ≥ 0`）或
   `A_h = 90° + 30°(h−1)`（`φ < 0`）的过天顶垂直圈与黄道的交点中，方位角
   等于 `A_h` 的那一个（以与该方位的地平方向点积为正判定分支）；赤道按
   北半球方向，保证第 1 宫头为东点且第 4/10 宫头为天底/中天；第 4 宫头
   显式取天底（`中天+180°`），第 7..12 宫头为第 1..6 宫头加 180°。
4. 黄经由黄道点的赤道向量反算：`λ = atan2(y cosε + z sinε, x)`。
5. 输入校验沿用 `house_cusps` 公共校验（LAST 有限、`ε ∈ (0, 90)`、
   `φ ∈ (−90, 90)`）；垂直圈与黄道重合（向量长度 ≤ 1e-12）或黄道经过
   天顶/天底（方位角无定义，|侧向点积| ≤ 1e-12）时返回错误，不静默回退。
6. 边界与对照：用 Swiss Ephemeris 2.10.03 `houses(..., 'H')` 作开发期
   参考（不引入依赖）。在 ARM C 280.457072438026、true obliquity
   23.43767671605485 下，lat 40 与 −30 的 12 宫头与参考值差 < 1e-6°；
   赤道参考样本中 Swiss 输出相对公开定义整体翻转 180°（首宫头落在西点），
   本库按定义取东点；文档记录该边界。
7. 测试（`qizheng.western`）：以 LAST {123.456, 280.457} × ε {23.4, 15} ×
   纬度 {0, 10, 40, 60, −30, −60, 89, −89} 网格核对宫头 1/2/3/5/6 的
   方位角、对宫 +180° 与第 4/10 宫头为天底/中天；核对两个 Swiss 参考
   样本；赤道首宫头为 0°；黄道过天顶（由 LAST 0、ε 23.4、纬度 0 构造）
   与另一组天顶退化输入报错；LAST/ε/纬度非法路径。

## 后果

- 宫制增至 22 种（枚举末尾追加，既有值、结果与 API 行为不变）；
  应用输入面板与 LAP 的宫制选择器仍只提供 Placidus/整宫制。
- 仍未实现 Sunshine（Treindl/Makransky）等少见宫制；Horizontal 在
  低南纬与部分恒星时与 Swiss Ephemeris 的 H 输出可能相差 180°，本库
  按公开几何定义（首宫头在东点）实现。

## 验证

- `tests/western_test.cpp` 的 Horizontal 块：网格核对、Swiss 参考样本、
  赤道约定、天顶退化与错误路径齐备；`qizheng.western` 2.17 秒通过。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过；LAP 冒烟通过。
