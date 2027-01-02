# ADR-0575：Topocentric 地面几何视差改正与观测者高程 API

- 状态：已接受（2027-01-02）
- 实现状态（2027-01-02）：新增 `include/qizheng/topocentric.hpp`/`src/topocentric.cpp`（加入根 `CMakeLists.txt` 的 `qizheng_core` 源列表，不新增 CTest 目标）提供 WGS84 公开常量 `kWgs84EquatorialRadiusKm`/`kWgs84Flattening`、`TopocentricCoordinates`、`topocentric_parallax_from_ecliptic`、`topocentric_parallax_from_equatorial`、`TopocentricBodyPosition`、`TopocentricBodySet`、`topocentric_body_position` 与 `topocentric_body_positions`；应用 `view_model.hpp/.cpp` 新增 `TopocentricPositionsViewModel` 与 `make_topocentric_positions_view_model`，`ChartViewModel` 新增可选字段 `topocentric_positions`（构造函数零 IO），`main.cpp` 新增启动参数 `--topo-elevation METERS`（默认 0 米，经纬度复用 `--latitude`/`--longitude`），在初始与两处重建共 3 处同步填充并发布只读 LAP `state.topocentric_positions`/`state.topocentric_positions_list`；`tests/four_pillars_test.cpp`（仅链 `Qizheng::Core`）、`tests/chart_jpl_test.cpp`（真实 DE440s）与 `app/tests/app_test.cpp` 在原测试 `failures` 检查之前新增断言；同步 `ASTRONOMY.md`、`APP.md`、`LAP.md`、`THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改既有地心 `Chart`、本命视位置 API、页面或视觉。
- 范围：上述文件与文档；不修改 `GeoLocation` 结构体布局（保持向后兼容，海拔高程以独立参数显式传入），不暴露 tyme 或 SPK 类型。
- 关联：补 `docs/ASTRONOMY.md`「尚未实现」中的“Topocentric 视差、观测者高程”与 `docs/THIRD-PARTY-GAP.md` 第 2.1 节「输入与观测」中的 Topocentric 缺口，建立在 `EphemerisProvider::apparent_geocentric_ecliptic` 地心视位置与 `earth_orientation` 恒星时之上。

## 背景与公开口径调研

本仓库星盘与 `EphemerisProvider::apparent_geocentric_ecliptic` 均返回**地心视位置**（假想位于地心的观测者所见），而地面实际观测者在地球表面（距地心约 6378 km 偏移），对月球（距离约 38 万 km）会产生可达约 1° 的几何视差位移（占星文献亦称地面视位置/Topocentric 视位置），对行星与太阳也有数角秒视差。此前仓库文档明确将“Topocentric 视差、观测者高程”列为未实现项。

公开文献核对（记录来源链接、一句话结论与对应项目现象）：
1. **Jean Meeus《Astronomical Algorithms》（2nd ed., 1998）第 40 章 “Correction for Parallax”**（公开原书算例数据经 MIT 许可的 Go 包文档页完整转载于 [pkg.go.dev – jnflint/meeus/v3/parallax](https://pkg.go.dev/github.com/jnflint/meeus/v3/parallax)，本次仅提取原书公开数值算例用于独立验收，未复制其代码）：
   - **Example 40.a（p.280）**：地心视赤经 `α = 339.530208°`、地心视赤纬 `δ = −15.771083°`、地心距离 `Δ = 0.37276` AU、水平赤道视差约 `23.592″`（由 `sin π = sin(8.794″)/Δ` 计算），视差常数 `ρ sin φ′ = 0.546861`、`ρ cos φ′ = 0.836339`，原书地面视位置为 **`α′ = 22ʰ38ᵐ08.54ˢ`**（`339.53564167°`）、**`δ′ = −15°46′30.0″`**（`−15.775°`）。
   - **p.282 习题（黄道直接公式）**：地心黄经 `λ = 181°46′22.5″`、黄纬 `β = +2°17′26.2″`、地心半直径 `s = 16′15.5″`（975.5″），观测站大地纬度 `φ = 50°05′07.8″`、高程 `h = 0`，真黄赤交角 `ε = 23°28′00.8″`，地方恒星时 `θ = 209°46′07.9″`，赤道水平视差 `π = 59′27.7″`；原书精确输出地面视黄经 **`λ′ = 181°48′05.0″`**（`181.80138889°`）、地面视黄纬 **`β′ = +1°29′07.1″`**（`1.48530556°`）、地面视半直径 **`s′ = 16′25.5″`**（`985.5″`，因地面距离比地心距离拉近，同一物理球体视半直径增大）。
   - 对应本项目现象：Meeus 第 40 章处理的正是**几何周日视差**（在已含光行时/周年光行差的视位置基础上做地心→地面原点平移），与本项目 `apparent_geocentric_ecliptic` 的输出自然衔接（不重复叠加或遗漏光行差，不引入大气折射）。黄道直接公式与向量平移法在月球视差下理论差异小于 0.05″，可作为原书输出逐角秒核对的独立基准。
2. **WGS84 大地参考椭球与《Explanatory Supplement to the Astronomical Almanac》周日视差几何**（Explanatory Supplement §3.24/3.241 公开节索引 <https://archive.org/details/131123ExplanatorySupplementAstronomicalAlmanac>；WGS84 参数见 UNOOSA 公开 WGS84 技术说明及通行值 `a = 6378.137` km、`1/f = 298.257223563`）：
   - 结论：观测者由大地纬度 `φ` 与椭球高 `h` 到地心直角坐标用卯酉圈曲率半径 `N = a / sqrt(1 − e² sin²φ)`（`e² = 2f − f²`），距极轴距离 `r_cyl = (N+h) cos φ`、赤道面高度 `z_site = (N(1−e²)+h) sin φ`；地面视位置向量等于地心位置向量减去观测者向量（`P_topo = P_geo − P_obs`），测站向量在日期真赤道系中的赤经方向即地方恒星时 `LAST = GAST + λ_east`。
   - 对应本项目现象：本库不采用固定纬度的“地心纬度近似”（`tan φ' = (1−f)² tan φ`）而直接用精确 WGS84 卯酉圈与高程公式计算三维测站向量，并通过绕极轴旋转地方恒星时 `LAST` 放入与地心视位置完全一致的日期真赤道系（含章动真春分点），避免参考系混用（测试中曾因交叉核对硬编码平黄赤交角 `23.4392911` 产生约 6″ 章动残差，改用 `earth_orientation` 的 `true_obliquity_deg` 后交叉核对一致到 `< 1e-5″`）。

