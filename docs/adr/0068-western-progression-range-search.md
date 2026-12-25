# ADR-0068：西洋次限推运相位范围搜索领域

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增 `ProgressionSearchOptions`、
  `ProgressionAspectEvent` 与 `find_progression_aspects`；桩与真实
  DE440s 测试通过。应用层推运搜索面板已由
  [ADR-0069](0069-app-progression-range-search.md) 接入。
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`；不改现有流年
  搜索、推运图表、盘种菜单或应用布局
- 承接：[ADR-0033](0033-western-secondary-progression.md)、
  [ADR-0044](0044-western-converse-progression.md)、
  [ADR-0050](0050-western-transit-range-search.md)
- 说明：Java 版的次限相位搜索菜单只作功能范围参照；本函数不复制 Java
  源码或资源，时间键与相位角全部在现有领域实现上独立计算。

## 背景

应用已有流年精确相位范围搜索（`find_transit_aspects` 与应用面板），
也有次限推运时间键/双轮页，但推运日期范围搜索仍未实现。Java 的西洋
搜索菜单包含流年、主限、次限与太阳弧四项，其中次限搜索用次限时间键
找出推运星体与本命星体的精确相位时刻。

## 决定

1. 输出与选项：
   - `ProgressionSearchOptions`：`sample_days`（目标日期采样步长，
     默认 10.0）、`max_events`（默认 1024）与
     `SecondaryProgressionOptions progression`（默认 1 天 = 1 回归年，
     `allow_converse=false`）；
   - `ProgressionAspectEvent`：目标 TDB、推进 TDB、年龄年数、推运体、
     本命体、相位类型、精确相位角、推运黄经、实际角距与残差。
2. 计算复用：
   - 先用 `secondary_progression_moment` 把目标起止 TDB 映射为推进 TDB
     范围；目标早于本命时是否允许由
     `progression.allow_converse` 控制；
   - 把 `sample_days` 按 `days_per_year / year_days` 换算为推进星历
     步长，要求为正且不超过 1.0 天，再以该步长调用
     `find_transit_aspects(provider, natal, progressed_body, ...)`；
   - 将每个事件的推进时刻反算为目标日期与年龄：
     `age = (progressed - natal) / days_per_year`，
     `target = natal + age * year_days`；事件按目标日期升序保持与流年
     搜索一致；
   - 不计算推进星体自身宫位/角度、推运星体之间的相位、主限或太阳弧；
     只支持 `kBodyOrder` 中十曜作为推运体，不按容许度截断。
3. 精度：目标日期由推进根反算得到，时间误差会按
   `year_days / days_per_year` 放大；桩测试对目标日期使用 1e-3 天容差，
   真实星历测试逐事件核对推进黄经、角距、残差与目标范围。

## 验证

- `qizheng.western`：
  - 桩 provider 从本命后 10–12 年搜出太阳→海王六合约 11.579 年
    事件；验证目标 TDB、推进 TDB、年龄、黄经 53°、角距/残差；
  - `allow_converse=true` 下从本命前 45–43 年搜出太阳→冥王六合
    约 -44.211 年事件；默认 `allow_converse=false` 拒绝早于本命；
  - 自定义推进率 0.5 天/360 天搜出同一类事件在约 23.158 年；
  - 覆盖日期倒置、非有限目标、零采样步长、采样步长换算超过 1 天、
    零事件上限、非法推运体、非有限本命时刻/黄经与 provider 失败；
- `qizheng.chart_jpl`：真实 DE440s 在本命后 1–30 年内搜索太阳推运
  相位，逐事件核对目标范围、目标/推进 TDB、年龄、推进黄经、角距、
  精确角与残差；
- 默认构建 `ctest` 18/18、应用构建 19/19、严格警告构建 19/19 且无
  警告；Markdown 链接与 `git diff --check` 通过。

## 来源与边界

- Java 参照：`MenuFolder.addSearchMenu` 中的 `search_secondary`
  与次限搜索行为；
- 本仓库实现：`secondary_progression_moment` 与
  `find_transit_aspects` 的既有公式/根求解；
- 未实现内容：推运搜索应用面板、主限搜索、太阳弧搜索、多颗推运体
  一次搜索、推运星体之间的相位、按容许度过滤。

## 后果

- 次限推运搜索具备独立的领域 API 和可复用的精确事件结果，应用层可在
  后续直接接入而不改推运盘本身；
- 实现复用流年搜索，不新增第二套相位定义；目标日期精度受推进压缩率
  影响已在文档中明确；
- 现有流年搜索、推运页面与其他盘种行为不变。
