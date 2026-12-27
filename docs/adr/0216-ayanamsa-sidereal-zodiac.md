# ADR-0216：恒星黄道 ayanamsa（Fagan/Bradley 与 Lahiri）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `AyanamsaSystem`、`AyanamsaKind`、
  `ayanamsa_system_name`、`ayanamsa_kind_name`、`ayanamsa_deg`、
  `sidereal_longitude_deg` 与 `tropical_longitude_deg`；位于
  `qizheng` 核心库；不修改 `Chart`、宫位/相位、盘种、应用界面、LAP 或
  截图
- 范围：`include/qizheng/ayanamsa.hpp`、`src/ayanamsa.cpp`、
  `CMakeLists.txt`、`tests/western_test.cpp`、
  `tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md) 的西洋盘
  范围，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) P0
  “宫制与黄道体系”的恒星黄道/ayanamsa 缺口
- 决定：先实现可独立单测的领域 API（Fagan/Bradley 与 Lahiri 的平/真
  ayanamsa、热带↔恒星黄经换算），采用公开锚定值与 IAU 2006（P03）总
  进动黄经传播；本轮不把恒星黄道接入 `Chart`、宫头或盘种

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“恒星黄道”条目指出，本
仓库目前只有热带黄道；第三方提供恒星黄道与 ayanamsa 选项，且该项影响
全部盘种，不能只作为显示选项。恒星黄道与热带黄道相差一个随日期缓慢
增大的 ayanamsa：热带黄经减去 ayanamsa 得到恒星黄经。

ayanamsa 的历史体系很多，定义历元与进动模型也不完全一致。本轮不试图
一次覆盖全部体系，也不从第三方代码或数据表复制实现，而是先选两个
常见体系，用公开的锚定值加公开进动多项式建立可追溯的领域接口：

- **Fagan/Bradley**：西洋恒星占星常用体系，由 B1950.0 的 SVP
  （Synetic Vernal Point）定义确定；
- **Lahiri/Chitrapaksha**：印度官方体系，采用 J2000.0 的官方锚定值。

## 决定

1. 新增 `AyanamsaSystem`：`FaganBradley`、`Lahiri`；`ayanamsa_system_name`
   返回“Fagan/Bradley”“Lahiri”，未知枚举值为空。
2. 新增 `AyanamsaKind`：`Mean`、`True`；`ayanamsa_kind_name` 返回“平”
   “真”，未知枚举值为空。`True` 在平值上加当前日期的 IAU 2000B 黄经
   章动 Δψ；只加 Δψ，不加方程差中除 Δψ 外的小项。
3. 锚点与传播：
   - Fagan/Bradley 取 B1950.0（JD `2433282.42345905`）的 SVP
     `335°57′28″.64`，等价 ayanamsa `24°02′31″.36`；
   - Lahiri 取 J2000.0 的官方值 `23°51′25″.53`；
   - 从锚点传播到目标 TT 儒略日使用 IAU 2006/P03 总进动黄经 `p_A`
     （角秒，T 为 J2000 起的 TT 儒略世纪）：
     `5028.796195 T + 1.1054348 T² + 0.00007964 T³ − 0.000023857 T⁴
     − 3.83×10⁻⁸ T⁵`；`ayanamsa(t) = 锚点值 + p_A(t) − p_A(锚点历元)`。
4. `ayanamsa_deg` 返回归一到 `[0, 360)` 的度值；要求 `jd_tt` 有限、
   体系与种类为已定义枚举值。不调用星历、不依赖 UT1 或 ΔT。
5. `sidereal_longitude_deg(tropical, jd_tt, system, kind)` 返回
   `normalize(tropical − ayanamsa)`；`tropical_longitude_deg` 为其逆运算
   `normalize(sidereal + ayanamsa)`。调用方必须让 `kind` 与输入黄经的
   春分点一致：真位置用 `True`，平位置用 `Mean`。黄经与 TT 非有限、
   非法枚举时返回带上下文的错误。
6. 不包含其他 ayanamsa 体系（如 Raman、Krishnamurti 等）、星位定义的
   动态 ayanamsa、用户自定义锚点、恒星宫头/上升/中天算法或 `Chart`
   接入。既有 `build_chart`、`earth_orientation`、`angles`、
   `house_cusps`、相位与盘种行为不变；应用界面、LAP 与截图不变。

## 验证

- 桩测试：
  - Lahiri 在 J2000.0 的平 ayanamsa 等于官方锚定值；
  - Fagan/Bradley 在 B1950.0 的平 ayanamsa 等于字面定义，J2000.0 值在
    公开常见值 `24.7403°` 的 `0.001°` 内（字面 1950 定义经 P03 传播为
    约 `24.7404145°`，与常见圆整值相差约 0.41″）；
  - 两体系 J2000 差值约 `0.8832°`，Lahiri 1900→2000 增长在
    `1.3966° ± 0.002°`；
  - 真值与平值之差与 `earth_orientation` 的 `(GAST − GMST)/cos ε`
    一致（`1e-4°`），独立核对 IAU 2000B 章动接入；
  - 100°、0.5° 等热带黄经的双向换算与跨 0°/360° 回绕往返；名称表与
    未知枚举返回空；非有限 TT/黄经、非法体系/种类返回错误。
- 真实 DE440s：
  - 在本命 TT 核对真 ayanamsa 与平值之差、以及本命 `GAST`/`GMST` 推出
    的章动一致；
  - 用本命太阳视黄经做热带↔恒星双向换算往返。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面。本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 后果

- “恒星黄道”缺口新增可独立调用的领域 API，但仍未接入 `Chart`、宫头/
  角度、相位、盘种或应用界面；因此该条仍为“部分”，不能把本轮视为完整
  恒星黄道盘种支持；
- 25 域总体计数保持**完整 8、部分 17、缺 0**；既有无恒星黄道的盘种
  行为不变；
- 两个体系采用本 ADR 明确写出的锚点与 P03 传播。其他软件可能使用不同
  锚点历元、旧进动常数或周期重锚，数值可有亚角秒到角分级差异；本仓库
  不声称逐位复现任何软件，后续若加入其他体系必须作为新增枚举或显式
  锚点选项，不改变既有体系语义。

## 来源与边界

- 总进动黄经 P03 多项式取 Capitaine, Wallace & Chapront (2003),
  *Expressions for IAU 2000 precession quantities*, A&A 412, 567–586,
  eq. (39)，DOI
  <https://doi.org/10.1051/0004-6361:20031542>；
- Lahiri 在 J2000.0 的官方锚定值 `23°51′25″.53` 与 Fagan/Bradley 的
  字面 1950 年定义说明参考
  [Ephemera 指南的恒星黄道章节](https://github.com/intellecat/ephemera/blob/0cc1afe8f134359343d98757271a80ffdd64e493/docs/guide.md)
  及
  [Ayanamsa](https://en.wikipedia.org/wiki/Ayanamsa)；
- Fagan/Bradley 的 SVP 数值 `335°57′28″.64`（epoch 1950.0）参考
  *The American Sidereal Ephemeris, 1976-2000*（Astro Computing
  Services, 1981）的公开引文；
- 章动使用本仓库既有的 IAU 2000B 实现与星历/时间转换一致的模型。本
  仓库按公开定义自行设计锚点表与换算 API，不复制其代码、数据表、字符
  串表或软件资源；其他 ayanamsa 体系与恒星黄道盘种接入不在本轮范围内。

## 后续

- `Chart` 恒星黄道化由
  [ADR-0231](0231-western-sidereal-chart.md) 的
  `western::sidereal_chart` 提供；本 ADR 的 ayanamsa 与黄经换算 API
  不变。