## 决定

1. **精确三维向量平移算法（不采用一阶小量近似）**：
   - 输入地心视位置为日期真黄道 `(λ_g, β_g)` 与地心距离 `D_geo`（km）时：先以真黄赤交角 `ε` 将黄道单位向量绕 x 轴旋转 `+ε` 得到日期真赤道单位向量 `u_g`（`x = cos β cos λ`、`y = cos β sin λ cos ε − sin β sin ε`、`z = cos β sin λ sin ε + sin β cos ε`），乘 `D_geo` 得 `P_geo`；`topocentric_parallax_from_equatorial` 则直接由输入地心视赤经/赤纬 `(α_g, δ_g)` 构造 `u_g`；
   - 计算 WGS84 测站向量 `P_obs = (r_cyl cos LAST, r_cyl sin LAST, z_site)`（`LAST = normalize(GAST + longitude_deg)`），地面向量 `P_topo = P_geo − P_obs`；
   - 由 `P_topo` 求地面视距离 `D_topo`、地面视赤经/赤纬（赤道系 `atan2`/`asin`），再经 `R_x(−ε)` 转回日期真黄道得地面视黄经/黄纬；视角位移角用 `atan2(|u_geo × u_topo|, u_geo · u_topo)` 计算（对数角秒到几度的小角度精度优于 `acos`）；赤道水平视差定义为 `asin(R_eq / D_geo)`；视半直径放大倍数为 `D_geo / D_topo`（提供 `distance_ratio_topo_over_geo = D_topo / D_geo` 字段）。
