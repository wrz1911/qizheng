# ADR-0145：七政飞限与年格提示

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增飞限领域函数；选择流年虚岁时左栏
  “命身”末行与点击中心提示追加飞限；大限年格提示追加活动年柱、
  小限与飞限；领域测试、应用测试、三条真实 LAP 与三套构建零警告
  通过；重拍流年页、流年神煞环提示与大限年格提示三张截图
- 范围：`include/qizheng/limit.hpp`、`src/limit.cpp`、
  `app/src/view_model.*`、`app/src/wheel.cpp`、`app/src/page.cpp`、
  `app/src/main.cpp`、`tests/limit_test.cpp`、`app/tests/app_test.cpp`、
  `docs/APP.md`、`docs/LIMITS.md`、`docs/LAP.md`、
  `docs/JAVA-RENDERING.md`、`README.md`、`AGENTS.md`；不改大限环几何、
  起岁、年格刻度、流年高亮或命中优先级
- 承接：[ADR-0072](0072-qizheng-small-limit.md) 的小限、
  [ADR-0130](0130-qizheng-limit-ring-tip.md) 与
  [ADR-0139](0139-qizheng-limit-year-tip.md) 的大限提示，以及
  [ADR-0144](0144-qizheng-limit-year-gregorian.md) 的公历年份
- 决定：复用 `state.wheel_tip` 与现有左栏/中心提示，不新增面板、
  命令或输入对象；不复制 Java Moira 的 GPL 代码、`.prop` 表或截图资源

## 背景

Java `ChartData.getLimitTip` 在出生年环的年格提示中同时给出虚岁、公历
年份、年柱、年星序列、小限、月限与飞限；本应用目前已有虚岁、公历
年份和流年小限，但年格提示没有年柱和小限，也未显示飞限。`docs/LIMITS.md`
把月限、飞限、童限列为未实现。

## 决定

1. 在 `qizheng::limit` 新增：
   - `FlyLimit{first, second}`，表示一个虚岁年内可能进入的一个或两个
     飞限宫；
   - `fly_limit_palace(life_palace, ranges, age)`，按实际大限区间与
     当前大限宫的宫支阴阳求飞限宫。
2. 飞限规则按公开的《洞微飞限歌》及午宫立命算例独立实现：
   - 以当前大限宫为本宫；
   - 每段从本宫起按“本、本、对、对、三合一、三合二”排列，每步一年，
     六年循环；
   - 按本仓库宫支枚举序号增加方向，阳宫三合依次取 +4、+8，阴宫依次
     取 +8、+4；
   - 大限换宫时重新从本宫起；`age` 为虚岁，取该虚岁年 `[age, age+1)`
     内的宫支；若年内跨大限半岁边界，`second` 保存后半年的宫支。
   实际宫段来自现有 `limit_ranges`，不依赖星历、当前日期或月限/童限。
3. `ChartViewModel` 保存活动年柱的六十甲子序号，并新增
   `flow_fly_limit`；`fly_limit_text` 生成“飞限 酉”或
   “飞限 酉、戌 各半年”。选择流年虚岁后，左栏“命身”末行追加飞限，
   点击中心的提示追加飞限；圆心常显起限行仍只追加小限，避免挤压中心
   小圆。
4. 大限年格提示按活动年柱推进该年格年柱（虚岁 N 对应活动年柱 + N − 1），
   并在公历年份之后追加年柱、小限与飞限，例如：
   `行限 · 相貌 · 15 岁 · 2039 年 · 戊寅 · 小限 午 · 飞限 酉 · 毕月 6.78°–毕月 3.82°`。
   年柱不带“年”后缀，与现有流年显示一致；小限使用既有
   `small_limit_palace` 对任意年格计算。起岁标签提示保持
   [ADR-0144](0144-qizheng-limit-year-gregorian.md) 的文本不变。
5. 本轮不实现童限、月限、农历月或具体公历月日时间轴，也不按当前日期
   自动定位飞限/流年；不改变大限年格、起岁环、流年神煞或页面布局。

## 依据

- 公开规则：《洞微飞限歌》及“午宫立命”算例，见
  [易德轩转载](https://m.yi958.com/yixuebj/posts/60216) 与
  [《星学大成》全览](https://zh.wikisource.org/wiki/%E6%98%9F%E5%AD%B8%E5%A4%A7%E6%88%90_(%E5%9B%9B%E5%BA%AB%E5%85%A8%E6%9B%B8%E6%9C%AC)/%E5%85%A8%E8%A6%BD)；
  算例核对午宫立命、起限 11 岁时的 11、13、15、16、77、86、90 岁。
- Java 参照：`ChartData.getLimitTip`、`getFlyLimit` 与
  `fly_seq_yang1`/`fly_seq_ying1`/`fly_seq_yang2`/`fly_seq_ying2` 的
  输出结构（仅查阅）。本项目不复制这些 GPL 数据表，也不把 Java 的
  固定预计算序列作为本应用的数据；对命度使大限起岁不是 11 的盘，
  飞限按实际大限段重新起算，可能与 Java 照表输出不同。
- 与 [ADR-0141](0141-app-current-flow-age-button.md) 的活动年柱口径
  一致：年格年柱由显式/四柱用时年柱推进，不从公历年份反推干支。

## 验证

- `qizheng.limit` 核对午宫、起限 11 岁的飞限
  11 未、13 丑、15 卯、16 亥，77 酉后寅、86 亥后辰、90 戌后申；
  默认盘起限 15 岁核对 1 申、15 酉、25 戌、77 卯、81 亥后辰、
  90 丑后午、95 戌后未、100 卯；无效命宫、年龄 0、年龄超出区间为空值。
- `qizheng.app` 核对 `rule_year_cycle`（活动年柱甲子序号 0）驱动的
  年柱、`flow_fly_limit` 的 1/15/25/81/95/96/100 岁值、左栏与中心提示
  的飞限、年格提示的年柱/小限/飞限。
- 真实 LAP：流年 15 岁 `state.flow_fly_limit` 为“飞限 酉”；年格
  (727.0,770.2) 为
  “行限 · 相貌 · 15 岁 · 2039 年 · 戊寅 · 小限 午 · 飞限 酉 · 毕月 6.78°–毕月 3.82°”；
  流年清空或时支改变后飞限清空；中心提示追加“飞限”。
- 仅重拍流年页、流年神煞环提示与大限年格提示三张截图；其余七政、
  西洋和比较盘截图不变。

## 参考

- [LIMITS.md](../LIMITS.md)、[APP.md](../APP.md)、[LAP.md](../LAP.md)、
  [JAVA-RENDERING.md](../JAVA-RENDERING.md)；
- [limit.hpp](../../include/qizheng/limit.hpp)、
  [limit.cpp](../../src/limit.cpp)、
  [view_model.hpp](../../app/src/view_model.hpp)、
  [view_model.cpp](../../app/src/view_model.cpp)、
  [wheel.cpp](../../app/src/wheel.cpp)、
  [page.cpp](../../app/src/page.cpp)、
  [limit_test.cpp](../../tests/limit_test.cpp)、
  [app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0072](0072-qizheng-small-limit.md)、
  [ADR-0130](0130-qizheng-limit-ring-tip.md)、
  [ADR-0139](0139-qizheng-limit-year-tip.md)、
  [ADR-0141](0141-app-current-flow-age-button.md)、
  [ADR-0144](0144-qizheng-limit-year-gregorian.md)。
