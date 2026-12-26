# ADR-0189：西洋三限推运相位范围搜索（T I）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：新增
  `TertiaryProgressionSearchOptions`、
  `TertiaryProgressionAspectEvent` 与
  `find_tertiary_progression_aspects`；复用 T I 时间键与既有流年精确
  相位搜索；不修改 `Chart`、既有相位表、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`、
  [ADR-0175](0175-western-tertiary-progression-time-key.md)、
  [ADR-0068](0068-western-progression-range-search.md)、
  [ADR-0050](0050-western-transit-range-search.md)；不引入星历、依赖、
  数据文件、盘种结构或 UI 选择器
- 承接：[ADR-0175](0175-western-tertiary-progression-time-key.md)（T I
  时间键）、[ADR-0068](0068-western-progression-range-search.md)（次限
  相位范围搜索）与 [ADR-0050](0050-western-transit-range-search.md)
  （流年精确相位搜索）
- 决定：在 T I 时间键上实现精确相位范围搜索，复用流年相位引擎与
  `find_progression_aspects` 的搜索口径；只做相位搜索，不做三限盘、
  页面或 T II/minor 推运

## 背景

[ADR-0175](0175-western-tertiary-progression-time-key.md) 已交付三限推运
（T I，“一天代表一月”）时间键，但缺口表仍列“无三限相位范围搜索”。
次限推运已有 [ADR-0068](0068-western-progression-range-search.md)：
把目标日期区间按推运率映射为推进星历区间，沿用
`find_transit_aspects` 求精确相位，再把事件反算回目标日期。

T I 的时间键为 `age_months = (target − natal) / month_days`、
`progressed = natal + age_months × days_per_month`，默认
`month_days = 27.321582`、`days_per_month = 1.0`，支持覆盖月长/推进率与
逆向推运。搜索可按同样的线性关系构造：把目标区间映射为推进 TDB 区间，
以换算后的推进步长复用流年精确相位搜索，再反算
`age_months = (progressed − natal) / days_per_month` 与
`target = natal + age_months × month_days`。

## 决定

1. 新增 `TertiaryProgressionSearchOptions`：`sample_days`（目标日期采样
   步长，默认 10.0）、`max_events`（默认 1024）、
   `TertiaryProgressionOptions progression`（复用 T I 时间键与
   `allow_converse`）与 `AspectOrbs aspect_orbs`（默认只启用主相位）。
2. 新增 `TertiaryProgressionAspectEvent`：目标 TDB、推进 TDB、年龄月数、
   推运体、本命体、相位类型、精确相位角、推运黄经、实际角距与
   `orb_deg` 残差。
3. 新增 `find_tertiary_progression_aspects(provider, natal,
   progressed_body, start_jd_tdb, end_jd_tdb, options)`：
   - 校验范围有限且不倒置、`sample_days` 正有限、
     `max_events` 正、`aspect_orbs` 合法、推运体属于 `kBodyOrder` 的
     十曜、本命 TDB 有限；
   - 用 `tertiary_progression_moment` 把目标起止 TDB 映射为推进 TDB
     范围；目标早于本命时的允许与否由
     `options.progression.allow_converse` 控制；
   - 推进步长为
     `sample_days × days_per_month / month_days`，必须为正有限且不超过
     1.0 天；以该步长调用
     `find_transit_aspects(provider, natal, progressed_body, ...)`；
   - 对每个推进事件按同一 T I 时间键反算
     `age_months = (progressed − natal) / days_per_month` 与
     `target = natal + age_months × month_days`；事件按目标日期升序，
     字段与次限相位事件对应但年龄以月计；
   - 只支持单个 `kBodyOrder` 十曜推运体；不按容许度截断，不计算推运
     星体之间相位、推运星体自身宫位/角度、主限或太阳弧。
4. 相位匹配复用既有 `find_transit_aspects` 与 `AspectOrbs`：默认五项
   主相位，六个次相位字段显式赋值时按其启用集合参与。
5. 错误覆盖：范围非有限或倒置、采样步长非正/非有限、推进步长非法或
   超过 1 天、`max_events=0`、非法推运体、非有限本命时刻、非法 T I
   选项、默认拒绝逆向、provider 失败与结果非有限；范围、采样步长、
   事件上限、推运体、本命时刻、推进步长与结果非有限的错误带
   `tertiary progression search` 上下文，底层流年搜索失败带
   `tertiary progression search:` 前缀；`aspect_orbs` 与 T I 时间键
   （含默认拒绝逆向）的错误原样返回，与次限搜索口径一致。
6. 不实现 T II/minor/quaternary、三限盘构建、应用页面或 LAP、主限、
   太阳弧、次限搜索改动、每颗推运体一次全搜、按容许度过滤或推运星体
   自身宫位/角度。

## 边界

目标日期由推进根反算，时间误差会按 `month_days / days_per_month` 放大；
真实星历事件以推进黄经、角距与残差核对，目标日期使用根求解残差口径。
`sample_days` 是目标日期步长，不是推进星历步长；推进步长上限沿用
ADR-0068 的 1.0 天限制。搜索不构建三限盘，也不判断宫位或解释。

## 验证

1. 真实 DE440s：在本命后 1–30 年搜索太阳（T I）相位，逐事件核对目标
   范围与升序、目标/推进 TDB、年龄月数、推进黄经、实际角距、精确角
   与残差，并验证按默认 T I 月长反算的年龄与推进时刻一致。
2. 自定义 T I 选项：`days_per_month = 0.5` 时核对事件年龄与
   `progressed = natal + age_months × 0.5`；允许逆向时在本命前 30–1 年
   搜索返回结果，事件目标与年龄均为负且满足 T I 反算关系。
3. 错误路径覆盖范围倒置、零采样步长、推进步长超过 1 天、零事件上限、
   非十曜推运体与默认拒绝逆向。
4. 三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
   本地 Markdown 链接与 `git diff --check` 通过。

## 来源

- T I 时间键、默认回归月与逆向约定沿用
  [ADR-0175](0175-western-tertiary-progression-time-key.md)；
- 目标范围映射、流年搜索复用、事件反算与错误口径沿用
  [ADR-0068](0068-western-progression-range-search.md) 与
  [ADR-0050](0050-western-transit-range-search.md)；
- 本仓库只按既有公开时间键与统一相位引擎实现搜索，不复制第三方代码、
  数据表、字符串表或资源。