2. **领域 API（全部在 `qizheng_core`）**：
   - 纯几何入口 `topocentric_parallax_from_ecliptic` 与 `topocentric_parallax_from_equatorial`：不访问 provider/文件/时钟；参数校验（距离 `> 0`、大地纬度 `[-90,90]`、地理经度 `[-180,180]`、海拔 `elevation_m` 单位**米**且在 `[-2000, 100000]`、真黄赤交角 `(0,90)`），错误前缀 `topocentric parallax: `；返回 `TopocentricCoordinates`（含地面黄经/黄纬/赤经/赤纬、两地距离、距离比、水平视差、视角位移角秒及相对地心的黄经/黄纬差，黄经差归一到 `(-180,180]`）；
   - 星历 provider 入口 `topocentric_body_position` 与 `topocentric_body_positions`：用 `provider.apparent_geocentric_ecliptic` 取地心视位置，用 `tyme::time::ut1_jd_from_tdb`/`tt_jd_from_tdb`（直接调 `tyme::time` 保持纯 `Qizheng::Core` 静态自包含，不依赖 `qizheng_ephemeris` 的 `time.hpp`）与 `qizheng_core` 的 `earth_orientation` 取 `gast_deg` 和 `true_obliquity_deg` 后调用几何核；拒绝 `Body::Earth` 或非十曜枚举；`topocentric_body_positions` 固定返回十曜 10 项（`Body` 0..9，即太阳、月亮、水星、金星、火星、木星、土星、天王星、海王星、冥王星），任一天体失败整体报错，前缀 `topocentric body position(s): `。
3. **应用视图、启动参数与只读 LAP（不改地心本命 `Chart` 与视觉）**：
   - `make_topocentric_positions_view_model(provider, jd_tdb, latitude_deg, longitude_deg, elevation_m = 0.0)`：十曜条目 `<中文星名> 地面 <%.3f>° 偏移 <+%.3f>° 视差角 <%.2f>"`，摘要 `地面视位置（Topocentric 视差） · 十曜 · 高程 <%.1f> 米 · 最大黄经偏移 <星名> <+%.3f>°`；
   - `ChartViewModel` 增加 `std::optional<TopocentricPositionsViewModel> topocentric_positions`；`main.cpp` 新增 `--topo-elevation M`（默认 `0`，范围 `-2000..100000` 米，越界或非有限退出码 2），测站经纬度取既有 `--latitude`/`--longitude`；初始与两处重建共 3 处填充；只读 LAP 新增 `state.topocentric_positions`（`地面视位置视差对照`）与 `state.topocentric_positions_list`（`地面视位置视差对照列表`）。

## 验证

1. `qizheng.four_pillars`（纯 `Qizheng::Core` 链接，Meeus 原书两道公开算例独立核对）：
   - **Meeus p.282 习题**：以 `π = 59′27.7″` 与 IAU 1976 赤道半径 6378.14 km 反算地心距离，输入原书黄经/黄纬/纬度/交角/地方恒星时，实测地面视黄经误差 **`0.048″`**、黄纬误差 **`0.039″`**、视半直径（`975.5″ / (D_topo/D_geo)`）误差 **`0.039″`**——三者均在原书印刷分辨率 0.1″ 以内（断言上限收紧至 `< 0.1″`）；
   - **Meeus Example 40.a（p.280）**：由 `ρ sin φ′ = 0.546861`、`ρ cos φ′ = 0.836339` 数值反解对应的测站纬度/高程，输入原书 `α/δ/Δ` 与 `LAST = α′ + H′`（`22h38m8.54s − 4h44m50.28s`）后，实测地面视赤经误差 **`0.0584″`**、赤纬误差 **`0.0422″`**（断言上限 `< 0.1″`）；
   - 参数边界（纬度 95°、高程 500 km、距离 0）拒绝；Mock provider 下月球视差角远大于太阳视差角、十曜 10 项齐全。
