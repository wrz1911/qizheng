# ADR-0576：大气折射、周日光行差与地面完整观测位置链

- 状态：已接受（2027-01-02）
- 实现状态（2027-01-02）：在已有 `include/qizheng/topocentric.hpp`/`src/topocentric.cpp`（`qizheng_core`，不新增源文件或 CTest 目标）中内聚扩展：`RefractionBelowHorizonMode`（`TaperLinearlyToZero` 默认 / `ClampConstant` / `Error`）、`RefractionOptions`、`refraction_lift_from_true_arcmin`（Sæmundsson 16.4）、`refraction_from_apparent_arcmin`（Bennett 16.3）、`refraction_corrected_from_apparent_arcmin`（Meeus 16.3 加正弦修正）、`refraction_tan_z_arcsec`（16.1/16.2）、`HorizontalCoordinates`/`equatorial_to_horizontal`、`EquatorialCoordinates`/`diurnal_aberration_equatorial`、`ObservedStage`、`ObservedPositionOptions`、`ObservedPureResult`/`observed_position_from_ecliptic`、`ObservedBodyPosition`/`observed_body_position`、`ObservedBodySet`/`observed_body_positions`；应用 `view_model.hpp/.cpp` 新增 `ObservedPositionsViewModel` 与 `make_observed_positions_view_model`，`ChartViewModel` 新增可选字段 `observed_positions`（构造函数零 IO），`main.cpp` 新增启动参数 `--obs-aberration`、`--obs-refraction`（`on`/`off`）与 `--obs-pressure`/`--obs-temp`，在初始与两处重建共 3 处同步填充并发布只读 LAP `state.observed_positions`/`state.observed_positions_list`；`tests/four_pillars_test.cpp`、`tests/chart_jpl_test.cpp` 与 `app/tests/app_test.cpp` 在原测试 `failures` 检查之前新增断言；同步 `ASTRONOMY.md`、`APP.md`、`LAP.md`、`THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改既有 ADR-0575 函数语义、地心 `Chart` 或页面视觉。
- 范围：上述文件与文档；不修改 `Chart` 或 `GeoLocation` 布局。
- 关联：紧接 ADR-0575（Topocentric 几何视差与观测者高程），补齐 `docs/ASTRONOMY.md`「尚未实现」中的地面周日光行差与大气折射精细修正项（大气折射默认关闭以符合星盘无折射惯例，周日光行差与几何视差在观测链视图默认开启）。

## 背景与公开文献/前人经验调研

ADR-0575 提供了地心到地面测站的几何视差（最大对月球约 1°）。完整的地面真实天文观测方向还包含**周日光行差**（测站随地球自转线速度引起的光行方向偏移，赤道最大约 0.32″）与**大气折射**（光线在大气层折射使天体地平高度抬升，地平附近可达约 29–34′）。两者属于标准天文归算，有公开原书算例与已知实现陷阱。

公开文献与前人经验核对（记录来源链接、一句话结论与对应本项目现象）：
1. **Jean Meeus《Astronomical Algorithms》（2nd ed.）第 16 章 “Atmospheric Refraction”**（公式形式与算例数值核对自公开 MIT 包源码注释与文档页 [refract.go](https://raw.githubusercontent.com/jnflint/meeus/v3.2.0/v3/refraction/refract.go) 与 [pkg.go.dev – refraction](https://pkg.go.dev/github.com/jnflint/meeus/v3/refraction)）：
   - 公式（标准大气 P=1010 mb、T=10°C、黄光）：
     - (16.1) 视高度→真高度（高度 >15°）：`R_arcsec = 58.294 tan z − 0.0668 tan³ z`（`z` 为天顶距）；
     - (16.2) 真高度→视高度（高度 >15°）：`R_arcsec = 58.276 tan z − 0.0824 tan³ z`；
     - (16.3) Bennett 公式（视高度输入）：`R_arcmin = cot(h_d + 7.31/(h_d + 4.4))`（原生无附加常数；`R − 0.06 sin(14.7R + 13)` 为其正弦修正版，精度提高到约 0.015 角分）；
     - (16.4) Sæmundsson 公式（真高度输入）：`R_arcmin = 1.02 cot(h_d + 10.3/(h_d + 5.11))`（原生无附加常数，真高度→视高度直接抬升无需迭代）；
   - 气候修正因子：`(P/1010) × (283/(273 + T_C))`。
   - **Example 16.a（p.107）原书精确到 3 位小数分的数值**：太阳视下边缘高度 `h0 = 0.5°` → Bennett 折射 `28.754′` → 真下边缘 `L = 30′ − 28.754′ = 1.246′` → 加太阳真直径 `32′` 得真上边缘 `U = 33.246′` → Sæmundsson 折射 `24.618′`。
   - 对应本项目现象：折射的输入是**高度角**而非黄经，因此不能对黄经/黄纬直接加折射角；本库先在局部东/北/天顶三轴求地平高度 `h` 与方位 `A`，求抬升 `R` 后得视高度 `h' = h + R`，方位 `A` 不变（球对称大气），再通过三轴向量的线性组合**重构方向向量**再转回赤道/黄道坐标——既保证方位严格不变，又避免折射反三角公式的代数误差。参数命名严格区分 `true_altitude_deg` 与 `apparent_altitude_deg`（防止把真高度误传给 Bennett 造成地平处高估约 5.5′ 的常见错误）。
