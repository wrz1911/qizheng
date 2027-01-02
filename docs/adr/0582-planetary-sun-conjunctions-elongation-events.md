# ADR-0582：行星合日/冲日、内行星上合/下合与日月朔望精确搜索（黄经/赤经双口径）

- 状态：已接受（2027-01-03）
- 实现状态（2027-01-03）：新增 `include/qizheng/planetary_sun.hpp`/`src/planetary_sun.cpp`（加入根 `CMakeLists.txt` 的 `qizheng_core` 源列表，不新增 CTest 目标）提供 `SunElongationFrame`（`EclipticLongitude` / `RightAscension`）、`SunElongationEventKind`（`SuperiorConjunction` / `InferiorConjunction` / `Conjunction` / `Opposition`）、`sun_elongation_event_kind_name`、`sun_elongation_event_label`、`SunElongationEvent`、`SunElongationOptions` 与 `find_sun_elongation_events(provider, body, start_jd_tdb, end_jd_tdb, options)`；应用 `view_model.hpp/.cpp` 新增 `SunElongationViewOptions`、`SunElongationViewModel` 与 `make_sun_elongation_view_model`（视图测试过程中捕获并修复了初版漏向领域函数传递 `frame` 选项的接线错误），`ChartViewModel` 新增可选字段 `sun_elongation`，`main.cpp` 新增启动参数 `--sun-elongation-body` 与 `--sun-elongation-frame` 并在初始与两处重建共 3 处填充，发布只读 LAP `state.sun_elongation`/`state.sun_elongation_list`；`tests/western_test.cpp`（纯 `Qizheng::Core` 解析闭式）、`tests/chart_jpl_test.cpp`（真实 DE440s）与 `app/tests/app_test.cpp` 在原测试 `failures` 检查之前新增断言；同步 `WESTERN.md`、`THIRD-PARTY-GAP.md`、`APP.md`、`LAP.md`、`README.md`、`AGENTS.md`；不改既有 `Chart`、月相/日食 API、页面或视觉。
- 范围：上述文件与文档；只报告精确几何成合/冲时刻与物理参数，不做肉眼可见性/高度折射判断或吉凶解释。
- 关联：补齐仓库此前完全空白的“行星—太阳会合周期关键点”计算（此前公共层仅有日月 `lunar_phase_times`、行星入座/留 `find_planetary_motion_events`（仅 Ingress/StationDirect/StationRetrograde）与恒星偕日合 `heliacal_conjunctions`，无内行星上下合、外行星合日冲日 API）；与 ADR-0173（月相时刻）和 ADR-0553（行星入座与留）互补。

## 背景与公开原典/星历口径调研

公开文献与星历站点调研（仅取公开概念、时刻与几何定义，**未使用任何第三方实现代码或受限星历表文件**）：

1. **In-The-Sky.org 行星会合与冲日事件说明及 DE440 星历表**：
   <https://in-the-sky.org/article.php?term=jupiter>（另见 `search.php` 内行星/外行星事件源，例如 <https://in-the-sky.org/search.php?distunit=0&endday=31&endmonth=12&endyear=2199&feed=DFAN&lyearmax=2021&lyearmin=1957&maxdiff=7&news_view=compact&obj1Type=0&objorder=1&ordernews=ASC&page=2&s=Mercury+inferior+conjunction&satdest=0&satgroup=0&satorder=0&satowner=0&satsite=0&satstatus=0&searchtype=News&startday=1&startmonth=1&startyear=1980>）
   - 一句话结论：木星冲日公开表注“computed from NASA's DE440 planetary ephemeris”（冲日周期约 399 天），内行星下合周期约 116 天（水星）/584 天（金星会合周期），外行星上合在太阳远侧、下合在近侧。
   - 对应本项目现象：提供了多组可独立核对的 DE440 预报时刻；同时排查其网页快照发现**搜索列表存在不同时区标注缓存混排**（同一事件曾出现 `00:36 GMT` 与自洽的 `08:36 JST`、`20:36 GMT-03`、`01:36 CEST` 并存——后者三者互证一致为 `2025-07-31 23:36 UTC`，而标 `GMT` 的那行错位了 1 小时）。因此本模块测试**只采用多个独立时区标注换算后完全互证的 UTC 时刻**，绝不采用来源不明的紧凑表单列值。
