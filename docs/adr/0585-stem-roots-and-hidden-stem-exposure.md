# ADR-0585：天干通根与地支藏干透出客观结构查询

- 状态：已接受（2027-01-03）
- 实现状态（2027-01-03）：新增 `include/qizheng/stem_roots.hpp`/`src/stem_roots.cpp`（加入根 `CMakeLists.txt` 的 `qizheng_core` 源列表，不新增 CTest 目标）提供 `PillarSlot`、`StemRootStatus` 与 `stem_root_in_branch`、`PillarStemRoots`（含 `exact_root_mask`/`main_qi_root_mask`/`same_wuxing_root_mask`）、`HiddenStemExposureItem`、`BranchExposureEntry`、`FourPillarsRootsExposure` 与 `four_pillars_roots_and_exposure`；应用 `view_model.hpp/.cpp` 新增 `StemRootsExposureViewModel`（固定 8 条）与 `make_stem_roots_exposure_view_model`，`ChartViewModel` 新增可选字段 `stem_roots_exposure`，`main.cpp` 在初始与两处重建共 3 处复用基准四柱填充（不新增 CLI 参数），发布只读 LAP `state.stem_roots_exposure`/`state.stem_roots_exposure_list`；`tests/four_pillars_test.cpp`（纯 `Qizheng::Core`）与 `app/tests/app_test.cpp` 在原测试 `failures` 检查之前新增断言；同步 `SIZHU.md`、`APP.md`、`LAP.md`、`README.md`、`AGENTS.md`；不改既有藏干/十神函数、子平神煞、`Chart`、页面或视觉。
- 范围：上述文件与文档；只返回客观集合包含与字面透出事实，不返回通根强弱分数、格局取格或吉凶断语。
- 关联：直接建立在 ADR-0577（《渊海子平》藏干集合与本气十神）之上，与 ADR-0578（干支关系）、ADR-0584（子平神煞）同层互补。

## 背景与公开原典调研

子平判断天干强弱与月令取格的核心结构关系是“天干通根”与“藏干透干”。本仓库此前已实现藏干列表（ADR-0577）和十神，但没有把“哪个天干在四支哪些位置通根（含什么根）”与“每个藏干透到了哪一柱天干”结构化的 API。

公开原典与文献调研（只取公版原书原文与公开规则说明，不抄第三方实现代码）：

1. **《子平真诠·论十干得时不旺失时不弱》公版原文（子平真诠原本/评注公开转录）**：
   - 原文摘录页：<https://m.zhangyue.com/readbook/13096776/7.html>
   - 子平真诠评注（daizhige 公版库）：<https://daizhige.org/%E6%98%93%E8%97%8F/%E6%9C%AF%E6%95%B0/%E5%AD%90%E5%B9%B3%E7%9C%9F%E8%AF%A0%E8%AF%84%E6%B3%A8.html>（原书评注章节链接见下方第 3 条）
   - 一句话结论：原文明确以**地支实际藏干**判断有无根——“长生禄旺，根之重者也；墓库余气，根之轻者也。天干得一比肩，不如得支中一墓库，**如甲逢未、丙逢戌之类。乙逢戌、丁逢丑、不作此论，以戌中无藏木，丑中无藏火也**”；“得二比肩，不如得一余气，**如乙逢辰、丁逢未之类**”。
   - 对应本项目现象：给出“通根是否成立”必须检查该地支藏干集合中是否**真的含有同五行天干**的铁证——**乙在戌（戌藏戊辛丁无木）绝不能因“戌为木库”就判有根**！这直接否定把四墓库字（辰戌丑未）不加分辨当作通根库的简化算法。同时“禄旺/墓库/余气根轻重”与下述阴长生分歧说明**强弱权重存在异文**，故本模块不硬编码强弱评分。
