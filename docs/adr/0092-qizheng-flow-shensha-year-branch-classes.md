# ADR-0092：七政流年神煞补全年支落宫类别

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：流年神煞环由 19 个标签扩为 38 个标签，覆盖
  GoodStar 年支神煞的全部 36 个落宫等价类；新增
  `flow_extra_shensha_labels` 与 LAP `state.flow_extra_shensha`；未改动
  驾前十二、驾后七或既有神煞表语义。
- 范围：`app/src/view_model.hpp`、`app/src/view_model.cpp`、
  `app/src/wheel.cpp`、`app/src/main.cpp`、`app/tests/app_test.cpp`、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md`、`README.md`、
  `AGENTS.md` 与流年虚岁截图；不改核心领域 API、神煞表、星历、四柱或
  西洋盘
- 承接：[ADR-0073](0073-qizheng-flow-year-shensha-ring.md)、
  [ADR-0078](0078-qizheng-flow-after-shensha.md)、
  [ADR-0091](0091-app-input-step-buttons.md)
- 数据：GoodStar `shensha.json` 1.0.0（CC BY 4.0）中的 `index` 为
  `yearBranch` 的表；不复制 Java Moira 的 GPL 代码、`.prop` 表或截图资源

## 背景

ADR-0073 给流年环加入驾前十二项，ADR-0078 又从《星学大成》卷三补入
驾后七项，共 19 个标签。Java 的 `now_master_display_list` 有约 36 项，
但项目明确不照搬其 `.prop` 显示名单；Java 名单还含天厨、禄勋、游奕、
擎天等并非年支索引的条目，与本应用的驾前/驾后口径并不相同。

GoodStar 的年支神煞表共有 70 张，但按十二宫支的落宫向量归并后只有
36 个不同类别。现有驾前十二与驾后七共 19 个标签只覆盖其中 17 类：
驾后“血刃”“浮沉”“解神”同属一类，其余 16 类各有一项。也就是说，
还有 19 个落宫类别完全没有出现在流年环上。本轮不改任何神煞的起法，
只从 GoodStar 年支表中为这 19 类各取一个代表补入流年环。

## 决定

1. 新增 19 个年支神煞 ID（均取 GoodStar `shensha.json` 的既有表）：
   `dijie` 地解、`xianchi` 咸池、`desha` 的杀、`guchen` 孤辰、
   `guaxiu` 寡宿、`dasha` 大杀、`sanxing` 三刑、`huangfan` 黄幡、
   `baowei` 豹尾、`yima` 驿马、`liuhai` 六害、`huagai` 华盖、
   `jiesha` 劫杀、`zaisha` 灾杀、`tiansha` 天杀、`disha` 地杀、
   `wangshen` 亡神、`jiangxing` 将星、`banan` 板鞍。
2. 每个 ID 只补一个当前未被覆盖的落宫类；驾前十二与驾后七保持原样。
   最终 38 个标签覆盖全部 36 类，其中血刃、浮沉、解神同类并显。
   不新增重复类别，不改变现有标签的宫位或名称。
3. `ChartViewModel` 新增 `flow_extra_shensha_labels`（按宫支归组）；
   流年视图构造时验证这 19 张表存在、落宫数均为 1、落宫合法；缺失时
   返回错误，不静默跳过。流年神煞环在驾前、驾后之后追加这 19 项。
   环带仍为 `0.865–0.895R`，同宫多标签仍沿宫弧单行排布，字号仍按
   7.6–6.0 逐级适配。
4. LAP 新增 `state.flow_extra_shensha`，格式与
   `state.flow_after_shensha` 相同：按子至亥列出有标签的宫支及其名称；
   未选流年或七政视图不可用时为空。既有的
   `state.flow_shensha`/`state.flow_after_shensha` 不变。
5. 不照搬 Java 的 36 项显示表，也不把这些年支表之外的 Java 选项目
   （如天厨、禄勋、游奕、擎天、阳刃、天贵）并入本轮。Java 的精确
   36 项名单仍属未完成范围。

## 验证

- `qizheng.app` 在流年 1 岁（甲子）与 15 岁（戊寅）核对驾前十二、
  驾后七与原有用例一致，并新增按宫支的 19 项补全结果：
  - 甲子：子将星，丑板鞍，寅孤辰/驿马，卯三刑，辰黄幡/华盖，
    巳的杀/劫杀，午灾杀，未地解/六害/天杀，申大杀/地杀，酉咸池，
    戌寡宿/豹尾，亥亡神；
  - 戊寅：子灾杀，丑寡宿/天杀，寅地杀，卯咸池，辰豹尾，
    巳孤辰/三刑/六害/亡神，午将星，未黄幡/板鞍，申地解/驿马，
    酉的杀，戌大杀/华盖，亥劫杀。
- 真实 LAP 核对 `state.flow_extra_shensha` 在流年 15 岁时为
  “子 灾杀 · 丑 寡宿、天杀 · 寅 地杀 · 卯 咸池 · 辰 豹尾 · 巳 孤辰、
  三刑、六害、亡神 · 午 将星 · 未 黄幡、板鞍 · 申 地解、驿马 · 酉 的杀 ·
  戌 大杀、华盖 · 亥 劫杀”，未选流年与改变时支后为空；
- 重拍流年虚岁截图，核对 38 个标签仍在流年环带内、无重叠且可辨；
  默认、四柱、盘种菜单与输入面板 4 张七政截图逐字节不变；
- 默认 18/18、应用 19/19、严格警告构建 19/19 且零警告。

## 后果

- 流年环从只显示 19 个标签提升为覆盖全部 36 个年支落宫类别，信息更完整；
- 驾前十二、驾后七的名称、顺序和宫位不变，既有 LAP 状态与测试含义不变；
- 流年环每宫标签数最多为 6，仍使用现有环带与字号自适应机制；
- Java 的精确 36 项显示名单、非年支条目与按当前日期驱动的 now 环仍未实现；
  本轮只补全 GoodStar 年支落宫类这一层，不将此结论外推为完整覆盖 Java。
