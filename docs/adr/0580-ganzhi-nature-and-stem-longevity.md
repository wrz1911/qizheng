# ADR-0580：干支五行阴阳属性与十干十二长生（双显式规则）

- 状态：已接受（2027-01-02）
- 实现状态（2027-01-02）：新增 `include/qizheng/ganzhi_nature.hpp`/`src/ganzhi_nature.cpp`（加入根 `CMakeLists.txt` 的 `qizheng_core` 源列表，不新增 CTest 目标）提供 `heavenly_stem_is_yang`、`earthly_branch_wuxing`、`earthly_branch_is_yang`、`LongLifeRule`（`YinYangSeparate` / `WuXingShared`）、`long_life_rule_name`、`long_life_start_branch`、`stem_long_life_stage_at`、`stem_long_life_stage_branch`、`stem_long_life_table` 与 `four_pillars_day_master_longevity`（复用 `shensha.hpp` 的 `LongLifeStage` 枚举与 `long_life_stage_name`，不重复定义枚举）；应用 `view_model.hpp/.cpp` 新增 `StemLongevityViewModel` 与 `make_stem_longevity_view_model`，`ChartViewModel` 新增可选字段 `stem_longevity`，`main.cpp` 新增启动参数 `--long-life-rule`（`yin-yang` 默认 / `wuxing`）并在初始与两处重建共 3 处复用基准四柱填充，发布只读 LAP `state.stem_longevity`/`state.stem_longevity_list`；`tests/four_pillars_test.cpp`（纯 `Qizheng::Core`）与 `app/tests/app_test.cpp` 在原测试 `failures` 检查之前新增断言；同步 `SIZHU.md`、`APP.md`、`LAP.md`、`README.md`、`AGENTS.md`；不改既有 `shensha`、十神、干支关系、`Chart` 或视觉。
- 范围：上述文件与文档；不修改 `shensha.long_life` 的既有神煞纳音长生逻辑。
- 关联：补齐公共层缺失的地支五行/阴阳属性查询与按天干起十二长生计算，与 ADR-0577（十神与藏干本气）、ADR-0578（干支关系）同层互补。

## 背景与公开原典调研

仓库基础层此前缺少地支五行与地支本身阴阳的公开查询，也没有按十干起十二长生的公共 API（`shensha.hpp` 中的 `long_life` 是按十二地支索引的**神煞局纳音长生数组**，用于 `shensha()` 纳音神煞，不能当作任意天干的十二长生表使用）。公开文献调研确认十二长生存在两派明确规则，各自内部定义完全唯一，因此以**显式枚举选择规则**实现，不强行混成唯一表。

