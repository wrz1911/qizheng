# 四柱与节气月

四柱（年、月、日、时柱）与节气月历法由领域层 `qizheng::four_pillars`
提供，公共声明见 [four_pillars.hpp](../include/qizheng/four_pillars.hpp)，
实现见 [four_pillars.cpp](../src/four_pillars.cpp)。设计决定见
[ADR-0019](adr/0019-four-pillars-and-solar-month.md)。

应用现已通过“时间/地点”面板的“四柱用时（北京时间口径）”字段接入本
API；留空时仍使用显式年柱/月支/时支。应用接入决定见
[ADR-0020](adr/0020-app-four-pillars-integration.md)，界面口径见
[APP.md](APP.md)。

农历日期换算另由 `qizheng::lunar_day_text` 提供，见下节与
[ADR-0147](adr/0147-qizheng-center-lunar-date.md)；它只做民用日期到
农历日期的转换，不参与四柱换柱。

## 输入与时间口径

- 输入为 `qizheng::CivilDateTime`，表示**不带时区**的民用日期时间；
  支持年份 2..3000。
- 本函数（`four_pillars`）本身不做时区、夏令时或真太阳时换算，输入视为
  用于四柱的地方民用时标签，节气按 tyme4cpp 北京时间（UTC+8）口径比较。
  需要显式处理非北京时区、夏令时或地方平/真太阳时时，请使用下节
  `four_pillars_for_epoch` / `four_pillars_from_zone_local` 系列 API（ADR-0572），
  不要在调用前自行把钟面改成真太阳时去对节气边界。
- 秒以下截断为整秒；`second` 必须是有限值且在 `[0, 60)` 内，闰秒不接受。
- 无效日期、非法月/时/分或其他历法错误以 `std::unexpected` 返回错误；
  公共函数不抛异常。

`tyme4cpp` 是仓库已有的 MIT 日历/纳音与章动依赖，公共头不暴露其类型；
本实现没有增加外部数据或新依赖。

## 年柱、月柱与节气月

- **年柱**以立春为界，不在公历 1 月 1 日或农历正月初一换年。
- **月柱**以十二节为界，分别从立春、惊蛰、清明、立夏、芒种、小暑、立秋、
  白露、寒露、立冬、大雪、小寒起寅、卯、辰、巳、午、未、申、酉、戌、亥、
  子、丑月；雨水、春分等中气不换月。月支即 `month.branch`，也就是
  `HuayaoInput`/`ShenshaInput` 所需的节气月支。
- 月柱天干按年干以五虎遁规则推出；年干、年支与月支的合法性由实现
  统一校验。

因此 `FourPillars::month` 直接给出节气月的干支；不需要再单独传入
`month_branch`。

## 日柱、时柱与晚子时

- 日柱按连续六十干支纪日；时支按两小时时段划分，23:00–00:59 为子时，
  01:00–02:59 为丑时，依此类推。
- 时干按日干以五鼠遁规则推出。
- 晚子时（23:00–23:59）有两种可选规则，由
  `FourPillarsOptions::late_zi` 选择：

| 规则 | 23:00–23:59 日柱 | 23:00–23:59 时干 | 说明 |
|---|---|---|---|
| `LateZiRule::NextDay`（默认） | 次日日柱 | 按次日日干起 | 子初换日；与 tyme4cpp 默认口径一致 |
| `LateZiRule::SameDay` | 当日日柱 | 按次日日干起 | 早晚子时；24:00 才换日柱 |

两种规则在 00:00 之后都使用新一天的日柱；差别只在 23:00–23:59 的子时。
`four_pillars` 的默认值是 `NextDay`。

## 公共 API

