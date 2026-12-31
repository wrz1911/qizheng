# ADR-0559：四柱历法层桥接神煞与化曜输入 API

- 状态：已接受（2026-12-31）
- 实现状态（2026-12-31）：`include/qizheng/shensha.hpp`/`src/shensha.cpp`（`qizheng_core`）新增 `shensha_input` 与 `shensha_at`；`include/qizheng/huayao.hpp`/`src/huayao.cpp`（`qizheng_core`）新增 `huayao_input` 与 `huayao_at`；`app/src/view_model.hpp/.cpp` 的 `ChartViewModel` 新增四柱桥接摘要与文本字段及纯函数 `fill_pillars_bridge_fields`；`app/src/main.cpp` 在初始、重建与输入提交三处填充并新增只读 LAP `state.pillars_shensha_bridge`/`_list` 与 `state.pillars_huayao_bridge`/`_list`；`tests/shensha_test.cpp`、`tests/huayao_test.cpp` 与 `app/tests/app_test.cpp` 在原测试内新增断言（CTest 总数不变）；同步 `SIZHU.md`、`SHENSHA.md`、`HUAYAO.md`、`APP.md`、`LAP.md`、`README.md`、`AGENTS.md`；不改视觉、不改 `ShenshaInput`/`HuayaoInput` 字段布局、不进 `Chart`。
- 范围：上述头/源文件与文档；不修改 tyme4cpp、GoodStar 数据、生成器或许可声明。
- 关联：补齐 `docs/SHENSHA.md`、`docs/HUAYAO.md`、`docs/SIZHU.md` 记录的“神煞/化曜自动接入四柱历法层（当前 `ShenshaInput`/`HuayaoInput` 仍需显式字段）”缺口；承接 [ADR-0009](0009-huayao-and-nayin.md)、[ADR-0010](0010-shensha-tables-and-rules.md)、[ADR-0019](0019-four-pillars-and-solar-month.md) 与 [ADR-0020](0020-app-four-pillars-integration.md)。

## 背景

ADR-0019 已实现 `four_pillars` 历法层（立春换年、十二节换月、两种晚子时规则），ADR-0020 已在应用“时间/地点”面板接入“四柱用时”字段并把推算的年干、年支、节气月支与时支写入活动 `RuleInput`/`ChartRequest`。但在**领域层**，`ShenshaInput` 与 `HuayaoInput` 仍只接受显式字段，调用方必须手工拆 `FourPillars` 的 `year.stem`/`year.branch`/`month.branch`/`hour.branch` 填入；化曜还需要 `life_branch`（命宫地支），它不属于四柱，容易被误当成节气月支填成同一个支。本仓库 `SIZHU.md`/`SHENSHA.md`/`HUAYAO.md` 的“尚未实现”均记录了“神煞/化曜自动接入四柱历法层”这一缺口。

本里程碑遵循用户“视觉先不管，只做功能逻辑/视图模型/只读 LAP”的指示，在领域层提供显式、纯函数、可独立测试的四柱桥接 API，并在应用侧以只读视图字段与 LAP 状态暴露，不改页面、盘种或视觉。

## 公开口径调研（先于实现完成）

按项目全局工作方法，动手前先检索公开文献与同类起例资料，核对桥接边界，不复制任何代码或 GPL 表：

