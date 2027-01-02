# ADR-0562：固定传统阿拉伯点表（Al-Biruni §476 精选 28 项）

- 状态：已接受（2027-01-02）
- 实现状态（2027-01-02）：`include/qizheng/western.hpp`/`src/western.cpp`（`qizheng_core`）新增 `TraditionalLotKind`（28 项）、`kTraditionalLotCount`、`TraditionalLotSpec`、`TraditionalLotPosition`、`TraditionalLotSet` 与 `traditional_lot_specs`、`traditional_lot_name`、`traditional_lot_id`、`traditional_lot_formula`、`traditional_lots`；`app/src/western_view_model.hpp/.cpp` 新增 `WesternTraditionalLotsViewModel` 与 `make_western_traditional_lots_view_model`、`WesternViewModel::traditional_lots`；`app/src/main.cpp` 在初始与重建时构建并提供只读 LAP `state.traditional_lots`/`_list`；`tests/western_test.cpp`、`tests/chart_jpl_test.cpp` 与 `app/tests/app_test.cpp` 在原测试 `if (failures != 0)` 检查之前新增断言（CTest 总数不变）；同步 `WESTERN.md`、`APP.md`、`LAP.md`、`THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改 `Chart`、既有 `hermetic_lots`/`part_of_fortune`/`custom_lot` 或视觉。
- 范围：固定传统阿拉伯点子集（纯黄经/七赫尔墨斯点操作数）；不新增外部数据文件、星历调用或 GPL/AGPL/Moira 表。
- 关联：承接 [ADR-0159](0159-western-hermetic-lots.md)（七赫尔墨斯点）与 [ADR-0437](0437-western-custom-lot-formula.md)（自定义三项公式）；推进 `docs/THIRD-PARTY-GAP.md` 第 17 域与第 8 节“有明确公开来源的其他点”扩展（遵循既定政策：补有明确公开来源的其他点，不追 177 项全表）。

## 背景与合规边界

本仓库此前阿拉伯点只有七赫尔墨斯点（`LotKind`）与调用方自行拼三元式的 `custom_lot`，`THIRD-PARTY-GAP.md` 记录“固定其他传统变体表未提供”，同时第 6 节明确“下一步补**有明确公开来源的其他点**；**不追 177 项清单**”。

合规约束（严格遵守仓库 `AGENTS.md` 硬约束）：
- **不采用 Moira（Java 或同名衍生仓库 `TheDaniel166/moira` 的 `lots.py`/`PARTS_DEFINITIONS`/wiki 表）**；
- **不采用 AGPL 代码/表**（如 `libephemeris` 的 `arabic_parts.py` 源码，仅从其公开方法论文档得知原典节号与公开网页地址，未读未复制其实现代码）；
- **不采用来源许可不明的商业软件导出 CSV** 或现代混合（含天王星/八字婚姻式混杂）百科列表；
- **只采用古典原典中的数学加减规则事实**（哪几个黄经相减、投影到哪个起点、昼夜是否交换），数学公式规则本身不受版权保护；不复制任何现代整理者的注释散文、解释性译文或网页排版文字，中文名称由本项目按事项自行命名。全部点均标明原典节号出处。

## 公开口径调研（先于实现完成）

1. **原典归属与三要素记法（mubdá / muntahá / malqá）**：
   - 来源：Al-Biruni（973–1048）*Kitāb al-Tafhīm li-Awāʾil Ṣināʿat al-Tanjīm*（《Book of Instruction in the Elements of the Art of Astrology》，1029 年成书）§476（R. Ramsay Wright 1934 英译；[Skyscript 原书数字化说明页](https://www.skyscript.co.uk/albiruni_elements.html) 注明其推荐引用格式为 “Al-Biruni, The Book of Instruction in the Elements of the Art of Astrology, R. Ramsay Wright (1934); Skyscript digital ed. (2003)”）。§476 中 Al-Biruni 说明该表转引自 **Abū Maʿshar（艾布·马沙尔）** 所列的 97 个常用 lot（7 个属行星/通用、80 个属十二宫、10 个不属行星或宫）。
   - 公开转录核对页：[Skyscript《Al Biruni's Parts》](https://www.skyscript.co.uk/alparts.html)（页内说明“除改为现代 A+B−C 记法外严格遵循其数据”）。另交叉参考 Haddad、Pingree、Kennedy 的[《Al-Bīrūnī’s Treatise on Astrological Lots》](https://www.jphogendijk.nl/biruni/Haddad.pdf)（比鲁尼另著阿拉伯点专论的研究，指出各 lots 在古典文献中常被归于不同作者与变体）。
   - 一句话结论：原典以三位置定义每个点——`place 1` 起点（被减端 `manqud`）、`place 2` 终点（从之减的一端 `manqud minhu`）、`place 3` 投射点（加到其上的位置 `malqá`，常为上升点 Asc）；即“从 place 1 到 place 2 的距离投到 place 3 上” = `place3 + place2 − place1`；部分点昼夜相同（**S**），部分点夜生交换 1 与 2（**R**，即夜式 `place3 + place1 − place2`）。
   - 对应本项目现象：用 `CustomLotFormula{base, plus, minus, sect_flip=false}` 即可精确表达 `base + plus − minus`（`base` 对应 `place3` 投射点、`plus` 对应 `place2` 终点、`minus` 对应 `place1` 起点），并把夜生 R 展开为 `{base, minus, plus}`、S 保持原样。验证锚点：该页首行 `Fortune or Lunar horoscope` 昼 `Asc + Moon - Sun` / 夜 `Asc + Sun - Moon`（R）与本项目 `part_of_fortune` 完全一致；`Daemon [Spirit]` 昼 `Asc + Sun - Moon` 与 `hermetic_lots` 精神点一致。
2. **变体与条件分支必须显式排除或标明（前人踩坑点）**：
   - 来源：同页 §476 表格脚注及 §477–§481 交叉说明：例如“Parents（父母点）”在 §476 写作 `Asc + Saturn - Sun (or Jupiter)` 并在注 3/§477 说明“当土星在太阳光线下（距太阳 15° 内，§481）改用木星”；“Brothers（兄弟）”在 §476 标 S（昼夜不变，`Asc + Jupiter - Saturn`），但注 2 指出 Dorotheus（I.19）要求夜生翻转；“Eros/爱欲”在 §476 的 “Friendship and love”（`Asc + Spirit - Fortune`）与本仓库 ADR-0159 的 `Eros`（Valens 口径 `Asc + Venus − Spirit`）是不同传统公式；同页 10th House “Kings and Sultans” 行 HTML 存在残缺标签；另有含宫主星（`Lord of ...`）、固定星座度数（`10 Gemini`/`15 Cancer`）、上朔望主星（`Lord of last syzygy`）、特定宫头（`Cusp of ...`）或日晷外特殊起盘时刻的条目。
   - 一句话结论：不能不加区分地把网上或第三方软件里的“阿拉伯点列表”当作唯一公式；每个固定表点必须限定到具体出处段落与无条件形式，并避开条件分支、动态宫主星和未解歧义符号，也要避免与已有七赫尔墨斯点同名不同式。
   - 对应本项目现象：
     - 本轮只选 **§476 中公式为纯三项、不含条件分支/宫主星/固定星座度/宫头/朔望主星且操作数完全落在现有 `LotOperand`（十曜 + Asc + MC + 七赫尔墨斯点）内**的 28 条（12 条 S、16 条 R，含 1 条非 Asc 起算 `MurderSickness`）；
     - 凡表中有括注替代或“or”歧义符号（如 `Saturn - Sun (or Jupiter)`、`Saturn - II`、`Kings and Sultans` 残缺行）的一律不纳入本批，在文档中明确留给后续单独调研；
     - 名称避开与既有七赫尔墨斯点同义冲突（如 §476 “Friendship and love” 不用“爱欲点”命名，本批直接不选以免混淆；§476 “Marriage of men a/t Hermes” 命名 `男婚点（赫尔墨斯）` 并标明流派，`MarriageWomenValens` 标明瓦伦斯）。

## 决定

1. **领域类型与 API**（`western.hpp`/`western.cpp`，`qizheng_core`）：
   - `enum class TraditionalLotKind : std::uint8_t`（28 个值，顺序固定）与 `inline constexpr std::size_t kTraditionalLotCount = 28`；
   - `TraditionalLotSpec{kind, id, name, source_ref, day_formula, night_formula}`：`day_formula`/`night_formula` 均为 `CustomLotFormula` 且 `sect_flip=false`（三元项已按昼夜完整展开）；
   - `TraditionalLotPosition{kind, longitude_deg, zodiac, house}` 与 `TraditionalLotSet{day_chart, positions[28]}`（与 `LotSet` 固定数组风格一致）；
   - 查询与计算函数：
     - `traditional_lot_specs()` 返回静态只读 `const std::array<TraditionalLotSpec, 28>&`；
     - `traditional_lot_name(kind)`/`traditional_lot_id(kind)` 返回中文名/稳定英文 id，无效枚举返回空 `string_view`（与 `lot_name` 一致）；
     - `traditional_lot_formula(kind, day_chart)` 返回该昼夜下可直接传给 `custom_lot` 的公式，非法 `kind` 返回 `traditional lot: invalid kind`；
     - `traditional_lots(chart)` 计算全部 28 点（先用第 0 项确定共享的 `day_chart` 太阳几何高度标志，再按昼夜选对应公式逐项调用 `custom_lot` 求值；失败错误统一带 `traditional lot` 前缀）。
   - 公开 `spec` 查询不依赖 `Chart`，不调用星历；`traditional_lots` 本身不修改 `Chart`、不进入 `Chart` 或相位表。
2. **精选 28 项完整公式对照表**（S = 昼夜同式；R = 夜生交换正项与减项；`Asc` = 上升黄经，`Fort` = 福点，`Spir` = 精神点，行星为视黄经黄经位置，结果归一 `[0,360)`）：

| # | `TraditionalLotKind` | id | 中文名 | 出处（Al-Biruni §476） | 昼夜规则 | 昼公式 | 夜公式 |
|---|---|---|---|---|---|---|---|
| 0 | `Life` | `life` | 生命点 | 第1宫 Life | R | `Asc + Saturn − Jupiter` | `Asc + Jupiter − Saturn` |
| 1 | `Debt` | `debt` | 债务点 | 第2宫 Debt | R | `Asc + Mercury − Saturn` | `Asc + Saturn − Mercury` |
| 2 | `Treasure` | `treasure` | 藏宝点 | 第2宫 Treasure Trove | S | `Asc + Venus − Mercury` | 同昼 |
| 3 | `Brothers` | `brothers` | 兄弟点 | 第3宫 Brothers | S | `Asc + Jupiter − Saturn` | 同昼 |
| 4 | `Ancestors` | `ancestors` | 先祖点 | 第4宫 Ancestors and relations | R | `Asc + Mars − Saturn` | `Asc + Saturn − Mars` |
| 5 | `Agriculture` | `agriculture` | 农耕点 | 第4宫 Agriculture, tillage | S | `Asc + Saturn − Venus` | 同昼 |
| 6 | `ChildrenTime` | `children_time` | 子嗣数时点 | 第5宫 Time and number of sexes | S | `Asc + Jupiter − Mars` | 同昼 |
| 7 | `FemaleOffspring` | `female_offspring` | 女嗣状况点 | 第5宫 Condition of females | S | `Asc + Venus − Moon` | 同昼 |
| 8 | `Servants` | `servants` | 奴仆点 | 第6宫 Slaves | S | `Asc + Moon − Mercury` | 同昼 |
| 9 | `MarriageMenHermes` | `marriage_men_hermes` | 男婚点（赫尔墨斯） | 第7宫 Marriage of men a/t Hermes | S | `Asc + Venus − Saturn` | 同昼 |
| 10 | `MarriageWomenValens` | `marriage_women_valens` | 女婚点（瓦伦斯） | 第7宫 Marriage of women (Valens) | S | `Asc + Mars − Moon` | 同昼 |
| 11 | `MarriageTime` | `marriage_time` | 婚时点 | 第7宫 Time of marriage (Hermes) | S | `Asc + Moon − Sun` | 同昼 |
| 12 | `Lawsuits` | `lawsuits` | 诉讼点 | 第7宫 Lawsuits | R | `Asc + Jupiter − Mars` | `Asc + Mars − Jupiter` |
| 13 | `MurderSickness` | `murder_sickness` | 病伤凶险点 | 第8宫 Place of murder and sickness | R | `Mercury + Mars − Saturn` | `Mercury + Saturn − Mars` |
| 14 | `Wisdom` | `wisdom` | 智慧点 | 第9宫 Understanding and wisdom | R | `Asc + Sun − Saturn` | `Asc + Saturn − Sun` |
| 15 | `Tradition` | `learning_tradition` | 传承学识点 | 第9宫 Traditions, knowledge of affairs | R | `Asc + Jupiter − Sun` | `Asc + Sun − Jupiter` |
| 16 | `Timidity` | `timidity` | 隐怯点 | 第9宫 Timidity and hiding | R | `Asc + Mercury − Moon` | `Asc + Moon − Mercury` |
| 17 | `SovereignVictory` | `sovereign_victory` | 王权征服点 | 第10宫 Sultan's victory, conquest | R | `Asc + Saturn − Sun` | `Asc + Sun − Saturn` |
| 18 | `Armies` | `armies` | 军旅点 | 第10宫 Armies and police | R | `Asc + Saturn − Mars` | `Asc + Mars − Saturn` |
| 19 | `Merchants` | `merchants` | 商旅点 | 第10宫 Merchants and their work | R | `Asc + Venus − Mercury` | `Asc + Mercury − Venus` |
| 20 | `Mothers` | `mothers` | 母亲点 | 第10宫 Mothers | R | `Asc + Moon − Venus` | `Asc + Venus − Moon` |
| 21 | `Hope` | `hope` | 希望点 | 第11宫 Hope | R | `Asc + Mercury − Jupiter` | `Asc + Jupiter − Mercury` |
| 22 | `Success` | `success` | 成就点 | 第11宫 Success | R | `Asc + Jupiter − Fortune` | `Asc + Fortune − Jupiter` |
| 23 | `Praise` | `praise` | 称誉点 | 第11宫 Praise and acceptation | R | `Asc + Venus − Jupiter` | `Asc + Jupiter − Venus` |
| 24 | `BadLuck` | `bad_luck` | 厄运点 | 第12宫 Bad luck | S | `Asc + Fortune − Spirit` | 同昼 |
| 25 | `Trickery` | `trickery` | 诡诈点 | 非星宫十类 Trickery and deceit | R | `Asc + Spirit − Mercury` | `Asc + Mercury − Spirit` |
| 26 | `NecessityWish` | `necessity_wish` | 急需愿望点 | 非星宫十类 Necessity and wish | S | `Asc + Mars − Saturn` | 同昼 |
| 27 | `DesireRealization` | `desire_realization` | 愿求实现点 | 非星宫十类 Realisation of needs and desires | S | `Asc + Mercury − Fortune` | 同昼 |

   特别说明：#6 子嗣数时点（S）与 #12 诉讼点（R）、#2 藏宝点（S）与 #19 商旅点（R）、#11 婚时点（S）与福点（R）、#24 厄运点（S）与 `BadLuck` 所对比的 R 类 Fort−Spirit 组合，都是原表中**同加减项但昼夜规则不同**的实例，已选入测试作天然对照。`Brothers` 采用 Al-Biruni 原表标注的 S（注 2 指出 Dorotheus 另有夜翻转传统，本表明确标注为 Al-Biruni 口径）。
3. **应用视图与只读 LAP（不改视觉）**：
   - `WesternTraditionalLotsViewModel{day_chart, summary, entries, entries_text}` 与 `make_western_traditional_lots_view_model(chart)`（失败前缀 `traditional lots view: `）；条目格式 `<中文名> <星座 度数°分′> <N>宫`（与 `hermetic_lots` 视图完全同风格），摘要 `<昼盘|夜盘> · 28 个传统阿拉伯点（比鲁尼 §476）`；
   - `WesternViewModel` 新增 `std::optional<WesternTraditionalLotsViewModel> traditional_lots`；`main.cpp` 在本命初始与输入重建时随 `custom_lot` 一并构建（失败打印 `传统阿拉伯点视图失败` 并留空）；只读 LAP 新增 `state.traditional_lots`（`传统阿拉伯点`）与 `state.traditional_lots_list`（`传统阿拉伯点列表`）。
4. **边界与未做项**：不实现 §477–§481 的燃烧/日光下条件替代分支、宫主星/宫头/交点/固定度数/朔望月主星操作数、卜卦/流年/农作物扩展 lots，不追求 97 项全表或 177 项全表；本批 28 项不进入相位或主限方向点枚举（后续可独立扩展）。

## 验证

1. `qizheng.western`（原测试内、末尾 `if (failures != 0)` 检查之前追加）：
   - 在独立构造的桩盘（Asc=100°、行星黄经 0/90/10/20/30/40/50…°、`GAST=0` 昼盘与 `GAST=180` 夜盘、等宫头）上，用测试内独立写出的 28×3 昼三元下标表与 12 项 S 标志（与实现分开书写）独立计算期望黄经，核对全部 28 项黄经、落宫与星座；
   - 手算精确锚点：昼/夜 `Life` 110°/90°、昼/夜 `Debt` 60°/140°、昼/夜 `MarriageTime` 均 190°（对照昼福点 190°、夜福点 10°）、非 Asc 起算 `MurderSickness` 昼 350°/夜 30°、`Success` 昼 310°/夜 70°；
   - 元数据（`id` 不重复、`sect_flip=false`、`name`/`source_ref` 非空、非法 `kind` 处理）与 `traditional_lot_formula` + `custom_lot` 交叉一致性；
   - 缺土星位置、太阳黄纬 NaN、宫头 NaN 均报错且带 `traditional lot` 上下文。
2. `qizheng.chart_jpl`（真实 DE440s 盘）：28 项黄经/落宫有效并与 `traditional_lot_formula`+`custom_lot` 一致；`day_chart` 与 `hermetic_lots` 一致；无条件恒等式 `MarriageTime` 昼盘等于福点、夜盘等于精神点。
3. `qizheng.app`：核对 `traditional_lots` 视图摘要、28 条文本、` · ` 拼接与 NaN 宫头报错前缀 `traditional lots view: `。
4. 真实 LAP 0.3 冒烟（适配 libliui `4f08b77d` / `libliui-agency/0.3` 后，北京经纬度 `--latitude 39.9 --longitude 116.4`）：
   - 白昼时刻（2025-01-10 UT 04:00 对应 JD）：摘要 `昼盘 · 28 个传统阿拉伯点（比鲁尼 §476）`，28 条 557 字符，首条 `生命点 水瓶 0°05′ 10宫`、第 12 条 `婚时点 处女 8°42′ 5宫`、末条 `愿求实现点 狮子 20°56′ 5宫`；
   - 黑夜时刻（2025-01-10 UT 16:00 对应 JD）：摘要 `夜盘 · 28 个传统阿拉伯点（比鲁尼 §476）`，28 条 554 字符，首条 `生命点 摩羯 10°26′ 3宫`、第 12 条 `婚时点 双鱼 1°31′ 5宫`、末条 `愿求实现点 金牛 21°16′ 8宫`；
   - 两轮 `lap stop` 后均无 `qizheng_app` 残留进程。
5. 构建、CTest、链接与差异检查：三套构建（`build`、`build-app`、`/home/wrz/jing/qizheng-build-app-warn` 严格告警 `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 严格串行 19/19、20/20、20/20（`qizheng.western` 2.15 秒、`qizheng.chart_jpl` 4.56 秒、`qizheng.app` 8.54 秒，warn 套 `qizheng.app` 8.53 秒）；文档相对链接 6829 个 0 缺失；`git diff --check` 通过。

## 参考

- Al-Biruni, *The Book of Instruction in the Elements of the Art of Astrology*, trans. R. Ramsay Wright, London: Luzac & Co., 1934, §476（转引 Abū Maʿshar 的 97 lots 表）；
- Skyscript 数字化说明与建议引用格式：https://www.skyscript.co.uk/albiruni_elements.html ；§476 公式转录核对页：https://www.skyscript.co.uk/alparts.html （仅核对数学公式事实，未复制其注释文字）；
- F. I. Haddad, D. Pingree, E. S. Kennedy, *Al-Bīrūnī’s Treatise on Astrological Lots*（公开研究论文，https://www.jphogendijk.nl/biruni/Haddad.pdf ，用于确认古典 lots 流派归属与变体差异背景）；
- 本仓库 [WESTERN.md](../WESTERN.md)、ADR-0159 与 ADR-0437。
