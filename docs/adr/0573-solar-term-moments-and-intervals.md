# ADR-0573：通用二十四节气精确时刻与节气区间查询（星历地心视黄经驱动）

- 状态：已接受（2027-01-02）
- 实现状态（2027-01-02）：新增 `include/qizheng/solar_terms.hpp`/`src/solar_terms.cpp`（加入 `qizheng_core` 源列表，不新增 CMake 测试目标）提供 `SolarTermKind`（24 项，按公历年内顺序小寒至冬至）、`solar_term_name`、`solar_term_longitude_deg`、`solar_term_is_jie`、`solar_term_jie_month_branch`、`SolarTermMoment`、`solar_term_moment`、`year_solar_terms`、`SolarTermInterval`、`solar_term_interval_at`；应用 `view_model.hpp/.cpp` 新增 `SolarTermsViewModel` 与 `make_solar_terms_view_model`、`ChartViewModel` 可选字段 `solar_terms`（构造函数零 IO），`main.cpp` 新增启动参数 `--solar-term-zone`（默认 `Asia/Shanghai`）、在初始与两处重建共 3 处同步填充并发布只读 LAP `state.solar_terms`/`state.solar_terms_list`；`tests/four_pillars_test.cpp`（仅链 `Qizheng::Core`）与 `tests/chart_jpl_test.cpp`（真实 DE440s）及 `app/tests/app_test.cpp` 在原测试 `failures` 检查之前新增断言；同步 `SIZHU.md`、`APP.md`、`LAP.md`、`THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改既有四柱 API、`Chart`、输入面板或页面视觉。
- 范围：上述文件与文档；公共头不暴露 tyme 或 SPK 类型，不新增数据文件。
- 关联：补 `docs/SIZHU.md`「尚未实现」中的“单独的通用节气查询 API”与农历/干支/节气对照中的精确节气时刻查询，复用 ADR-0571 IANA 时区桥显示各地当地节气时刻；与 ADR-0019 的四柱节气月规则形成“精确时刻查询 + 换柱规则”的互补。

## 背景与公开口径调研

仓库此前没有独立的通用节气精确时刻查询 API：八字四柱通过 tyme `SixtyCycleHour` 间接比较东八区节气时刻，但调用方无法直接查询某节气精确几点几分交接，也无法查询任意 TDB 瞬间所在的节气区间与节气月支。七政太阳过宫/月将、择日与中西历法核对均需要独立的精确节气时刻接口。

公开文献核对（按全局规范记录来源链接、一句话结论与对应本项目现象）：
1. **国家标准 GB/T 33661-2017《农历的编算和颁行》**（定义文本见公开文献引用与整理，如 <https://zenodo.org/records/23077185>）：
   - 结论：“二十四节气是一个回归年内 24 个太阳地心视黄经等于 15° 整数倍的时刻的总称。”节气为**定气**（太阳实际黄经到达点，非古代均分时间的平气），时刻以太阳地心视黄经唯一确定。
   - 对应本项目现象：本库直接用 `EphemerisProvider::apparent_geocentric_ecliptic(Body::Sun, jd_tdb)` 的太阳地心视黄经求根。核对 `src/ephemeris/reduction.cpp:346` 实现确认：该函数含光行时迭代、周年光行差、IAU 2006 岁差与 IAU 2000B 章动矩阵并旋转至**日期真黄道（真黄赤交角，日期真春分点）**，正是 GB/T 33661 与农历编算所用的“太阳地心视黄经”，且与本仓库排盘十一曜视黄经同一归约源。
2. **香港天文台官方《二十四节气》说明与节气表**（简体页 <https://www.hko.gov.hk/sc/gts/time/24solarterms.htm>、繁体页 <https://www.hko.gov.hk/tc/gts/time/24solarterms.htm>；HKO 2025 节气数据表 <https://www.hko.gov.hk/tc/gts/astron2025/files/2025SolarTerms24.pdf>）：
   - 结论：“二十四节气正好把黄道分成二十四等份，即每个气相差黄经 15 度。春分时黄经为 0 度，清明时黄经为 15 度……”冬至为 270°、小寒 285°、大寒 300°、立春 315°；十二中气与十二“节”相间（春分起十二中气：春分、谷雨、小满、夏至、大暑、处暑、秋分、霜降、小雪、冬至、大寒、雨水；立春、惊蛰、清明等十二项为节）。HKO 英文称中气为 `major solar terms`、节为 `minor solar terms`。
   - 对应本项目现象：枚举 `SolarTermKind` 以 `XiaoHan`（285°）至 `DongZhi`（270°）按公历年内出现顺序排列 24 项；提供 `solar_term_is_jie`（严格表示“是否十二节之一”）和中文条目尾标 `节`/`中气`，避免与英文 `major/minor` 或中文“节气”总称混淆。HKO 公布的 2025 春分（黄经 0°）北京时间 **3 月 20 日 17:01**、冬至（270°）**12 月 21 日 23:03** 直接作为跨机构数值验收锚点。
3. **日本国立天文台（NAOJ）暦計算室公开节气时刻**（<https://eco.mtk.nao.ac.jp/cgi-bin/koyomi/cande/phenomena_sy.cgi?lst=9&year=2025>，页面注明 `標準時: UT+9h ΔT=69s`、定气法、太阳黄经 315°）：
   - 结论：2025 年立春（太阳黄经 315°）为日本标准时 `2025/02/03 23:10`（即东八区北京时间 `22:10`）。
   - 对应本项目现象：与 HKO 锚点一起作为独立外部机构分钟级时刻交叉核验，允许 ±120 秒窗口容纳官方四舍五入到分钟的舍入；实测本库 DE440s 结果分别为北京 `2025-02-03 22:10:28`（立春）、`2025-03-20 17:01:28`（春分）、`2025-12-21 23:03:05`（冬至），三者与官方公布分钟完全一致。

## 决定

1. **枚举、名称与辅助属性（`solar_terms.hpp`）**：
   - `SolarTermKind` 共 24 项按公历年内顺序：`XiaoHan`(0,285°)、`DaHan`(1,300°)、`LiChun`(2,315°)、`YuShui`(3,330°)、`JingZhe`(4,345°)、`ChunFen`(5,0°)、`QingMing`(6,15°)、`GuYu`(7,30°)、`LiXia`(8,45°)、`XiaoMan`(9,60°)、`MangZhong`(10,75°)、`XiaZhi`(11,90°)、`XiaoShu`(12,105°)、`DaShu`(13,120°)、`LiQiu`(14,135°)、`ChuShu`(15,150°)、`BaiLu`(16,165°)、`QiuFen`(17,180°)、`HanLu`(18,195°)、`ShuangJiang`(19,210°)、`LiDong`(20,225°)、`XiaoXue`(21,240°)、`DaXue`(22,255°)、`DongZhi`(23,270°)；
   - `solar_term_name` 返回中文名；`solar_term_longitude_deg` 返回目标视黄经（未知枚举 NaN）；`solar_term_is_jie` 对十二节返回 true（小寒、立春、惊蛰、清明、立夏、芒种、小暑、立秋、白露、寒露、立冬、大雪）；`solar_term_jie_month_branch` 返回对应节气月支（立春寅、惊蛰卯、清明辰、立夏巳、芒种午、小暑未、立秋申、白露酉、寒露戌、立冬亥、大雪子、小寒丑），非节返回 `std::nullopt`。
2. **精确时刻求根（`solar_terms.cpp`，属 `qizheng_core`）**：
   - `year` 范围限定 `1583..3000`（格里历全面通行后，避免 1582 儒略/格里改历边界混入初值）；
   - 初值 `jd_guess` 用 Howard Hinnant 格里历天数公式求该节气典型月日（小寒 1/5、大寒 1/20、立春 2/4……冬至 12/22）相对 1970-01-01 的天数再加 `2440587.5`（与现代真实节气差恒在 ±2 天内）；
   - 先在 `jd_guess ± 6` 天（失败再试 `± 9` 天）窗口验证误差函数 `f = angle_diff(sun_lon, target)`（归一到 `(-180,180]`）严格满足 `f(lo) < 0 < f(hi)`（太阳视黄经单调递增，12 天窗口内变化约 12°，远离 ±180° 跳变与相邻 15° 节气）；
   - 二分/割线保护迭代（割线候选限制在区间内部 `1/8..7/8` 保护区，防贴边退化）最多 60 次：当 `|f(mid)| < 1e-9` 度（约 0.1 毫秒时间等效）或区间宽度 `< 2e-9` 天（约 0.17 毫秒）时收敛；结束后复算残差须 `< 1e-6` 度，且根的 UT1 公历年份须等于请求年份（`tyme::time::ut1_jd_from_tdb` + `civil_from_ut1_jd` 校验，UT1 直接调用 `qizheng_core` 已链接的 `tyme::time` 以维持纯 `Core` 自包含）。
   - 只调用 `provider.apparent_geocentric_ecliptic(Body::Sun, ...)`，不调用星历 `barycentric_state` 直接口、不读 GMST 或系统时钟；provider 报错（含超出 DE440s 等星历文件覆盖范围）原样带上下文返回，不静默外推。错误前缀统一为 `solar term: `。
3. **节气区间查询（`solar_term_interval_at`）**：
   - 区间一律为**左闭右开 `[start, end)`**（恰在交接瞬间 `jd_tdb` 即已进入新节气）；`jd_tdb` 非有限报错；
   - 先求 `jd_tdb` 所在 UT1 公历年的 `year_solar_terms`（24 项），仅当 `jd_tdb` 在该年小寒之前时补上年 `DaXue`、`DongZhi` 两项插到池首，或在其大于等于该年冬至时补次年 `XiaoHan` 插到池尾（最多 27 项）；
   - 用 `std::upper_bound` 定位相邻 `previous_term`（24 气总称，含中气）与 `next_term`，再前后扫描最近的 `is_jie` 项作为 `previous_jie`（当前节气月起点）与 `next_jie`；附带 `jie_month_branch = solar_term_jie_month_branch(previous_jie)` 以及 `days_since_previous_jie`/`days_to_next_jie`。
   - 正确区分 1 月初小寒前（`previous_jie` 为上年大雪子月，`previous_term` 为上年冬至——冬至是中气！）与 12 月冬至后（`previous_jie` 仍是大雪子月，但 `next_jie` 与 `next_term` 都是次年小寒）。
4. **应用视图模型、启动参数与只读 LAP（不改视觉）**：
   - `SolarTermsViewModel{year, zone_name, summary, entries, entries_text}` 与 `make_solar_terms_view_model(provider, jd_tdb, zone_name = "Asia/Shanghai")`（属 `qizheng_app_view`）：
     - 按 `zone_name` 加载 `IanaTimeZone` 并求当前时刻的当地年份作为节气表年份；24 条文本为 `<名称> YYYY-MM-DD HH:MM:SS 节|中气`（当地民用时整秒显示）；摘要为 `节气 · <year> 年 · 上一节 <名> · 下一节 <名> · 节气月支 <支> · 时区 <zone_name>`（基于 `solar_term_interval_at`）；任一失败返回 `solar terms view` 上下文错误；
   - `ChartViewModel` 增加 `std::optional<SolarTermsViewModel> solar_terms`（默认空）；`main.cpp` 新增 `--solar-term-zone NAME`（默认 `Asia/Shanghai`，须通过 IANA 名称白名单校验，语法非法退出码 2），在初始与两处视图重建共 3 处同步调用 `fill_solar_terms_view`（若时区名合法但本机 zoneinfo 中不存在该文件，或目标年份超出星历覆盖范围，则打印 stderr 并将可选字段留空，应用正常运行不崩溃）；
   - 只读 LAP 新增 `state.solar_terms`（`二十四节气表`）与 `state.solar_terms_list`（`二十四节气列表`），视图不可用时为空字符串。

## 验证

1. `qizheng.four_pillars`（仅链接 `Qizheng::Core`，解析非匀速太阳 Mock Provider）：
   - 24 项名称、黄经（立春 315°、春分 0°、冬至 270°、小寒 285°）与 12 节 + 12 中气分类、月支（立春寅、大雪子、小寒丑，冬至非节返回空）核对；
   - 在 1583、1900、2025、2100、3000 五个公历年份下用 Mock 求全年 24 节气，每个根回代解析视黄经残差均 `< 1e-6` 度，时间严格升序；
   - 立春交界左闭右开：`jd_lichun ± 0.5` 秒前属小寒丑月/后属立春寅月；小寒前 2 天（1 月初跨年）`previous_jie` 为上年大雪（子月）且 `previous_term` 为上年冬至、`next_jie` 为小寒；冬至后 3 天 `previous_jie` 为大雪、`next_jie` 与 `next_term` 均为次年小寒；非法年份/枚举/NaN 报错。
2. `qizheng.chart_jpl`（真实 DE440s）：
   - 2025 全年 24 节气逐根回代 `apparent_geocentric_ecliptic` 的最大黄经残差实测为 **`7.333e-10` 度**（远小于 1e-7 度断言上限，时间等效约 0.06 毫秒）；
   - 外部机构公开锚点核对（北京时间）：立春 **`2025-02-03 22:10:28`**（NAOJ 官方 22:10）、春分 **`2025-03-20 17:01:28`**（HKO 官方 17:01）、冬至 **`2025-12-21 23:03:05`**（HKO 官方 23:03），全部与官方公布分钟吻合（误差 < 60 秒，远小于 ±120 秒上限）；
   - 真实星历下立春 ±0.5 秒区间切换与冬至后跨年区间断言通过；超出 DE440s 覆盖的年份（1600 年）显式返回错误不崩溃。
3. `qizheng.app`：用解析太阳 Mock 验证视图 24 条格式、摘要上一节/下一节、`entries_text` 拼接、北京时区与 UTC 时区文本不同及非法/不存在时区名报错。
4. 真实 LAP 0.3 冒烟：
   - **重要工程记录**：由于本应用已累计大量只读状态，不携带过滤参数的 `observe.snapshot` 全量快照当前**超过 libliui LAP 单响应上限 `kSingleResponseLimit = 4 MiB`**（`src/agency/agency.cpp:189`），返回错误 `-32002`（`response exceeds single response limit`）。后续冒烟统一改用 LAP 0.3 原生支持的 `observe.snapshot` `include` 过滤参数（`--params '{"include": {"node_ids": [...]}}'`，源码 `src/core/detail/agency/protocol.cpp:1000` 校验支持 `node_ids`/`prefixes` 等键）按需拉取目标节点，响应仅数百字节且稳定可靠。
   - 非法语法 `--solar-term-zone ../etc` 启动退出码 `2`；
   - `--jd-tdb 2451545.0` 默认（`Asia/Shanghai`）：摘要 `节气 · 2000 年 · 上一节 大雪 · 下一节 小寒 · 节气月支 子 · 时区 Asia/Shanghai`，24 条共 657 字符，首条 `小寒 2000-01-06 09:00:40 节`、第 2 条 `大寒 2000-01-21 02:23:01 中气`、第 3 条 `立春 2000-02-04 20:40:22 节`、末条 `冬至 2000-12-21 21:37:25 中气`；
   - `--solar-term-zone UTC`：摘要尾部时区为 `UTC`，24 条共 657 字符，首条 `小寒 2000-01-06 01:00:40 节`、末条 `冬至 2000-12-21 13:37:25 中气`（与北京时间严格相差 8 小时，大寒北京 `01-21 02:23:01` 对应 UTC `01-20 18:23:01` 跨日正确）；
   - 两组 `lap stop` 后均无 `qizheng_app` 残留进程。
5. 三套构建、CTest、链接与差异检查：三套构建（`build`、`build-app`、`/home/wrz/jing/qizheng-build-app-warn` `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 严格串行 19/19、20/20、20/20（`qizheng.four_pillars` 0.02 秒、`qizheng.chart_jpl` 4.68 秒、`qizheng.app` 8.55 秒，warn 套 `qizheng.app` 8.59 秒）；文档相对链接 6915 个 0 缺失；`git diff --check` 通过。