```cpp
#include "qizheng/four_pillars.hpp"

// 1893-12-26 08:30（地方民用时）：
// 癸巳年、甲子月、丁酉日、甲辰时。
const auto result =
    qizheng::four_pillars({1893, 12, 26, 8, 30, 0.0});
if (result) {
    const std::string year = qizheng::pillar_name(result->year);
    const std::string month = qizheng::pillar_name(result->month);
    const std::string day = qizheng::pillar_name(result->day);
    const std::string hour = qizheng::pillar_name(result->hour);
}

// 晚子时日柱按当日（早晚子时）：
const auto late_zi = qizheng::four_pillars(
    {2024, 2, 10, 23, 30, 0.0},
    qizheng::FourPillarsOptions{
        .late_zi = qizheng::LateZiRule::SameDay});
```

`FourPillars` 的四个字段均为 `Pillar{HeavenlyStem, EarthlyBranch}`；
`pillar_name` 返回“甲子”这类两字名称，任一枚举无效时返回空串。
解析成功后，年柱/月柱的干支与时柱地支可直接用于 `HuayaoInput` 与
`ShenshaInput`；两个输入结构本身仍保持纯显式字段（不直接调用历法层），
但领域层另提供四柱桥接 API（见 [ADR-0559](adr/0559-four-pillars-shensha-huayao-bridge.md)）：

- `shensha_input(const FourPillars&)` → `ShenshaInput`（年柱、节气月支、
  时支）；`shensha_at(civil, options = {})` 一步完成 `four_pillars` →
  `shensha_input` → `shensha`；
- `huayao_input(const FourPillars&, EarthlyBranch life_branch)` →
  `HuayaoInput`（`life_branch` 命宫支不属于四柱，必须显式传入，不用月支
  代替）；`huayao_at(civil, life_branch, options = {})` 一步完成
  `four_pillars` → `huayao_input` → `huayao`。

两者沿用 `four_pillars` 的全部时间口径与 2..3000 年范围；神煞与化曜均只用
年柱干支、节气月支及各自的时支/命宫支，因此晚子时 `LateZiRule` 不影响桥接
结果。应用侧在“四柱用时”启用时以命盘命宫支填充只读桥接视图字段与 LAP
`state.pillars_shensha_bridge(+_list)`、`state.pillars_huayao_bridge(+_list)`。

## 时区、夏令时与地方太阳时时间基准（ADR-0572）

