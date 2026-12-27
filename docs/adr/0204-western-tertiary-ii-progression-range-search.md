# ADR-0204：西洋 T II/minor 推运相位范围搜索

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `TertiaryIIProgressionSearchOptions`、
  `TertiaryIIProgressionAspectEvent` 与
  `find_tertiary_ii_progression_aspects`；复用既有流年精确相位搜索与
  T II/minor 时间键；不修改 `Chart`、T I/次限/相位、盘种、应用界面、
  LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0175](0175-western-tertiary-progression-time-key.md) 的
  T I 时间键、[ADR-0189](0189-western-tertiary-progression-range-search.md)
  的三限相位范围搜索、[ADR-0203](0203-western-tertiary-ii-minor-progressions.md)
  的 T II/minor 时间键与推运盘，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 5 域“三限”的 T II
  相位范围搜索缺口
- 决定：在 T II/minor 时间键上新增单个推运星体对本命十曜的精确相位
  范围搜索；目标日期与推进时刻互转使用 T II/minor 时间键，搜索本身
  复用既有 `find_transit_aspects`

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 5 域已有 T I（1 天 =
1 月）与 T II/minor（1 月 = 1 年）时间键、T I 相位范围搜索以及次限/
三限/T II 推运盘，但缺少 T II/minor 相位范围搜索。公开资料把 T II
与 quaternary/minor 常作为“一个太阴月代表一年”的同组时间键；部分
资料另列出逆向 quaternary/minor 推运。月长可有朔望月、恒星月等变体，
年长可有回归年、恒星年等变体。

本仓库已在 ADR-0203 将月长与年长做成显式选项，并在 ADR-0189 建立了
T I 的搜索结构：先把目标范围映射为推进范围，按推进步长复用流年精确
搜索，再把推进根反算回目标日期与年龄。T II/minor 可沿用同一结构，
仅替换时间键与采样步长换算关系。

## 决定

1. 新增 `TertiaryIIProgressionSearchOptions`：
   - `sample_days` 默认 `10.0`，是目标日期采样步长；
   - `max_events` 默认 `1024`；
   - `progression` 复用 `TertiaryIIProgressionOptions`（默认
     `month_days = 29.530588`、`year_days = 365.2422`、
     `allow_converse = false`）；
   - `aspect_orbs` 传入精确相位搜索，默认只启用主要相位；次相位赋值后
     加入搜索，不按容许度截断事件。
2. 新增 `TertiaryIIProgressionAspectEvent`，保存目标 TDB、推进 TDB、
   年龄年数、推运体、本命体、相位类型、精确相位角、推进黄经、实际
   角距与 `orb_deg` 残差。
3. 新增 `find_tertiary_ii_progression_aspects`：
   - 先用 `tertiary_ii_progression_moment` 把目标起止 TDB 映射为推进
     TDB 范围；
   - 推进采样步长为
     `sample_days * progression.month_days / progression.year_days`，须为
     正且不超过 1.0 天；
   - 以该步长调用 `find_transit_aspects` 搜索单个推运星体对本命十曜的
     精确相位；
   - 对每个事件反算
     `age_years = (progressed - natal) / progression.month_days`、
     `target = natal + age_years * progression.year_days`；
   - 事件按目标日期升序，`orb_deg` 为根求解残差；目标早于本命是否
     允许由 `progression.allow_converse` 控制。
4. 只支持 `kBodyOrder` 十曜作为推运体；不搜索推运星体之间的相位、
   推运星体自身宫位/角度、应用三限盘/页面、T II 盘与角点接触、T II
   相位搜索之外的时间键变体、解释文本或地点/选项覆盖。
5. 输入/范围/选项/本命时刻/相位容许度/推运体非法、时间键错误、推进
   步长超过 1 天、provider 失败、事件数超过上限或结果非有限时返回
   错误；时间键错误保留 `T II progression` 上下文，流年搜索错误带
   `T II progression search:` 前缀。不修改 T I、次限、太阳弧、`Chart`、
   盘种、应用界面或 LAP。

