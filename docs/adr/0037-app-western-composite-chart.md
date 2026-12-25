# ADR-0037：应用接入西洋组合盘（双盘启动输入）

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：`qizheng.app` 增加“组合盘”盘种；盘种菜单扩为
  七项；第二盘时间/坐标由 `--partner-*` 启动选项提供；组合盘单轮页面、
  视图模型、LAP 对象与真实快照均已接入。
- 范围：应用盘种/菜单、第二盘启动输入、组合盘视图与单轮页面、LAP；
  依赖 [ADR-0036](0036-western-composite-domain.md) 的组合中点盘领域
- 承接：[ADR-0018](0018-in-app-time-location-input.md)、
  [ADR-0035](0035-western-relationship-domain.md)、
  [ADR-0036](0036-western-composite-domain.md)
- 说明：组合盘是独立盘种，不是关系盘或本命页的显示模式；面板仍是原有
  七字段“第一盘”输入，第二盘输入暂只由启动参数给出，未增加显示模式、
  主题或第二个页面。

> 后续：[ADR-0038](0038-app-partner-input-panel.md) 已接入第二盘输入
> 面板，并把未覆盖字段改为随第一盘当前值动态跟随；本 ADR 的启动参数
> 与组合盘单轮页保持不变。[ADR-0040](0040-western-composite-reference-place.md)
> 已实现参考地点宫头法领域，[ADR-0041](0041-app-composite-reference-place.md)
> 已把方法选择与参考地点输入接入应用；默认中点法保持不变。

## 背景

ADR-0036 已提供 `western::build_composite_chart`，但应用仍只有六个盘种、
组合盘领域也没有界面。组合盘需要两张本命盘：

- 第一盘已有星盘时刻、地点与宫制输入（启动参数或“时间/地点”面板）；
- 第二盘需要独立的时刻与地点；把它加入现有固定 540×610、七字段面板会
  超出页面高度，并混入四柱用时、流年虚岁、返照/共享目标等与组合盘无关
  的字段。

因此本轮先把第二盘输入放在启动参数中，验证组合盘视图、菜单、页面与
LAP；第二盘的界面输入与关系盘页面留待后续 ADR。组合盘页面可复用西洋
单轮布局，因为领域结果已是一张合成盘（十曜、宫头、相位齐全），只需
在左栏补充第一盘/第二盘信息，并在右侧标明速度不参与合成。

## 决定

1. `ChartKind` 增加 `WesternComposite`，中文标签“组合盘”，LAP/CLI 标识
   `composite`；菜单顺序为七政四余、西洋占星、太阳返照、太阴返照、
   流年、推运、组合盘。`--chart-kind composite` 与中文“组合盘”使用同一
   解析。
2. 第二盘启动输入：
   - `--partner-utc TIME` 或 `--partner-ut1 TIME`（互斥）给出第二盘民用
     时，经与应用相同的民用时解析/换算得到 TDB/UT1；
   - 或 `--partner-jd-tdb VALUE` 与 `--partner-jd-ut1 VALUE` 成对给出原始
     儒略日；
   - `--partner-latitude`/`--partner-longitude` 给出第二盘坐标，未给出时
     取第一盘坐标；第二盘未给出时间时取第一盘时刻；
   - 两盘共用当前 `--house-system`/面板宫制；第二盘暂无四柱、返照目标、
     共享目标等输入；
   - 民用时与原始儒略日两组互斥，`--partner-jd-*` 必须成对；第二盘坐标
     沿用西洋盘的经纬度范围；非法组合在启动解析阶段以非零退出码拒绝。
3. 新增 `make_western_composite_view_model(provider, base_request,
   partner_request)`：分别用 `make_western_view_model` 建两张盘，再调用
   `western::build_composite_chart`。返回的 `WesternViewModel` 容器沿用
   第一盘的 `chart.request`/`orientation`，但把 `chart` 的星体黄经/星座/
   宫位/宫头/角度/相位与格式化表替换为合成结果；星体速度显示“—”、
   逆行标志为 false（不合成速度）。`composite_rows` 依次为“第一盘”
    “第二盘”“地点一”“地点二”“说明 中点合成 · 不合成速度”。
4. 组合盘单轮页面复用西洋页：
   - 页头标题“组合盘”、副标题“组合中点盘 · 宫制”，右侧以简短坐标显示
     两盘地点；页脚列出第一盘/第二盘 TDB、UT1 与星历来源；
   - 左栏为“组合盘面”“组合十二宫宫头”“说明”“组合”；说明写明星体取
     两盘黄经较短弧中点、宫头取两盘宫头中点并按中天对齐 180°、速度与
     逆行不参与合成、相位只计合成十曜黄经；
   - 右侧为“组合十曜”（星座度数、合成宫位，速度“—”）与“组合相位”；
     组合盘不显示双方各自盘面、关系盘跨盘相位或比较盘并排数据；
   - 合成盘构建失败或第二盘不可用时，组合盘页显示不可用说明，其他盘种
     不受影响。
5. 面板提交时只修改第一盘时刻/地点/宫制；第二盘请求保持不变，仅同步
   宫制。提交后重建七政、西洋本命、返照、流年、推运、组合盘与共享状态；
   切换盘种不改变已提交的两盘值。
6. LAP 新增 `chart_menu.composite`（第 7 项）与 `state.composite`（第一盘/
   第二盘 UT1、两盘地点、合成说明）；`state.chart_kind` 增加 `composite`。
   `qizheng.app` 核对七项菜单标签/选中标志与点击“组合盘”切换；桩
   provider 核对组合盘视图标题/副标题、五行信息、合成黄经与角度、速度
   “—”、相位条数与非法第二盘；真实 LAP 从“西洋占星”经菜单切到
   “组合盘”，核对两盘 UT1 与地点，修改第一盘时刻/经度并应用后组合盘
   状态与快照更新；重拍七盘种菜单截图。七字段输入面板不变。
7. 本轮不实现第二盘的界面输入、关系盘应用页、比较盘、由合成中天重新
   计算宫头、主限或太阳弧角；这些保留后续 ADR。

## 后果

- 应用现有七个盘种；组合盘可以经启动参数提供第二盘后浏览和验证，但
  普通用户仍不能通过界面编辑第二盘；
- 组合盘视图借用第一盘的 `ChartRequest` 容器，只用于页面复用；真实
  时刻/地点以 `composite_rows` 与页脚为准，不将第一盘时刻当作合成时刻；
- 关系盘与组合盘都需要两张本命盘，后续设计第二盘面板或独立输入浮层
  时应同时服务两个盘种，并保持现有 540×610 面板的第一盘输入不变；
- 七盘种菜单与七字段面板的测试、LAP、截图与文档同步更新。

## 参考

- [APP.md](../APP.md)、[LAP.md](../LAP.md)、[WESTERN.md](../WESTERN.md)、
  [README.md](../../README.md)、[AGENTS.md](../../AGENTS.md)；
- [shell.hpp](../../app/src/shell.hpp)、[shell.cpp](../../app/src/shell.cpp)、
  [western_view_model.hpp](../../app/src/western_view_model.hpp)、
  [western_view_model.cpp](../../app/src/western_view_model.cpp)、
  [western_page.cpp](../../app/src/western_page.cpp)、
  [main.cpp](../../app/src/main.cpp)、[app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0036](0036-western-composite-domain.md)、
  [ADR-0035](0035-western-relationship-domain.md)、
  [ADR-0018](0018-in-app-time-location-input.md)。