1. **立春换年、十二节换月，不以农历正月初一换年**：
   - 来源：[《千里命稿》](https://daizhige.org/%e6%98%93%e8%97%8f/%e6%9c%af%e6%95%b0/%e5%8d%83%e9%87%8c%e5%91%bd%e7%a8%bf.html#2) 推年/推月例五～例七（如癸卯年十二月二十日未时立春，申时生“不独癸卯年作甲辰年推……且须以甲辰年正月所遁干支排为月柱”；午时未交节则仍为癸卯年乙丑月）；以及[四柱推理形式化研究（华东师大公开 PDF）](http://jinrongdong.faculty.ecnu.cn/_upload/article/31/7a/6dedc51b48f08d87dce66e319dee/fe53d5f4-9336-4f4c-974c-a8b2d7d4fbd4.pdf)“确定年份干支时必须以农历的立春为一年之始……排月份干支时需严格以节为界限”。
   - 一句话结论：年柱以立春精确交节时刻为界（正月初一后未交立春仍属上年；腊月交立春后即为下一年），月柱地支以十二节为界，中气不换月。
   - 对应本项目现象：`four_pillars` 已满足该口径（ADR-0019），桥接必须直接取 `FourPillars::year` 与 `FourPillars::month.branch`（节气月支），不能误用农历年干支或农历月支。测试与真实 LAP 用 `2025-01-30T12:00:00`（2025 春节 1-29 之后、立春 2-3 22:10 之前）验证仍为甲辰年丑月。
2. **七政四余神煞与化曜以年柱（年干、年支）为主，不同于子平以日干起神煞**：
   - 来源：[《果老星宗入门图示》](https://ia601307.us.archive.org/16/items/20240117_20240117_1032/%E6%9E%9C%E8%80%81%E6%98%9F%E5%AE%97%E5%85%A5%E9%97%A8%E5%9B%BE%E7%A4%BA.pdf)（“禄以年干起，马以年支起”）；[《七政四余天星十干化曜破解》](https://xm.yi958.com/gsqm/213)（引吴师青“政余十干化曜起例系从年干变化”，以及“其法以年为主，年之干为禄，年之支为命……”）；对照[子平批八字步骤资料](https://m.btime.com/item/02tm0l3nl0ufkpjr9jlp1esp5gj#1)中“命带神煞：以日干、年支、月支、日支，或其他神煞表，分别取配神煞”。
   - 一句话结论：七政四余（果老/星学大成体系）的化曜、禄马与本项目 99 张神煞表按年干、年支、节气月支等起例，不应混入子平日干十神起例。
   - 对应本项目现象：本项目 `ShenshaInput`/`HuayaoInput` 字段正是 `year_stem`/`year_branch`/`month_branch`（无日干字段）。桥接只从 `pillars.year` 与 `pillars.month.branch` 取值，绝不使用 `day.stem` 或 `hour.stem`；日柱与时柱天干完全不影响结果。
3. **命宫地支与节气月支（月建）是两套独立坐标**：
   - 来源：公开七政体系资料（如[青江子七政四余天星择日体系](http://mp.weixin.qq.com/s?__biz=Mzg2NjU1MzY2Ng==&mid=2247487689&idx=1&sn=1cb221feb7eab980db26800c1b35f8d6)）明确指出“月建基本度只能用到年日干支度……命宫度……用的是中气，和交节的月建基本度不同……互不相干”，且七政命宫支本身只需地支即可查化曜表（部分流派另用五虎遁推命宫天干，但本项目 `HuayaoInput` 不需要命宫天干）。
   - 一句话结论：七政命宫支由出生时太阳宫与时刻（卯上起命等）推定，不等于交节月建；`HuayaoInput` 只需命宫地支 `life_branch`，不需命宫天干。
   - 对应本项目现象：`HuayaoInput::life_branch` 不能从 `FourPillars` 推出，也不能默认等于 `month.branch`。因此 `huayao_input`/`huayao_at` 把 `life_branch` 设计为**必填显式参数**并原样透传（只校验为合法地支），不引入五虎遁推命宫天干，也不擅自用月支代替。应用视图与 LAP 侧显式使用命盘 `chart.life.palace` 作为命宫支。

## 决定

1. **神煞桥接 API**（`shensha.hpp`/`shensha.cpp`，属 `qizheng_core`）：
   - `shensha_input(const FourPillars& pillars)` → `std::expected<ShenshaInput, std::string>`：映射 `year_stem = year.stem`、`year_branch = year.branch`、`month_branch = month.branch`（节气月支）、`hour_branch = hour.branch`。年柱经 `sixty_cycle_index` 校验枚举与阴阳配对，月支与时支校验 `< kEarthlyBranchCount`；失败返回带 `shensha bridge` 上下文的错误。
   - `shensha_at(const CivilDateTime& local_civil_time, FourPillarsOptions options = {})` → `std::expected<ShenshaResult, std::string>`：顺序执行 `four_pillars` → `shensha_input` → `shensha`；历法时间错误返回带 `shensha bridge four pillars` 前缀的错误。时间口径完全继承 `four_pillars`（年份 2..3000、立春换年、十二节换月、tyme4cpp 北京时间 UTC+8 节气、秒以下截断、拒绝闰秒与 NaN 秒、不做时区/夏令时/真太阳时换算）。
2. **化曜桥接 API**（`huayao.hpp`/`huayao.cpp`，属 `qizheng_core`）：
   - `huayao_input(const FourPillars& pillars, EarthlyBranch life_branch)` → `std::expected<HuayaoInput, std::string>`：映射 `year_stem`/`year_branch`/`month_branch` 同神煞，`life_branch` 取显式传入的命宫地支（原样保留，不用月支覆盖）；校验年柱六十甲子合法、月支与 `life_branch` 为合法地支，错误带 `huayao bridge` 上下文。
   - `huayao_at(const CivilDateTime& local_civil_time, EarthlyBranch life_branch, FourPillarsOptions options = {})` → `std::expected<HuayaoResult, std::string>`：顺序执行 `four_pillars` → `huayao_input` → `huayao`；错误带 `huayao bridge` 上下文。
3. **晚子时不变量**：`ShenshaInput` 只依赖年柱、节气月支与时支，`HuayaoInput` 只依赖年柱、节气月支与命宫支。23:00–23:59 内 `LateZiRule::NextDay` 与 `SameDay` 都只改日柱与时干，时支均为子，因此两种规则下 `shensha_at` 与 `huayao_at` 的结果完全相同（测试显式断言两规则算出的 `FourPillars.day` 不同而桥接结果逐字段相等）。
4. **结构与边界兼容**：`ShenshaInput`、`HuayaoInput`、`Chart`、`ChartRequest`、`ChartOptions` 的成员与顺序完全不变，既有聚合初始化与显式输入调用方零影响；不新增源文件（复用 `qizheng_core` 已有的 `shensha.cpp`、`huayao.cpp`、`four_pillars.cpp`），公共头只新增包含轻量的 `four_pillars.hpp`（其仅含 `ganzhi.hpp`/`time.hpp`），无循环依赖、不暴露 tyme 类型。桥接结果不进入 `Chart`；卦气 `guaqi()` 仍需显式昼夜与日月宫，不纳入本轮桥接。
5. **应用视图模型与只读 LAP**（不改视觉）：
   - `ChartViewModel` 新增 `pillars_shensha_summary`、`pillars_shensha_lines`（6 条 `std::vector<std::string>`）、`pillars_shensha_text`（` · ` 连接）与 `pillars_huayao_summary`、`pillars_huayao_lines`（5 条）、`pillars_huayao_text`。
   - 纯函数 `qizheng::app::fill_pillars_bridge_fields(ChartViewModel&, const std::optional<FourPillars>&)` 负责填充：神煞走 `shensha_input`+`shensha`；化曜走 `huayao_input`（`life_branch` 取 `view.chart.life.palace`）+`huayao`。`pillars` 为空（未启用四柱用时）或桥接失败时清空这六个字段；不改动既有按活动 `RuleInput` 填充的 `huayao_rows`/`shensha_tables` 等面板字段。
   - `main.cpp` 在初始建盘、`rebuild_view`、`apply_input` 三处统一调用（`apply_input` 直接按本次 `parsed->local_time_given` 与 `parsed->four_pillars` 判断，保证提交与清空立即生效）。
   - 格式：
     - 神煞摘要：`四柱神煞桥接 · <年柱>年 <月支>月 <时支>时 · 99 表`；6 行依次为 `桥接输入 年柱… 节气月支… 时支…`、`空亡 … · 孤虚 …`、`四煞 …`、`隔角 …`、十二长生前 6 支、后 6 支。
     - 化曜摘要：`四柱化曜桥接 · <年柱>年 <月支>月 · 命宫 <命宫支>`；5 行依次为 `桥接输入 年柱… 节气月支… 命宫支…` 与科甲、寿元、禄元、马元四规则。
   - 只读 LAP：`state.pillars_shensha_bridge`（`四柱神煞桥接`）/`state.pillars_shensha_bridge_list`（`四柱神煞桥接列表`）与 `state.pillars_huayao_bridge`（`四柱化曜桥接`）/`state.pillars_huayao_bridge_list`（`四柱化曜桥接列表`）。未启用四柱用时（含清空后保留显式规则时）四个状态均为空字符串，不拿显式柱冒充四柱历法层桥接结果。

## 验证

1. `qizheng.shensha`（`tests/shensha_test.cpp` 原测试内追加）：
   - 1893-12-26 08:30 桥接得 `癸巳` 年、`子` 节气月支、`辰` 时支，与显式 `ShenshaInput{Gui, Si, Zi, Chen}` 的 99 表、十二长生、隔角、四煞、空亡孤虚逐项一致；
   - 公开锚点 1984-02-10 00:30（甲子年丙寅月子时）：文昌巳、岁驾子、斗杓辰、空亡戌亥、孤虚辰巳；02:30（丑时）结果随之改变；
   - 2025-01-30（春节后立春前）仍甲辰年，`22:05`/`22:15` 立春前后分别为甲辰丑月/乙巳寅月；2025-02-20 雨水后仍寅月（中气不换月）；
   - 晚子时 `NextDay`/`SameDay` 日柱天干不同但神煞结果完全相等；
   - 甲丑阴阳不配、天干/地支枚举越界（年干、月支、时支）、年份 1/3001、2 月 30 日、小时 24、闰秒 60、负秒、NaN 秒全部报错且含 `shensha` 上下文。
2. `qizheng.huayao`（`tests/huayao_test.cpp` 原测试内追加）：
   - 1984-02-10 00:30 命宫申时 `huayao_at` 与显式 `HuayaoInput{Jia, Zi, Yin, Shen}` 完全相等；`huayao_input(pillars, Wu)` 保留 `life_branch=午` 而不被月支寅覆盖；
   - 甲年独立锚点：天禄火星、禄神木星·月孛双星、寿元纳音金星；
   - 命宫支独立性：同甲子寅月，命宫寅与命宫申的 `地纬`（`tables[17]`）和科甲（`rules[0]`）不同，而年干表 `天禄` 不变；
   - 立春前农历正月初二仍甲辰丑月；晚子时两规则结果相等；
   - 甲丑年、非法月支、非法 `life_branch`、年份 1/3001、2025-02-29（非闰年）、分 60、秒 60、NaN 秒全部报错且含 `huayao` 上下文。
3. `qizheng.app`（`app/tests/app_test.cpp` 原测试内追加）：
   - 默认 `ChartViewModel` 桥接字段为空；填入甲子年寅月子时四柱后摘要精确等于 `四柱神煞桥接 · 甲子年 寅月 子时 · 99 表`、`lines[0]` 与 `空亡 戌、亥` 匹配、化曜摘要含命盘命宫支、`寿元 金` 匹配，`text` 与逐行 ` · ` 拼接一致；
   - 改变 `chart.life.palace` 后化曜命宫支同步改变而节气月支仍为寅；既有 `huayao_rows[0]`/`shensha_tables[0]` 不被污染；
   - `std::nullopt` 与非法甲丑四柱均清空六个字段且不抛异常。
4. 真实 LAP 冒烟（`build-app/app/qizheng_app`，经 `libliui/scripts/lap` 启动、`act` 语义点击与 `input.inject` 键入/聚焦）：
   - 初始 `pillars_shensha_bridge`/`_list` 与 `pillars_huayao_bridge`/`_list` 四个状态均存在且为空，`four_pillars_active` 为 `false`；
   - 填入 `1984-02-10T00:30:00` 应用后：神煞摘要 `四柱神煞桥接 · 甲子年 寅月 子时 · 99 表`，化曜摘要 `四柱化曜桥接 · 甲子年 寅月 · 命宫 午`（默认示例盘命宫在午），列表分别 121 与 48 字符（含 `寿元 金`）；
   - 改填 `2025-02-03T22:15:00`（立春后）应用后：摘要变为 `四柱神煞桥接 · 乙巳年 寅月 亥时 · 99 表`；
   - 改填 `2025-01-30T12:00:00`（春节后立春前）应用后：摘要变为 `四柱神煞桥接 · 甲辰年 丑月 午时 · 99 表`，化曜摘要 `四柱化曜桥接 · 甲辰年 丑月 · 命宫 …`；
   - 清空四柱用时应用后：`four_pillars_active` 变回 `false`，四个桥接状态全部恢复为空字符串（不残留旧值），`input_error` 为空；`lap stop` 退出码 0，无 `qizheng_app` 残留进程。
5. 构建、CTest、链接与差异检查：三套构建（`build`、`build-app` 与 `/home/wrz/jing/qizheng-build-app-warn` 严格告警 `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 严格串行 19/19、20/20、20/20（`qizheng.shensha` 0.01 秒、`qizheng.huayao` 0.01 秒、`qizheng.chart_jpl` 4.56 秒、`qizheng.app` 8.53 秒，warn 套 `qizheng.app` 8.47 秒）；文档相对链接 6800 个 0 缺失；`git diff --check` 通过。

## 参考

- 本仓库 [SIZHU.md](../SIZHU.md)、[SHENSHA.md](../SHENSHA.md)、[HUAYAO.md](../HUAYAO.md)、[APP.md](../APP.md) 与 [LAP.md](../LAP.md)；
- [ADR-0009](0009-huayao-and-nayin.md)、[ADR-0010](0010-shensha-tables-and-rules.md)、[ADR-0019](0019-four-pillars-and-solar-month.md)、[ADR-0020](0020-app-four-pillars-integration.md)；
- 《千里命稿》推年推月例五～七（https://daizhige.org/ 公开文本）、《果老星宗入门图示》（公开 PDF）与《七政四余天星十干化曜破解》公开文章。
