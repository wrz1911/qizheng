# ADR-0028：应用补齐神煞剩余三规则与左栏紧凑布局

- 状态：已接受（2026-12-25）
- 后续（2026-12-26）：左栏神煞规则保留，99 表网格与左栏坐标由
  [ADR-0055](0055-qizheng-shensha-ring.md) 重排；本决定保留历史记录。
- 实现状态（2026-12-25）：领域增加只读 `shensha_stem_ranges()`；七政四余
  左栏显示十二长生、隔角与十二段干神起止宿度，99 表改为 9 列 × 11 行，
  说明合并为两行；视图/领域测试、真实快照与文档已更新。
- 范围：神煞领域只读范围 API 与七政四余左栏布局；不改神煞取值、表值、
  落宫算法、输入字段、命令行或显示模式
- 承接：[ADR-0010](0010-shensha-tables-and-rules.md)、
  [ADR-0012](0012-app-rule-summary-and-explicit-pillars.md)、
  [ADR-0015](0015-single-page-light-chart-ui.md)、
  [ADR-0024](0024-app-complete-shensha-tables.md)
- 说明：不增加显示模式、标签页、弹层或“摘要/完整”切换；所有内容仍在
  单一整页浅色盘面上常显。

## 背景

ADR-0024 已在七政四余左栏显示全部 99 张神煞表，并保留空亡、孤虚、
四煞三条规则。领域 `shensha()` 还返回十二长生、隔角与干神起止宿度，
但界面此前没有单独显示后三条规则，文档也把它们列为未展示项。

左栏已从 y=78 排到 y=846（页脚），没有可直接插入三至六行的空余区域：

- 三条主规则占 362–425；
- 99 表紧凑网格占 432–600（8 列 × 12 行，每行 14）；
- 宽表块占 600–642；
- 卦气标题/内容占 654–705；
- 说明标题与四行占 717–831；
- 页脚分隔线在 838。

因此补齐规则必须同时压缩排版，但不能隐藏已有信息或引入新页面/切换。

## 决定

1. 领域新增只读数据接口（不改任何既有规则或数据结构）：

   ```cpp
   inline constexpr std::size_t kShenshaStemRangeCount = 12;
   struct ShenshaStemRange {
       ShenshaValue value;
       MansionPosition from;
       MansionPosition to;
       ShenshaPlacement placement;
   };
   std::array<ShenshaStemRange, kShenshaStemRangeCount>
   shensha_stem_ranges() noexcept;
   ```

   十二项按 GoodStar 数据顺序（壬、癸、艮、甲、乙、巽、丙、丁、坤、
   庚、辛、乾）返回；`from`/`to` 为起止宿度（含古度与 360 度），
   `placement` 为该范围经过的两宫。数据与落宫仍来自原有
   `goodstar_shensha.inc` 和 `shensha_palaces`，没有新增来源。
2. `ChartViewModel` 增加三条规则的格式化文本：
   - `shensha_long_life[2]`：按子至亥分两行、每行 6 支，显示
     “地支 + 完整阶段名”，如“子死 丑墓 寅绝 卯胎 辰养 巳长生”与
     “午沐浴 未冠带 申临官 酉帝旺 戌衰 亥病”；
   - `shensha_ge_jiao`：隔角八支一行，如“未 申 戌 亥 丑 寅 辰 巳”；
   - `shensha_stem_ranges[3]`：十二段干神分三行、每行 4 项，显示
     “干神 + 起宿度 → 止宿度”，如“壬危6→室4”“巽轸1→轸16”。
3. 左栏“神煞（99 表）”重排为：
   - 空亡、孤虚、四煞三条主规则保留 21px 行高，值列从 x=30+46 调整
     为 x=30+60，给“干神起止宿度”标签留出对齐宽度；
   - 新增六行紧凑规则（428–500，行高 12，标签 9.2、值 9.4）：
     十二长生两行、隔角一行、干神起止宿度三行；分隔线移至 501；
   - 99 表紧凑网格改为 9 列 × 11 行，行高 13、列宽 40、值偏移 21，
     起点 505；长名与干/卦表仍为 2 列宽格，行高同步 13；
   - 卦气标题/内容移至 699/729；说明标题/两行内容移至 759/789，
     原四行合并为两行（保留授时历宿度、四柱来源、大限起岁年格与页脚索引）；
   - 页脚分隔线/文字仍为 838/846，底部留出与原先相近的空隙。
4. 干神起止宿度块显示十二段起止宿度本身；每项经过的两宫不在此块重复，
   继续由 99 表的“值 → 落宫”显示，并由 `shensha_stem_ranges()` 的
   `placement` 提供。十二长生与隔角显示其计算结果，不增加规则解释文本。
5. `qizheng.shensha` 核对新 API 的 12 项顺序、干/卦名、起止宿（宿与
   古度/360 度）和落宫顺序；`qizheng.app` 核对三条新规则的格式化文本；
   真实快照核对左栏无重叠，9 列 × 11 行仍可读。不新增 LAP 对象或状态。
6. 不实现 `otherReadings`、`Chart` 接入、显式年柱/月支直接选择器或
   神煞自动读取四柱；这些仍是后续工作。

## 后果

- 七条神煞规则（六条进入 `ShenshaResult`，卦气独立）全部能在同一整页
  看到；十二长生、隔角、干神起止宿度不再只是领域 API；
- 左栏比此前更密：99 表由 8 列变 9 列、行高 14→13；说明由四行变两行。
  不减少任何已有表值与文字，仍受 1620×880 默认窗口和 1640×900 页面
  基准的等比缩放约束；
- 干神起止宿度显示起止宿度而非经过宫名；落宫仍可从 99 表的
  “值 → 落宫”读取，领域 API 保留两者；
- 领域接口只增不改，现有 `shensha()`、`shensha_palaces()` 与 99 表测试
  继续通过。

## 参考

- [SHENSHA.md](../SHENSHA.md)、[APP.md](../APP.md)；
- [shensha.hpp](../../include/qizheng/shensha.hpp)、
  [shensha.cpp](../../src/shensha.cpp)、
  [shensha_test.cpp](../../tests/shensha_test.cpp)、
  [view_model.hpp](../../app/src/view_model.hpp)、
  [view_model.cpp](../../app/src/view_model.cpp)、
  [page.cpp](../../app/src/page.cpp)、
  [app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0010](0010-shensha-tables-and-rules.md)、
  [ADR-0024](0024-app-complete-shensha-tables.md)。
