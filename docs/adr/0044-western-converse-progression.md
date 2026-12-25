# ADR-0044：西洋次限推运支持逆向

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：领域 `SecondaryProgressionOptions::allow_converse`
  已实现（默认 `false`）；应用推运视图模型增加可选 `allow_converse`
  参数，主程序启用逆向；推运页目标早于本命时显示负年龄与“（逆向）”；
  `qizheng.western`、`qizheng.app` 与真实 LAP/截图验证通过。
- 范围：次限推运时间键的正负方向、推运视图模型参数与年龄显示、不可用
  说明；不改推运盘计算方式、输入面板字段、域内其他技术或盘种
- 承接：[ADR-0033](0033-western-secondary-progression.md)、
  [ADR-0034](0034-app-western-progression-chart.md)
- 后续：[ADR-0049](0049-app-progression-double-wheel.md) 已把推运页扩为
  本命/推运双轮与推运→本命相位；本 ADR 的逆向公式、负年龄显示和不可用
  边界的决定不变。
- 说明：逆向推运沿用同一“1 天 = 1 回归年”公式和目标时刻语义，不新增
  方向开关、面板字段或显示模式。

## 背景

ADR-0033 的次限推运时间键显式拒绝目标早于本命，并注明应用若允许早于本命
的日期需在后续 ADR 中明确逆向规则。Java 版次限推运使用带符号比例
`birth + ratio * (target - birth)`，目标早于本命自然得到早于本命的推运
时刻。项目后续待办把“推运的逆向”列为推运进阶首项。

## 决定

1. `SecondaryProgressionOptions` 增加 `bool allow_converse = false`：
   - 默认 `false` 保持既有 API 行为：目标早于本命返回
     `target_jd_tdb must not precede natal_jd_tdb`；
   - 为 `true` 时按同一公式计算负年龄与早于本命的推进 TDB；不另设逆向
     推进率，也不改变 `days_per_year`/`year_days` 的校验。
2. 应用视图模型 `make_western_progression_view_model` 增加第 4 个可选参数
   `bool allow_converse = false`；主程序构建推运视图时传 `true`，因此应用
   接受早于本命的目标，按逆向次限推运计算。既有 3 参数调用保持默认拒绝
   语义，供测试与未来调用方显式选择。
3. 推运信息行：年龄为负时显示负值并追加“（逆向）”，例如
   `-5.583 年（逆向）`；年龄非负时保持原 `30.000 年` 格式。目标、推运
   UT1 与推运盘仍按推进 TDB 计算，页脚格式不变。
4. 推运页不可用条件不再包含“目标早于本命”；仅保留目标/地点/宫制导致
   排盘失败（如极区 Placidus）或格式/换算错误。输入面板的共享“目标
   时刻”字段格式、标签和校验不变；LAP 无新对象或状态。
5. 领域测试：
   - 默认目标早于本命仍报错；
   - `allow_converse=true` 时目标早于本命 30 年得到 `age_years=-30`、
     推进 TDB 为本命前 30 天；非有限输入、零/负推进率与非正回归年长度
     仍报错；
   - 真实 DE440s 的顺行 30 年测试保持不变。
6. 应用测试：
   - 既有 3 参数调用对早于本命目标仍失败；
   - 4 参数 `true` 时 30 年前目标得到 4 行推运信息（无“目标留空”
     说明）、年龄行 `-30.000 年（逆向）`、推运请求 TDB 为本命前 30 天；
   - 真实 LAP：以 `2055-08-01` 正向目标验证顺行；再填写
     `2020-01-01T00:00:00` 后 `state.progression` 含目标 UT1 2020-01-01、
     推运 UT1 2025-07 与“-5.583 年（逆向）”；清空目标恢复默认年龄 0；
     真实快照核对逆向推运页与信息行。

## 后果

- 应用现在同时支持顺行与逆向次限推运；逆向时目标早于本命、推运时刻早于
  本命，页面仍为推运单轮盘（按推运时刻与出生地点重算），不显示本命/
  推运双轮或本命↔推运相位。
- 领域默认行为保持兼容；要启用逆向必须显式传 `allow_converse=true`。
- 本轮不实现本命/推运双轮、本命→推运相位、日期范围搜索、主限或太阳弧；
  README、APP、WESTERN、LAP 与 AGENTS 的边界同步更新。

## 参考

- [WESTERN.md](../WESTERN.md)、[APP.md](../APP.md)、[LAP.md](../LAP.md)、
  [README.md](../../README.md)、[AGENTS.md](../../AGENTS.md)；
- [western.hpp](../../include/qizheng/western.hpp)、
  [western.cpp](../../src/western.cpp)、
  [western_view_model.hpp](../../app/src/western_view_model.hpp)、
  [western_view_model.cpp](../../app/src/western_view_model.cpp)、
  [main.cpp](../../app/src/main.cpp)、
  [western_test.cpp](../../tests/western_test.cpp)、
  [app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0033](0033-western-secondary-progression.md)、
  [ADR-0034](0034-app-western-progression-chart.md)。
