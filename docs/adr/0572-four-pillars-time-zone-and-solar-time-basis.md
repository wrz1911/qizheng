# ADR-0572：四柱多时区/夏令时与地方平/真太阳时时间基准桥

- 状态：已接受（2027-01-02）
- 实现状态（2027-01-02）：`include/qizheng/four_pillars.hpp`/`src/four_pillars.cpp`（`qizheng_core`）新增 `FourPillarsTimeBasis`、`four_pillars_time_basis_name`、`FourPillarsAtEpoch`、`four_pillars_for_epoch`、`four_pillars_for_epoch_in_zone`、`ZoneLocalFourPillars` 与 `four_pillars_from_zone_local`；同步修复 ADR-0571 引入的静态库依赖边界问题——将 `src/iana_time.cpp` 对 `qizheng/time.hpp`（实现在 `qizheng_ephemeris`）的调用全部改为内部直接调用 `tyme::time`（`qizheng_core` 已链接的 `tyme::tyme`），使 `iana_time.o` 在仅链接 `Qizheng::Core` 时严格自包含；应用 `view_model.hpp/.cpp` 新增 `FourPillarsBasisViewModel` 与 `make_four_pillars_basis_view_model`、`ChartViewModel` 可选字段 `four_pillars_basis`（构造函数零 IO），`main.cpp` 新增启动参数 `--pillar-basis`/`--pillar-zone`/`--pillar-late-zi`、初始与两处视图重建（共 3 处来源）同步填充及 2 个只读 LAP 状态 `state.four_pillars_basis`/`state.four_pillars_basis_list`；`tests/four_pillars_test.cpp`（仅链接 `Qizheng::Core`）与 `app/tests/app_test.cpp` 在原测试 `failures` 检查之前新增断言；同步 `SIZHU.md`、`APP.md`、`LAP.md`、`THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改既有 `four_pillars` 语义、`Chart`、输入面板或页面视觉。
- 范围：上述文件与文档；不修改 tyme4cpp 源码、不新增外部数据或 CMake 目标。
- 关联：承接 ADR-0019（四柱与节气月）、ADR-0020（应用四柱用时接入）、ADR-0273/0274（真/平太阳时与均时差）与 ADR-0571（IANA 时区解析与天文儒略日桥接），补齐 `docs/SIZHU.md`「尚未实现」首条中的“非北京时区的节气边界偏移、时区/夏令时、真太阳时”领域与只读 LAP 缺口，并把“星盘时刻”与“基准四柱”在同一 TDB 瞬间上打通。

## 背景与公开口径调研

既有 `four_pillars` 直接接收无时区 `CivilDateTime` 并把 tyme4cpp 节气表当北京时间使用，非北京时区、夏令时和地方真太阳时只能由调用方自己换钟面；若直接把地方真太阳时钟面丢给旧函数，节气交界会被经度差错误地平移。

公开口径检索与源码核对结论（记录来源链接、一句话结论与对应项目现象）：
1. **维基百科「八字」**（<https://zh.wikipedia.org/wiki/%E5%85%AB%E5%AD%97>，「换算方法」节）与公开历法计算论文 **Fan Yafu《四柱排盘的历法计算与规则引擎》**（Zenodo，DOI <https://doi.org/10.5281/zenodo.24090180>）：
   - 结论：“**四柱不是用同一把尺量出来的**。”年柱看出生瞬间在立春前后，月柱以十二“节”那一分钟为界，“立春是全球同一瞬间的节气，比较的是绝对时刻……立春前后若先把钟面改成真太阳时再去对节气，年柱可能进错一年”；时柱以出生地的太阳位置定时辰（真太阳时口径需处理法定时区/夏令时、经度时差每度约四分钟与均时差）；子时换日存在夜子时 23:00 进日与 0:00 换日分歧。
   - 对应本项目现象：必须把**年/月柱（节气瞬时边界）**与**日/时柱（地方时间基准）**分离计算——前者固定用绝对瞬间对应的东八区（UTC+8）民用时刻对 tyme 节气表判定，全球同一瞬间换柱；后者才按所选基准（当地时区民用时/地方平太阳时/地方真太阳时）民用日期时间标签计算。
2. **本仓库 tyme4cpp 依赖源码核对**（`tyme4cpp/tyme/calendar/extra.h` `SixtyCycleHour(const SolarTime&)` 构造函数，本地只读核对未改源码）：
   - 结论：`SixtyCycleHour` 的立春与十二节比较（`spring_solar_time`、`term`）全部按传入 `SolarTime` 的民用日历字段与东八区 `SolarTerm` 时刻比较；`day` 在 `hour >= 23` 时 `.next(1)`（即默认 23 点子初换日），而 `lunar_day.get_sixty_cycle()` 是 0 点换日日干支；`hour = lunar_hour.get_sixty_cycle()`（时干按时辰与起时规则，与既有 `four_pillars` 的 `SameDay` 分支用同一对象作时干支一致）。
   - 对应本项目现象：分别用 `beijing_civil`（截断整秒）与 `pillar_civil`（截断整秒）构造两个 `SolarTime` 取 `year/month` 与 `day/hour`，当 `basis == BeijingStandard` 时与旧 `four_pillars` 的 `NextDay`/`SameDay` 两分支每一行表达式完全等价（回归测试逐柱验证）。
3. **太阳视黄经与均时差计算口径**：
   - 均时差定义沿用本仓库 ADR-0273/0274（`western::apparent_solar_time`/`mean_solar_time`/`equation_of_time`：真太阳时 − 平太阳时，主值在 `(-12, 12]`）；太阳视黄经用 tyme 内建公开工具 `tyme::util::ShouXingUtil::sa_lon(t, -1)`（本地 `tyme/core/util.cpp` 核对：`e_lon + nutation_lon2(IAU 2000B) + gxc_sun_lon(光行差) + π`，单位弧度，`n=-1` 取全量项，`t = (jd_tt − 2451545.0)/36525`），黄纬取 0（视黄纬 < 1″，对均时差影响 < 0.05 秒），恒星时与真黄赤交角由 `qizheng_core` 的 `earth_orientation(jd_ut1, jd_tt)`（IAU 2006/2000B）提供。不调用星历 provider、不用太阳系外数据。

## 决定

1. **时间基准枚举 `FourPillarsTimeBasis`**：
   - `BeijingStandard`（默认/旧口径）：北京时间东八区 UTC+8（无夏令时）；`beijing_civil == pillar_civil`；
   - `LocalZoneCivil`：指定 IANA 时区的当地法定民用时（含 TZif 历史 DST 与秒级 LMT 偏移）；
   - `LocalMeanSolar`：地方平太阳时，民用标签取 `UT1 + longitude_deg × 240 秒`（每度 4 分钟）；
   - `ApparentSolar`：地方真太阳时，地方平太阳时再精确平移均时差秒数 `E`（跨午夜日期自动推进）。
2. **领域 API（全部在 `qizheng_core`）**：
   - `four_pillars_for_epoch(jd_tdb, basis, longitude_deg = 120.0, options = {})`：支持 `BeijingStandard`/`LocalMeanSolar`/`ApparentSolar`（传 `LocalZoneCivil` 报错提示需要时区句柄）；`longitude_deg` 须在 `[-180, 180]`；
   - `four_pillars_for_epoch_in_zone(jd_tdb, zone, basis = LocalZoneCivil, longitude_deg = 120.0, options = {})`：支持全部四种基准；
   - `four_pillars_from_zone_local(zone, local_civil_time, basis = ApparentSolar, longitude_deg = 120.0, dst_options = {}, options = {})`：先经 ADR-0571 的 `iana_local_to_astro_time(zone, local_civil_time, dst_options)`（支持 `LocalTimeAmbiguity::Earlier/Later` 与 `LocalTimeGap::ShiftForward`）把当地出生钟表时间解析为唯一物理瞬间（`jd_tdb/jd_ut1/jd_tt`），再在该 `jd_tdb` 上按 `basis` 算四柱——**返回的 `astro.jd_tdb` 可直接建星盘，`four_pillars` 为同一瞬间对应基准的四柱**；
   - 结果 `FourPillarsAtEpoch` 回显 `pillars`、`basis`、`late_zi`、`utc_civil`（UTC 民用时，1972 前为 UT1 基准）、`beijing_civil`（东八区）、`pillar_civil`（截断到整秒）、`offset_seconds_from_utc`（`pillar_civil` 与 `utc_civil` 的整秒差）、`daylight_saving`、`equation_of_time_seconds` 与三个儒略日。
   - 历法规则不变：年柱以立春为界、月柱以十二节为界（中气不换月）；`LateZiRule::NextDay` 23:00 换日、`SameDay` 日柱 0 点换日而时干按次日起（沿用 `four_pillars` 原逻辑）；秒以下截断；年份须在 `2..3000`（东八区与基准民用标签两者均检查）。内部儒略日计算直接调 `tyme::time` 而非 `qizheng_ephemeris` 的 `qizheng/time.hpp` 包装，保证纯 `Qizheng::Core` 静态链接自包含。
3. **修复 ADR-0571 的静态库依赖边界隐患**：
   - 原因：`qizheng_core` 包含 `src/iana_time.cpp`，但 `include/qizheng/time.hpp` 中的函数实现在 `src/ephemeris/time.cpp`（属于 `qizheng_ephemeris`，仅 PUBLIC 链接 `Qizheng::Core`）。此前 ADR-0571 的 CTest 目标均链接 `Ephemeris`/`Full` 故未暴露，但第三方仅链接 `Qizheng::Core` 并使用 `iana_time` 函数时会出现 `undefined reference`。
   - 修复：`src/iana_time.cpp` 直接调用 `tyme::time::*`（`qizheng_core` 已链接 `tyme::tyme`），行为与数值完全不变；并在只链接 `Qizheng::Core` 的 `qizheng.four_pillars` 测试中直接调用 `iana_local_to_astro_time` 与 `iana_astro_time_from_tdb` 强制拉入 `iana_time.o` 以验证。
4. **应用视图模型、启动参数与只读 LAP（不改视觉、不改原四柱用时输入行为）**：
   - `FourPillarsBasisViewModel{pillars, basis, summary, entries, entries_text}` 与 `make_four_pillars_basis_view_model(jd_tdb, basis, longitude_deg = 120.0, zone_name = "Asia/Shanghai", options = {})`；摘要 `四柱 · <基准名> · 年 月 日 时`（如 `四柱 · 地方真太阳时 · 己卯 丙子 戊午 壬戌`），条目为 `年柱 …` 等 4 条以 ` · ` 连接；
   - `ChartViewModel` 新增可选字段 `four_pillars_basis`；`main.cpp` 新增启动参数 `--pillar-basis beijing|zone|mean-solar|apparent-solar`（默认 `beijing`）、`--pillar-zone NAME`（默认 `Asia/Shanghai`，非法 IANA 名拒绝启动）、`--pillar-late-zi next-day|same-day`（默认 `next-day`）；太阳时基准经度取 `--longitude`（即 `options.location.longitude_deg`）；在初始构建与两处视图整体重建共 3 处 `view` 来源同步填充（失败打印 stderr 留空）；
   - 只读 LAP 新增 `state.four_pillars_basis`（`四柱地方时间基准`）与 `state.four_pillars_basis_list`（`四柱地方时间基准列表`），视图不可用时为空。不改变应用原“四柱用时”开关与显式年柱/月支/时支输入语义，不改页面。

## 验证

1. `qizheng.four_pillars`（**仅链接 `Qizheng::Core`**，在 `failures` 检查前追加）：
   - 纯 Core 链接验证：直接调用 `iana_local_to_astro_time`/`iana_astro_time_from_tdb` 往返成功，证明修复后 `iana_time.o` 无 `qizheng_ephemeris` 符号依赖；
   - 6 组代表时刻 × `NextDay`/`SameDay` 两种晚子时规则：`BeijingStandard` 与旧 `four_pillars` 四柱逐柱完全一致；
   - 年月柱全球同一瞬间不变性：同一 J2000 后任意瞬间在 `BeijingStandard`、西经平/真太阳时、东经平太阳时、不同经度真太阳时（如 80°E）下的年柱、月柱完全相同；在 2025-02-03 立春交界窗口内逐 10 秒扫描找到年柱翻转点后，80°E 真太阳时与北京时间在同一绝对 TDB 点同步翻转年柱；
   - 日/时柱随基准变化：北京时间 `00:30`（子时）在西经 `76°E` 地方平太阳时退到前一日约 `13:26`（非子时且 `pillar_civil.day` 减 1）；
   - 均时差物理值：2 月 12 日约 `-850.85` 秒（在 `-600..-1100` 秒区间），11 月 3 日在 `900..1100` 秒区间；同一瞬间真太阳时与平太阳时民用标签小时差等于均时差（误差 ≤ 1.5 秒）；`pillar_civil` 相对 UTC 偏移与 `28800 + (lon−120)·240 + E` 一致（误差 ≤ 2 秒）；
   - DST 消歧：伦敦 `2025-10-26 01:30` 重复时默认拒绝，`Earlier`（BST）与 `Later`（GMT）对应 `jd_tdb` 精确相差 3600 秒；`BeijingStandard` 基准下分别落在北京 `08:30`（辰时）与 `09:30`（巳时），而 `LocalZoneCivil` 下均按当地钟表 `01:30`（丑时）且 `daylight_saving` 分别为 `true`/`false`；无 zone 句柄调用 `four_pillars_for_epoch(LocalZoneCivil)` 与越界经度 190° 报错。
2. `qizheng.app`：三组基准视图条目/摘要/拼接核对与非法时区名、越界经度报错。
3. 真实 LAP 0.3 冒烟（同一 J2000 瞬间 `--jd-tdb 2451545.0`）：
   - 非法启动参数 `--pillar-basis bogus`、`--pillar-zone ../etc`、`--pillar-late-zi bogus` 退出码均为 `2`；
   - `--pillar-basis` 各模式真实快照：
     - 默认北京（`--longitude 116.4`）：`四柱 · 北京时间 · 己卯 丙子 戊午 壬戌`（列表 `年柱 己卯 · 月柱 丙子 · 日柱 戊午 · 时柱 壬戌`）；
     - `--pillar-basis zone --pillar-zone America/New_York`：`四柱 · 当地民用时 · 己卯 丙子 戊午 乙卯`（当地 06:58 卯时）；
     - `--pillar-basis mean-solar --longitude -74.0`：`四柱 · 地方平太阳时 · 己卯 丙子 戊午 丙辰`（地方平太阳时约 07:02 辰时）；
     - `--pillar-basis apparent-solar --longitude 116.4`：`四柱 · 地方真太阳时 · 己卯 丙子 戊午 壬戌`（真太阳时约 19:41 仍属戌时）；
     - 四组年/月柱一致，时柱与五鼠遁（戊日子时壬子起）逐位吻合；每组 `lap stop` 后均无 `qizheng_app` 残留。
4. 三套构建、CTest、链接与差异检查：三套构建（`build`、`build-app`、`/home/wrz/jing/qizheng-build-app-warn` `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 严格串行 19/19、20/20、20/20（`qizheng.four_pillars` 0.02 秒、`qizheng.time` 0.03 秒、`qizheng.app` 8.58 秒，warn 套 `qizheng.app` 8.55 秒）；文档相对链接 6907 个 0 缺失；`git diff --check` 通过。

## 边界

- 不替用户规定唯一流派：四种时间基准（北京标准时、当地法定民用时含 DST、地方平太阳时、地方真太阳时）与两种晚子时规则均由调用方显式选择并回显。
- 仍不提供城市经纬度库或随附时区数据库；输入面板未新增时区选择器（仅启动参数与只读 LAP 对照），应用原“四柱用时”面板字段仍按原北京时口径工作。
- 1972 年前 UTC 闰秒未定义，领域桥与 ADR-0571 一致使用 UT1 近似基准并在返回字段体现；UTC 反演不表示闰秒 `:60` 那一秒。

## 参考

- 维基百科「八字」（换算方法、立春绝对瞬时与真太阳时不可混量节气）：<https://zh.wikipedia.org/wiki/%E5%85%AB%E5%AD%97>。
- Fan Yafu《四柱排盘的历法计算与规则引擎》，Zenodo DOI：<https://doi.org/10.5281/zenodo.24090180>。
- 本仓库 ADR-0019、ADR-0020、ADR-0273、ADR-0274、ADR-0571 与 `tyme4cpp/tyme/calendar/extra.h`（`SixtyCycleHour` 节气比较实现）。