2. **前人已知陷阱：Sæmundsson 公式的地平线下发散与 JPL Horizons 处理经验**（公开 JPL Horizons 算法文档 <https://extras.springer.com/1999/978-1-4471-0555-8/chap4/horizons/horizons.pdf> 及其在开源天文库文档注释中的转述，如 <https://docs.rs/solar-ephemeris/latest/solar_ephemeris/coords/index.html>；以及 Horizons `Normal` 折射模式向天底递减的描述）：
   - 结论：Sæmundsson 公式分母 `h + 10.3/(h+5.11)` 在 `h = -5.11°` 附近奇异发散，JPL Horizons 因此把公式的输入高度下限钳制在 `-1.0°`（地平线以下约 1° 天体本已不可见）；而 Horizons 自身 `Normal` 折射模式在更低高度会向天底方向逐渐减少折射量。
   - 对应本项目现象：实测若把 `-1°` 恒值折射（约 38.8′ ≈ 0.65°）不加衰减地加到天底附近（真实 LAP 中月亮高度 `-60.97°`）会让它抬升 `0.64°` 并反常拉扯黄经偏移，物理上不合理。因此本库设计三种显式模式，**默认采用 `TaperLinearlyToZero`**（在 `-1°..-90°` 间从 `R(-1°)` 线性衰减至天底 `0`，函数值连续且随深度单调减小），同时保留 `ClampConstant`（Horizons 恒值钳制复现）和 `Error`（低于 `-1°` 报错）供调用方显式选择。
3. **周日光行差（Diurnal Aberration）标准常数与几何**（IAU/IERS 地球自转角速度与测站自转线速度公式；公开介绍见 <https://znanija.com/task/25722210> 与 Explanatory Supplement）：
   - 结论：地球自转角速度 `ω ≈ 7.2921150×10⁻⁵ rad/s`，赤道线速度约 `0.465 km/s`，光速精确值 `c = 299792.458 km/s`，赤道周日光行差常数 `k ≈ 0.320″`；光行差使天体方向向观测者运动方向偏移。
   - 对应本项目现象：用精确向量推导——光线传播速度矢量 `-c·u` 减去观测者自转速度矢量 `v_obs` 后，来向方向矢量为 `u_app ∝ u + v_obs/c`（`v_obs = Ω × r_obs`，在赤道系中为 `(-ω·y_obs, +ω·x_obs, 0)` km/s，三阶二阶残差 `< 1e-12 rad` 可忽略）；实测赤道上正交方向赤经偏移恰为 **`0.32000″`**，地理极点自转线速度为 0 时偏移严格为 **`0`**。
4. **数值端点稳健性经验**：在 `asin` 接近 ±1（天顶/极点）时，导数 `1/sqrt(1−x²)` 把向量点积 `1e-16` 舍入误差放大为约 `1e-6°` 高度误差；统一改用 `atan2(z, sqrt(x²+y²))` 计算赤纬、黄纬与高度角后，天顶 90° 误差回到 `1e-13°` 量级。

## 决定

