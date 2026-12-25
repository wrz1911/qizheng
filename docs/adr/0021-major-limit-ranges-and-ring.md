# ADR-0021：大限虚岁区间与起岁环

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：已实现 `LimitRange`、`limit_ranges`、
  `qizheng.limit` 测试、视图字段 `limit_start_ages` 与七政四余页的
  十二宫起岁环；应用与严格警告构建通过，并用真实 Wayland 快照核对。
- 范围：大限虚岁区间（含命宫段的推导）与盘面起岁环；不改变现有
  `limit_start`、`limit_years` 的起岁公式或十一段年数；不实现流年、
  行限、顶度、公历日期换算或当前大限高亮
- 承接：[ADR-0008](0008-major-limit-start.md)、
  [ADR-0015](0015-single-page-light-chart-ui.md)、
  [ADR-0016](0016-western-astrology-and-chart-menu.md)
- 说明：起岁环属于七政四余整页的常显盘面信息，不增加盘种内部的显示
  模式、切换或主题。

> 后续：[ADR-0025](0025-major-limit-year-ticks.md) 在起岁环外缘加入
> 虚岁年格细刻度；[ADR-0026](0026-app-flow-year-age.md) 再增加流年
> 虚岁选择与年格高亮；[ADR-0027](0027-current-limit-segment-highlight.md)
> 增加当前大限宫段高亮。起岁区间与宫段标签不变，行度/顶度仍未实现。

## 背景

ADR-0008 已实现 `limit_start` 与 `limit_years`：

- `limit_start` 由命度求出 `first_age`，即“走完命宫、进入相貌宫的虚岁”；
- `limit_years` 给出命宫以后十一段的年数：相貌 10、福德 11、官禄 15、
  迁移 8、疾厄 7、夫妻 11、奴仆 4.5、男女 4.5、田宅 4.5、兄弟 5、
  财帛 5。

GoodStar `limits.json` 的 `wholeYears` 只定义 `first_age` 的口径，没有
列出命宫段自身的起点或年数。要绘制含命宫在内的十二段大限环，必须补上
这一段，否则年龄标签和首段边界会把“相貌起岁”误当作“命宫起岁”。

本轮查阅了 GoodStar 公开的星案与示例脚本，作为口径核对：

- `data/zheng-charts.json` 的 `printed.limits` 从“相貌”开始列出年龄；
  例如第 2 盘为相貌 12、福德 22、官禄 33、迁移 48、疾厄 56、夫妻 63、
  奴仆 74，每段差值正好接续现有十一段年数；
- `examples/forty_charts.py` 的 `first_age()` 注释是
  “Age at which the limit leaves the life palace”，`check_ages()` 将
  该结果与 `printed.limits[0].age` 比较。

因此可确定 `first_age` 是离开命宫、进入相貌的虚岁；数据仍未单列命宫段
的起点。虚岁自出生记 1 岁是本库采用的传统年龄计数口径，所以本轮把
命宫段定义为 `[1, first_age)`：命宫从 1 岁起，走完命宫后于
`first_age` 进入相貌。这是为了形成连续十二段而作出的项目决定，不是
GoodStar 数据中的独立字段。

## 决定

1. 新增 `LimitRange` 与 `limit_ranges(const LimitStart&)`：
   - `LimitRange` 含 `House house`、`double start_age`、`double end_age`，
     区间为半开区间 `[start_age, end_age)`；
   - 返回十二段，顺序为命宫、相貌、福德、官禄、迁移、疾厄、夫妻、奴仆、
     男女、田宅、兄弟、财帛；
   - 命宫段为 `[1, first_age)`，相貌段从 `first_age` 起，之后按
     `limit_years()` 的年数依次累加；
   - 半岁段不取整，输出可以是 `81.5` 一类的起岁；`first_age < 2` 时返回
     错误，避免产生零长度或倒置的命宫段。
2. 保持 `first_age` 的原有含义和 `limit_years()` 的十一段数组不变；
   新的十二段视图只在大限模块中追加，不改变起岁公式。
3. 应用视图模型增加按 `House` 索引的起岁文本
   （`ChartViewModel::limit_start_ages`），由 `limit_ranges` 格式化而来。
   七政四余圆盘在宫位环外、星曜标签内增加常显的起岁环：十二段对齐
   实际宫界，各段在中间位置标出该宫虚岁起岁；起岁 1、15、25……的位置
   与命宫、相貌、福德……的宫位一致。
4. 起岁环不表示当前大限，也没有流年小格、选中态或交互；左侧“说明”
   增加“大限环数字为各宫起岁（虚岁）”一行。圆心仍显示“起限 X 岁”，
   该值继续表示相貌段起岁。
5. 本轮不引入新的 GoodStar 数据文件、不修改 `limits.json` 或原书
   `sources`，也不引入 Moira 或其他 GPL 项目的代码/资源。

## 依据

- GoodStar `qizheng-data` v1.0.0 的
  [`data/limits.json`](https://github.com/goodstar-app/qizheng-data/blob/main/data/limits.json)
  （`years`、`lifeDegree`、`wholeYears`、`even`）；
- 同仓库
  [`data/zheng-charts.json`](https://github.com/goodstar-app/qizheng-data/blob/main/data/zheng-charts.json)
  的 `printed.limits`（相貌起列年龄）；
- 同仓库
  [`examples/forty_charts.py`](https://github.com/goodstar-app/qizheng-data/blob/main/examples/forty_charts.py)
  的 `first_age()` 与 `check_ages()`；
- 本库 ADR-0008、ADR-0015、ADR-0016 与现有 `limit_start`/`limit_years`
  测试。

这些公开资料只用于核对口径与边界；本轮没有导入新的数据或复制代码。

## 后果

- 七政四余页现在能常显十二宫的大限虚岁起岁；示例盘为命宫 1、相貌 15、
  福德 25、官禄 36、迁移 51、疾厄 59、夫妻 66、奴仆 77、男女 81.5、
  田宅 86、兄弟 90.5、财帛 95.5；
- 4.5 年的宫段会显示半岁起岁，说明文字明确标为虚岁；页面不把它当作
  公历年份或真实当前年龄；
- 命宫起点是本库的推导决定。若后续古籍或生产口径给出不同的命宫段
  起法/年数，应新增 ADR 并修改本接口，不能静默改义；
- 命度落在宫界外时，现有 `first_age` 仍可能很大；起岁环会照此显示，
  不夹取、不额外报错，继续沿用 ADR-0008 的边界行为；
- 流年、行度、顶度、顶星、公历日期换算与当前大限高亮仍未实现，后续
  必须作为独立规则补齐；
- 默认测试、开启应用测试、严格警告构建与真实 Wayland 快照均已核对，
  覆盖十二段宫序、半岁起岁、非法 `first_age` 与应用视图文本。

## 参考

- [LIMITS.md](../LIMITS.md)、[APP.md](../APP.md)；
- [limit.hpp](../../include/qizheng/limit.hpp)、
  [limit.cpp](../../src/limit.cpp)、
  [limit_test.cpp](../../tests/limit_test.cpp)、
  [wheel.cpp](../../app/src/wheel.cpp)、
  [view_model.cpp](../../app/src/view_model.cpp) 与
  [app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0008](0008-major-limit-start.md)。
