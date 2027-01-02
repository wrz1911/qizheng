# ADR-0583：行星距角/圆面相位/视直径与内行星东西大距双口径精确搜索

- 状态：已接受（2027-01-03）
- 实现状态（2027-01-03）：新增 `include/qizheng/planetary_phase.hpp`/`src/planetary_phase.cpp`（加入根 `CMakeLists.txt` 的 `qizheng_core` 源列表，不新增 CTest 目标）提供 `planetary_equatorial_radius_km`、`planetary_apparent_diameter_arcsec`、`PlanetaryPhaseState` 与 `planetary_phase_at`（瞬时黄经距角/球面角距/相位角/照亮比例/赤道视直径），以及 `ElongationMeasure`（`LongitudeDifference` / `AngularSeparation`）、`GreatestElongationKind`（`Eastern` / `Western`）、`greatest_elongation_kind_name`、`GreatestElongationEvent`、`GreatestElongationOptions` 与 `find_greatest_elongation_events`（水星/金星大距搜索）；应用 `view_model.hpp/.cpp` 新增 `PlanetaryPhaseViewOptions`、`PlanetaryPhaseViewModel`（固定 9 条瞬时相位 + 水星与金星合并大距列表）与 `make_planetary_phase_view_model`，`ChartViewModel` 新增可选字段 `planet_disk_phase`，`main.cpp` 新增启动参数 `--elongation-measure` 与 `--greatest-elongation-days` 并在初始与两处重建共 3 处填充，发布只读 LAP `state.planet_disk_phase`/`_list` 与 `state.greatest_elongation`/`_list`（**刻意与既有 `state.planetary_phases`（ADR-0222 黄经相位东出/西入）区分命名**）；`tests/western_test.cpp`（纯 `Qizheng::Core`）、`tests/chart_jpl_test.cpp`（真实 DE440s）与 `app/tests/app_test.cpp` 在原测试 `failures` 检查之前新增断言；同步 `WESTERN.md`、`THIRD-PARTY-GAP.md`、`APP.md`、`LAP.md`、`README.md`、`AGENTS.md`；不改 `Chart`、月相照明 API、ADR-0222 相位 API、页面或视觉。
- 范围：上述文件与文档；只做几何距角、圆面几何照亮与视直径计算，不做目视星等（V 星等相位项系数各表不同）或大气散射观测亮度计算。
- 关联：承接 ADR-0582（行星合日/冲日与上下合，距角为 0°/180° 极值零点），补齐距角非零时的极大值点（内行星大距）与任意时刻行星自身圆面相位/视直径（此前仓库仅有 `MoonIllumination` 月相照明）。

## 背景与公开文献/数据调研

公开文献与权威数据调研（只取公开数学公式、物理常数与天文事件表，**未参考或使用任何第三方实现代码或 Swiss Ephemeris 代码**）：

1. **Encyclopaedia Britannica（大英百科全书）Elongation 条目**：
   <https://www.britannica.com/print/article/185271>
   - 一句话结论：“Elongation, in astronomy, the angular distance in **celestial longitude** separating the Moon or a planet from the Sun”；内行星（金星、水星）最大距角分别约 48° 与 28°。
   - 对应本项目现象：确认经典历象中“距角（Elongation）/大距”默认指**黄经差**而非球面投影角距，故本模块将 `LongitudeDifference`（黄经距角）设为默认 `measure`，同时显式提供 `AngularSeparation`（球面角距极值）作为第二口径，绝不混用两口径。
2. **Jean Meeus《Astronomical Algorithms》第 41–42 章（Planetary Phases / Planetary Elongations）公版公式与 NASA Planetary Fact Sheet 半径表**：
   - 公开转引与事实表说明（NASA 事实表数值）：<https://solarsystem.nasa.gov/genesismission/educate/scimodule/PlanetaryDiversity/plandiv_pdf/AreWeRelatedSD.pdf> 与 NASA 事实表数值摘录 <https://elearning.reb.rw/pluginfile.php/54927/mod_resource/content/3/ANP-Physics-S5-SB.pdf>（水星赤道半径 2439.7 km、金星 6051.8 km、木星赤道半径 71492 km 等）。
   - 一句话结论：行星相位角 `i` 是**在行星处**看太阳与地球方向的夹角（Sun–Planet–Earth），圆面几何照亮比例为 `(1 + cos i)/2`；视圆面直径由赤道半径与地心距离决定 `2·asin(R_eq / d)`。
   - 对应本项目现象：直接给出了 `planetary_phase_at` 与 `planetary_apparent_diameter_arcsec` 的闭式公式；同时调研中见到某开源摘要误把内行星相位角顶点写成 Earth–planet–Sun，本模块用三个几何三角形极端算例（下合 180°/照亮 0、上合 0°/照亮 1、90° 直角三角形 45° 照亮 `(1+cos45°)/2`）严格锁定正确的夹角顶点。