## 依据

- T I 与 T II/quaternary/minor 的“一天/一年”“一月/一年”时间键及
  逆向推运说明参考
  [Astrological progression](https://en.wikipedia.org/wiki/Astrological_progression)；
- T II 使用朔望月代表一年的公开说明参考
  [AstroWiki: Tertiary Progression](https://www.astro.com/wiki/astrowiki-en/index.php?title=Tertiary_Progression)；
- 恒星月、恒星年与其他月长/年长变体参考
  [Progressions in Astrology](https://archive.org/download/ProgressionsInAstrology/Progressions%20in%20astrology.pdf)
  与
  [Considerations 关于推运的讨论](http://www.archive.org/download/considerations-21-1/considerations-11-4_text.pdf)；
  本仓库只按公开时间键关系与自身既有搜索架构实现，不复制表格、示例、
  数据或软件；
- T I 搜索范围映射与反算口径沿用
  [ADR-0189](0189-western-tertiary-progression-range-search.md)；T II
  时间键与默认常量沿用
  [ADR-0203](0203-western-tertiary-ii-minor-progressions.md) 与回归年
  `365.2422`。

## 验证

- `qizheng.western` 桩测试覆盖：
  - 默认 T II：桩太阳在本命后推进 `11.578947` 天与本命海王六合，目标
    为 `143.211514` 天、年龄 `0.392100` 年；核对事件目标/推进 TDB、
    年龄、黄经、角距与残差；
  - 启用半六合后同一时刻增加太阳对本命火星半六合，共两条；
  - 逆向：本命前太阳推进 `-8.421053` 天与本命金星六合，目标
    `-104.153828` 天、年龄 `-0.285164` 年；
  - 自定义 `month_days=30`、`year_days=360` 的目标/推进/年龄反算；
  - 范围倒置、非有限范围、零/过大采样步长、零事件上限、非法推运体、
    默认拒绝逆向、非有限本命时间/黄经、provider 失败、非法月长/年长与
    负次相位容许度的错误路径。
- `qizheng.chart_jpl` 用真实 DE440s 与北京 `Chart` 核对：
  - 本命后 1–3 年的默认 T II 搜索：事件非空、目标在范围内、按目标
    升序，逐事件核对年龄、推进 TDB、推进黄经、角距、精确角与残差；
  - 自定义 `month_days=30`、`year_days=360` 的 1–3 年范围同样核对；
  - 启用 `allow_converse` 后搜索本命前 3–1 年，逐事件核对负年龄、
    目标早于本命与同一时间键关系；
  - 范围倒置/非有限、零/过大采样、零事件上限、非法推运体、默认拒绝
    逆向、零月长/年长与 provider 失败。
- 三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
  本地 Markdown 链接无缺失，应用界面与截图未改动。

## 后果

- 第 5 域“三限”在 T I 搜索之外新增 T II/minor 相位搜索；仍为“部分”，
  因为 T II 盘与角点/宫位接触、T II 相位搜索之外的时间键变体、应用三限
  盘/页面与 T II 盘搜索尚未实现；25 域总体计数保持**完整 8、部分 17、
  缺 0**；
- 既有 T I 搜索、次限、推运盘、相位、`Chart`、应用界面与 29 条 LAP
  不受影响；
- T II 搜索结果与推运盘共用同一时间键；后续如需角点/宫位接触或页面，
  可在本接口上扩展，但不得把本实现宣称为完整的 T II/minor 推运体系。

## 来源与边界

本 ADR 只使用公开推运时间键概念、T II/minor 相位日期映射与本仓库既有
搜索/时间键架构。没有引入新的第三方星历、数据表、表格、示例或运行时
依赖；不声称与任何商业软件的 T II/minor 月长、日期舍入、事件排序、
页面或相位搜索一致。
