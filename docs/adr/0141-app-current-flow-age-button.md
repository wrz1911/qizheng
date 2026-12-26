# ADR-0141：输入面板按当前日期填流年虚岁

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：输入面板“流年虚岁”字段右侧新增“当前”按钮，
  按当前本地日历年与星盘出生年份填入 `当前虚岁 = 当前年份 - 出生年份
  + 1`，只写草稿并聚焦字段，仍需“应用”；应用测试、真实 LAP、三套构建
  与严格警告构建通过；仅重拍输入面板截图
- 范围：`app/src/shell.hpp`、`app/src/shell.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/JAVA-RENDERING.md`、`README.md`、`AGENTS.md`；不改领域
  `limit_ranges`、虚岁年柱推导、星盘时刻或四柱计算，不改其他页面
- 承接：[ADR-0026](0026-app-flow-year-age.md) 的流年虚岁输入与年柱
  推导、[ADR-0027](0027-current-limit-segment-highlight.md) 的大限/年格
  高亮与 [ADR-0139](0139-qizheng-limit-year-tip.md) 的年格行限提示；
  对照 Java `ChartData.current_age` 补上“当前年份推算虚岁”的入口
- 决定：复用现有输入面板与草稿机制，不新增常驻面板、盘面环层、命令或
  主题；不复制 Java Moira 的 GPL 代码、`.prop` 表或截图资源

## 背景

Java 的 `ChartData` 在每个盘面写入当前虚岁：

```java
int[] date_buf = now.getNowDay();
current_age = date_buf[0];
date_buf = birth.getBirthDay();
current_age -= date_buf[0] - 1;
```

即当前日历年减出生年份加一；此年龄又用于当前大限、流年、小限与月限
等显示。本应用把流年虚岁设计为面板中的显式草稿，需要用户填写并
“应用”后才在盘面高亮和推导。该设计保持盘面确定、截图可复现，但用户
要自己计算当前虚岁。本轮只补“把当前虚岁算出来并填入草稿”的入口，
不把实时日期直接注入盘面。

## 决定

1. 输入面板“流年虚岁”字段由 500 宽收窄为 390，右侧同高放置 100 宽的
   “当前”按钮（面板内 `x + 420`、`y + 360`），与字段之间留 10 像素
   间距；其余控件位置、面板尺寸、Tab 字段顺序不变。
2. 内部 `fill_current_flow_age` 取出生年份：
   - 先取“星盘时刻”字段草稿去空白后的文本；
   - 草稿为空时回退到 `ChartInputCurrent::civil_time_text`（已提交
     民用时刻）；两者都为空则报错。
   出生年份用现有 `parse_civil_time` 解析。当前年份取本机
   `std::time` + `std::localtime` 的日历年，计算
   `当前年份 - 出生年份 + 1`。
3. 结果只写入 `input_edits[7]` 并聚焦“流年虚岁”字段，清除输入错误；
   不置 `input_apply_requested`，不重建视图、盘面或 LAP 的
   `state.flow_age`。范围校验仍由“应用”完成（示例盘 1..100）。
4. 错误文本：
   - 星盘时刻无民用日期：“星盘时刻没有民用日期，无法填入当前虚岁”；
   - 时刻格式无效：“星盘时刻格式无效，无法填入当前虚岁：…”；
   - 当前年份早于出生年份：“当前年份早于出生年份，无法填入当前虚岁”；
   - 写入失败：“无法写入流年虚岁字段”。
   均保留面板与原草案。
5. 指针路径与 LAP 共用同一逻辑：新增 `input.flow_now` 按钮对象（名称
   “填入当前虚岁”）及 `ShellInputLayout::flow_age_now_button`；外壳
   绘制按钮、维护悬浮状态，按下时调用同一函数。LAP 点击由既有对象到
   指针事件的映射转成同一按下处理。
6. 不实现 Java 的“当前虚岁常显”、当前大限/小限自动定位、now 环或
   按当前日期计算流年神煞；这些仍留待后续里程碑。

## 依据

- Java `ChartData.current_age` 的口径是公历年份差加一，而不是按生日
  换算的周岁；
- 本应用已有“草稿 → 应用”的输入模型，按钮只填草稿可以保留既有
  校验、视图重建与 LAP 状态语义；
- 当前年份依赖运行环境，应用测试和 LAP 测试按同一机器的本地年份动态
  计算期望值，不写死 2026；出生年份用固定示例盘值以确定算式。

## 验证

- `qizheng.app` 核对输入面板“当前”按钮在草稿民用时 2025-08-01 下
  填入 `当前本地年份 - 2025 + 1`、聚焦流年虚岁、无错误；核对星盘时刻
  草稿和已提交民用时刻都为空时点击按钮显示“星盘时刻没有民用日期”
  且不写草稿；核对仅有已提交民用时刻、草稿为空时回退成功；
- 真实 LAP 默认盘无民用时刻时错误正确；先输入并应用
  2000-01-01T12:00:00，再打开面板点“当前”，草稿为当前年份 - 2000 + 1，
  应用前 `state.flow_age` 仍为空，应用后 `state.flow_age` 与草稿一致，
  流年年柱、大限宫与小限宫非空；
- 输入面板截图重拍显示字段与“当前”按钮；其余七政、西洋与比较盘截图
  不变。

## 参考

- [APP.md](../APP.md)、[LAP.md](../LAP.md)、[JAVA-RENDERING.md](../JAVA-RENDERING.md)；
- [shell.hpp](../../app/src/shell.hpp)、[shell.cpp](../../app/src/shell.cpp)、
  [main.cpp](../../app/src/main.cpp)、[app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0026](0026-app-flow-year-age.md)、[ADR-0027](0027-current-limit-segment-highlight.md)、
  [ADR-0139](0139-qizheng-limit-year-tip.md)。