公开文献核对（记录来源链接、一句话结论与对应本项目现象）：
1. **《三命通会·论天干阴阳生死》（[维基文库《三命通會/卷二》公版](https://zh.wikisource.org/wiki/%E4%B8%89%E5%91%BD%E9%80%9A%E6%9C%83/%E5%8D%B7%E4%BA%8C)）及长生口诀通行整理（[公开十干十二态口诀](https://zhuanlan.zhihu.com/p/383840380)）**：
   - 原文明确“阳生阴死，阳死阴生，循环逆顺”，通行口诀：“甲木起亥……甲亥、乙午、丙戊寅、丁己酉、庚巳、辛子、壬申、癸卯”——阳干甲丙戊庚壬分别起于亥寅寅巳申，阴干乙丁己辛癸分别起于午酉酉子卯；阳干顺行、阴干逆行（如甲木生亥顺行死于午，乙木生午逆行死于亥，“甲长生在亥死在午，乙长生在午死在亥”）。
   - 对应本项目现象：`YinYangSeparate` 规则按 `start[10] = {亥,午,寅,酉,寅,酉,巳,子,申,卯}`、方向 `sign = 阳 ? +1 : -1` 计算：`stage_index = ((branch - start) * sign) mod 12`（归一到 `0..11`）。
2. **《滴天髓》干支总论任氏曰（[高校图书馆公开《滴天髓》第 12 章原文](https://jxlib.hnuahe.edu.cn/book/read/12157739/12/1)）与清代公版文献（[识典古籍 `7587917039546040346`](https://www.shidianguji.com/mid-page/7587917039546040346)）**：
   - 《滴天髓》任氏曰：“古法只有四长生，从无子午卯酉为阴长生之说……木皆生在亥……阴阳同生同死可知也”；清代公版文献进一步写明两派差别：“十干八长生，阳顺阴逆……近世之士，不分阴阳，均以**五行长生顺行**……**五行四长生**：甲乙寅卯木长生在亥……”——即另一派“**五行四长生**”中木（甲乙）皆生亥、火土（丙丁戊己，土从火）皆生寅、金（庚辛）皆生巳、水（壬癸）皆生申，**十个天干一律顺行**。
   - 对应本项目现象：`WuXingShared` 规则按 `start_shared[10] = {亥,亥,寅,寅,寅,寅,巳,巳,申,申}`、方向恒 `sign = +1` 计算。同文献指出重要结构不变量“**十二神由临官，即日之禄神**”（甲自亥顺行 3 步临官在寅禄、乙自午逆行 3 步临官在卯禄）——因此在 `YinYangSeparate` 规则下全部 10 天干（含阴干！）的临官（`stage=3`）地支必须严格等于该天干禄位（甲寅、乙卯、丙巳、丁午、戊巳、己午、庚申、辛酉、壬亥、癸子），而在 `WuXingShared` 下阳干临官同样在禄位、阴干则与阳干一致（如乙临官在寅而非卯——这也正对应上文批评“若混用四长生，则临官并非干禄”的原话！）。测试把这两条文献级不变量都写成了断言。
3. **地支五行与阴阳属性**（[科普中国《十二地支》](https://cloud.kepuchina.cn/newSearch/imgText?id=6969171195022553088) 与公开干支属性教学）：
   - 结论：寅卯属木、巳午属火、申酉属金、亥子属水、辰戌丑未属土；子寅辰午申戌为阳支、丑卯巳未酉亥为阴支（按支序奇偶划分）。
   - 对应本项目现象：地支本身阴阳与**地支本气藏干的阴阳不同**——例如午支本身为阳火支（藏干本气为丁火阴干）、巳支为阴火支（本气为丙火阳干）！因此八字里“地支十神按本气干算”（ADR-0577），而“地支本身的五行阴阳属性”由本模块的 `earthly_branch_wuxing` / `earthly_branch_is_yang` 给出，两套口径各归其位并在文档中明确区分，绝不混用。

## 决定

1. **基础属性 API**：
   - `heavenly_stem_is_yang(stem)` / `earthly_branch_is_yang(branch)`：返回 `std::optional<bool>`（阳为 true，偶数索引；无效枚举返回 `std::nullopt`）；
   - `earthly_branch_wuxing(branch, out)`：返回 `bool`（五行映射：木寅卯、火巳午、土辰戌丑未、金申酉、水亥子）。
2. **十干十二长生 API（复用 `LongLifeStage`）**：
   - `LongLifeRule{YinYangSeparate, WuXingShared}` 与 `long_life_rule_name`（`阳生阴死` / `五行同生`）；
   - `long_life_start_branch(stem, rule)`：返回该规则下的长生起始支；
   - `stem_long_life_stage_at(stem, branch, rule)`：返回 `std::optional<LongLifeStage>`，计算 `s = ((b - start)*sign) mod 12`；
   - `stem_long_life_stage_branch(stem, stage, rule)`：逆运算 `b = (start + sign*s) mod 12`（查“某干墓在何支”等直接可用），与 `stage_at` 互逆（测试对 120 格逐一验证互逆）；
   - `stem_long_life_table(stem, rule)`：返回 `std::array<LongLifeStage, 12>`（子至亥索引）；
   - `four_pillars_day_master_longevity(pillars, day_master, rule)`：返回日主在年/月/日/时四地支上的四个十二长生阶段。
   - 所有函数纯整数模 12 运算，不调星历、不读时钟、不访问外部表；错误前缀 `stem longevity: `。
3. **应用视图与只读 LAP（不改视觉）**：
   - `make_stem_longevity_view_model(pillars, rule)`：固定生成 **11 条**条目——前 10 条为十天干各自的关键五阶段所在支（`<干>：长生<X> 临官<Y> 帝旺<Z> 墓<W> 死<V>`，以空格分隔），末条为日主坐年/月/日/时支（`日主戊坐支 年沐浴 月胎 日帝旺 时墓`）；摘要 `十干十二长生 · <规则名> · 日主<干>坐年/月/日/时支：<s0>/<s1>/<s2>/<s3>`；条目内部不含 `" · "`；
   - `ChartViewModel` 新增 `stem_longevity` 可选字段；`main.cpp` 新增 `--long-life-rule yin-yang|wuxing`（默认 `yin-yang`，非法值退出码 2），在初始与两处重建共 3 处复用 `four_pillars_basis` 填充；只读 LAP 新增 `state.stem_longevity`（`十干十二长生`）与 `state.stem_longevity_list`（`十干十二长生表`）。

## 验证

1. `qizheng.four_pillars`（纯 `Qizheng::Core` 链接）：
   - 12 地支五行与本身阴阳全表核对（含午阳火、巳阴火与藏干阴阳相反的检查）及非法枚举拒绝；
   - `YinYangSeparate` 全部 **10 天干 × 12 地支 = 120 格**与独立模 12 公式逐一核对、且 `stage_at` 与 `stage_branch` 互逆；10 天干长生支与口诀表一致；**全部 10 天干临官支等于禄神支**（甲寅、乙卯、丙巳、丁午、戊巳、己午、庚申、辛酉、壬亥、癸子）；
   - 两派阳干十二长生全表完全一致；乙木在亥时：`YinYangSeparate` 下为 `Si`（死）而 `WuXingShared` 下为 `ChangSheng`（长生），证明两派差异精确生效；
   - 戊日主在卯、子、午、戌分别为沐浴（MuYu）、胎（Tai）、帝旺（DiWang）、墓（Mu）。
2. `qizheng.app`：甲、乙两行精确字符串（甲 `长生亥 临官寅 帝旺卯 墓未 死午`、乙 `长生午 临官卯 帝旺寅 墓戌 死亥`）、摘要、两派间阳干行相同而阴干行不同、条目不含 `" · "`、非法规则枚举报错。
3. 真实 LAP 0.3 冒烟（`observe.snapshot` 带 `include.node_ids` 过滤）：
   - `--long-life-rule bad` 退出码 `2`；
   - `--jd-tdb 2451545.0` 默认（`yin-yang`）：摘要 `十干十二长生 · 阳生阴死 · 日主戊坐年/月/日/时支：沐浴/胎/帝旺/墓`，11 条共 239 字符，前三条 `甲：长生亥 临官寅 帝旺卯 墓未 死午`、`乙：长生午 临官卯 帝旺寅 墓戌 死亥`、`丙：长生寅 临官巳 帝旺午 墓戌 死酉`，末条 `日主戊坐支 年沐浴 月胎 日帝旺 时墓`；
   - `--long-life-rule wuxing`：摘要规则名变为 `五行同生`，甲行与丙行不变，乙行变为 `乙：长生亥 临官寅 帝旺卯 墓未 死午`（与甲相同），两组各 239 字符；`lap stop` 后均无 `qizheng_app` 残留。
4. 三套构建、CTest、链接与差异检查：三套构建（`build`、`build-app`、`/home/wrz/jing/qizheng-build-app-warn` `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 严格串行 19/19、20/20、20/20（`qizheng.four_pillars` 0.03 秒、`qizheng.app` 8.66 秒，warn 套 `qizheng.app` 8.61 秒）；文档相对链接 6964 个 0 缺失；`git diff --check` 通过。

## 边界

- 本模块提供两派各自的十二长生位置计算，不裁判哪一派在论命中更正确，也不做旺衰打分或吉凶推断；调用方必须显式选择或知晓默认 `YinYangSeparate` 口径。
- 与 `shensha` 中的 `long_life`（神煞局纳音十二长生）用途不同，互不替换或交叉使用；不修改 `Chart` 与盘面视觉。

## 参考

- 维基文库《三命通會》卷二《论天干阴阳生死》：<https://zh.wikisource.org/wiki/%E4%B8%89%E5%91%BD%E9%80%9A%E6%9C%83/%E5%8D%B7%E4%BA%8C>。
- 《滴天髓》干支总论（任氏曰论阴阳同生同死）：<https://jxlib.hnuahe.edu.cn/book/read/12157739/12/1>；清代公版文献论“十干八长生/五行四长生”与临官干禄：<https://www.shidianguji.com/mid-page/7587917039546040346>。
- 科普中国《十二地支》（五行、方位与阴阳）：<https://cloud.kepuchina.cn/newSearch/imgText?id=6969171195022553088>。
- 本仓库 ADR-0577、ADR-0578。