2. **《子平真诠》论通根处范围与阴长生异文对比（学术论文通根透干概念考原文引注表 2）**：
   - 文献链接：<https://www.jdaos.org/archive/view_article?pid=jdaos-42-0-109>（PDF 原文引注 <https://www.jdaos.org/download/download_pdf?pid=jdaos-42-0-109>）
   - 一句话结论：对比原典表指出通根处存在版本差异——《子平真诠》原注将“阴长生不作此论（如乙逢午、丁逢酉之类，然亦为明根，可比得一余气）”，而徐乐吾评注等后注派主张“天干通根，不仅禄旺为美，**长生余气墓库皆其根也**”且阴阳通论（如乙木在午亦作明根）。
   - 对应本项目现象：证实“通根打多少分、阴长生算不算根”是明确的文献异文，因此本模块**坚决只输出三个正交、无权重、无争议的客观布尔维度**（本干字根 `exact_stem_root`、本气同五行根 `main_qi_root`、广义同五行根 `same_wuxing_root`）与具体提供根的藏干列表 `matching_hidden_stems`，把流派取舍权留给调用方。
3. **《子平真诠》透干定义与“寅亥卯未等字皆甲木之根”原句（公版摘录与百科文库）**：
   - 公版原书段落（daizhige 库）：<https://daizhige.org/%E6%98%93%E8%97%8F/%E6%9C%AF%E6%95%B0/%E5%AD%90%E5%B9%B3%E7%9C%9F%E8%AF%A0%E8%AF%84%E6%B3%A8.html>（另参北京书店版《子平真诠评注》杂气取用节公开摘录 <https://mail.beijingbookstore.com/DispOne.php?itemid=9787805892672>：“何谓透干？如甲生辰月，透戊则用偏财，透癸则用正印，透乙则用月劫是也……透干者以支中所藏之神，透于干也”）
   - 一句话结论：透干是**支中所藏的具体天干（字）显于天干之上**（“透戊”“透癸”“透乙”皆指具体天干字，不是笼统透出五行）；同书又举“命中有一甲字，统观四支，有寅、亥、卯、未等字否，有一字，皆甲木之根也”。
   - 对应本项目现象：① 透出采用**藏干天干与四柱天干字面严格相等**判定（甲藏干透甲字，甲不把乙木当甲字透出），并给出 `exposed_mask`（四柱天干全比对）与 `other_pillars_exposed_mask`（排除本柱天干）两个明确掩码；② 甲木通根于寅（藏甲）、亥（藏壬甲）、卯（藏乙）、未（藏己丁乙）恰好与本模块的 `same_wuxing_root`（藏干含甲或乙）一致，其中寅/亥含本干字甲（`exact_stem_root`）、寅本气为甲、卯本气为乙、亥本气为壬（非本气根但有甲长生根）、未本气为己（非本气根但藏乙余气根）——三个客观布尔量把这一原句内部的不同根类型精准拆开而不混淆。

## 数学定义与逻辑包含定理

对天干 `s`（五行 `W(s)`）与地支 `b`（藏干有序列表 `H[0..n-1]`，`H[0]` 为本气）：
- `exact_stem_root` ⟺ 存在 `j` 使 `H[j] == s`（藏干含同一字天干）。
- `main_qi_root` ⟺ `W(H[0]) == W(s)`（首项本气与该天干同五行）。
- `same_wuxing_root` ⟺ 存在 `j` 使 `W(H[j]) == W(s)`（藏干含同五行天干）；`matching_hidden_stems` 收集所有满足 `W(H[j]) == W(s)` 的藏干（保持原藏干顺序）。

**严格逻辑包含定理**（任意 10 干 × 12 支共 120 组合恒成立）：
1. `exact_stem_root ⟹ same_wuxing_root`（本干自身必与自己同五行）；掩码级 `(exact_root_mask & same_wuxing_root_mask) == exact_root_mask`。
2. `main_qi_root ⟹ same_wuxing_root`（首项本气也是藏干列表的一员）；掩码级 `(main_qi_root_mask & same_wuxing_root_mask) == main_qi_root_mask`。
3. `same_wuxing_root ⟺ !matching_hidden_stems.empty()`；若 `main_qi_root` 为真，则 `matching_hidden_stems` 首项恒等于 `H[0]`。