1. **独立折射函数（`topocentric.hpp`，纯 Core）**：
   - `refraction_lift_from_true_arcmin(true_altitude_deg, options)`：Sæmundsson (16.4)，返回**加到真高度上的折射抬升角分**；
   - `refraction_from_apparent_arcmin(apparent_altitude_deg, options)`：Bennett (16.3)，返回**应从视高度减去的折射角分**；
   - `refraction_corrected_from_apparent_arcmin(...)`：在原始标准大气 `R` 上加 `-0.06 sin(14.7R + 13)` 修正后再乘气候因子；
   - `refraction_tan_z_arcsec(altitude_deg, is_true_input, options)`：公式 (16.1)/(16.2)，严格限制输入高度在 `(15°, 90°]`（否则报错）；
   - 公共气候参数：`pressure_hpa ∈ [0, 1200]`（`0` 表示零折射真空），`temperature_c ∈ (-100, 80)`；所有函数统一前缀 `refraction: `。
   - 地平线下策略：`h >= -1°` 正常计算；`h < -1°` 按 `options.below_horizon`：`TaperLinearlyToZero`（默认，乘以 `clamp((h + 90)/89, 0, 1)` 衰减因子）、`ClampConstant`（不乘衰减恒取 `-1°` 处公式值）、`Error`（直接报错）。
2. **坐标转换与周日光行差**：
   - `equatorial_to_horizontal(ra, dec, latitude, longitude, gast)`：由赤道单位向量与局部东/北/天顶三轴（大地纬度）点积求高度（`atan2` 形式）与方位（自正北向东顺时针 `[0, 360)`）；
   - `diurnal_aberration_equatorial(...)`：在赤道系中对方向向量叠加 `v_obs/c` 后归一化输出 `(ra', dec')`。
3. **三阶段地面观测链（`observed_position_from_ecliptic` 与 provider 接口）**：
   - 阶段 0：输入为 `apparent_geocentric_ecliptic` 的地心视位置（已含光行时与周年光行差、岁差章动）；
   - 阶段 1（`include_parallax` 开关）：与 ADR-0575 相同的精确测站向量平移（`include_parallax=true` 且其余 false 时与 ADR-0575 函数结果完全一致）；
   - 阶段 2（`include_diurnal_aberration` 开关）：在当前方向上叠加测站自转速度项 `v_obs/c`；
   - 阶段 3（`include_refraction` 开关，**默认 false**）：在当前地平高度求折射抬升 `R`（默认 `TaperLinearlyToZero`），视高度 `h + R`、方位不变，重构局部方向向量；
   - 返回结构回显 `stage_after_parallax`、`stage_after_aberration` 与最终 `stage`（各含黄经/黄纬/赤经/赤纬/高度/方位六个角度）及 `refraction_lift_arcmin`、`delta_longitude_from_geo_deg`。
4. **应用视图与只读 LAP（不改地心 `Chart` 与视觉）**：
   - `make_observed_positions_view_model(provider, jd_tdb, lat, lon, elevation_m = 0, options = {})`：条目 `<中文星名> 高度 <%.2f>° 方位 <%.2f>° 视黄经 <%.3f>°（较地心 <+%.3f>°）`（10 条）；摘要 `地面观测位置 · 十曜 · 视差+周日光行差+无折射 · P=1010hPa T=10.0°C`（按开关状态拼接）；
   - `main.cpp` 新增 `--obs-aberration on|off`（默认 `on`）、`--obs-refraction on|off`（默认 `off`）、`--obs-pressure`（默认 `1010`）、`--obs-temp`（默认 `10`），非法值退出码 `2`；经纬度与高程复用 `--latitude`/`--longitude`/`--topo-elevation`；初始与两处重建共 3 处填充；只读 LAP 新增 `state.observed_positions`（`地面观测位置`）与 `state.observed_positions_list`（`地面观测位置列表`）。

## 验证

