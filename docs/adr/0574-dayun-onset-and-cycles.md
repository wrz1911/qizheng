# ADR-0574：八字大运起运折算与六十甲子序列（数节精确时刻驱动）

- 状态：已接受（2027-01-02）
- 实现状态（2027-01-02）：新增 `include/qizheng/dayun.hpp`/`src/dayun.cpp`（加入根 `CMakeLists.txt` 的 `qizheng_core` 源列表，不新增 CTest 目标）提供 `DaYunGender`、`DaYunDirection`、`dayun_direction_name`、`dayun_gender_name`、`DaYunStep`、`DaYunChart` 与 `dayun(provider, jd_birth_tdb, year_stem, month_pillar, gender, step_count = 8, year_days = 365.2422)`；应用 `view_model.hpp/.cpp` 新增 `DayunViewOptions`、`DayunViewModel` 与 `make_dayun_view_model`，`ChartViewModel` 新增可选字段 `dayun`（构造函数零 IO），`main.cpp` 新增启动参数 `--dayun-gender`/`--dayun-year-days`/`--dayun-steps`（大运年干与月柱基准复用 `--pillar-basis`/`--pillar-zone`/`--pillar-late-zi` 与 `--longitude`），在初始与两处重建共 3 处同步填充并发布只读 LAP `state.dayun`/`state.dayun_list`；`tests/four_pillars_test.cpp`（仅链 `Qizheng::Core`）、`tests/chart_jpl_test.cpp`（真实 DE440s）与 `app/tests/app_test.cpp` 在原测试 `failures` 检查之前新增断言；同步 `SIZHU.md`、`APP.md`、`LAP.md`、`THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改既有 `four_pillars`/`solar_terms`/`limit` API、`Chart`、页面或视觉。
- 范围：上述文件与文档；八字“大运”与七政“大限”（`limit.hpp`）严格区分命名与语义，不改动七政大限代码。
- 关联：补 `docs/SIZHU.md`「尚未实现」中的“大运”历法功能，直接建立在 ADR-0573 `solar_term_interval_at` 的精确十二节交接时刻之上，并通过 `FourPillars`（ADR-0019/0572）与 IANA 时区桥（ADR-0571）组成完整起运链。

## 背景与公开原典调研

`SIZHU.md` 将“大运/流年等其他历法功能”列为尚未实现。八字大运起运与干支序列在子平经典文献中有明确、统一的公开规则，而交运公历日期的古法手工“实历累加与闰月退补”现代多简化或口径不一，需把**无争议的折算量与干支序列**同**显式约定的比例时间映射**分开表达。

公开文献检索与原文逐字核对（记录来源链接、一句话结论与对应本项目现象）：
1. **《三命通会·论大运》公版原文**（《古今图书集成·博物汇编·艺术典》卷五百九十八，[维基文库公开全文](https://zh.wikisource.org/wiki/%E6%AC%BD%E5%AE%9A%E5%8F%A4%E4%BB%8A%E5%9C%96%E6%9B%B8%E9%9B%86%E6%88%90/%E5%8D%9A%E7%89%A9%E5%BD%99%E7%B7%A8/%E8%97%9D%E8%A1%93%E5%85%B8/%E7%AC%AC598%E5%8D%B7) 及 [识典古籍全文](https://www.shidianguji.com/zh/book/HY1521/chapter/1mgq6i470m59u)）：
   - 顺逆与数节原文：“阳男阴女，大运以生日后未来节气日时为数，顺而行之；阴男阳女，大运以生日前过去节气日时为数，逆而行之。”同卷运限起例与醉醒子曰明确：“只论立春、惊蛰、清明、立夏、芒种、小暑、立秋、白露、寒露、立冬、大雪、小寒，**论节不论气**”；起运干支“俱从本生月起”，顺行从下一干支、逆行从上一干支依次排。
   - 折算原理原文：“凡三日有三十六时，乃见三百六十日为一岁之数……三日有三十六时”以及“五日三时……折除计六百三十日，乃一岁奇九月之大运”“若立春在寅时，则多一时，乃零一旬也”“若欠一时，乃借一旬也”。
   - 对应本项目现象与精确公式：
     - 阳干为甲、丙、戊、庚、壬（枚举索引 0、2、4、6、8），阴干为乙、丁、己、辛、癸（1、3、5、7、9）；`forward = (yang_stem == is_male)` 统一表达阳男阴女顺、阴男阳女逆；
     - 数节直接取 ADR-0573 `solar_term_interval_at` 的 `next_jie`（顺行，严格晚于出生时刻）与 `previous_jie`（逆行，不晚于出生时刻），这些字段在领域层已严格筛掉中气（验证“论节不论气”）；
     - **折算总日数 = 实距天数 `interval_days` × 120**（3 天 → 360 折算日 = 1 岁；1 天 → 120 折算日 = 4 个折算月；1 时辰（1/12 天）→ 10 折算日 = 一旬）。按 1 折算岁 = 360 折算日、1 折算月 = 30 折算日用纯整数除法拆分整折算日 `floor(总折算日 + 1e-9)`：5.25 天 × 120 = 630 折算日 = `1*360 + 9*30 + 0` → **1 岁 9 个月 0 日**（与原典算例逐字吻合！）；3 + 1/12 天 → 370 折算日 → **1 岁 0 月 10 日**（对应“多一时零一旬”）；3 天 → **1 岁 0 月 0 日**（一岁全）；1 天 → 120 折算日 → **0 岁 4 个月**（一日四月）。
2. **大运干支序列公开算例交叉验证**（中国道教协会网 [《大运及其起法》](https://www.daoisms.com.cn/2017/17/20/50271/) 与公开《大运小运》说明）：
   - 结论：月柱 `辛丑` 顺排为 `壬寅、癸卯、甲辰`，逆排为 `庚子、己亥、戊戌`；阳年（甲辰）男五月十六生月柱己巳，顺排到芒种约 21 天起运约 7 岁，大运依次为 `庚午、辛未、壬申、癸酉`。
   - 对应本项目现象：六十甲子干支配对用 `sixty_cycle_index(month_pillar.stem, month_pillar.branch)` 校验并定位月柱序号 `m_idx`（甲子 0…癸亥 59），第 `k` 步序号 `((m_idx ± k) % 60 + 60) % 60`，再还原为 `HeavenlyStem(c % 10)` 与 `EarthlyBranch(c % 12)`——测试逐字核对了上述两组公开算例（`辛丑` 顺逆六步、`己巳` 顺 `庚午` 起/逆 `戊辰` 起）。
3. **交运公历日期口径分歧与取舍**：
   - 原典“折除实历”法涉及按农历实历出生日数累加月日并在遇农历闰月时“退还一月”（原文举例“只要算足十二个月，却为本年有闰四月乃多一月矣，当退还本年十二月初七日子正一刻交运”）；现代软件另有“按公历月日累加”与“按比例年长映射”等不同实现。
   - 对应本项目现象：核心 `DaYunChart` 以无歧义的**实距天数、精确折算年数与整岁/月/日拆分**为主输出；每步附带的 `start_jd_tdb`/`end_jd_tdb` 明确标注为**调用方参数化的线性比例 TDB 映射**（`jd_birth_tdb + age_years × year_days`，默认回归年 `365.2422` 天/折算岁，`year_days` 可覆盖），绝不把它冒充成传统农历闰月退补古法日期。古法“闰月退还实历加日法”与公历直接加月法明确列为本轮未实现项。

## 决定

1. **领域类型与 API（`dayun.hpp`/`dayun.cpp`，`qizheng_core`）**：
   - `DaYunGender{Male, Female}`、`DaYunDirection{Forward, Reverse}` 与名称辅助 `dayun_direction_name`（`顺行`/`逆行`）、`dayun_gender_name`（`男`/`女`）；
   - `DaYunStep{index, pillar, start_age_years, end_age_years, start_jd_tdb, end_jd_tdb}`：第 `k` 步（1-based）`start_age_years = folded_years + 10*(k-1)`、`end_age_years = start_age_years + 10`；`start_jd_tdb` 在首步取 `jd_birth_tdb + folded_years*year_days`，后续步严格取上一步 `end_jd_tdb`（保证相邻两步 TDB 边界在浮点上严格相等），`end_jd_tdb = jd_birth_tdb + end_age_years*year_days`；
   - `DaYunChart` 回显 `gender`、`year_stem`、`month_pillar`、`direction`、`jd_birth_tdb`、`anchor_jie`（起运所数的那个节）、`interval_days`（非负实距天数）、`folded_years`（精确折算岁 `interval_days/3`）、`folded_years_whole`/`folded_months`/`folded_days`（纯整数拆分整折算日：360 天/岁、30 天/月，保证月 0..11、日 0..29，避免浮点 `12 月`/`30 日` 溢出）、`folded_fractional_days`（不足一折算日的小数部分 `[0,1)`）、`year_days` 与 `steps`；
   - 前提与错误（统一前缀 `dayun: `）：`jd_birth_tdb` 有限、`year_stem` 为有效天干、`month_pillar` 通过 `sixty_cycle_index` 校验为六十甲子合法配对（如 `甲丑` 报错）、`gender` 枚举合法、`step_count` 0..36（默认 8；`0` 表示只算起运不列步）、`year_days` 有限且 `> 0`；起运节调用 `solar_term_interval_at` 失败原样包装 `dayun: ...`（含超出星历覆盖年代时报错）。不读速度、不修改 `Chart`、不做吉凶解释。
2. **应用视图与只读 LAP（不改视觉，不改七政大限）**：
   - `DayunViewOptions` 打包四柱时间基准（`pillar_basis`/`longitude_deg`/`pillar_zone_name`/`four_pillars`）与大运参数（`gender`/`year_days`/`step_count`/`display_zone_name`）；
   - `make_dayun_view_model(provider, jd_tdb, options)`：先复用四柱时间基准 API 求同一 `jd_tdb` 的年干与月柱（保证与 `--pillar-basis` 基准四柱视图口径一致），再调领域 `dayun`；摘要 `大运 · <顺行|逆行> · 月柱 <月干支> · 起运 <y>岁<m>月<d>日（折算 <%.3f> 岁） · 基准 <基准名>`；每条运文本 `第<k>运 <干支> <%.3f>岁起（约 YYYY-MM-DD）`（比例映射 TDB 经 `iana_astro_time_from_tdb` 转为 `display_zone_name` 当地日期，日期转换超范围时省略括号日期）；
   - `ChartViewModel` 增加 `std::optional<DayunViewModel> dayun`；`main.cpp` 新增 `--dayun-gender male|female`（默认 `male`）、`--dayun-year-days D`（默认 `365.2422`，须 > 0）、`--dayun-steps N`（默认 `8`，整数 0..36，非法值退出码 2）；大运四柱基准复用 `--pillar-basis`/`--pillar-zone`/`--pillar-late-zi` 与 `--longitude`，交运日期显示时区复用 `--solar-term-zone`（默认 `Asia/Shanghai`）；在初始与两处重建共 3 处同步调用 `fill_dayun_view`（失败打印 stderr 留空）；
   - 只读 LAP 新增 `state.dayun`（`八字大运`）与 `state.dayun_list`（`八字大运列表`），视图不可用时为空字符串。

## 验证

1. `qizheng.four_pillars`（纯 `Qizheng::Core` 链接，解析非匀速太阳 Mock）：
   - 顺逆 4 组合矩阵（甲男顺、甲女逆、乙男逆、乙女顺）全过，且 `anchor_jie` 恒为十二节之一；
   - **《三命通会》原典算例精确核对**（以立春精确交接时刻反推相差精确天数的出生时刻）：3 天 → `1岁0月0日`（一岁全）；3 天 1 时辰（`3 + 1/12` 天）→ `1岁0月10日`（零一旬）；1 天 → `0岁4月0日`（一日四月）；5 天 3 时辰（`5.25` 天）→ `1岁9月0日`（原典“五日三时……六百三十日，乃一岁奇九月”逐字吻合）；
   - 公开干支序列核对：月柱 `辛丑` 顺排 `壬寅、癸卯、甲辰`、逆排 `庚子、己亥、戊戌` 全对；各步起止岁差恒为 10 且相邻 TDB 边界严格相等；
   - 参数错误路径（阴阳不配月柱 `甲丑`、NaN 出生时刻、步数 37、`year_days=0`）全部拒绝；`step_count=0` 仅返回起运信息。
2. `qizheng.chart_jpl`（真实 DE440s，1964-05-16 04:00 北京时公开案例）：
   - 年干甲（阳干）月柱己巳：**阳男顺行** `anchor_jie.kind == MangZhong`（下一节为芒种，正确跳过中气小满！）实距 >15 且 <25 天、折算起运约 7 岁，大运前四步为 `庚午、辛未、壬申、癸酉`（与公开案例一致）；
   - **阳女逆行** `anchor_jie.kind == LiXia`（上一节为立夏，正确跳过中气谷雨！），大运前三步逆排为 `戊辰、丁卯、丙寅`。
3. `qizheng.app`：解析太阳 Mock 下测试男女顺逆摘要差异、8 步条目编号与拼接、比例 `year_days`/`step_count` 透传及零 `year_days`、非法时区名报错。
4. 真实 LAP 0.3 冒烟（`observe.snapshot` 带 `include.node_ids` 过滤拉取；注意过滤结果列表字段在协议中为 `result.nodes`，脚本解析需兼容 `result.objects` 或 `result.nodes`）：
   - 非法参数 `--dayun-gender unknown`、`--dayun-year-days 0`、`--dayun-steps 99` 退出码均为 `2`；
   - `--jd-tdb 2451545.0`（J2000，北京时 `2000-01-01 19:58:55`，年柱己卯（己阴干）、月柱丙子）：
     - `--dayun-gender male`（阴男逆行，数上一节大雪）：摘要 `大运 · 逆行 · 月柱 丙子 · 起运 8岁3月20日（折算 8.308 岁） · 基准 北京时间`（8 步，列表 252 字符），前三步 `第1运 乙亥 8.308岁起（约 2008-04-23）`、`第2运 甲戌 18.308岁起（约 2018-04-23）`、`第3运 癸酉 28.308岁起（约 2028-04-23）`；
     - `--dayun-gender female`（阴女顺行，数下一节小寒）：摘要 `大运 · 顺行 · 月柱 丙子 · 起运 1岁6月5日（折算 1.514 岁） · 基准 北京时间`（8 步，列表 252 字符），前三步 `第1运 丁丑 1.514岁起（约 2001-07-07）`、`第2运 戊寅 11.514岁起（约 2011-07-08）`、`第3运 己卯 21.514岁起（约 2021-07-07）`——实距小寒约 4.5426 天折合约 545 折算日 = 1 岁 6 月 5 折算日，折算与干支完全自洽；
     - 每组 `lap stop` 后均无 `qizheng_app` 残留进程。
5. 三套构建、CTest、链接与差异检查：三套构建（`build`、`build-app`、`/home/wrz/jing/qizheng-build-app-warn` `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 严格串行 19/19、20/20、20/20（`qizheng.four_pillars` 0.02 秒、`qizheng.chart_jpl` 4.62 秒、`qizheng.app` 8.46 秒，warn 套 `qizheng.app` 8.87 秒）；文档相对链接 6922 个 0 缺失；`git diff --check` 通过。

