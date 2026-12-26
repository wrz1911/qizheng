# ADR-0144：七政大限提示加入公历年份

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：大限起岁标签提示追加该宫段覆盖的公历年份
  范围，年格行限提示追加以年格虚岁换算的公历年份；应用测试、真实 LAP、
  三套构建与严格警告构建通过；仅重拍大限起岁与大限年格两张提示截图
- 范围：`app/src/view_model.hpp`、`app/src/view_model.cpp`、
  `app/src/wheel.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LIMITS.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md`、
  `README.md`、`AGENTS.md`；不改环层几何、大限起岁、年格刻度、流年
  高亮或领域 `limit_ranges`
- 承接：[ADR-0130](0130-qizheng-limit-ring-tip.md) 的起岁标签提示与
  [ADR-0139](0139-qizheng-limit-year-tip.md) 的年格行限提示，补上 Java
  `getLimitTip` 中“虚岁 + 公历年份”的时间信息
- 决定：复用现有 `state.wheel_tip` 与浮层，不新增常驻面板、命令或输入
  对象；不复制 Java Moira 的 GPL 代码、`.prop` 表或截图资源

## 背景

当前大限环以虚岁展示起岁和年格，点击起岁标签显示“大限 · 宫名 ·
起岁–止岁 岁”，点击年格显示“行限 · 大限宫名 · N 岁 · 宿度起止”。
Java 的 `birth_year_ring` 在每个年格提示中同时给出出生时的公历年份推进
后的年份（`year = cur_year + cur_age`）与年柱；本应用尚无由虚岁到公历
年份的显示。大限虚岁到具体月日的时间轴、年柱按实际历法年的联动仍
未实现。

## 决定

1. `ChartViewModel` 新增 `std::optional<int> birth_year`，在
   `make_chart_view_model` 中以 `chart.request.jd_ut1` 调用
   `qizheng::civil_from_ut1_jd`，取该 UT1 民用年份；无法换算为支持范围
   的民用日期时留空，此时所有提示保持旧文本。
2. 虚岁年格按“虚岁 1 岁对应出生那一年”换算：整数年格
   `[N, N+1)` 对应公历年 `birth_year + N - 1`。年格提示在“N 岁”后追加
   “ · YYYY 年”，其余宿度起止与命中规则不变。
3. 大限起岁标签的公历年份范围取该宫段重叠的年格年份：
   - 首个公历年为 `birth_year + max(1, floor(start_age)) - 1`；
   - 末个公历年为 `birth_year + max(first_age, ceil(end_age) - 1) - 1`；
   - 起止不同显示“首–末 年”，相同显示“某 年”；追加在“起岁–止岁 岁”
     之后，例如“大限 · 相貌 · 15–25 岁 · 2039–2048 年”。
   这里使用的是宫段覆盖的整数虚岁年格，不把半岁边界换算成具体日期。
4. 只显示公历年，不显示月日；不按当前系统日期定位；不使用流年活动
   年柱或显式规则年柱替代公历年份换算；不新增“年柱”文本，避免与
   应用显式年柱/流年虚岁的既有口径混淆。
5. 不改变大限起岁环、年格细刻度、起岁/年格命中窗口、颜色高亮或
   点击优先级；起岁标签仍先于年格命中，年格提示仍不命中环带之外。

## 依据

- 虚岁与公历年的关系与 [ADR-0141](0141-app-current-flow-age-button.md)
  的“当前年份 − 出生年份 + 1”互为逆式；
- `civil_from_ut1_jd` 是仓库已有确定性的 UT1 民用时换算；只取公历年份，
  不引入当前日期、时区、夏令时或本地时区推断；
- 起岁标签的年范围采用“与宫段重叠的整数年格”口径，与现有大限年格
  刻度、行限提示使用的整数年格一致，避免把 4.5 年段的半岁边界伪装成
  具体日历日期；
- Java 的 `getLimitTip` 还显示年柱、小限、月限、飞限与出生年/月/日，
  本轮只补公历年，不把它们静默拼入本应用提示。

## 验证

- `qizheng.app` 使用基准 `jd_ut1 = 2461000.5`（UT1 民用年 2025）：
  核对 `ChartViewModel::birth_year` 为 2025；起岁标签提示包含由
  `limit_ranges` 宫段首/末整数虚岁换算的公历年份范围；15.5 岁年格
  提示为“行限 · 相貌 · 15 岁 · 2039 年 · 宿度起止”，25.5 岁年格
  为“行限 · 福德 · 25 岁 · 2049 年 · 宿度起止”；圆心与 (10,50) 仍
  未命中，外壳点击写入并在空白处清空；
- 真实 LAP 默认盘：起岁标签命中
  “大限 · 相貌 · 15–25 岁 · 2039–2048 年”“大限 · 夫妻 · 66–77 岁 ·
  2090–2100 年”“大限 · 命宫 · 1–15 岁 · 2025–2038 年”；年格
  (727.0,770.2) 为“行限 · 相貌 · 15 岁 · 2039 年 · 毕月 6.78°–毕月
  3.82°”；起岁标签仍优先返回带年份的“大限 · 相貌 · 15–25 岁 ·
  2039–2048 年”；
- 仅重拍大限起岁环与大限年格两张提示截图；七政默认页、流年页、四柱页、
  流星/星格/宫环等不显示该提示的截图逐字节不变。

## 参考

- [APP.md](../APP.md)、[LIMITS.md](../LIMITS.md)、[LAP.md](../LAP.md)、
  [JAVA-RENDERING.md](../JAVA-RENDERING.md)；
- [view_model.hpp](../../app/src/view_model.hpp)、
  [view_model.cpp](../../app/src/view_model.cpp)、
  [wheel.cpp](../../app/src/wheel.cpp)、
  [app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0130](0130-qizheng-limit-ring-tip.md)、
  [ADR-0139](0139-qizheng-limit-year-tip.md)、
  [ADR-0141](0141-app-current-flow-age-button.md)。
