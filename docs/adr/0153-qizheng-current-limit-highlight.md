# ADR-0153：七政默认当前虚岁高亮大限与年格

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：未选择流年虚岁时，七政大限起岁环按当前虚岁
  高亮所在大限宫段与年格；选择流年虚岁时仍按所选虚岁高亮；应用测试、
  三套构建与全部测试通过；重拍全部 18 张含七政盘的截图
- 范围：`app/src/wheel.cpp`、`app/src/wheel.hpp`、
  `app/src/page.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/JAVA-RENDERING.md`、`README.md`、`AGENTS.md`；
  不改领域、流年选择、中心摘要、流年神煞环、LAP 状态或命中区域
- 承接：[ADR-0026](0026-app-flow-year-age.md) 的流年虚岁高亮、
  [ADR-0027](0027-current-limit-segment-highlight.md) 的大限宫段高亮、
  [ADR-0151](0151-qizheng-current-date-line.md) 的当前日期行与
  [ADR-0152](0152-qizheng-current-age-limits.md) 的当前虚岁/当前限
- 后续：[ADR-0154](0154-qizheng-current-year-pillar-lunar-month-day.md)
  在中心提示当前块中补充当前年柱与农历月日
- 决定：沿用既有淡蓝大限段与淡粉年格颜色，不新增环层、选择状态或 LAP
  命令；不复制 Java Moira 的 GPL 代码、`.prop` 表或截图资源

## 背景

当前虚岁已经在左栏今日行与中心提示的“当前 N 岁”块中显示（ADR-0152）。
但盘圈上的大限宫段与年格只有在应用流年虚岁后才高亮；未选择流年时，盘面
看不到当前虚岁所在的大限区间和年格，无法与 Java `show_now` 的当前大限
信息对应。Java 的当前年龄以 `当前年份 - 出生年份 + 1` 计算，文档口径
见 ADR-0152；本应用不自动把当前虚岁写入流年选择，以免改变流年年柱
（由活动年柱加虚岁减 1 推出）或流年神煞。

## 决定

1. 新增 `limit_highlight_age(view)`：
   - 已选流年虚岁时返回 `flow_age`，与既有行为一致；
   - 未选流年、但有 `current_age` 且它落在某个 `limit_ranges` 区间
     `[start_age, end_age)` 内时返回 `current_age`；
   - 否则为空。
2. `draw_limit_age_ring` 用该函数返回的年龄作为高亮年龄：未选流年时
   以同样的淡蓝色高亮当前虚岁所在大限宫段，以淡粉色高亮
   `[当前虚岁, 当前虚岁 + 1)` 年格（末段按末段终点截断）。当前虚岁在
   大限区间之外时不绘制默认高亮；选流年虚岁时仍按所选虚岁绘制。
3. 该高亮只影响起岁环弧段颜色，不改变 `flow_age`、圆心摘要中的大限/
   流年文本、流年神煞环、星格环、大限起岁标签、命中区域或流年小限/
   童限/月限/飞限文本。
4. 左栏“说明”由三行改为四行：新增
   “大限环数字为虚岁起岁，细刻度为年格；高亮未选时取当前虚岁。”，
   原“时间源、星历、身法见页脚。”独立成行，末行（星格着色说明）
   不变。
5. 不新增“当前高亮”专用颜色、图例、LAP 状态或选择开关；不自动选择
   流年虚岁、不自动生成流年星/now 环、不增加当前小限环或当前年柱。

## 依据

- 当前虚岁与当前限已经有文本入口（ADR-0152），把同一个年龄用于默认
  盘圈高亮，用户无需额外操作即可看到当前大限位置，符合 Java `show_now`
  的当前大限信息；
- 大限环本身显示的是虚岁起岁，当前年龄落在固定区间；直接用既有
  `limit_ranges` 与 `limit_ring_age_angle` 计算即可，不引入新的领域
  算法或数据；
- 已选流年虚岁仍具有更高优先级，避免默认高亮覆盖用户明确选择的流年；
  默认高亮不写入 `flow_age`，因此不会把显式年柱示例盘的流年年柱误当成
  实际当前年柱；
- 不新增专用颜色可减少盘面元素与图例负担；当前年龄数值已在左栏可见，
  与当前虚岁高亮相互印证。

## 验证

- `qizheng.app` 核对：
  - 未传 `now_local`、也没有流年虚岁时 `limit_highlight_age` 为空；
  - 固定 `now_local = 2026-12-26`、未选流年时返回 2（当前虚岁）；
  - 同一视图选流年 15 时返回 15（所选流年优先）；
  - 当前虚岁改为 0（不在任何大限区间）时为空；
- 真实 LAP 与截图：
  - 默认七政页显示当前虚岁 2 所在命宫段的淡蓝大限高亮和 [2,3) 年格
    的淡粉高亮；左栏“说明”四行、未与页脚重叠；
  - 流年虚岁 15 的页面仍显示相貌段 [15,25) 淡蓝高亮和 [15,16) 淡粉
    年格，中心提示/左栏流年文本不变；流年虚岁 5 也同样按所选虚岁；
- 重拍全部 18 张含七政盘的页面/提示截图，均有变化；西洋与比较盘截图
  不显示七政大限环，保持不变；
- 三套构建（含 `-Wall -Wextra -Wpedantic` 严格警告构建）、CTest
  （18/18、19/19、19/19）与 29 条真实 Wayland LAP 通过；Markdown 链接
  无缺失，`git diff --check` 无问题。

## 参考

- [APP.md](../APP.md)、[LAP.md](../LAP.md)、
  [JAVA-RENDERING.md](../JAVA-RENDERING.md)、
  [README.md](../../README.md)、[AGENTS.md](../../AGENTS.md)；
- [wheel.cpp](../../app/src/wheel.cpp)、
  [wheel.hpp](../../app/src/wheel.hpp)、
  [page.cpp](../../app/src/page.cpp)、
  [app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0026](0026-app-flow-year-age.md)、
  [ADR-0027](0027-current-limit-segment-highlight.md)、
  [ADR-0151](0151-qizheng-current-date-line.md)、
  [ADR-0152](0152-qizheng-current-age-limits.md)。