## 边界

- 交运公历日期在本结构中只提供参数化**线性比例 TDB 映射**（`year_days` 默认回归年 365.2422 天，明确回显该参数），不冒充传统农历“实历累加 + 闰月退补”古法交运日期；该古法与公历直接加年月日法列为后续需显式选型的扩展。
- 大运顺逆所用年干与月柱由调用方显式给定（应用视图按 `--pillar-basis` 指定的四柱时间基准取本命时刻对应四柱的年干、月柱），不在 `dayun` 内隐含选择真太阳时或北京时间。
- 不做大运吉凶、十神、用神或强弱推断；八字大运与七政大限（`limit.hpp`）互不混用。

## 参考

- 《三命通会·论大运》（《古今图书集成》艺术典卷 598 公版）：<https://zh.wikisource.org/wiki/%E6%AC%BD%E5%AE%9A%E5%8F%A4%E4%BB%8A%E5%9C%96%E6%9B%B8%E9%9B%86%E6%88%90/%E5%8D%9A%E7%89%A9%E5%BD%99%E7%B7%A8/%E8%97%9D%E8%A1%93%E5%85%B8/%E7%AC%AC598%E5%8D%B7>；[识典古籍本](https://www.shidianguji.com/zh/book/HY1521/chapter/1mgq6i470m59u)。
- 中国道教协会网《大运及其起法》（公开干支序列与算例）：<https://www.daoisms.com.cn/2017/17/20/50271/>。
- 本仓库 ADR-0019、ADR-0571、ADR-0572、ADR-0573。