2. `qizheng.chart_jpl`（真实 DE440s，`jd = 2451545.0`、北京 `39.9042°N/116.4074°E`、高程 50 m）：
   - 月球地面视角位移实测约 `1574.98″`（约 26.2 角分，在典型区间 500–3700″ 内）；十曜结果与独立赤道球面公式重算（使用 `earth_orientation` 真黄赤交角）最大残差 `< 1e-5″`；`Body::Earth` 显式报错。
3. `qizheng.app`：10 条中文条目顺序、拼接、摘要、越界纬度与高程拒绝核对。
4. 真实 LAP 0.3 冒烟（`observe.snapshot` 带 `include.node_ids` 过滤）：
   - 非法 `--topo-elevation 100001` 与 `-2001` 退出码均为 `2`；
   - `--jd-tdb 2451545.0 --latitude 39.9 --longitude 116.4` 下高程 `0` 米组：摘要 `地面视位置（Topocentric 视差） · 十曜 · 高程 0.0 米 · 最大黄经偏移 月亮 +0.060°`（10 条，381 字符），前三条 `太阳 地面 280.366° 偏移 -0.002° 视差角 7.44"`、`月亮 地面 223.375° 偏移 +0.060° 视差角 1574.82"`、`水星 地面 271.887° 偏移 -0.001° 视差角 4.66"`；
   - 高程 `8848` 米（珠峰）组：摘要 `… 高程 8848.0 米 …`，月球视差角由 `1574.82″` 增至 `1576.99″`（增大 `2.17″`，约 0.138%，与观测者抬升 8.848 km 相对地球半径的比例一致），太阳视差角由 `7.44″` 微增至 `7.45″`；两组列表互不相同；`lap stop` 后均无 `qizheng_app` 残留。
5. 三套构建、CTest、链接与差异检查：三套构建（`build`、`build-app`、`/home/wrz/jing/qizheng-build-app-warn` `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 严格串行 19/19、20/20、20/20（`qizheng.four_pillars` 0.03 秒、`qizheng.chart_jpl` 4.46 秒、`qizheng.app` 8.68 秒，warn 套 `qizheng.app` 8.65 秒）；文档相对链接 6931 个 0 缺失；`git diff --check` 通过。

## 边界

- 本模块提供独立于本命 `Chart` 的 Topocentric 位置查询与只读视图/LAP，**不修改 `Chart` 内十曜黄经与现有相位/主限/盘制逻辑**（占星界对星盘用不用地面视位置有流派分歧，本库坚持默认地心不变、地面视位置作为显式对照层）。
- 仅改正几何周日视差；不含周日光行差（自转速度引起，最大约 0.31″）、大气折射（高度角相关）与 IERS 极移（< 0.01″）。距离取自 `apparent_geocentric_ecliptic` 的地心距离（含光行时迭代距离），非瞬时几何距离原值，差异在 1e-5 相对量级内不影响角秒级视差。

## 参考

- Meeus 第 40 章原书算例数值公开引用：[pkg.go.dev – parallax](https://pkg.go.dev/github.com/jnflint/meeus/v3/parallax)（Example 40.a p.280 与 p.282 习题；MIT 文档页）。
- Explanatory Supplement to the Astronomical Almanac（§3.24 Parallax / §3.241 Diurnal Parallax 公开索引）：<https://archive.org/details/131123ExplanatorySupplementAstronomicalAlmanac>。
- 本仓库 `src/ephemeris/reduction.cpp`（地心视位置归约参考系核对）与 ADR-0279、ADR-0571、ADR-0572。