## 边界

- 定气法只按太阳地心视黄经计算（不实现古代平气/恒气均分日数的历法史回算）；年份参数公开支持 1583..3000，实际可算范围受所用 `EphemerisProvider` 星历覆盖年代限制（超出时显式报错）。
- 返回的 `jd_tdb` 为 TDB 儒略日；民用时显示经 ADR-0571 桥接转换（离线 ΔT 模型，与官方未来预报年表在分钟级一致，不保证跨机构在毫秒级完全一致，未来闰秒变化也会影响未来 UTC 民用秒）。
- 仅提供时刻与区间查询及只读视图/LAP，不修改既有 `four_pillars` 与农历朔望月模块，不接入页面视觉。

## 参考

- 香港天文台《二十四节气》：<https://www.hko.gov.hk/sc/gts/time/24solarterms.htm>；HKO 2025 节气数据表：<https://www.hko.gov.hk/tc/gts/astron2025/files/2025SolarTerms24.pdf>。
- 日本国立天文台暦計算室 2025 节气时刻：<https://eco.mtk.nao.ac.jp/cgi-bin/koyomi/cande/phenomena_sy.cgi?lst=9&year=2025>。
- GB/T 33661-2017 定气定义（转引与说明）：<https://zenodo.org/records/23077185>。
- libliui LAP `observe.snapshot` 参数规范：`libliui/src/core/detail/agency/protocol.cpp`（`include`/`node_ids` 与 4 MiB 单响应上限）。
- 本仓库 ADR-0019、ADR-0571、ADR-0572。