3. **In-The-Sky.org 水星专页与金星专页官方 Apparitions 大距表（基于 NASA DE440 计算）**：
   - 水星：<https://in-the-sky.org/article.php?term=mercury>
   - 金星：<https://in-the-sky.org/article.php?term=venus>
   - 一句话结论：水星专页统一以 **JST** 列出大距时刻与当时视直径（如 `04 Jul 2025 13:37 JST` 东大距 `8.1″`、`19 Aug 2025 21:25 JST` 西大距 `7.4″`、`30 Oct 2025 05:28 JST` 东大距 `6.6″`、`08 Dec 2025 09:14 JST` 西大距 `6.6″`、`19 Feb 2026 23:35 JST` 东大距 `7.1″`）；金星专页统一以 **CST** 列出（如 `10 Jan 2025 16:31 CST` 东大距 `24.5″`、`01 Jun 2025 04:57 CST` 西大距 `23.9″`）。
   - 对应本项目现象：同一文章页同一张表的时区标签自洽（避免了 ADR-0582 中搜索缓存页跨页时区混排陷阱），除精确时刻外还附带**视直径角秒**这一极稳定的独立校验量，可做“时刻 + 视直径”双重外部硬断言。

## 领域定义与公式

### 1. 半径与视直径

`planetary_equatorial_radius_km`（单位 km）：
- 太阳 695700（与既有食模型一致）、月球 1737.4（与既有食模型一致）；
- 水星 2439.7、金星 6051.8、火星 3389.5、木星 71492（1 bar 赤道半径，不含土星环且木/土按赤道半径算视圆面直径）、土星 60268、天王星 25559、海王星 24764、冥王星 1188.3；
- `Earth` 或非法枚举返回 `std::nullopt`。

`planetary_apparent_diameter_arcsec` 返回 `2·asin(R_eq / distance_km)·(180/π)·3600` 角秒；距离非有限或 `<= R_eq` 返回 `std::nullopt`。

### 2. 瞬时距角与圆面相位（`planetary_phase_at`）

对除太阳外九颗十曜星体，取 provider 视位置黄经/黄纬/距离 `distance_km`：
- 有符号黄经距角 `D = remainder(λ_p − λ_sun, 360)` ∈ `(-180, 180]`（正为东、负为西）；
- 球面角距 `sep = acos(sin β_p sin β_s + cos β_p cos β_s cos(λ_p − λ_s))` ∈ `[0, 180]`；
- 令地心行星距 `Δ`、地心日距 `R`、球面角距 `sep`，行星—太阳距离 `r = √(Δ² + R² − 2ΔR cos(sep))`（用 `(Δ−R)² + 2ΔR(1−cos sep)` 形式保持近零角数值稳定），相位角 `i = acos(clamp((r² + Δ² − R²)/(2rΔ), -1, 1))` ∈ `[0, 180]`，照亮比例 `k = clamp((1 + cos i)/2, 0, 1)`。

### 3. 内行星东西大距搜索（`find_greatest_elongation_events`）

仅接受 `Mercury` / `Venus`（大距为内行星专有概念，外行星/月球返回 `greatest elongation search: ` 前缀错误）。
- 粗扫步长 `step_days`（默认 0.25 天，须 `(0, 1]`），逐点求 `lon_diff` 与球面角距 `sep`。
- **离散局部峰筛选**：只在内网格点 `k` 处 `f(t_k) >= f(t_{k±1})`（至少一端严格大于）且 `lon_diff` 符号对应（东 `>0`、西 `<0`）的粗邻域 `[t_{k-1}, t_{k+1}]` 内继续求解（其中黄经口径目标东为 `D`、西为 `-D`；球面角距口径目标均为角距 `sep`）。窗口两端不足一个粗扫间隔的边缘极值不强行报告（每个报告事件保证在窗口内为真实局部极值）。
- **求极值算法的重要数值结论（已实测验证）**：光滑极大值附近纯函数值比较的黄金分割存在 `√(ε / |f″|)` 的浮点噪声平台——实测正弦模型下纯黄金分割（即使相对坐标迭代）误差停在 `1.77e-7` 天（约 `√(ulp/6.17)`），无法继续收敛。本实现改为**在粗采样局部峰邻域 `[t_{k-1}, t_{k+1}]` 内直接对中心差分导数 `g(t) = (f(t + h) − f(t − h))/(2h)`（`h = 0.001` 天）做 50 次二分**（验证端点导数满足 `g(t_{k-1}) >= 0 >= g(t_{k+1})`）。对称差分在真极值点处严格为 0，横坐标精度突破 `√ε` 平台直达 **`< 1e-10` 天**（测试实测误差约 `1e-12` 天级）。
- 去重（`1e-4` 天）、按时间升序、`max_events` 上限保护。

## 视位置精度与大距极值的二阶稳定性（实测规律）

