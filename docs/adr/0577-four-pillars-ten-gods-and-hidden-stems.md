# ADR-0577：八字十神与地支本气/藏干十神查询

- 状态：已接受（2027-01-02）
- 实现状态（2027-01-02）：新增 `include/qizheng/ten_gods.hpp`/`src/ten_gods.cpp`（加入根 `CMakeLists.txt` 的 `qizheng_core` 源列表，不新增 CTest 目标）提供 `TenGod`（10 项）、`ten_god_name`、`heavenly_stem_wuxing`、`ten_god_for_stems`、`earthly_branch_main_qi_stem`、`earthly_branch_ten_god`、`earthly_branch_hidden_stems`、`earthly_branch_hidden_ten_gods`、`FourPillarsTenGods` 与 `four_pillars_ten_gods`；应用 `view_model.hpp/.cpp` 新增 `TenGodsViewModel` 与 `make_ten_gods_view_model`，`ChartViewModel` 新增可选字段 `ten_gods`（构造函数零 IO），`main.cpp` 在初始与两处重建共 3 处直接复用已算好的基准四柱 `four_pillars_basis->pillars` 填充该视图，并发布只读 LAP `state.ten_gods`/`state.ten_gods_list`；`tests/four_pillars_test.cpp`（纯 `Qizheng::Core` 链接）与 `app/tests/app_test.cpp` 在原测试 `failures` 检查之前新增断言（含条目内不得含 ` · ` 列表分隔符的回归断言）；同步 `SIZHU.md`、`APP.md`、`LAP.md`、`README.md`、`AGENTS.md`；不改既有四柱 API、`Chart`、输入面板或视觉。
- 范围：上述文件与文档；不新增外部数据表文件，不计算十神吉凶强弱，不修改神煞表。
- 关联：补仓库在四柱基础干支关系中缺失的“十神”与“地支藏干/本气”领域层（此前只有神煞十二长生阶段 `shensha.hpp` 与四柱干支本身），与 ADR-0019（四柱）、ADR-0572（多时区基准四柱）直接衔接。

## 背景与公开口径调研

本仓库四柱层只提供干支本身（`Pillar`/`FourPillars`），未提供八字最常用的十神（以日干为中心的生克阴阳十类关系）与地支藏干/本气查询（`shensha` 中的“十二长生”属于神煞表，不是十神模块）。调研中确认**十神规则完全统一**，而**地支藏干的“中气/余气/墓气”标签与司事天数在不同古籍间存在异文**——按项目“遇到异说不混表、不硬造唯一口径”的原则分别处理。

