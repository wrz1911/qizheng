# ADR-0078：七政流年驾后七神煞

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：流年神煞环在既有十二驾前神煞之外补入驾后
  七神煞；应用测试、LAP 状态与真实流年截图通过；未改变领域 `shensha()`
  或 Java 的 `.prop` 资源。
- 范围：`app/src/view_model.hpp`、`app/src/view_model.cpp`、
  `app/src/wheel.cpp`、`app/src/page.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/SHENSHA.md`、`docs/APP.md`、
  `docs/LAP.md`、`docs/JAVA-RENDERING.md`、`docs/STAR_PATTERNS.md`、
  `README.md`、`AGENTS.md` 与流年虚岁截图；不改星历、四柱、领域神煞表
  或西洋盘
- 承接：[ADR-0073](0073-qizheng-flow-year-shensha-ring.md)、
  [ADR-0055](0055-qizheng-shensha-ring.md)、
  [ADR-0077](0077-qizheng-star-patterns-third-batch.md)
- 数据：GoodStar `shensha.json`（CC BY 4.0）与《星学大成》卷三
  “总论驾后神煞歌”（公共领域）；不复制 Java Moira 的 `.prop` 显示名单、
  代码或截图资源

## 背景

Java 七政有 birth/now 双神煞环，`now_master_display_list` 含 36 项；
ADR-0073 已决定不照搬该显示名单，只从 GoodStar 公开表选了十二驾前
神煞。若要继续贴近 Java 的更密流年环，需要在不复制 `.prop` 列表的
前提下从公开传统文献取更多有明确出处的条目。

《星学大成》卷三“总论驾后神煞歌”列出了另一组流年神煞：红鸾、天喜、
血刃、浮沉、解神、天哭、披头。其歌诀为“子年红鸾卯为首，天喜对宫在于
酉，血刃浮沉及解神，戌上分明牢掣肘，天哭还从午上寻，披头更向辰宫究”。
这些名称与 GoodStar `shensha.json` 的年支表一一对应，适合先补入应用
流年环。

## 决定

1. 取公开典籍“驾后七神煞”，不加入 Java 36 项显示名单中的其余名称：
   - 红鸾（GoodStar `hongluan`）、天喜（`tianxi`）、血刃（`xueren`）、
     浮沉（`chenfu`）、解神（`jieshen`）、天哭（`tianku`）、披头（`pitou`）；
   - 七项都属于 `ShenshaIndex::YearBranch`，每项在 GoodStar 结果中只落
     一宫；
   - 部分后世列表把“五鬼”并为第八项；本库现有驾前十二已列官符，
     而“五鬼”与官符同义，因此不重复加入，避免同宫出现两个同义标签。
2. 视图模型新增
   `flow_after_shensha_labels`（`array<vector<string>, 12>`），仅在流年
   虚岁有效时按流年支从 `shensha()` 结果取上述七项并按宫支归组；
   原有 `flow_shensha_labels`（十二驾前）不变。缺失表、落宫数不为 1
   或宫支非法时视图构造失败。
3. 流年环仍位于 `0.865–0.895R`（星格环与大限环之间）：
   - 每宫先列驾前项（若有），再列驾后项；同宫多标签沿宫段弧单行等距
     分布，左右两侧仍在环带内保持正立；
   - 字号按 7.6、7.2、6.8、6.4、6.0 逐级尝试，选择首个能容纳该宫全部
     标签的档位；最小档仍无法容纳时返回内部错误，不回退到重叠位置；
   - 不改变星格环、大限环、神煞环（99 表）或任何其他环层几何。
4. 不新增领域接口或输入：七项由既有 `shensha()` 结果的年支表提供；
   流年支仍由已选流年虚岁和当前活动年柱推出，不按今天日期自动推算。
5. LAP 新增 `state.flow_after_shensha`，按子至亥顺序只列有驾后标签的
   宫支与名称（如“丑 红鸾 · 寅 披头 · 辰 天哭 · 未 天喜 · 申 血刃、
   浮沉、解神”）；未选流年时为空。左栏说明在选中流年时统一写“另显流年神煞”。

## 验证

- `qizheng.app`：
  - 流年 1 岁（甲子）核对驾后 `flow_after_shensha_labels`：卯红鸾、
    辰披头、午天哭、酉天喜、戌血刃/浮沉/解神；
  - 流年 15 岁（戊寅）核对：丑红鸾、寅披头、辰天哭、未天喜、
    申血刃/浮沉/解神；
  - 未选流年时该字段全空；既有十二驾前数组逐项不变；
  - 示例流年 15 岁每宫最多 4 个标签（驾前+驾后），一行排布不重叠。
- 真实 LAP：写入 15 后 `state.flow_after_shensha` 为
  “丑 红鸾 · 寅 披头 · 辰 天哭 · 未 天喜 · 申 血刃、浮沉、解神”；
  清空与改变时支后为空；`state.flow_shensha` 十二项保持不变。
- 重拍流年虚岁截图，核对新增 7 个标签与星格环、大限环不重叠；
  其余 4 张七政截图逐像素不变。
- 默认 18/18、应用 19/19、严格警告 19/19 零警告；Markdown 链接与
  `git diff --check` 通过。

## 来源与边界

- 古典出处：[《星学大成》卷三](https://zh.wikisource.org/wiki/%E6%98%9F%E5%AD%B8%E5%A4%A7%E6%88%90_%28%E5%9B%9B%E5%BA%AB%E5%85%A8%E6%9B%B8%E6%9C%AC%29/%E5%8D%B703)
  “总论驾后神煞歌”（维基文库，作品为公共领域；页面文字许可为
  CC BY-SA 4.0，仅作传统名目核对，不复制其全文）；
- GoodStar `shensha.json` 1.0.0（CC BY 4.0）：七项的名称、id、年支
  取值与落宫，以及 `docs/SHENSHA.md` 的既有口径；
- Java 行为参照：`now_master_display_list` 存在 36 项、流年环使用
  `now_table`；本实现不读取或复制其 `.prop` 表，也不声称已覆盖其
  完整 36 项；
- 未实现：Java birth/now 双环的 66/36 完整显示名单、按实际当前日期/
  时辰计算 now 表、流年星体位置与月/日神煞；留待后续。

## 后果

- 流年环从 12 项增至 19 项，新增红鸾、天喜、血刃、浮沉、解神、天哭、
  披头七项；用户可在同一环内看到更多有公开出处的流年神煞；
- 驾前与驾后同宫时沿宫弧排布，现有窄环带和大限环位置不变，不需要
  显示模式切换；
- 仍未达到 Java 的 36 项显示名单：后续若继续扩展，应从公开经典或
  GoodStar 数据取条目，避免复制 `.prop`；
- 领域 `shensha()`、99 表、四柱与星格判定不受影响。
