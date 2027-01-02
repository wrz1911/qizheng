# ADR-0578：干支五合/合冲会害刑与六十甲子纳音专名查询

- 状态：已接受（2027-01-02）
- 实现状态（2027-01-02）：新增 `include/qizheng/ganzhi_relations.hpp`/`src/ganzhi_relations.cpp`（加入根 `CMakeLists.txt` 的 `qizheng_core` 源列表，不新增 CTest 目标）提供 `nayin_name`（现代通行名）、`nayin_sanming_name`（《三命通会》原书字形名）、`heavenly_stem_combine_partner`、`earthly_branch_liu_he_partner`、`earthly_branch_clash_partner`、`earthly_branch_harm_partner`、`SanHeGroup`/`san_he_group_name`/`san_he_group_element`/`san_he_group_members`/`earthly_branch_san_he_group`、`SanHuiGroup`/`san_hui_group_name`/`san_hui_group_element`/`san_hui_group_members`/`earthly_branch_san_hui_group`、`BranchPunishmentKind`/`earthly_branch_punishment_kind`/`branches_punish`、`BranchRelationFlags`/`branch_relations` 与 `branch_relation_labels`；应用 `view_model.hpp/.cpp` 新增 `GanZhiRelationsViewModel` 与 `make_ganzhi_relations_view_model`，`ChartViewModel` 新增可选字段 `ganzhi_relations`，`main.cpp` 在初始与两处重建共 3 处复用基准四柱（紧跟十神视图填充）并发布只读 LAP `state.ganzhi_relations`/`state.ganzhi_relations_list`；`tests/four_pillars_test.cpp`（纯 `Qizheng::Core` 链接）与 `app/tests/app_test.cpp` 在原测试 `failures` 检查之前新增断言；同步 `SIZHU.md`、`APP.md`、`LAP.md`、`README.md`、`AGENTS.md`；不改既有 `nayin_element`、四柱 API、`Chart` 或页面视觉。
- 范围：上述文件与文档；不修改 `ganzhi.hpp` 既有 API，不计算干支组合的吉凶强弱。
- 关联：与 ADR-0019（四柱）、ADR-0577（十神与藏干）同层互补，复用 ADR-0572 的四柱时间基准视图输入。

## 背景与公开原典调研

仓库已有六十甲子序号（`sixty_cycle_index`）与纳音五行（`nayin_element` 返回 `WuXing`），但没有 30 个纳音专名，也没有公共的天干五合、地支六合/六冲/三合/三会/六害/相刑关系 API。调研公版原典后发现：**天干五合配对、地支六合/六冲/三合/三会/六害配对高度统一，而纳音专名存在原书字形与现代通行名差异、三刑称号在《三命通会》正文与注文间互异、六破与天干戊己冲存在流派分歧**。本模块因此只收录零分歧的关系与明确的版本化纳音名。