公开文献核对（记录来源链接、一句话结论与对应本项目现象）：
1. **十神标准定义**（百度百科公开词条 [《十神》](https://baike.baidu.com/item/%E5%8D%8A%E7%A5%9E/9532559) 及公版命理文献通行规则；台湾/香港公开教学资料亦给出同一五行生克推导）：
   - 结论：以日干（日主）为“我”，按五行五种关系（同我、我生、我克、克我、生我）各分阴阳两类共十神：“阳干见阴干、阴干见阳干为正，阳干见阳干、阴干见阴干为偏”——具体对应：同我同阴阳为比肩、同我异阴阳为劫财（原文亦注“劫财为正，比肩为偏”指生克关系中的偏正称谓，十神专名固定为比肩/劫财）；我生同阴阳为食神、异阴阳为伤官；我克同阴阳为偏财、异阴阳为正财；克我同阴阳为七杀（偏官）、异阴阳为正官；生我同阴阳为偏印（枭神）、异阴阳为正印。公开原表：甲木日主见甲、乙、丙、丁、戊、己、庚、辛、壬、癸依次为比肩、劫财、食神、伤官、偏财、正财、七杀、正官、偏印、正印（如“同性为偏印，也叫枭神……比如日干为甲木，壬水为偏印，癸水为正印”）。
   - 对应本项目现象：直接复用 `ganzhi.hpp` 的 `WuXing`（`Wood=0..Water=4`）与 `wuxing.hpp` 的 `wuxing_generates`/`wuxing_overcomes`（不重复造生克表），天干五行按索引 `stem/2` 映射（甲 0 乙 1 → Wood，……壬 8 癸 9 → Water），阴阳按索引奇偶（偶为阳）；结果只返回标准十神专名（七杀/偏印等异名“偏官/枭神”写进文档备注，不进主枚举避免重名）。测试硬编码甲日主、乙日主两张公开标准十神表并对全部 100 对天干独立公式核对。
2. **《渊海子平》藏干歌诀原文与异文边界**（公版歌诀原文见公开转载《渊海子平白话详解地支藏干》引原句 <http://www.suanming.com/fszs/454164.html> 及维基文库《渊海子平》干支体象诗；异文见《三命通会·论人元司事》[识典古籍](https://www.shidianguji.com/book/SK1610/chapter/1kf5v6o9by5o3) 与 [墨书院](https://www.moshuyuan.com/chapter/zibu/san-ming-tong-hui/lun-ren-yuan-si-shi.html)）：
   - 《渊海子平》歌诀原句逐字为：“**子宫癸水在其中，丑宫辛癸己土同，寅宫甲木兼丙戊，卯宫乙木独相逢，辰藏乙戊三分癸，巳中庚金丙戊丛，午宫丁火并己土，未宫乙己丁其宗，申位庚金壬水戊，酉宫辛字独丰隆，戌宫辛金及丁戊，亥中壬甲是真踪**”。
   - 异说与分歧点：《三命通会·论人元司事》记有“亥中有戊土五日”“子中有壬水用事七日/五日，癸水二十三日/十八日”等司事天数异文及玉井/渊源不同天数表；同时各书对“中气、余气、墓气”的名称标注顺序不一（如丑歌诀字序“辛癸己”，但本气是己）。
   - 对应本项目现象：
     - **藏干集合**严格取上述《渊海子平》歌诀 12 句逐字所含天干的**集合**（不增不减、不混入《三命通会》司事异文中的戊/壬/辛等）；
     - **首项固定为各派一致的本气天干**（子癸、丑己、寅甲、卯乙、辰戊、巳丙、午丁、未己、申庚、酉辛、戌戊、亥壬），其余项按天干枚举序稳定排列；文档明确声明“除首项本气外，其余藏干顺序不表示中/余气权重”，从而彻底回避中气/余气命名与司事天数分歧；
     - **地支十神**按八字通例“地支以本气论十神”用本气天干计算（如甲木日主见子支藏癸水为正印、见亥支藏壬水为偏印——若误用地支本身的阴阳支性会把子算成阳水偏印，必须明确按本气天干癸计算！）。

## 决定

1. **领域 API（`ten_gods.hpp`/`ten_gods.cpp`，`qizheng_core`）**：
   - `TenGod` 枚举 10 项：`BiJian`（比肩）、`JieCai`（劫财）、`ShiShen`（食神）、`ShangGuan`（伤官）、`PianCai`（偏财）、`ZhengCai`（正财）、`QiSha`（七杀）、`ZhengGuan`（正官）、`PianYin`（偏印）、`ZhengYin`（正印）；`ten_god_name` 返回上述标准名；
   - `ten_god_for_stems(day_master, target)`：校验两个天干枚举有效后用 `WuXing` 与 `wuxing_generates`/`wuxing_overcomes` 判定五种关系、以 `index % 2` 判定阴阳同异返回 `TenGod`；错误前缀 `ten gods: `；
   - `earthly_branch_main_qi_stem(branch)` 返回 `std::optional<HeavenlyStem>`（12 支本气）；
   - `earthly_branch_ten_god(day_master, branch)` 以本气天干求地支十神；
   - `earthly_branch_hidden_stems(branch)` 返回 `std::vector<HeavenlyStem>`（首项本气、其余按天干索引升序，集合严格对应歌诀；无效地支枚举返回空 vector）；`earthly_branch_hidden_ten_gods(day_master, branch)` 返回顺序一一对应的十神 vector（无效参数报错）；
   - `four_pillars_ten_gods(const FourPillars&)` 以 `pillars.day.stem` 为日主，计算年/月/时天干十神与四柱地支本气十神（日干自身十神留作日主身份由调用方标注）。
2. **应用视图与只读 LAP（不改视觉）**：
   - `make_ten_gods_view_model(const FourPillars& pillars)`（无需 provider，纯历法十神逻辑）：固定生成 **20 条**条目——前 4 条为四柱天干（`年干 己(劫财)`、`日干 戊(日主)` 格式），次 4 条为四柱地支本气（`年支 卯藏乙(本气正官)`），后 12 条为子至亥十二地支藏干及十神（`子藏癸(正财)`、`亥藏壬(偏财)、甲(七杀)` 格式，同一支内多个藏干用顿号 `、` 分隔）；摘要 `十神 · 日主戊(土) · 年月时干 劫财/偏印/偏财`（`wuxing_name` 给出日主五行名）；
   - **LAP 列表格式红线**：所有条目内部**严禁出现 `" · "` 分隔符**（否则客户端按 ` · ` 拆分 `entries_text` 会把单条切碎）。本轮首次真实 LAP 冒烟即发现前 8 条条目内部含 `" · "` 导致切分为 28 段而非 20 段，已改为括号内嵌格式并在 `app_test` 加入“遍历断言每条 `entry` 都不含 `" · "`”的回归测试；
   - 主程序无需新增命令行参数：十神视图直接以已按 `--pillar-basis`/`--pillar-zone`/`--pillar-late-zi` 构建的基准四柱（`target.four_pillars_basis->pillars`）为输入，保证与同屏基准四柱视图完全一致；`ChartViewModel` 新增 `ten_gods` 可选字段，在初始与两处重建共 3 处紧跟 `fill_four_pillars_basis_view` 调用 `fill_ten_gods_view`；只读 LAP 新增 `state.ten_gods`（`四柱十神`）与 `state.ten_gods_list`（`四柱十神与藏干列表`）。

## 验证

1. `qizheng.four_pillars`（仅链接 `Qizheng::Core`）：
   - 甲木日主与乙木日主两张独立硬编码公开十神全表（10+10 项）与函数逐一比对通过（含乙日主甲劫财/乙比肩、丙伤官/丁食神、戊正财/己偏财、庚正官/辛七杀、壬正印/癸偏印的阴阳反转核对）；
   - 全部 100 对天干按独立生克条件重算结果逐一一致；未知 `TenGod` 名称返回空串、非法天干枚举报错；
   - 12 地支藏干集合与《渊海子平》歌诀 12 句逐一对应（大小 1/3/3/1/3/3/2/3/3/1/3/2，集合元素完全相等），首项恒等于 `earthly_branch_main_qi_stem`；
   - 甲日主地支本气十神：子=正印、亥=偏印、午=伤官、卯=劫财核对通过。
2. `qizheng.app`：构造 `甲子 丙寅 甲午 乙丑` 四柱，核对 20 条条数、前 5 条精确文本（`年干 甲(比肩)`、`月干 丙(食神)`、`日干 甲(日主)`、`时干 乙(劫财)`、`年支 子藏癸(本气正印)`）、`entries_text` 拼接、全部条目不含 `" · "` 分隔符、非法日主报错。
3. 真实 LAP 0.3 冒烟（`observe.snapshot` 带 `include.node_ids` 过滤）：
   - `--jd-tdb 2451545.0` 默认北京基准（基准四柱 `己卯 丙子 戊午 壬戌`，日主戊土）：
     - 摘要 `十神 · 日主戊(土) · 年月时干 劫财/偏印/偏财`，20 条共 317 字符；
     - 条目依次核对：`年干 己(劫财)`、`月干 丙(偏印)`、`日干 戊(日主)`、`时干 壬(偏财)`、`年支 卯藏乙(本气正官)`、`月支 子藏癸(本气正财)`、`日支 午藏丁(本气正印)`、`时支 戌藏戊(本气比肩)`，第 8 条 `子藏癸(正财)`，末条 `亥藏壬(偏财)、甲(七杀)`；
   - `--pillar-basis zone --pillar-zone UTC`（UTC 时刻 11:58 时柱变 `戊午`）：摘要变为 `十神 · 日主戊(土) · 年月时干 劫财/偏印/比肩`，时干条目变为 `时干 戊(比肩)`、时支变为 `时支 午藏丁(本气正印)`，日主与年月柱十神不变；两组列表互不相同，`lap stop` 后均无 `qizheng_app` 残留。
4. 三套构建、CTest、链接与差异检查：三套构建（`build`、`build-app`、`/home/wrz/jing/qizheng-build-app-warn` `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 严格串行 19/19、20/20、20/20（`qizheng.four_pillars` 0.03 秒、`qizheng.app` 8.61 秒，warn 套 `qizheng.app` 8.58 秒）；文档相对链接 6945 个 0 缺失；`git diff --check` 通过。

## 边界

- 十神只做关系命名与归类，不做十神旺衰、强弱、格局成败或吉凶解释；干支藏干未采用司事天数或中余气加权。
- 藏干集合固定为《渊海子平》通行歌诀版本；调用方若需其他司事异说（如《三命通会》人元司事 360 日分配），应另建显式版本枚举，不在本接口混表。
- 本模块为独立语义视图与只读 LAP 对照，不修改 `Chart` 或盘面视觉。

## 参考

- 《渊海子平》藏干歌诀原文转载（逐句核对）：<http://www.suanming.com/fszs/454164.html>；维基文库《渊海子平》：<https://zh.wikisource.org/wiki/%E6%B7%B5%E6%B5%B7%E5%AD%90%E5%B9%B3%E5%A4%A7%E5%85%A8>。
- 《三命通会·论人元司事》（异文参考，未混入本库表）：<https://www.shidianguji.com/book/SK1610/chapter/1kf5v6o9by5o3>。
- 十神公开定义：<https://baike.baidu.com/item/%E5%8D%81%E7%A5%9E/9532559>。
- 本仓库 ADR-0019、ADR-0196（`wuxing.hpp` 五行生克复用）、ADR-0572。
