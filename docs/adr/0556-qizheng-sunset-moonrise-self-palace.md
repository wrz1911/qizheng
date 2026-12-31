# ADR-0556：七政四余日落身宫法与月出身宫法

- 状态：已接受（2026-12-31）
- 实现状态（2026-12-31）：`include/qizheng/self.hpp` 的 `SelfPalaceModel` 末尾新增 `Sunset` 与 `Moonrise`，`self_palace`/`self_point` 末尾新增默认参数 `std::optional<EarthlyBranch> horizon_hour_branch = std::nullopt`；`ChartOptions` 新增 `self_horizon_hour_branch` 并由 `src/chart.cpp` 校验与透传；星历层 `include/qizheng/planetary_hours.hpp` 与 `src/ephemeris/planetary_hours.cpp` 新增 `HorizonHourBranchResult`、`horizon_hour_branch` 与 `self_point_at_horizon`；`tests/self_test.cpp` 与 `tests/chart_jpl_test.cpp` 新增测试；同步 `docs/SELF.md`、`README.md`、`AGENTS.md`；不改变默认身宫模型、视觉或界面
- 范围：上述核心与星历文件、测试与文档
- 关联：承接 `docs/SELF.md` 的 `Moon`/`HourToYou` 身宫法（ADR 见 SELF.md）与 ADR-0174 的 `rise_set_events` 升落搜索

## 背景

`SELF.md` 记录的七政身宫古法除“太阴为身”与“太阴起生时逆数至酉”外，另有“太阴起生时逆数至日落”与“太阴起生时逆数至月出”两法；此前因领域核心库没有观测地点与升落输入而未实现。本仓库星历层已有精确升落搜索 `rise_set_events`（ADR-0174），可在不破坏核心/星历分层的前提下补齐。

## 决定

1. 分层设计（核心不反向依赖星历库）：
   - `SelfPalaceModel` 追加 `Sunset`（日落身宫法）与 `Moonrise`（月出身宫法），枚举值排在 `HourToYou` 之后，旧枚举值不变；
   - 核心 `self_palace` 与 `self_point` 末尾追加可选参数 `horizon_hour_branch`：对 `Sunset`/`Moonrise` 必须由调用方提供升落事件的时辰地支，否则返回错误（不用近似值替代）；公式为 `self_palace_index = (moon_palace_index + hour_branch_index - horizon_branch_index) mod 12`（与 `HourToYou` 把 `-9` 换成 `-9`（酉）的结构完全同构）；`Moon` 与 `HourToYou` 行为不变并忽略该参数；
   - `ChartOptions` 末尾新增 `self_horizon_hour_branch`（默认空）；`src/chart.cpp` 的 `build_chart` 放开对 `Sunset`/`Moonrise` 的枚举校验，把该字段透传给 `self_point`；未传时 `build_chart` 自然报错，提示调用方先经星历层求升落时支。
2. 升落时刻与时支解析（星历层 `planetary_hours`）：
   - `horizon_hour_branch(provider, model, birth_jd_tdb, location)` 用 `rise_set_events` 搜索出生前 16 天窗口（`[birth−16, birth]`）内太阳落下（`Sunset` 找 `Set`）或月亮升起（`Moonrise` 找 `Rise`）事件，取时刻最晚（`jd_tdb ≤ birth + 1e-9` 的最大值）的一次；窗口内无对应事件（如极区）报错；
   - 时辰地支按**事件时刻的地方真太阳时**划分：复用本文件内部 `apparent_equatorial` 与 `local_sidereal_minus_ra_deg` 求该时刻太阳的地方时角 `H`（归一 `(-180,180]`，随时间增大），时支序号公式 `branch = (floor((H + 15°) / 30°) + 6) mod 12`——每时辰 30°，午正 `H = 0` 对应午（6）、子正 `H = ±180°` 对应子（0）、子初 23:00 `H = 165°` 对应子（0），全南北半球与日期线无歧义；`model` 非 `Sunset`/`Moonrise` 时报错；
   - 错误上下文统一为 `horizon hour branch`（`self_point_at_horizon` 内核心失败另带 `self_point_at_horizon: ` 前缀）。
3. 测试与验证：
   - `self_test`：12×12×4 组 `(m,h,hb)` 核对 Sunset/Moonrise 公式，未给时支、非法时支（12）报错，`HourToYou` 传多余时支时行为不变（子+寅−酉 = 巳）；
   - `chart_jpl_test`（真实 DE440s 北京本命）：独立调 `rise_set_events` 核对 返回的日落 `event_jd_tdb` 为出生前最晚一次日落（< 1e-9 天）；实测该盘日落时支为申时（8）、月出时支为辰时（4）；日落时角 H = 73.706° 对应真太阳时16:54 属申时末，独立时角公式重算时支与返回一致；时支范围断言（未至戌，7..10）通过；`self_point_at_horizon` 身度/太阴宫/身宫核对一致；非 Sunset/Moonrise 模型与 NaN TDB 报错；
   - 既有 `self_test`、`chart_test`（非法模型值 99 仍报错）回归通过。
4. 三套构建（含严格告警 `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 串行执行 19/19、20/20、20/20（`qizheng.self` 0.00 秒、`qizheng.chart_jpl` 4.59 秒、`qizheng.app` 8.73 秒）；文档相对链接 6768 个 0 缺失；`git diff --check` 通过。
5. 范围与边界：身度固定取太阴宿度（与既有规则一致）；时支按真太阳时而非民用时区/夏令时划分（避免未内置时区库造成歧义）；应用界面身宫法下拉开关与自动填充属于视觉调整阶段，留待后续统一处理；其他身宫历史变体未做。

## 参考

- `docs/SELF.md` 所列七政身宫传统取法与既有 `HourToYou` 公式结构。
- ADR-0174 的 `rise_set_events` 默认升落阈值与星历归算模型。