1. `qizheng.four_pillars`（纯 `Qizheng::Core` 链接）：
   - **Meeus Example 16.a（p.107）精确核对**：实测 `Bennett(0.5°) = 28.7537′`（原书四舍五入 `28.754′`，误差 `0.0003′`）、真下边缘 `L = 1.2463′`（原书 `1.246′`）、`Saemundsson(33.2463′) = 24.6181′`（原书 `24.618′`，误差 `0.0001′`），断言误差 `< 0.0005′` 全通过；
   - 修正 Bennett 在 `0.5°` 处使折射减小约 `0.058′`；真空 `P=0` 时抬升严格为 `0`，低温高压使抬升增大；tan z 公式在 45° 给出 `50–70″` 且拒绝 `10°`；
   - 地平线下默认模式：`-1° → -2° → -20° → -90°` 折射量严格单调递减且天底严格为 `0`，`-1°` 两侧连续；`ClampConstant` 模式天底等于 `R(-1°)`；`Error` 模式拒绝 `-2°`/`-5°`；
   - 天顶天体高度精确为 `90°`（改用 `atan2` 后消除 `asin` 端点放大）；北极点自转速度为零周日光行差为 `0`，赤道正交赤经偏移实测 `0.32000″`；
   - 纯视差档与 ADR-0575 函数结果差异 `< 1e-11°`；折射后高度增量精确等于 `lift/60`（误差 `< 1e-10°`）且方位角完全不变（误差 `< 1e-10°`）。
2. `qizheng.chart_jpl`（真实 DE440s）：纯视差档十曜黄经与 ADR-0575 `topocentric_body_positions` 十项逐一一致；完整三阶段链（含折射）正常返回十曜有限坐标。
3. `qizheng.app`：十曜条目数、开关摘要（`无折射`/`折射`）、首条星名与越界纬度拒绝核对。
4. 真实 LAP 0.3 冒烟（`observe.snapshot` 带 `include.node_ids` 过滤）：
   - 非法参数 `--obs-refraction maybe`、`--obs-pressure -5`、`--obs-aberration yes` 退出码均为 `2`；
   - `--jd-tdb 2451545.0 --latitude 39.9 --longitude 116.4`：
     - 默认（视差+周日光行差+无折射）：摘要 `地面观测位置 · 十曜 · 视差+周日光行差+无折射 · P=1010hPa T=10.0°C`（10 条，523 字符），月亮 `高度 -60.97° 方位 348.25° 视黄经 223.375°（较地心 +0.060°）`；
     - `--obs-refraction on`（开折射）：月亮高度由 `-60.97°` 变为 `-60.76°`（地平线下约 61° 处经默认天底衰减后抬升约 `0.21°` ≈ 12.8′，无反常大幅抬升），方位保持 `348.25°`，太阳方位保持 `266.71°`；三组摘要两两不同且列表在开关改变时变化；
     - `--obs-aberration off`：摘要正确回显 `无周日光行差`；`lap stop` 后均无 `qizheng_app` 残留进程。
5. 三套构建、CTest、链接与差异检查：三套构建（`build`、`build-app`、`/home/wrz/jing/qizheng-build-app-warn` `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 严格串行 19/19、20/20、20/20（`qizheng.four_pillars` 0.01 秒、`qizheng.chart_jpl` 4.66 秒、`qizheng.app` 8.79 秒，warn 套 `qizheng.app` 8.39 秒）；文档相对链接 6939 个 0 缺失；`git diff --check` 通过。

## 边界

- 大气折射只按球对称标准大气与 Sæmundsson/Bennett/tan z 经验公式计算，不含实测气象剖面、逐时温度梯度、异常海市蜃楼或地形遮挡；地平线下（`h < -1°`）仅提供显式可选的数学延拓，不代表天体可见。
- 折射改正只进入独立的“地面观测位置”对照视图与只读 LAP；地心本命 `Chart`、既有升落/相位/主限计算仍保持原口径不变。
- 极移（IERS polar motion）与地壳潮汐形变未计入测站向量（对月球方向影响 < 0.01″ 量级），列入剩余未做的精细项。

## 参考

- Meeus 第 16 章公式与 Example 16.a 数值：[refract.go（MIT 源码注释含公式编号）](https://raw.githubusercontent.com/jnflint/meeus/v3.2.0/v3/refraction/refract.go) 与 [pkg.go.dev – refraction](https://pkg.go.dev/github.com/jnflint/meeus/v3/refraction)。
- JPL Horizons 大气折射说明（地平线下角度处理）：<https://extras.springer.com/1999/978-1-4471-0555-8/chap4/horizons/horizons.pdf>。
- 本仓库 ADR-0575、ADR-0571。
