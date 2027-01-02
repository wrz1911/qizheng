# ADR-0571：IANA 时区名安全解析、时区枚举与本地/儒略日天文时间桥接

- 状态：已接受（2027-01-02）
- 实现状态（2027-01-02）：`include/qizheng/iana_time.hpp`/`src/iana_time.cpp`（`qizheng_core`）新增 `default_iana_zone_search_dirs`、`IanaZonePathOptions`、`validate_iana_time_zone_name`、`resolve_iana_time_zone_path`、`list_iana_time_zone_names`、`IanaTimeZone::load_named`、`IanaJulianBasis`/`iana_julian_basis_name`、`IanaAstroTime`、`iana_local_to_astro_time` 与 `iana_astro_time_from_tdb`；应用 `view_model.hpp/.cpp`（`qizheng_app_view`）新增 `TimeZoneAstroViewModel`、`default_time_zone_astro_names` 与 `make_time_zone_astro_view_model`，`ChartViewModel` 新增可选字段 `time_zone_astro`（构造函数零 IO，由主程序显式填充）；`main.cpp` 新增启动参数 `--time-zones LIST`（默认 8 个常用时区），初始与两处重建填充视图字段并发布 2 个只读 LAP 状态 `state.time_zone_astro`、`state.time_zone_astro_list`；`tests/time_test.cpp` 与 `app/tests/app_test.cpp` 在原测试 `failures` 检查之前新增断言；同步 `ASTRONOMY.md`、`APP.md`、`LAP.md`、`THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改 `Chart`、输入面板字段或页面视觉。
- 范围：上述文件与文档；不随附时区数据库、不修改 `qizheng/time.hpp` 既有函数语义、不读取系统当前时区环境变量或系统时钟。
- 关联：补齐 ADR-0277（显式时区/夏令时规则）与 ADR-0295（按路径加载 TZif）之上的“按 IANA 名称自动定位系统时区库 + 与天文儒略日贯通 + 应用视图/LAP 暴露”断层，对应 `docs/THIRD-PARTY-GAP.md` 第 2.1/5.1 节“输入基础”优先项。

## 背景与公开口径调研

既有 `IanaTimeZone`（ADR-0295）只能由调用方手拼绝对/相对路径 `load(path)` 做本地↔UTC 民用时换算，既不能按标准时区名安全查找系统 zoneinfo（且存在 `..` 路径穿越与符号链接逃逸风险），也不能枚举可用时区名；同时 `time.hpp` 的 JD 换算与 IANA 本地民用时互不直接连通，应用视图与只读 LAP 完全没有时区能力（`THIRD-PARTY-GAP.md` 2.1「输入与观测」、P0「输入基础」均记为未接入界面/LAP）。`ASTRONOMY.md` 原“未做：本地时区/DST 规则”亦滞后于 ADR-0277/0295，本轮一并校准。

公开文献与标准核对（按全局规范检索前人规范并记录来源、结论与对应项目现象）：
1. **IANA《Theory and pragmatics of the tz code and data》**（<https://data.iana.org/time-zones/theory.html>，“Timezone identifiers”节）：
   - 结论：名称采用 `AREA/LOCATION` 地理格式；新条目命名指南建议组件只用 ASCII 字母与 `.`、`-`、`_`、避免数字以防与 POSIX `TZ` 串混淆、不以 `-` 开头、组件 ≤14 字符，但同页亦说明数据含数字偏移与历史兼容名（如 `GMT0`、`GMT+8`、`Etc/GMT+8`、`EST5EDT` 及 `America/Argentina/Buenos_Aires` 等长组件），且 `right/` 子树是计入闰秒（`right`）的并行数据。
   - 对应本项目现象：若机械照搬“只允许字母与 `._-`、≤14 字符”会把系统库中真实存在的 `GMT0`/`Etc/GMT+8`/`EST5EDT` 拒之门外。因此本库采用兼容超集白名单（段首须 ASCII 字母/数字、段内允许字母数字与 `._+-`、段长 1..64、1..8 段），并由 canonical 目录约束与 `TZif` magic 双重兜底防穿越；枚举时显式跳过 `posix/`、`right/` 子树与 `localtime`/`posixrules`。
2. **RFC 8536 / RFC 9636《The Time Zone Information Format (TZif)》**（<https://www.rfc-editor.org/rfc/rfc8536>、现行修订版 <https://www.rfc-editor.org/rfc/rfc9636>；IANA Theory 引用现行 RFC 9636）：
   - 结论：TZif 二进制文件以四字节 ASCII magic `TZif`（`0x54 0x5A 0x69 0x66`）起始，后跟 44 字节头与数据块；POSIX TZ 字符串的偏移字段定义为 `UTC − local`（与本地减 UTC 符号相反），footer 由换行符包围。
   - 对应本项目现象：目录枚举与路径解析必须以 `TZif` magic 排除 `tzdata.zi`、`leap-seconds.list`、`README` 等非时区文本文件（同时名称白名单禁 `.` 开头段）；测试自建 TZif 样本必须同时满足 `charcnt` 字符区字节与 POSIX footer 符号约定（首次测试即捕获了测试样本漏写 4 字节字符区及 `TST-0` 零偏移串的样本笔误）。
3. **UTC 闰秒适用起点**：本仓库 `time.hpp` 与 IERS 闰秒表口径明确 UTC 及闰秒表仅自 `1972-01-01` 起有效，“历史民用时不应冒充 UTC”；UT1 通过 GoodStar ΔT 年表（CC BY 4.0，既有依赖，未新增数据）与 TT 相连。
   - 对应本项目现象：IANA TZif 含 19 世纪 LMT 等 1972 前记录，直接拿 1972 前本地时调用 `CivilTimeBasis::Utc` 会报错。故本桥接按目标时刻是否 ≥ 1972 显式分流 `UtcLeapSeconds` 与 `Ut1Approximation`，并以返回枚举字段向调用方明示，绝不静默把 1972 前偏移基准冒充精确 UTC。

## 决定

1. **时区名称校验与路径安全（`qizheng_core`）**：
   - `validate_iana_time_zone_name(name, max_name_length = 128)`：总长 `1..max_name_length`（`max_name_length ∈ [1,1024]`），按 `/` 分 1..8 段，每段长 1..64，首字符为 ASCII 字母或数字，其余字符限 ASCII 字母、数字、`.`、`_`、`-`、`+`（因此 `.` 与 `..` 开头段被彻底禁绝，亦拒绝 `\`、空格、冒号、非 ASCII 与控制字符）；错误前缀 `IANA time zone name`。
   - `default_iana_zone_search_dirs()` 固定返回 `"/usr/share/zoneinfo"`、`"/usr/share/lib/zoneinfo"`、`"/etc/zoneinfo"`（不读 `TZ`/`TZDIR` 环境变量，行为确定）；`IanaZonePathOptions{search_dirs, max_name_length}` 允许调用方显式指定搜索目录（测试与自带数据场景）。
   - `resolve_iana_time_zone_path(name, options)`：先校验名称与选项，再逐目录检查普通文件、`weakly_canonical` 目标路径按路径组件严格位于 canonical 搜索目录之下（`is_within_base` 逐组件比较，避免 `/foo/bar2` 被误判为 `/foo/bar` 子路径），且文件首 4 字节为 `TZif`；失败时报错，绝不回退到目录外文件。
   - `IanaTimeZone::load_named(name, options)` 在路径解析成功后调用 `load(path)`（复用 tyme 解析，支持历史 LMT 秒级偏移与 DST 消歧选项）。
   - `list_iana_time_zone_names(options)`：至少一个搜索目录存在才返回列表（否则报错），否则对存在的目录递归枚举（`skip_permission_denied`，深度限制 `depth < 7`）：跳过目录名 `posix`/`right`（不进入递归）与文件 `localtime`/`posixrules`，用 `validate_iana_time_zone_name` 与 `TZif` magic 及 canonical 不逃逸三重过滤，结果用 `std::set` 排序去重。相对路径使用 `entry.path().lexically_relative(dir)` **纯词法计算**，保留指向目录内合法 TZif 的符号链接别名条目名（如 `PRC`、`US/Eastern`）；测试曾捕获 `std::filesystem::relative` 因内部 `weakly_canonical` 把别名折叠成目标路径的问题并改为纯词法路径。
2. **本地民用时 ↔ 天文儒略日桥接（`qizheng_core`）**：
   - `iana_local_to_astro_time(zone, local, options = {})`：调 `zone.local_to_utc`（默认 `Reject` 重复/缺失本地时，支持 `Earlier`/`Later` 与 `ShiftForward`）；`conv.local`（`ShiftForward` 时为顺延后本地时）与 `conv.utc` 写入结果。若 `conv.utc.year >= 1972` 则 `basis = UtcLeapSeconds`，以 `CivilTimeBasis::Utc` 分别求 `ut1_jd`、`tt_jd`、`tdb_jd`（走闰秒表 + 离线 ΔT 年表 + TDB−TT 级数）；否则 `basis = Ut1Approximation`，以 `CivilTimeBasis::Ut1` 求 `jd_ut1` 再经 `tt_jd_from_ut1`/`tdb_jd_from_ut1` 求 TT/TDB。不调用星历或系统时钟。
   - `iana_astro_time_from_tdb(jd_tdb, zone)`：由 `ut1_jd_from_tdb` 与 `tt_jd_from_tdb` 得 UT1/TT 儒略日；`civil_from_ut1_jd` 得整秒初值，经纯日历平移恢复小数秒得 `u_precise`。
     - 若 `u_precise.year >= 1972`：以 `tt_jd_from_civil(c, Utc)` 为正函数做不动点迭代（每轮把 `err_sec = (jd_tt − cand_tt)·86400` 拆整数秒与小数部分，经 `shift_civil_exact` 精确平移 `guess`），12 轮内残差收敛至 `< 1e-4` 秒（且 `is_utc_scale_era` 复核不早于 1972-01-01）得精确 `utc_civil`；再用 `zone.utc_to_local(utc_civil)` 得偏移秒与 DST 标志，并通过 `shift_civil_exact(utc_civil, offset_seconds, 0.0)` 纯日历平移得到保留小数秒的 `local`（保证 `local` 与 `utc` 严格相差 `offset_seconds` 秒，不受下游取整影响）。
     - 若 1972 前：`basis = Ut1Approximation`，`utc` 字段存 UT1 基准民用时（文档明示不冒充 UTC），同样由 `zone.utc_to_local` 取偏移并精确平移得 `local`。
     - `shift_civil_exact` 利用 `ut1_jd_from_civil`/`civil_from_ut1_jd`（纯 UT1 民用日历，不受 ΔT 与闰秒干扰）迭代消除整秒舍入残差，最后加 `[0,1)` 小数秒保证秒值恒在 `[0,60)` 不溢出。
   - 本桥接仅做时间尺度/时区转换，不处理闰秒 `:60` 秒文本输入（`CivilDateTime.second` 支持范围 `[0,60)`），UT1 仍基于离线 ΔT 年表而非实时 IERS DUT1。
3. **应用视图模型、启动参数与只读 LAP（不改视觉、不改输入面板）**：
   - `TimeZoneAstroViewModel{zone_names, summary, entries, entries_text}` 与 `make_time_zone_astro_view_model(jd_tdb, zone_names, path_options = {})`：名称列表须非空，任一加载/换算失败整体返回 `time zone astro view` 上下文错误；条目格式 `<name> 本地 YYYY-MM-DD HH:MM:SS.mmm 偏移 ±HH:MM[:SS] 标准时|夏令时 基准UTC闰秒|UT1近似`，摘要 `IANA 时区对照 · N 个时区`；
   - `ChartViewModel` 新增 `std::optional<TimeZoneAstroViewModel> time_zone_astro`（默认空；构造函数不触磁盘）；`main.cpp` 新增 `--time-zones LIST`（逗号分隔、允许两侧空格，逐项经 `validate_iana_time_zone_name` 校验，空项/非法项拒绝启动并返回退出码 2），未传时默认 `default_time_zone_astro_names()` 8 个常用时区（`UTC`、`Asia/Shanghai`、`Asia/Tokyo`、`Europe/London`、`America/New_York`、`America/Los_Angeles`、`Australia/Sydney`、`Pacific/Auckland`）；在初始构建与两处视图整体重建点显式调用 `fill_time_zone_astro_view`（失败打印 stderr 并留空 `nullopt`）；
   - 只读 LAP 新增 `state.time_zone_astro`（`IANA 时区对照`）与 `state.time_zone_astro_list`（`IANA 时区对照列表`），视图不可用时为空字符串。不随附时区数据库、不做城市库或视觉改动。

## 验证

1. `qizheng.time`（在 `failures` 检查前新增独立时间戳临时目录并 RAII 清理，不依赖外部固定临时文件名）：
   - 名称白名单：`UTC`、`Asia/Shanghai`、`Etc/GMT+8`、`GMT0`、`EST5EDT`、`America/Argentina/Buenos_Aires` 通过；空、首尾斜杠、双斜杠、`..`、`.`、`.` 开头隐藏段、`-` 开头段、反斜杠、空格、冒号、超段数与超 `max_name_length` 全部拒绝；
   - 自建最小合法 TZif v2 样本：自定义 `search_dirs` 下 `resolve_iana_time_zone_path` 与 `load_named` 成功且偏移正确；`../outside` 路径穿越、指向搜索目录外合法 TZif 的符号链接逃逸、`tzdata.zi` 非 TZif 文件全部拒绝；
   - 列表枚举：正确收录 `Area/East8` 与目录内符号链接别名 `Alias/LinkToEast8`，排除 `posix/`、`right/`、`localtime`、`posixrules`、`tzdata.zi`、`README.txt` 与逃逸符号链接，且结果有序；空 `search_dirs` 与全不存在目录报错；
   - 往返精度：固定 `+08:00` 时区本地 `2025-06-15 12:30:45.25` 往返 `local` 误差 < 1e-3 秒；1920-05-01 往返标记 `Ut1Approximation` 且本地时分秒一致；
   - 系统 `/usr/share/zoneinfo`（存在时）：列表含 `UTC`/`Asia/Shanghai`/`America/New_York` 且无 `localtime`；`Asia/Shanghai` 在 1988-06-01 为夏令时 `+09:00`（32400 秒）而 1988-12-01 为标准时 `+08:00`（28800 秒）；`America/New_York` 2025-11-02 01:30 默认拒绝，`Earlier`（EDT −04:00 DST）与 `Later`（EST −05:00）相差精确 3600 秒且分别经 `iana_astro_time_from_tdb` 反查回到 `01:30` 及各自偏移；2025-03-09 02:30 缺口默认拒绝，`ShiftForward` 得 `03:30` 且反查一致。
2. `qizheng.app`：默认 8 时区视图条目数、格式、拼接与摘要核对，`UTC`+`Asia/Shanghai` 双时区偏移符号核对，空列表、`../etc/passwd`、不存在时区名报错核对。
3. 真实 LAP 0.3 冒烟：
   - 非法启动参数 `--time-zones ../etc` 进程退出码为 `2`，未打开窗口；
   - `--jd-tdb 2451545.0 --latitude 39.9 --longitude 116.4 --time-zones Asia/Shanghai,UTC,America/New_York` 启动后 `observe.snapshot` 得摘要 `IANA 时区对照 · 3 个时区`（列表 185 字符）：
     - `Asia/Shanghai 本地 2000-01-01 19:58:55.816 偏移 +08:00 标准时 基准UTC闰秒`
     - `UTC 本地 2000-01-01 11:58:55.816 偏移 +00:00 标准时 基准UTC闰秒`
     - `America/New_York 本地 2000-01-01 06:58:55.816 偏移 -05:00 标准时 基准UTC闰秒`
     三组与 J2000（2000-01-01 12:00 TT，UTC 11:58:55.816）手算结果毫秒级吻合；`lap stop` 后无 `qizheng_app` 残留进程。
4. 三套构建、CTest、链接与差异检查：三套构建（`build`、`build-app`、`/home/wrz/jing/qizheng-build-app-warn` `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 严格串行 19/19、20/20、20/20（`qizheng.time` 0.03 秒、`qizheng.app` 8.73 秒，warn 套 `qizheng.time` 0.03 秒、`qizheng.app` 8.59 秒）；文档相对链接 6898 个 0 缺失；`git diff --check` 通过。

## 边界

- 不随附时区数据库或城市经纬度库，也不自动更新系统时区历史变更；仅只读搜索目录（默认 Linux `/usr/share/zoneinfo` 等）中的既有 TZif 文件。
- UTC 闰秒尺度仅用于 1972-01-01 起；此前为显式标记的 UT1 近似。UT1−UTC 仍来自离线 ΔT 模型，非实时 IERS DUT1/EOP。
- 未改动用户输入面板字段与页面视觉；调用方亦可直接用领域 API `iana_local_to_astro_time` 将带消歧策略的本地民用时转换为 `jd_tdb`/`jd_ut1` 后传入建盘流程。

## 参考

- IANA Theory：<https://data.iana.org/time-zones/theory.html>（Timezone identifiers、命名建议与 POSIX/历史兼容名、闰秒数据说明）。
- RFC 8536：<https://www.rfc-editor.org/rfc/rfc8536>；RFC 9636（现行 TZif 规范）：<https://www.rfc-editor.org/rfc/rfc9636>。
- 本仓库 ADR-0277、ADR-0295 与 `include/qizheng/time.hpp`。
