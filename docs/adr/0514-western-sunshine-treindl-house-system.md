# ADR-0514：西洋 Sunshine（Treindl）宫制与带太阳赤纬的宫头重载

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 的 `HouseSystem`
  末尾追加 `SunshineTreindl`，并新增五参
  `house_cusps(system, local_apparent_sidereal_time_deg,
  true_obliquity_deg, latitude_deg, sun_declination_deg)`；四参重载对
  Sunshine 返回错误（不静默回退），五参对非 Sunshine 忽略太阳赤纬并委托
  四参；`src/western.cpp` 以实现升差、昼/夜半日弧三等分与球面三角投影
  计算 Sunshine 宫头，并在 `normalize(上升 − 中天)` 为负时同时翻转上升
  与中天、在中天位于地平线下时翻转 8 个中间宫头，`c < 1e-6°` 的退化与
  非法太阳赤纬报错；`app/src/western_view_model.cpp` 仅补宫制名称映射
  `Sunshine (Treindl)`；`tests/western_test.cpp` 增加测试；不修改 `Chart`、
  `ChartOptions`、`build_chart`、`--house-system`、LAP、引擎、页面或视觉
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `app/src/western_view_model.cpp`、`tests/western_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0155](0155-western-house-systems-extension.md)、
  [ADR-0157](0157-western-house-systems-completion.md)、
  [ADR-0241](0241-western-vehlow-meridian-house-systems.md)、
  [ADR-0242](0242-western-pullen-sinusoidal-house-systems.md)、
  [ADR-0265](0265-western-sripati-house-system.md)、
  [ADR-0266](0266-western-krusinski-house-system.md)、
  [ADR-0267](0267-western-savard-a-house-system.md)、
  [ADR-0268](0268-western-carter-poli-equatorial-house-system.md)、
  [ADR-0280](0280-western-apc-house-system.md)、
  [ADR-0281](0281-western-natural-gradient-house-system.md) 与
  [ADR-0505](0505-western-horizontal-house-system.md) 的宫制扩展模式

## 背景

`docs/THIRD-PARTY-GAP.md` 的宫制缺口仍记“更多少见宫制”。Sunshine 是
公开资料中的一种宫制（Bob Makransky 1988；Treindl 数值解与 Makransky
上/下中天变体）。它把太阳的昼/夜半日弧分成六份，再把分点经家圈投影到
黄道，因此每个宫头都依赖太阳视赤纬。现有 `house_cusps(system, last,
obliquity, latitude)` 四参签名没有太阳赤纬，无法表达；若在四参中对它
静默回退到 Porphyry 会掩盖缺参。公开定义还要求在极区做轴与中天的
翻转：`上升 − 中天` 归一到 `[0, 360)` 后落在 `[180°, 360°)`（即差为负）
时同时翻转上升与中天，中天在地平线下（`|φ − δ_MC| > 90°`）时 8 个中间
宫头各加 180°；球面三角形的 `c` 过小时几何退化。

## 决定

1. `HouseSystem` 末尾追加 `SunshineTreindl`，既有枚举值与数值不变。
2. 新增五参重载
   `house_cusps(system, last, true_obliquity, latitude, sun_declination_deg)`：
   - 仅 `SunshineTreindl` 使用第五参；太阳视赤纬须有限且在 `(-90, 90)`。
   - 其余宫制忽略第五参并委托四参重载，行为与错误文本不变。
   - 四参重载对 Sunshine 返回错误 `sunshine house cusps require solar
     declination`，不静默改用其他宫制。
3. 由 LAST、真黄赤交角与纬度用现有 `angles` 求上升与中天，再实现
   Sunshine：
   - 升差 `AD = asin(tan δ⊙ · tan φ)`；当 `|tan δ⊙ · tan φ| ≥ 1` 时取
     `±(90° − 1e-10)`；夜/昼半日弧 `NSA = 90° − AD`、`DSA = 90° + AD`。
   - 第 2/3/5/6 宫头分别取夜半日弧偏移 `−2/3 · NSA`、`−1/3 · NSA`、
     `+1/3 · NSA`、`+2/3 · NSA`；第 8/9/11/12 宫头取昼半日弧偏移
     `−2/3 · DSA`、`−1/3 · DSA`、`+1/3 · DSA`、`+2/3 · DSA`；偏移经
     球面三角（边 `xhs = 2 · asin(cos δ⊙ · sin(offset/2))`、内角
     `α = acos(tan δ⊙ · tan(xhs/2))`、边 `b`、角 `α2`）求得天顶距 `zd`，
     再以 `RA = armc + atan(cos φ · tan zd)`（夜侧 `pole = −pole` 且
     `RA = armc + 180° + offset`）与上升点黄经公式投影到黄道。
   - 中天赤纬 `δ_MC = atan(sin LAST · tan ε)`；`|φ − δ_MC| > 90°` 时，
     2/3/5/6/8/9/11/12 宫头各加 180°。
   - 球面三角 `c < 1e-6°` 时返回带 `sunshine house cusps` 上下文与宫号
     的错误，不静默回退到 Porphyry 或其他宫制。
   - 宫头 4 取中天+180°，宫头 7 取上升+180°；本宫制的中间宫头不要求
     对宫相等（与公开定义一致）。
4. 不复制第三方源码。算法依据公开的宫制定义与球面几何自行实现；
   Swiss Ephemeris 2.10.03 `houses_armc_ex2(..., b'I', sun_declination)`
   仅作为开发期对照，参考样本写入测试注释。
5. 本轮不把 Sunshine 接入 `ChartOptions`/`build_chart`、应用
   `--house-system`、LAP 或页面：`build_chart` 与组合盘参考地点、
   `house_cusp_phased_aspects` 等既有调用点使用四参重载，遇到 Sunshine
   会得到明确错误；应用只补名称映射 `Sunshine (Treindl)`，选择器仍只
   提供 Placidus/整宫制。Makransky 变体 `i` 与更多少见宫制留待后续。

## 验证

- `tests/western_test.cpp`：9 组 Swiss 2.10.03 I 参考样本（LAST
  0/90/123.456/200/270/280.457，ε 23.4/23.44，纬度 −30/0/40/67/80/89，
  太阳视赤纬 −20..20）逐项核对 12 宫头（阈值 `1e-6°`，与 Swiss 参考值）；
  其中 40°N、−30°、赤道、89°N 与 67°N 无轴交换，80°N 轴交换样本核对
  宫头 1/10 同时 +180° 与 4/7 对宫关系；对 2/3/5/6/8/9/11/12 宫头直接
  核对 Swiss 参考值；`200°/70°N` 的 ±20° 太阳赤纬样本返回 `c` 退化错误；
  `sun_declination` NaN/±90°/±91°、LAST NaN、交角 0°、纬度 90° 与四参
  Sunshine 均报错；五参对 Placidus、整宫制、Porphyry 与 Horizontal 与
  四参结果一致（`1e-12°`）。开发期另以 5040 组网格（LAST 0..345 步长
  15、纬度 −89..89 的 20 档、ε {23.44, 15}、太阳赤纬 {0, ±23.4, ±10}）
  与 Swiss I 对照：除 96 组双方均退化的输入外全部一致，最大差
  4.3e-8°（仅开发期对照，不进仓库）。
- 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.03 秒、
  `qizheng.chart_jpl` 4.21 秒、`qizheng.app` 8.45 秒）；文档相对链接
  6495 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
- 兼容性：`HouseSystem` 是 `std::uint8_t` 枚举，追加末尾值不改变既有
  枚举的数值与布局；四参 `house_cusps` 对既有体系行为不变；新增重载
  不改变现有符号；`Chart`/`ChartOptions`/应用/LAP 未变。
