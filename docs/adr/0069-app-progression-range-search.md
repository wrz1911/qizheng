# ADR-0069：应用推运日期范围搜索

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：推运页顶部加入“推运搜索”按钮，复用流年
  搜索面板与 LAP 的 `transit_search.*` 对象；调用
  `make_progression_search_result`；两张推运页截图和新增推运搜索截图
  已重拍。构建与测试、真实 LAP 验证通过。
- 范围：`app/src/transit_search.*`、`app/src/shell.*`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/LAP.md`、
  `docs/APP.md`、`docs/WESTERN.md` 与截图；不改盘种菜单、推运图表
  或七政页面
- 承接：[ADR-0054](0054-app-transit-range-search.md)、
  [ADR-0068](0068-western-progression-range-search.md)
- 说明：Java 的流年/次限搜索菜单只作功能范围参照；本应用沿用现有
  libliui 搜索面板和自有领域 API，不复制 Java 源码或资源。

## 背景

ADR-0068 已提供 `find_progression_aspects`，但应用仍只有流年页的
“流年搜索”面板。推运页没有范围搜索入口；若直接新增第二套面板，会
重复大量布局、焦点、翻页与 LAP 状态代码。

## 决定

1. 复用面板与对象：
   - `chart_has_search_panel` 把流年与推运都视为可搜索盘种；按钮文案由
     `chart_search_label` 给出“流年搜索”/“推运搜索”，面板标题与
     “流年星体/推运星体”标签随盘种变化；
   - 保留 `transit_search.*` 字段、按钮与按钮动作对象 ID，避免破坏既有
     LAP 调用方；`topbar.transit_search` 节点在流年页名“流年搜索”、在
     推运页名“推运搜索”；
   - 新增 `state.transit_search_mode`，值为 `transit`、`progression`
     或 `none`（非搜索页）。
2. 结果模式与隔离：
   - `TransitSearchCurrent` 增加 `progression` 标志；结果摘要、行与
     预填只对同一搜索模式生效；
   - 切换盘种关闭面板但保留最近结果；返回同一搜索页可预填，切换到另一
     搜索页不会误用旧结果；LAP 的分页和页码状态也只在当前模式有匹配
     结果时计数；
   - 盘种切换、第一盘输入提交、第二次失败等沿用流年搜索的既有清理/
     保留规则。
3. 推运搜索行为：
   - 新增 `make_progression_search_result`：以当前西洋本命盘调用
     `find_progression_aspects`，显式启用
     `progression.allow_converse=true`，目标范围可早于本命；采样步长
     与事件上限使用领域默认值；
   - 摘要以“推运”开头，事件行以“推”与年龄标记，如
     `2048-03-26 05:26:46 UT1 推日→天 刑相 90.00° · 22.651 年`；
     时间仍显示为 UT1；
   - 搜索失败显示“推运搜索失败：…”，保持面板与上一次结果；
     第一盘不可用时提示无法搜索推运相位。
4. 界面与测试：
   - 新增 `app/tests/app_test.cpp` 对 `make_progression_search_result`
     与流年/推运搜索模式隔离的断言；
   - 真实 LAP 在推运页验证顶部按钮名称、打开面板、2025-08-01 至
     2060-08-01 太阳搜索得到 5 条（首条 0 岁推日→日合相，后续含年龄
     22.651 年的刑相）、`state.transit_search_mode=progression`；
   - 重拍两张推运页截图（新按钮可见），新增
     `qizheng-western-progression-search-2025.png`。

## 验证

- `qizheng.app` 与真实 LAP 通过；默认 18/18、应用 19/19、严格警告
  19/19 无警告；Markdown 链接与 `git diff --check` 通过。
- 真实 LAP 流年搜索原有流程保持不变；推运页按钮存在且面板标题/结果为
  推运模式。

## 来源与边界

- 领域：`find_progression_aspects`（ADR-0068）；
- 应用面板：既有 `transit_search.*` 控件、焦点、翻页与结果输出；
- 未实现内容：主限搜索、太阳弧搜索、多颗推运体一次搜索、推运搜索按
  容许度过滤；领域的目标日期精度限制沿用 ADR-0068。

## 后果

- 用户可在推运页直接搜索次限推运的精确相位日期，结果行带年龄；流年
  搜索的交互与 LAP 兼容性不变；
- 推运搜索与流年搜索共用面板，新增按钮仅出现在两个搜索盘种的顶部；
  其他盘种页面与既有截图不受影响。