2. **StarWalk 与 ExploreScientific 对火星 2025 冲日的报道差异**：
   <https://starwalk.space/en/news/mars-opposition> 与 <https://explorescientific.com/pages/oppositions-of-mars>
   - 一句话结论：前者写 2025-01-16 `01:17 GMT`，后者写 `02:52 UTC` 左右，而 In-The-Sky 的 `10:32 CST(UTC+8)` 与 `21:32 EST(UTC−5)` 互证为 `02:32 UTC`。
   - 对应本项目现象：证实通俗科普网页经常混用“黄经冲日时刻”“赤经对冲时刻”“最接近地球时刻（perigee/closest approach）”三个不同概念（火星三者可相差数十分钟至数小时），因此测试基准必须选用明确声明为天文视黄经合冲口径且有精确时区换算的来源。
3. **Gulf News 报道阿联酋 Khatm 天文台白昼拍摄金星残月**：
   <https://gulfnews.com/uae/watch-rare-daylight-sighting-of-venus-crescent-captured-over-uae-skies-1.500069974>
   - 一句话结论：文中 “The event occurred at 9:18 am UAE time” 实为**白昼成功拍摄残月形金星的事件时刻**（09:18 UAE = 05:18 UTC），而 In-The-Sky 给出的金星下合时刻为 `10:02 JST`（即 `01:02 UTC`），本模块 DE440s 精确视黄经下合为 `01:07:30 UT1`。
   - 对应本项目现象：避免把新闻报道的“拍摄时刻”误作天文合点精确时刻；同时报道中“金星轨道倾角使其在下合时距太阳 8.4°”与本模块实测下合时球面角距 **`8.41°`** 精确互证（正是这个 8.4° 黄纬引发了下述赤经/黄经分离效应）。

## 领域定义与算法

### 1. 坐标差口径（`SunElongationFrame`）

- `EclipticLongitude`（默认）：差值 `D(t) = λ_p(t) − λ_sun(t)`，取自 `provider.apparent_geocentric_ecliptic` 的当日地心视黄经。
- `RightAscension`：以当日真黄赤交角 `ε`（Core 内 `earth_orientation`，UT1/TT 由 `tyme::time::ut1_jd_from_tdb`/`tt_jd_from_tdb` 求得）把视黄经黄纬 `(λ, β)` 转赤道赤经 `α = atan2(sin λ cos ε − tan β sin ε, cos λ)`，取 `D(t) = α_p(t) − α_sun(t)`。
- 连续展开：网格相邻点间用 `Δu = remainder(D(t_i) − D(t_{i-1}), 360°)` 累加为连续量 `u(t)`，消除 `±180°`/`±360°` 回绕；每个粗扫子区间（长度 ≤ `step_days` ≤ 1 天，单步相对变化远小于 180°，并对病态 provider 设 `>=180°` 保护性报错）内求 `u(t) = m·360°`（合类）与 `u(t) = m·360° + 180°`（冲类）整数目标根，二分 60 次至机器精度。闭区间两端（含起点恰在根上的情况）均计入，同根按 `1e-5` 天内去重，最终按 `jd_tdb` 升序。

### 2. 事件分类（物理不变量）

- **上合/下合分类只用黄经相对角速度 `d(λ_p − λ_sun)/dt`**（中心差分步长 0.001 天，保证上下合分类不随搜索坐标口径改变）：
  - `> 0`（从太阳以西顺行向东越过太阳）→ `SuperiorConjunction`（上合，外合）；
  - `< 0`（从太阳以东逆行向西越过太阳）→ `InferiorConjunction`（下合，内合）。
