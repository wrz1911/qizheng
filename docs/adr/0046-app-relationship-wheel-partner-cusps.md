# ADR-0046：应用关系盘圆盘叠加第二盘宫头

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：关系盘视图保存第二盘十二宫宫头的数值黄经；关系盘
  圆盘在第一盘浅灰宫头线上叠加第二盘细蓝宫头线；说明写明灰/蓝线含义；
  `qizheng.app` 与真实 LAP/截图验证通过。
- 范围：关系盘视图模型的数值宫头字段、圆盘绘制与说明文字；不改变宫头计算、
  圆盘参照系、跨盘相位/互落宫位、左侧表格或 LAP 状态
- 承接：[ADR-0042](0042-app-relationship-partner-cusps.md)、
  [ADR-0039](0039-app-western-relationship-chart.md)
- 说明：蓝线是关系盘常显信息的一部分，不增加显示模式、图例开关或图层面板。

## 背景

ADR-0042 已在关系盘页左上与“两盘十二宫宫头”表中并列两盘宫头，但圆盘上
仍只画第一盘宫头。项目待办把“在圆盘上叠加第二盘宫头”列为后续项。视图模型
已有第二盘的宫头文本，另需保留数值黄经用于按实际度数绘制。

## 决定

1. `WesternViewModel` 增加
   `std::array<double, western::kHouseCount> relationship_partner_cusps_deg`，
   由关系视图构建时从第二盘 `partner_view->chart.houses.cusp_longitudes_deg`
   复制；其他盘种保持零值。
2. 关系盘圆盘绘制在原有第一盘宫头线之后、黄道线之前，新增第二盘宫头线：
   - 每宫从 `aspect_circle`（0.40R）到 `zodiac_inner`（双轮 0.90R）画径向线；
   - 颜色为中等蓝灰色 `rgb(0x5f93b5)`，线宽 `0.75 × scale`；第一盘宫头线
     保持原浅灰色 `rgb(0xc5ccdd)`、`0.9 × scale`；
   - 蓝线只画完整十二宫宫头，不额外绘制第二盘宫数；宫数、宫制文字与中心
     相位参照系仍取第一盘。只有关系盘绘制蓝线，流年、本命、推运与组合盘
     不变。
3. 关系盘“说明”第 3 行改为
   “内圈第一盘（一），外圈第二盘（二）；灰线第一盘宫头，蓝线第二盘宫头。”
   让颜色对应两盘；左上“一/二”升中与左侧两盘宫头表保持不变。
4. 测试：
   - `qizheng.app` 关系盘视图测试核对
     `relationship_partner_cusps_deg[index]` 与第二盘 `Chart` 宫头逐项相等
     （容差 0），其余盘种保持默认零值；
   - 真实 LAP：关系盘与组合盘仍按既有流程运行，`state.relationship_partner_houses`
     12 段及第二盘面板更新验证通过；真实快照核对圆盘上蓝色第二盘宫头线与
     浅灰第一盘宫头线同时可见、位置对应左侧第二盘宫头数值、说明含灰/蓝线
     文字且无文字溢出。

## 后果

- 关系盘圆盘现在同时给出两套宫头线，便于把互落宫位与第二盘宫头方位对应；
  两套线叠加会增加圆盘线条密度，因此蓝线使用较细线宽，说明文字给出颜色
  图例；左侧表格仍是精确读数的位置。
- 圆盘宫头/宫数仍以第一盘为参照系；跨盘相位线不受影响。未加入第二盘宫数、
  线型开关、第二盘宫头颜色自定义或图层面板。
- 本轮不实现关系盘相位过滤/搜索、比较盘、推运双轮、主限或太阳弧角；
  README、APP、WESTERN、LAP 与 AGENTS 的边界同步更新。

## 参考

- [APP.md](../APP.md)、[LAP.md](../LAP.md)、[WESTERN.md](../WESTERN.md)、
  [README.md](../../README.md)、[AGENTS.md](../../AGENTS.md)；
- [western_view_model.hpp](../../app/src/western_view_model.hpp)、
  [western_view_model.cpp](../../app/src/western_view_model.cpp)、
  [western_page.cpp](../../app/src/western_page.cpp)、
  [app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0042](0042-app-relationship-partner-cusps.md)。