透干定义：对第 `b` 柱地支的藏干 `H[j]`，扫描四柱天干 `{T[0..3]}`，`T[t] == H[j]` 的柱位 `t` 置位得 `exposed_mask`；`other_pillars_exposed_mask = exposed_mask & ~(1u << b)`（清除本柱位自身位）。不变量：`other_pillars_exposed_mask` 不含第 `b` 位且恒为 `exposed_mask` 的子集；`other_pillars_exposed_mask != 0 ⟹ exposed == true`。十神 `ten_god` 统一通过 `ten_god_for_stems(day_master, H[j])` 求得（与 ADR-0577 完全一致），每项另附 `is_main_qi`（`j == 0`）标明本气。

## 测试与验证

- `tests/four_pillars_test.cpp`（纯 `Qizheng::Core`）：
  - 全 120 个 `(stem, branch)` 组合验证集合包含定理、`matching_hidden_stems` 非空 ⟺ `same_wuxing_root`，并与独立遍历 `earthly_branch_hidden_stems` 重算的计数/布尔结果逐项一致。
  - 原书判例逐一核对：`乙逢戌`（无根三 false）、`乙逢辰`（藏乙有根但本气为戊非根）、`丁逢丑`（丑无火无根）、`甲在亥`（`exact=true`、`main_qi=false`（本气壬））、`甲在卯`（`exact=false`（本干非甲）而 `main_qi=true`（本气乙）且匹配藏干仅为 `{乙}`）。非法干/支枚举返回 `stem roots: ` 错误。
  - 多柱重复天干精确掩码（四柱 `甲寅 甲寅 乙卯 甲午`，日主乙）：年/月支寅藏甲 `exposed_mask == 11`（年、月、时三干为甲），年支藏甲 `other_pillars_exposed_mask == 10`（排除年柱自身）、月支藏甲 `other_mask == 9`（排除月柱自身）；藏丙不透（因四柱天干无丙）；年干甲四支通根掩码 `exact=3`（年寅月寅）、`main_qi=7`（加日卯本气乙）、`same=7`；藏干十神与 `ten_god_for_stems` 一致；非法柱返回 `stem roots: ` 错误。
- `app/tests/app_test.cpp`：8 条条目逐字核对（如 `年干甲通根 本干[年寅、月寅] 本气[年寅(藏甲)、月寅(藏甲)、日卯(藏乙)] 同五行[年寅(藏甲)、月寅(藏甲)、日卯(藏乙)]`、`年支寅藏干：甲(本气·劫财 透年、月、时)、丙(伤官 不透)、戊(正财 不透)`）与摘要，条目均不含 `" · "`；非法柱枚举返回 `stem roots view: ` 错误。
- 三套构建（`build`、`build-app`、`/home/wrz/jing/qizheng-build-app-warn` `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 严格串行 19/19、20/20、20/20（`qizheng.four_pillars` 0.03 秒、`qizheng.app` 8.68 秒，warn 套 `qizheng.app` 8.51 秒）；文档相对链接 7001 个 0 缺失；`git diff --check` 通过。
- 真实 LAP 0.3 冒烟（`include.node_ids` 过滤拉 `state.stem_roots_exposure` 与 `_list`）：
  - `--jd-tdb 2451545.0`（J2000，四柱 `己卯 丙子 戊午 壬戌`，日主戊）：摘要 `通根透出 · 日主戊本干根[时] 同五行根[日、时] · 月令子本气癸(正财)未透`（8 条 275 字符）。其中午藏丁己不含戊字本身故日主戊本干字根仅在时戌、而年干己本干字根在日支午（`年干己通根 本干[日午] 本气[时戌(藏戊)] 同五行[日午(藏己)、时戌(藏戊)]`）等全部与手算逐字吻合；时支戌藏干按“首项本气戊 + 其余按干序”顺序输出 `戊(本气·比肩 透日)、丁(正印 不透)、辛(伤官 不透)`；
  - 第二时刻 `--jd-tdb 2460685.856`（四柱 `甲辰 丁丑 己卯 壬申`，日主己）：摘要 `日主己本干根[月] 同五行根[年、月、时] · 月令丑本气己(比肩)透`，月令丑藏己透出到日干己、壬水日主时干壬在时支申本干有根而本气无根等全部物理自洽；停止后无 `qizheng_app` 残留进程。