- 内行星（水星、金星）**只搜索合类目标**（物理上永不到达 180° 冲日），事件种类仅为上合/下合。
- 外行星（火、木、土、天、海、冥）：合类 `Conjunction`（合日）、冲类 `Opposition`（冲日）。
- 月球：合类 `Conjunction`（标签 `朔(日月合)`）、冲类 `Opposition`（标签 `望(日月冲)`）；朔望黄经时刻与既有 `western::lunar_phase_times` 同源一致。
- 开关 `include_conjunctions` / `include_oppositions`（不可同时 false）；内行星冲类开关自然不产出冲事件。

### 3. 球面角距与地心距

每条事件给出 `longitude_deg`/`sun_longitude_deg`、`right_ascension_deg`/`sun_right_ascension_deg`、`distance_au` 以及真实三维**球面视位置角距 `separation_deg`**（由黄经黄纬球面余弦定理求得，旋转不变）。因此在下合/上合时虽然经度差为 0，但与太阳的真实角距等于黄纬差（如金星下合实测 `8.41°`），不混淆“经度相等”与“三维方向重合”。

## 验证过程中发现的两项重要球面天文事实（已固化为回归测试）

1. **视位置（含光行差）与部分星历表几何位置口径存在 4~8 分钟系统差**：
   本模块用 `apparent_geocentric_ecliptic`（含光行时与周年光行差），而 In-The-Sky 的会合预报按几何黄经模型给出。实测 5 组多源互证的参照时刻中，本模块精确解均比其晚 **+4.2 至 +8.0 分钟**（火星冲日 +6.59 分、木星冲日 +8.01 分、金星下合 +5.5 分、水星三次下合 +4.34/+5.30/+4.24 分）。这与周年光行差常数 `κ ≈ 20.5″`（太阳视黄经滞后 `20.5″`，折合约 `8.3` 分钟太阳运行时间，部分被行星光行时抵消）的量级与方向完全吻合。因此外部参照断言容差设为 **±15 分钟**（足够吸收口径偏移与分钟舍入，同时能抓出任何 1 小时时区错误）；内部几何残差断言 `< 1e-8°`（实测约 `1e-10 ~ 1e-9°`），不依赖外部容差。
2. **赤经合与黄经合的事件数与时间偏移在几何上不保证一一相等**：
   - **数量边界效应**：海王星在测试 812 天窗口内黄经事件 5 个、赤经事件 4 个，原因是某次赤经合相对黄经合偏移后落到了窗口端点之外（差几十分钟到数天）。测试因此不强行假设两口径数组等长，改为分别独立验算各自判据并验证窗口内邻域配对。
   - **大角距投影偏移实例**：金星 2025 年 3 月下合时黄纬约 **−8.4°** 且太阳近春分点，赤经投影偏移使**赤经下合时刻（`2025-03-20 17:53 UT1`）比黄经下合时刻（`2025-03-23 01:07 UT1`）早约 2.30 天**（精确 `dt` 为 2.30 天）！这解释了传统星历表中“赤经合”与“黄经合”日期可相差数日的原因。该实测偏移 `∈ (1.0, 3.5)` 天已作为专门断言写入 `chart_jpl_test.cpp`。

## 测试与验证