公开文献核对（记录来源链接、一句话结论与对应本项目现象）：
1. **《三命通会》纳音条目原书目录与正文（《古今图书集成》艺术典卷 595，[cnkgraph 公版全文](https://hhl.cnkgraph.com/Book/%e5%ad%90%e9%83%a8/%e9%a1%9e%e6%9b%b8%e9%a1%9e/%e6%ac%bd%e5%ae%9a%e5%8f%A4%e4%bb%8A%e5%9c%96%E6%9b%B8%E9%9b%86%e6%88%90.%e5%8D%9a%e7%89%a9%e5%bd%99%e7%b7%a8.%e8%97%9d%e8%a1%93%e5%85%B8/14367/KR7a0017_595)）及通行纳音歌诀对照**：
   - 《三命通会》卷 3 目录原文与通行表对照：
     - 庚午辛未：原书 **“路傍土”**（通行“路旁土”）；
     - 庚辰辛巳：原书 **“白镴金”**（通行“白蜡金”，“镴”通“蜡”）；
     - 甲申乙酉：原书 **“井泉水”**（通行歌诀常作“泉中水”）；
     - 甲午乙未：原书 **“砂中金”**（通行“沙中金”）；
     - 甲辰乙巳：原书正文明确写“乃曰**覆灯火**也”、目录作“**覆灯火**”（现代民俗通行“佛灯火”）；
     - 丙辰丁巳：原书 **“砂中土”**（通行“沙中土”）；
     - 其余 24 对两版字面相一致（如甲子乙丑海中金、丙寅丁卯炉中火、戊辰己巳大林木、壬申癸酉剑锋金、甲戌乙亥山头火、丙子丁丑涧下水、戊寅己卯城头土、壬午癸未杨柳木、丙戌丁亥屋上土、戊子己丑霹雳火、庚寅辛卯松柏木、壬辰癸巳长流水、丙申丁酉山下火、戊戌己亥平地木、庚子辛丑壁上土、壬寅癸卯金箔金、丙午丁未天河水、戊申己酉大驿土、庚戌辛亥钗钏金、壬子癸丑桑柘木、甲寅乙卯大溪水、戊午己未天上火、庚申辛酉石榴木、壬戌癸亥大海水）。
   - 对应本项目现象：**同时提供两个显式命名的函数**——`nayin_name`（现代通行常用名，便于界面与通用阅读）与 `nayin_sanming_name`（《三命通会》原书字形名），在文档中公开完整 30 项映射与差异清单；均以 `sixty_cycle_index` 校验合法六十甲子配对并用 `序号 / 2` 索引 30 项表，非合法配对返回空串。测试核对全部 60 个干支名称后缀汉字与既有 `nayin_element` 五行值一一相符，且相邻两干支共享同一名称。
2. **天干五合与地支六合/六冲/三合/六害/三刑公版原文**（维基文库公版 [《選擇紀要》上編](https://zh.wikisource.org/zh-hant/%E9%81%B8%E6%93%87%E7%B4%80%E8%A6%81/%E4%B8%8A%E7%B7%A8) 与 [《三命通會》四库全书本卷 02 论三刑](https://zh.wikisource.org/zh-hant/%E4%B8%89%E5%91%BD%E9%80%9A%E6%9C%83_%28%E5%9B%9B%E5%BA%AB%E5%85%A8%E6%9B%B8%E6%9C%AC%29/%E5%8D%B702)）：
   - 《选择纪要》原文：“子与丑合〈土〉、寅与亥合〈木〉、卯与戌合〈火〉、辰与酉合〈金〉、巳与申合〈水〉、午与未合〈午为日，未为月〉”；“寅午戌合火、巳酉丑合金、申子辰合水、亥卯未合木”；六害歌诀“子未相穿丑相午，寅巳申亥是非祥，卯辰六害酉与戌”（注文明言“正月建寅，与亥合而巳冲之，故寅与巳害”）；
   - **关键分歧记录**：
     - 《选择纪要》天干相冲明确标注“**一云戊己无冲**：甲庚乙辛冲，丙壬丁癸从”——天干相冲本身存在“戊己无冲”与“十干皆冲”异说，故本模块**不做天干相冲**，只做毫无异议的**天干五合配对**（甲己、乙庚、丙辛、丁壬、戊癸，公式 `±5 mod 10`）；
     - 六合中“午未合”原书特别标注“午为日，未为月”而不单称合土，故六合接口**只返回配对支，不附合化五行**；也不做合化成化条件或半合力度评分；
     - 三刑：《三命通会》正文将寅巳申段称“无恩”、丑戌未段称“恃势”，而同篇所引《三车一览》注文却写“以寅巳申为恃势……丑戌未为无恩，其说亦通”——**连原书正文与引注的刑名都对调**！且刑向歌诀断句易歧义。因此本模块只做**无方向的相刑布尔判定 `branches_punish`** 与**中性刑组枚举**（寅巳申组、丑戌未组、子卯组、自刑组），不附“恃势/无恩”争议名称，也不宣称单向刑谁：
       - 寅巳申组中两个不同支互刑（寅-巳、巳-申、寅-申）；
       - 丑戌未组中两个不同支互刑（丑-戌、戌-未、丑-未）；
       - 子卯组仅子与卯互刑（`a != b`，子子/卯卯不刑）；
       - 自刑组仅同支自刑（辰辰、午午、酉酉、亥亥）。
     - 六破：各派组合分歧较大（如子酉破/子卯破异说），本模块**明确不实现六破**。

## 决定

1. **纳音专名**：30 对表按六十甲子 `cycle_index / 2` 排列（`nayin_name` 现代通行版、`nayin_sanming_name` 《三命通会》原书版），输入非六十甲子合法配对时返回空 `std::string`。
2. **配对查询函数**：`heavenly_stem_combine_partner`（±5 mod 10）、`earthly_branch_liu_he_partner`（六合公式 `b' = (13 - b) mod 12`：子 0→丑 1、寅 2→亥 11、卯 3→戌 10、辰 4→酉 9、巳 5→申 8、午 6→未 7，双向对称）、`earthly_branch_clash_partner`（`(b + 6) % 12`）、`earthly_branch_harm_partner`（子未、丑午、寅巳、卯辰、申亥、酉戌对称六对）。无效枚举返回 `std::nullopt`。
3. **三合/三会归属与成员**：
   - `SanHeGroup` 4 组（水局申子辰、火局寅午戌、金局巳酉丑、木局亥卯未）与 `SanHuiGroup` 4 方（北方水亥子丑、东方木寅卯辰、南方火巳午未、西方金申酉戌）；
   - 每组提供中文名（`水局`/`北方水` 等）、五行 `WuXing`、固定三支成员数组 `std::array<EarthlyBranch, 3>` 及单支反查所属组 `earthly_branch_san_he_group`/`earthly_branch_san_hui_group`；四组各含 3 支恰好无重叠拼满 12 支。不实现“半合/半会强度”判断。
4. **相刑与两两关系汇总**：
   - `branches_punish(a, b)` 按上述无方向规则判定；`BranchPunishmentKind` 返回 `YinSiShen`/`ChouXuWei`/`ZiMao`/`Self` 中性枚举；
   - `branch_relations(a, b)` 汇总 `BranchRelationFlags{liu_he, clash, harm, punish, same_san_he, same_san_hui}`（`same_san_he`/`same_san_hui` 仅在 `a != b` 且同属一局/方时置 true；自刑单独由 `punish` 表示）；
   - `branch_relation_labels(a, b)` 按固定顺序返回中文标签列表（`六合`、`相冲`、`六害`、`相刑` 或同支时 `自刑`、`同三合局(<名>)`、`同三会方(<名>)`），无命中返回空 vector。
5. **应用视图与只读 LAP（不改视觉）**：
   - `make_ganzhi_relations_view_model(pillars)`：要求四柱四柱干支均为合法六十甲子配对（否则报 `ganzhi relations view` 错误）；固定生成 **10 条**条目——前 4 条 `<柱名> <干支>纳音 <通行纳音名>`，后 6 条按 `(年,月)、(年,日)、(年,时)、(月,日)、(月,时)、(日,时)` 顺序输出 `<X>支<支>与<Y>支<支>：<标签用顿号连接或“无合冲害刑关系”>`；摘要 `干支关系 · 纳音 <年>/<月>/<日>/<时>`；
   - 条目内部不含 `" · "`（测试加入逐条检查）；主程序复用 `four_pillars_basis->pillars` 在 3 处同步填充（无需新启动参数），只读 LAP 新增 `state.ganzhi_relations`（`干支纳音与关系`）与 `state.ganzhi_relations_list`（`干支纳音与关系列表`）。

## 验证

1. `qizheng.four_pillars`（纯 `Qizheng::Core` 链接）：
   - 遍历全部 60 个六十甲子组合：相邻两干支纳音名相同，且名称末尾字（金/木/水/火/土）与既有 `nayin_element` 返回的 `WuXing` 值 100% 对应，纳音五行与独立 30 项预期数组一致；非六十甲子配对（如甲丑）返回空串；抽查双版本差异项（甲辰 `nayin_sanming_name` 为“覆灯火”/`nayin_name` 为“佛灯火”，甲申“井泉水”/“泉中水”）准确；
   - 天干五合对称且差模 5 为 0；六合 `b' = (13-b)%12` 与六对公开配对逐对一致；
   - 三合与三会各自把 12 个地支无重叠分为 4 组每组 3 支；
   - 相刑与自刑边界测试：寅巳、巳申、寅申、丑戌、子卯、卯子、辰辰、亥亥均为真；子子、卯卯、午子（相冲非刑）、辰戌（相冲非刑）均为假；
   - 两两标志测试：子未仅 `harm`；卯戌仅 `liu_he`；午戌 `same_san_he`。
2. `qizheng.app`：四柱 `己卯 丙子 戊午 壬戌` 下 10 条条目逐一精确核对（纳音 城头土/涧下水/天上火/大海水；关系 相刑/无/六合/相冲/无/同三合局(火局)），条目内不含 `" · "`，非法干支配对报错。
3. 真实 LAP 0.3 冒烟（`observe.snapshot` 带 `include.node_ids` 过滤）：
   - `--jd-tdb 2451545.0` 默认启动后读取 `state.ganzhi_relations`：摘要 `干支关系 · 纳音 城头土/涧下水/天上火/大海水`，10 条列表共 147 字符，10 条文本与上述预期逐字完全一致（同盘同时展示六合、相冲、相刑与同三合局，且午卯之间不误报有争议的六破）；`lap stop` 后无 `qizheng_app` 残留。
4. 三套构建、CTest、链接与差异检查：三套构建（`build`、`build-app`、`/home/wrz/jing/qizheng-build-app-warn` `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 严格串行 19/19、20/20、20/20（`qizheng.four_pillars` 0.03 秒、`qizheng.app` 8.80 秒，warn 套 `qizheng.app` 8.75 秒）；文档相对链接 6951 个 0 缺失；`git diff --check` 通过。

## 边界

- 只提供干支关系的结构与名称判定，不计算“合化是否成功”“争合”“合解冲”“半三合强弱”或吉凶权重（此类规则流派条件多，不在纯结构层隐含判断）。
- 未实现天干相冲、地支六破与有方向“某刑某”标签（均存在公开异说）；三合局成员关系仅表示同属一组，是否构成完整合局由调用方结合全部三支判断。
- 视图只展示现代通行纳音名；《三命通会》原书字形通过领域函数 `nayin_sanming_name` 提供。不修改 `Chart` 与视觉。

## 参考

- 《三命通会》三十纳音原书条目（《古今图书集成》艺术典卷 595 目录与正文）：<https://hhl.cnkgraph.com/Book/%e5%ad%90%e9%83%a8/%e9%a1%9e%e6%9b%b8%e9%a1%9e/%e6%ac%bd%e5%ae%9a%e5%8f%A4%e4%bb%8A%e5%9c%96%E6%9b%B8%E9%9b%86%E6%88%90.%e5%8D%9a%e7%89%a9%e5%bd%99%E7%B7%a8.%e8%97%9d%e8%a1%93%e5%85%B8/14367/KR7a0017_595>。
- 维基文库《選擇紀要》上編（六合、三合、相冲、六害与“戊己无冲”异说原文）：<https://zh.wikisource.org/zh-hant/%E9%81%B8%E6%93%87%E7%B4%80%E8%A6%81/%E4%B8%8A%E7%B7%A8>。
- 维基文库《三命通會》卷 02 论三刑（正文与《三车一览》注刑名互异记录）：<https://zh.wikisource.org/zh-hant/%E4%B8%89%E5%91%BD%E9%80%9A%E6%9C%83_%28%E5%9B%9B%E5%BA%AB%E5%85%A8%E6%9B%B8%E6%9C%AC%29/%E5%8D%B702>。
- 本仓库 ADR-0019、ADR-0572、ADR-0577。