公开口径（[维基百科「八字」换算方法](https://zh.wikipedia.org/wiki/%E5%85%AB%E5%AD%97)
与 Fan Yafu 历法规则论文 <https://doi.org/10.5281/zenodo.24090180>）指出“四柱不是用
同一把尺量出来的”：**立春与十二节是全球同一绝对瞬间**，先把钟面改成真太阳时再去
对节气会把年/月柱推错；而时辰由出生地时间基准决定。因此本层把四柱拆成两个独立
判定基准：

- **年柱与月柱**：恒取目标绝对瞬间对应的东八区（UTC+8）民用时刻，对 tyme4cpp 东八区
  节气表判定，全球同一时刻换年月柱，绝不按经度或真太阳时平移节气边界。
- **日柱与时柱**：按 `FourPillarsTimeBasis` 选择的基准民用日期时间（截断整秒）与
  `FourPillarsOptions::late_zi`（`NextDay` 23 点换日 / `SameDay` 0 点换日、时干按次日起）
  判定：
  - `BeijingStandard`：北京时间 UTC+8（与既有 `four_pillars` 逐柱完全一致）；
  - `LocalZoneCivil`：指定 IANA 时区的当地法定民用时（含 TZif 历史夏令时/DST）；
  - `LocalMeanSolar`：地方平太阳时（`UT1 + longitude_deg × 240 秒`）；
  - `ApparentSolar`：地方真太阳时（地方平太阳时 + 均时差，均时差取太阳视黄经
    `tyme::util::ShouXingUtil::sa_lon` + IAU 2006/2000B 恒星时计算）。

公共函数（均在 `qizheng_core`，错误前缀 `four-pillars time basis` / `four-pillars zone local`）：

- `four_pillars_for_epoch(jd_tdb, basis, longitude_deg = 120.0, options = {})`：计算非时区
  句柄的三种基准（传 `LocalZoneCivil` 报错）；
- `four_pillars_for_epoch_in_zone(jd_tdb, zone, basis = LocalZoneCivil, ...)`：传入已加载的
  `IanaTimeZone` 句柄计算全部四种基准；
- `four_pillars_from_zone_local(zone, local_civil_time, basis = ApparentSolar, longitude_deg = 120.0, dst_options = {}, options = {})`：
  由 IANA 时区当地出生钟表时间与 DST 消歧选项（`Earlier`/`Later`/`ShiftForward`，默认拒绝
  歧义与缺口），经 ADR-0571 `iana_local_to_astro_time` 求出唯一绝对瞬间，返回
  `ZoneLocalFourPillars{four_pillars, astro}`——其中 `astro.jd_tdb` 可直接用于星历建盘，
  `four_pillars` 即同一瞬间在选定基准下的四柱，从而在领域层打通了星盘时刻与四柱用时。

返回 `FourPillarsAtEpoch` 还包含 `utc_civil`（1972 前为 UT1 近似基准，不冒充精确 UTC）、
`beijing_civil`、`pillar_civil`、`offset_seconds_from_utc`、`daylight_saving` 与
`equation_of_time_seconds` 回显。应用侧新增只读对照视图 `make_four_pillars_basis_view_model`
及只读 LAP `state.four_pillars_basis`/`_list`，由启动参数 `--pillar-basis`、`--pillar-zone`、
`--pillar-late-zi` 控制（默认 `beijing`/`Asia/Shanghai`/`next-day`；太阳时经度取 `--longitude`），
详见 [ADR-0572](adr/0572-four-pillars-time-zone-and-solar-time-basis.md)。

## 通用节气精确时刻与节气区间查询（ADR-0573）

`include/qizheng/solar_terms.hpp`（`qizheng_core`，与 `four_pillars` 并列）按国家标准
GB/T 33661-2017 的定气法定义（24 个太阳地心视黄经为 15° 整数倍的时刻）与香港天文台
公开节气表提供独立的节气查询 API：

- `SolarTermKind`：24 项按公历年内顺序排列（`XiaoHan` 小寒 285° 至 `DongZhi` 冬至 270°，
  立春 `LiChun` 为 315°、春分 `ChunFen` 为 0°）；
- 元数据函数：`solar_term_name`（中文名）、`solar_term_longitude_deg`（目标视黄经）、
  `solar_term_is_jie`（是否十二“节”之一，与十二“中气”区分；注意英文资料常把中气称
  `major solar terms`）、`solar_term_jie_month_branch`（十二节对应月支，立春寅……小寒丑）；
- `solar_term_moment(provider, year, kind)` / `year_solar_terms(provider, year)`：用
  `provider.apparent_geocentric_ecliptic(Body::Sun, jd_tdb)`（日期真黄道地心视黄经，与
  星盘太阳同源）在公历近似日期 ±6 天单调窗口内二分/割线保护求根，公开年份范围
  1583..3000（实际受 provider 星历年代覆盖限制，超出报错）；`year_solar_terms` 按
  小寒→冬至顺序返回严格递增的 24 项；
- `solar_term_interval_at(provider, jd_tdb)`：返回左闭右开区间内的 `previous_term`/
  `next_term`（含中气）、`previous_jie`/`next_jie`（十二节）、当前 `jie_month_branch`
  与间隔天数；正确处理小寒前（上一节大雪、上一中气冬至）与冬至后（下一节/下一气均为
  次年小寒）跨年边界。

真实 DE440s 下 2025 年 24 节气最大黄经残差约 `7.33e-10` 度，立春/春分/冬至北京时间分别
为 `2025-02-03 22:10:28`、`2025-03-20 17:01:28`、`2025-12-21 23:03:05`，与 NAOJ、香港
天文台官方公布的分钟级时刻一致。应用新增 `make_solar_terms_view_model` 与只读 LAP
`state.solar_terms`/`state.solar_terms_list`（显示时区由 `--solar-term-zone` 指定，默认
`Asia/Shanghai`），见 [ADR-0573](adr/0573-solar-term-moments-and-intervals.md)。

## 八字大运起运折算与干支序列（ADR-0574）

`include/qizheng/dayun.hpp`（`qizheng_core`，与七政“大限” `limit.hpp` 完全不同体系）
按《三命通会·论大运》公版规则（[维基文库](https://zh.wikisource.org/wiki/%E6%AC%BD%E5%AE%9A%E5%8F%A4%E4%BB%8A%E5%9C%96%E6%9B%B8%E9%9B%86%E6%88%90/%E5%8D%9A%E7%89%A9%E5%BD%99%E7%B7%A8/%E8%97%9D%E8%A1%93%E5%85%B8/%E7%AC%AC598%E5%8D%B7)）
提供八字大运计算：

- 顺逆：年干甲丙戊庚壬为阳、乙丁己辛癸为阴；阳男阴女顺行、阴男阳女逆行
  （`forward = (yang_stem == (gender == Male))`，性别显式输入）；
- 数节论节不论气：顺行取出生之后最近的未来十二“节” `next_jie`，逆行取不晚于出生的
  上一“节” `previous_jie`（精确交接时刻取自 ADR-0573 `solar_term_interval_at`，
  跳过中气）；
- 三日一岁折算：`folded_years = interval_days / 3.0`；按 1 折算岁 = 360 折算日、
  1 折算月 = 30 折算日拆分（`interval_days × 120` 折算日，对应三日一岁、一日四月、
  一时辰十日），同时返回精确的岁/月/日整数拆分（月 0..11、日 0..29）与小数折算日余量；
- 六十甲子序列：从月柱六十甲子序起，顺行取 `m_idx + k`、逆行取 `m_idx - k`（模 60），
  第 `k` 步（1 起）起止折算岁为 `folded_years + 10*(k-1)` 至 `+10`；
- 交运日期比例映射（显式参数）：`start_jd_tdb`/`end_jd_tdb` 按
  `jd_birth_tdb + age_years * year_days`（默认 `year_days = 365.2422` 可覆盖）线性映射，
  与古法农历闰月退补日期明确区分，不混同。

接口：`dayun(provider, jd_birth_tdb, year_stem, month_pillar, gender, step_count = 8, year_days = 365.2422)`，
与 `four_pillars_from_zone_local`（由当地出生钟表时间求同一瞬间 `astro.jd_tdb` 与基准四柱）
可直接串联。应用新增 `make_dayun_view_model`（选项 `DayunViewOptions`）与只读 LAP
`state.dayun`/`state.dayun_list`（大运四柱基准跟随 `--pillar-basis` 等参数，性别与年长由
`--dayun-gender`、`--dayun-year-days`、`--dayun-steps` 指定），见
[ADR-0574](adr/0574-dayun-onset-and-cycles.md)。

## 十神与地支本气/藏干查询（ADR-0577）

`include/qizheng/ten_gods.hpp`（`qizheng_core`）提供以日干为中心的生克阴阳十神与地支
藏干/本气查询：

- 十神：同我同阴阳比肩、异阴阳劫财；我生同阴阳食神、异阴阳伤官；我克同阴阳偏财、
  异阴阳正财；克我同阴阳七杀（偏官）、异阴阳正官；生我同阴阳偏印（枭神）、异阴阳正印。
  接口 `ten_god_for_stems(day_master, target)` 复用 `wuxing_generates`/`wuxing_overcomes`
  判定，名称由 `ten_god_name` 给出；
- 地支本气与本气十神：`earthly_branch_main_qi_stem` 给出各派一致的主气干（子癸、丑己、
  寅甲、卯乙、辰戊、巳丙、午丁、未己、申庚、酉辛、戌戊、亥壬）；`earthly_branch_ten_god`
  按**本气天干**求地支十神（如甲日主见子藏癸为正印、见亥藏壬为偏印，不可直接拿地支阴阳
  支性当本气干阴阳）；
- 藏干集合：`earthly_branch_hidden_stems` 采用《渊海子平》通行歌诀（“子宫癸水在其中，
  丑宫辛癸己土同……”）逐字对应的天干集合，首项恒为本气、其余按天干稳定序排列（不赋予
  未统一的中/余气权重，不混入《三命通会》人元司事异文）；`earthly_branch_hidden_ten_gods`
  返回对应十神列表；
- 四柱汇总：`four_pillars_ten_gods(pillars)` 以 `pillars.day.stem` 为日主求年月时干十神
  与四柱地支本气十神。

应用提供 `make_ten_gods_view_model(pillars)`（固定 20 条：4 天干 + 4 地支本气 + 12 藏干）
与只读 LAP `state.ten_gods`/`state.ten_gods_list`（自动采用 `--pillar-basis` 对应的基准四柱，
干支十神条目用括号格式不含列表分隔符 ` · `），见
[ADR-0577](adr/0577-four-pillars-ten-gods-and-hidden-stems.md)。

## 干支关系与纳音专名（ADR-0578）

`include/qizheng/ganzhi_relations.hpp`（`qizheng_core`）提供基础干支配对关系与纳音名称：

- 纳音：在既有 `nayin_element`（纳音五行）之外提供 `nayin_name`（现代通行名，如路旁土、白蜡金、
  泉中水、沙中金、佛灯火、沙中土）与 `nayin_sanming_name`（《三命通会》原书字形，如路傍土、白镴金、
  井泉水、砂中金、覆灯火、砂中土）；非六十甲子合法配对返回空串；
- 配对关系：天干五合 `heavenly_stem_combine_partner`、地支六合 `earthly_branch_liu_he_partner`、
  六冲 `earthly_branch_clash_partner`、六害 `earthly_branch_harm_partner`（子未、丑午、寅巳、卯辰、
  申亥、酉戌）；
- 三合与三会：`SanHeGroup`（水/火/金/木四局）与 `SanHuiGroup`（北水/东木/南火/西金四方）提供局名、
  五行、三支成员与单支所属局查询；不判半合强弱；
- 相刑：`branches_punish` 做无方向相刑判定（寅巳申互刑、丑戌未互刑、子卯相刑、辰午酉亥自刑），
  不贴《三命通会》正文与引注互异的“恃势/无恩”名；`branch_relations`/`branch_relation_labels`
  汇总两关系标签。

应用 `make_ganzhi_relations_view_model` 与只读 LAP `state.ganzhi_relations`/`_list` 复用
`--pillar-basis` 基准四柱给出四柱纳音与柱间六对地支关系（见
[ADR-0578](adr/0578-ganzhi-relations-and-nayin-names.md)）。

## 干支五行阴阳与十干十二长生（ADR-0580）

`include/qizheng/ganzhi_nature.hpp`（`qizheng_core`）补齐干支基础属性与按天干起的十二长生：

- 基础属性：`heavenly_stem_is_yang`、`earthly_branch_wuxing`（寅卯木、巳午火、申酉金、亥子水、
  辰戌丑未土）、`earthly_branch_is_yang`（子寅辰午申戌阳、丑卯巳未酉亥阴）。注意地支本身的
  阴阳（如午阳火支）与本气藏干阴阳（午藏丁阴干）不同：地支十神按本气干算，支自身属性用本接口；
- 十干十二长生（复用 `LongLifeStage` 枚举；与 `shensha.long_life` 神煞纳音长生数组不同）提供
  `LongLifeRule` 两种公开口径：
  - `YinYangSeparate`（默认，阳生阴死、阳顺阴逆，《三命通会》口径）：甲亥、乙午、丙戊寅、
    丁己酉、庚巳、辛子、壬申、癸卯起长生，阳顺阴逆（此口径下十干临官恰均在本干禄位）；
  - `WuXingShared`（五行四长生、阴阳同生顺行，《滴天髓》任氏口径）：木甲乙同生亥、火土丙丁戊己
    同生寅、金庚辛同生巳、水壬癸同生申，全部顺行。
- 查询接口：`long_life_start_branch`、`stem_long_life_stage_at`（干在支之阶段）、
  `stem_long_life_stage_branch`（阶段所在支，互逆）、`stem_long_life_table` 与
  `four_pillars_day_master_longevity`（日主坐年/月/日/时支四阶段）。

应用 `make_stem_longevity_view_model` 与只读 LAP `state.stem_longevity`/`_list` 复用
`--pillar-basis` 基准四柱，规则由 `--long-life-rule yin-yang|wuxing` 指定（见
[ADR-0580](adr/0580-ganzhi-nature-and-stem-longevity.md)）。

## 子平四柱神煞（ADR-0584）

与 `shensha.hpp` 的七政四余 99 神煞表（`ShenshaInput` 只有年干/年支/月支/时支、按宫位序列查表）不同，子平神煞按日干/年干、节气月支、三合局参考支或年支三会方查干支配对。领域接口位于 `include/qizheng/ziping_shensha.hpp`（`qizheng_core`）：

- **基础查询函数**：`tian_yi_branches`（`BranchTargets` 最多 2 支，支持 `TianYiVariant` 经典甲戊庚/兼牛羊与 `TianYiDayNight` 通查/昼贵/夜贵）、`wenchang_branch`、`lu_shen_branch`、`yuede_stem`、`tiande_point`（`TiandePoint::is_stem` 标明查天干还是地支，规则 `TiandeRule` 区分渊海申亥寅巳与考原墓库）、三合系 6 神煞（`yima_branch` 驿马、`xianchi_branch` 咸池、`huagai_branch` 华盖、`jiangxing_branch` 将星、`jiesha_branch` 劫煞、`wangshen_branch` 亡神，均显式接收参考支）、年支系 4 神煞（`hongluan_branch` 红鸾、`tianxi_branch` 天喜、`guchen_branch` 孤辰、`guasu_branch` 寡宿，按三会方前/后一辰）。
- **四柱汇总报告**：`ziping_shensha_report(pillars, options)` 返回 `ZipingShenshaReport`：每个神煞的目标位置与 4 位命中掩码（`kShenshaHitYear/Month/Day/Hour`，`shensha_hit_labels` 转为“年、月”文字，无命中为“无”）。地支神煞查四支、月德查四干、天德按 `is_stem` 自动查四干或四支。三合系命中掩码按 `options.sanhe_ref_by_day_branch`（默认 `false` 传统年支起，`true` 今法日支起）计算，同时报告附带 `year_ref_*` 与 `day_ref_*` 两套目标支供对照。所有结果只做位置事实，不做吉凶断语。
- **应用与只读 LAP**：视图 `make_ziping_shensha_view_model`（固定 16 条）复用 `--pillar-basis` 基准四柱；参数 `--shensha-tianyi-rule classic|jian`、`--shensha-tianyi-daynight both|day|night`、`--shensha-tiande-rule yuanhai|kaoyuan`、`--shensha-ref year|day`；只读 LAP `state.ziping_shensha`/`_list`。详见 [ADR-0584](adr/0584-ziping-shensha-separate-from-qizheng-99-tables.md)。

## 天干通根与藏干透出（ADR-0585）

基于 ADR-0577 的《渊海子平》藏干集合，提供纯集合事实的通根与透出结构（不做强弱分数或取格断语，避免《子平真诠》原注与徐乐吾评注在阴长生/根轻重上的异文）：

- **通根三客观布尔量**（`stem_root_in_branch(stem, branch)` → `StemRootStatus`）：`exact_stem_root`（藏干含字面同一干）、`main_qi_root`（首项本气同五行）、`same_wuxing_root`（藏干含任意同五行干，对应《子平真诠》“以实际藏干论，戌中无藏木则乙逢戌不作此论”）与 `matching_hidden_stems`（具体提供根的藏干列表）。逻辑恒有：本干字根 ⊆ 同五行根、本气根 ⊆ 同五行根。
- **四柱汇总**：`four_pillars_roots_and_exposure(pillars)` 返回 `FourPillarsRootsExposure`：`stems[0..3]` 为年/月/日/时四干各自在四支的 `PillarStemRoots`（含三类根的柱位掩码）；`branches[0..3]` 为四支藏干 `HiddenStemExposureItem` 列表（含是否本气 `is_main_qi`、相对日主十神 `ten_god`、字面透出掩码 `exposed_mask` 与排除本柱自身天干的 `other_pillars_exposed_mask`）。
- **应用与只读 LAP**：`make_stem_roots_exposure_view_model` 固定输出 8 条（前 4 条四干通根、后 4 条四支藏干透出），复用 `--pillar-basis` 基准四柱填充；只读 LAP `state.stem_roots_exposure`/`_list`。见 [ADR-0585](adr/0585-stem-roots-and-hidden-stem-exposure.md)。

## 年份边界

`qizheng::time` 的 `CivilDateTime` 支持 1..3000；四柱 API 的公开年份
范围为 `kFourPillarsMinYear = 2` 到 `kFourPillarsMaxYear = 3000`。
限制原因：tyme4cpp 在公元 1 年 1 月 1–8 日会因内部太阳年 0 报错；
公元 1 年 1 月 9 日以后底层可以运行，但为避免只支持部分年份，本 API
不从公元 1 年开始作承诺。若后续需要支持公元 1 年，应先扩展 tyme4cpp
的历法边界或在四柱层补特例。

## 应用接入

应用的“时间/地点”面板含有“四柱用时（北京时间口径）”字段；启用后，
`four_pillars` 的年柱、节气月支与时柱驱动七政的活动年/月/时柱，页头显示
完整四柱。清空四柱用时并应用后，派生的年/月/时柱保留为显式输入。星盘
UTC/UT1 时刻仍是独立字段，不会被四柱用时换算。具体交互、快捷键锁定与
验证见 [APP.md](APP.md) 与 [ADR-0020](adr/0020-app-four-pillars-integration.md)。

## 农历日期

`include/qizheng/lunar.hpp` 与 `src/lunar.cpp` 提供：

```cpp
[[nodiscard]] std::optional<std::string>
lunar_day_text(const CivilDateTime& civil) noexcept;

[[nodiscard]] std::optional<std::string>
lunar_month_day_text(const CivilDateTime& civil) noexcept;

[[nodiscard]] std::optional<int>
lunar_month_number(const CivilDateTime& civil) noexcept;
```

它只使用民用日期的年、月、日，按 tyme4cpp 的 `SolarTime` →
`LunarDay` 返回“农历乙巳年十月初二”“农历癸卯年闰二月初一”等文本；
支持 2..3000 年，非法日期或转换失败返回空值且不抛异常。函数不做
时区、夏令时、真太阳时或 UTC/UT1 换算，日界由调用方给出的民用日期
决定。应用以星盘时刻的 UT1 民用日期作为该日期，在七政中心提示末尾
显示 UT1 日期时间与农历日期；以本机本地当前日期显示今日行、当前虚岁
与中心提示当前块（ADR-0151、ADR-0152）。`lunar_month_day_text` 返回
同一民用日期的农历月名加日名，不含“农历”和年，如“十一月十八”
“十二月廿三”“闰二月初一”；范围与非法日期口径同 `lunar_day_text`，
供中心提示当前块显示农历月日（ADR-0154）。
`lunar_month_number` 返回同一民用日期的农历月数字（1..12，闰月按同月
数字处理）；当前虚岁月限另由本机当前农历月与出生农历月计算，见
[ADR-0148](adr/0148-qizheng-month-limit.md)。口径见
[ADR-0147](adr/0147-qizheng-center-lunar-date.md)。

## 验证

`qizheng.four_pillars` 测试覆盖：

- 公开命例：1893-12-26 08:30 的癸巳、甲子、丁酉、甲辰；
- 2025 立春（北京时间 22:10）前后的年柱/月柱变化：
  22:05 为甲辰年丁丑月，22:15 为乙巳年戊寅月；
- 2025 惊蛰（北京时间约 16:07）前后的月柱变化：
  16:05 仍为戊寅月，16:10 为乙巳年己卯月；
- 2025-02-20 已过雨水但未到惊蛰，仍为戊寅月；
- 2025-08-01 12:00 的完整四柱，以及以 JDN 公式独立核对的连续 60 天
  日柱/午时柱；
- 晚子时 `NextDay`/`SameDay` 两规则、秒以下截断、合法年份边界和非法
  日期、非法时分秒、闰秒、非有限秒的拒绝；
- 测试用 1893 年丁酉日独立校验干支日公式的历元常数。
- 农历日期：2025-11-21（含 23:59:59）为“农历乙巳年十月初二”，
  2025-01-28/2025-01-29 分别为甲辰年十二月廿九与乙巳年正月初一，
  2024-02-10 为甲辰年正月初一，2023-03-22 为癸卯年闰二月初一；
  1 年、13 月、2 月 30 日、0 日返回空值；2 年和 3000 年边界可转换。
- 农历月日：2025-11-21→“十月初二”、2025-01-28→“十二月廿九”、
  2025-01-29→“正月初一”、2024-02-10→“正月初一”、
  2023-03-22→“闰二月初一”、2026-02-10→“十二月廿三”、
  2026-12-26→“十一月十八”；非法日期返回空值。
- 农历月数字：2025-11-21→10、2023-03-22（闰二月）→2、
  2026-12-26→11；非法日期返回空值。

独立参考：

- 毛泽东出生时间 1893-12-26 08:30（辰时）：
  [韶山市人民政府](http://shaoshan.gov.cn/11679/11548/content_763642.html)；
- 四柱“癸巳年、甲子月、丁酉日、甲辰时”：
  [《一篇读罢头飞雪重读毛泽东》节选](http://newbooks.lib.pku.edu.cn/bookdetail.jsp?bookid=559527)；
- 2025 立春 2 月 3 日 22:10（北京时间）：
  [央视网](https://tv.cctv.cn/2025/02/02/VIDEsGqAejmQJxprTeOVGCtX250202.shtml)；
- 2025 惊蛰 3 月 5 日 16:07（北京时间）：
  [央视网](https://tv.cctv.com/2025/03/05/VIDEV1paFc7Yxu3EwGb6T239250305.shtml)。

节气实现的精度与验证记录见 [tyme4cpp](https://github.com/wrz1911/tyme4cpp)
的 `docs/REGRESSION-TEST-REPORT.md`；本仓库没有修改该库，只按私有依赖
调用其历法/四柱接口。

## 尚未实现

- 城市经纬度库与随附时区数据库；应用输入面板中的 IANA 时区选择器与直接
  以当地民用时间输入并联动改盘（非北京时区节气瞬时判定、夏令时/IANA 时区与
  地方平/真太阳时基准的领域 API、由当地民用时一次求建盘 `jd_tdb` 与四柱的
  `four_pillars_from_zone_local` 以及按星盘同刻的只读 LAP 对照已由 ADR-0571
  与 [ADR-0572](adr/0572-four-pillars-time-zone-and-solar-time-basis.md)
  提供；面板原“四柱用时”字段仍保持 ADR-0020 的北京时口径不变）。
- 流年等其他历法功能，以及大运古法交运日期的“实历累加 + 农历闰月退补”
  公历映射；八字大运的顺逆数节、三日一岁折算与六十甲子干支序列已由
  [ADR-0574](adr/0574-dayun-onset-and-cycles.md) 提供（见下节）。
- 公元 1 年的时间边界；见“年份边界”。