- `tests/western_test.cpp`（纯 `Qizheng::Core`，自包含解析 Mock provider）：
  - 正弦相对运动内行星模型 `D(t) = 25 sin(2π t / 60)`：避开起点零点后 `[base+1, base+125]` 内精确返回 4 个事件，时刻闭式解 `base+30/60/90/120` 误差 `< 1e-9` 天，种类依次为 `下合、上合、下合、上合`，相对角速度正负交替；固定黄纬 5° 时 `RightAscension` 口径各根独立验算赤经差 `< 1e-8°` 且与黄经口径时刻差最大值 `> 0.01` 天（两坐标口径确实分离）。
  - 火星线性相对模型 `D = 90 + 8t`：闭式冲日 `base+11.25`、合日 `base+33.75`、冲日 `base+56.25` 精确核对，合日点三维角距验证为黄纬差 `3°`（非零）；`include_conjunctions`/`include_oppositions` 过滤精确。
  - `body` 为太阳或地球、起止倒置、窗口超 3660 天、`step_days` 越界、`max_events=0`、两类全关、非法 frame、`max_events` 超限均报错且带 `sun elongation search: ` 前缀。
- `tests/chart_jpl_test.cpp`（真实 DE440s）：
  - 九颗非太阳星体在黄经与赤经两种口径下全部精确根残差 `< 1e-8°`；内行星只出上/下合且严格交替、上合地心距 `> 1.15 ×` 相邻下合地心距。
  - 月球朔/望与 `lunar_phase_times` 的新月/满月数量与时刻完全一致，最大时间差 **`0.000000` 秒**（阈值 `< 0.0864` 秒）。
  - 5 个多源互证公开时刻（火星冲日 2025-01-16 02:32 UTC、木星冲日 2024-12-07 20:50 UTC、金星下合 2025-03-23 01:02 UTC、水星下合 2025-07-31 23:36 UTC 与 2025-11-20 09:19 UTC）全部匹配在 **15 分钟**内（实测最大差 **8.0112 分钟**）。
  - 金星 2025-03 下合赤经/黄经偏移在 `1.0 ~ 3.5` 天内（实测约 2.30 天）。
- `app/tests/app_test.cpp`：Mock 下默认水星视图摘要/列表格式、`entries_text` 拼接与无 `" · "`、火星与赤经口径视图切换（且两口径文本不同——此断言直接捕获了初版视图漏传 `frame` 的 bug）、`body=Sun` 与零半窗宽返回 `sun elongation view: ` 错误。
- 三套构建（`build`、`build-app`、`/home/wrz/jing/qizheng-build-app-warn` `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 严格串行 19/19、20/20、20/20（`qizheng.western` 2.22 秒、`qizheng.chart_jpl` 5.29 秒、`qizheng.app` 8.62 秒，warn 套 `qizheng.app` 8.58 秒）；文档相对链接 6978 个 0 缺失；`git diff --check` 通过。
- 真实 LAP 0.3 冒烟（`observe.snapshot` 带 `include.node_ids` 过滤拉 `state.sun_elongation` 与 `state.sun_elongation_list`）：
  - `--jd-tdb 2460757.5477`（2025-03-23 金星下合附近）默认水星视图：`行星合冲 · 水星 黄经口径 · ±90天 3 次(上合2 下合1)`，3 条为 `水星 上合 2025-02-09 12:08 UT1 经度 320.99° 角距 2.05° 地心距 1.393 AU`、`水星 下合 2025-03-24 19:48 UT1 经度 4.42° 角距 3.18° 地心距 0.606 AU`、`水星 上合 2025-05-30 04:12 UT1 经度 69.02° 角距 0.57° 地心距 1.322 AU`（180 字符，上下合地心距 1.393 对 0.606 AU 直观印证内外位置）；
  - `--sun-elongation-body venus`（黄经）：`金星 下合 2025-03-23 01:07 UT1 经度 2.65° 角距 8.41° 地心距 0.281 AU`；
  - `--sun-elongation-body venus --sun-elongation-frame ra`（赤经）：`金星 下合 2025-03-20 17:53 UT1 经度 4.10° 角距 9.30° 地心距 0.281 AU`（比黄经下合早 2 天 7 小时 14 分，直观呈现投影偏移）；
  - 非法 `--sun-elongation-body sun|earth|moon2` 与 `--sun-elongation-frame foo` 均以退出码 2 拒绝；停止后无 `qizheng_app` 残留进程。