与 ADR-0582 合冲时刻（视位置比 In-The-Sky 几何位置预报晚 4~8 分钟）形成鲜明对照：**大距极值时刻与官方表公布时刻只差约 0.9 分钟以内（实测最大 `0.90` 分钟，即约 54 秒）**！原因是极值点处一阶导数为 0，坐标系统口径偏移造成的横移是二阶量，加上极值附近运动缓慢，时间稳定度远高于过零点。且极值处视直径对时间极不敏感——7 组官方大距视直径与程序计算值最大差仅 **`0.0421″`**（阈值收紧到 `0.08″` 仍大幅余量通过）。因此本模块外部断言采用比 ADR-0582 严 7 倍的 **±2.0 分钟 + ±0.08″** 双容差。

## 测试与验证

- `tests/western_test.cpp`（纯 `Qizheng::Core`）：
  - 半径表正确，`Earth` 返回 `nullopt`；视直径反向闭式（给定 `θ` 构造 `d = R_eq / sin(θ/2)`，反算角径误差 `< 1e-9″`）与非法距离拒绝。
  - 三角形精确几何相位：下合（`Δ=0.4 AU, R=1 AU`）得 `i=180°`、照亮 `0`、行星日距 `0.6 AU`；上合（`Δ=1.6 AU`）得 `i=0°`、照亮 `1`、日距 `0.6 AU`；距角 90° 直角边三角形得 `i=45°`、照亮 `(1+cos45°)/2`（精确到 `1e-9`/`1e-12`）。
  - 正弦大距 Mock（振幅 25°、周期 40 天、等腰 1 AU 距离）：精确返回 3 个事件，闭式时刻 `base+10/30/50` 误差 `< 1e-10` 天，东西方向依次为东/西/东，幅度 25°，等腰相位角闭式 `(180−25)/2 = 77.5°`（误差 `< 1e-8°`）；球面口径亦返回 3 个。
  - 对火星/月球调大距搜索、倒置窗口、非法步长/开关、`planetary_phase_at` 传太阳等均报错且前缀 `planetary phase: ` / `greatest elongation search: `。
- `tests/chart_jpl_test.cpp`（真实 DE440s）：
  - 九颗非太阳星体瞬时相位角/照亮比例/角距/视直径均在物理区间，外行星（火木土）相位角 `< 50°` 且照亮 `> 80%`。
  - 水星大距幅度全部在 `15°~29°`、金星在 `44°~48.5°`，东/西严格交替（金星在 812 天窗口内正确返回 2 个内部极大点）。
  - 官方天体页 7 组大距表（水星 5 次 JST 换算 + 金星 2 次 CST 换算）：时刻全部在 **±2.0 分钟**内（实测最大 **0.8965 分钟**），视直径全部在 **±0.08″** 内（实测最大 **0.0421″**）。
  - 水星在 `LongitudeDifference` 与 `AngularSeparation` 下事件数相同、方向序列一致但每个事件时刻均不同（最小偏移实测 **1.60 分钟** > 1 分钟）。
- `app/tests/app_test.cpp`：固定 9 条顺序与格式、大距非空且合并排序、`entries_text`/`elongation_events_text` 拼接与无 `" · "`、`Ang` 口径摘要变化、非法半窗宽与非法 measure 返回 `planetary phase view: ` 错误。
- 三套构建（`build`、`build-app`、`/home/wrz/jing/qizheng-build-app-warn` `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 严格串行 19/19、20/20、20/20（`qizheng.western` 2.30 秒、`qizheng.chart_jpl` 5.51 秒、`qizheng.app` 8.63 秒，warn 套 `qizheng.app` 8.65 秒）；文档相对链接 6985 个 0 缺失；`git diff --check` 通过。
- 真实 LAP 0.3 冒烟（`include.node_ids` 过滤拉 4 个新状态）：
  - 以 `--jd-tdb 2460685.856`（2025-01-10 金星东大距当日）运行：默认黄经口径 `state.planet_disk_phase` 摘要为 `行星圆面相位 · 9星瞬时状态 · 内行星大距 · 黄经距角口径 · ±120天 共 5 次(东大距3 西大距2) · 水：黄经距角 -17.60°`；`state.planet_disk_phase_list` 9 条（625 字符），金星瞬时行为 `金：黄经距角 +47.17° 角距 47.17° 相位角 89.0° 照亮 50.9% 视径 24.48角秒 地心距 0.682AU`（大距恰为半照亮弦月相，视径与官方 `24.5″` 差 `0.02″`）；`state.greatest_elongation_list` 5 条含 `金星 东大距 2025-01-10 08:30 UT1 黄经距角 +47.17° …`（官方 `16:31 CST` = `08:31 UTC`）与水星东/西大距 4 次；
  - `--elongation-measure ang --greatest-elongation-days 100`：球面角距口径下大距时间明显不同（如金星东大距变为 `2025-01-10 05:01 UT1`、水星西大距由 `07:10` 变为 `02:30 UT1`），且列表计数随窗口收窄为 4 次；
  - 非法 `--elongation-measure bad`、`--greatest-elongation-days 0/600` 均退出码 2；停止后无 `qizheng_app` 残留进程。
