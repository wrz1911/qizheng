# ADR-0358：应用古典行星光线传递与收集视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternLightTransferViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternLightTransferViewModel> light_transfer`；新增
  `make_western_light_transfer_view_model(chart, orbs)`（默认
  `AspectOrbs{}`）；`app/src/western_view_model.cpp` 调用
  `translations_of_light(chart, orbs)` 与
  `collections_of_light(chart, orbs)` 并经 `aspect_name` 生成传递/收集
  文本与摘要；`app/src/main.cpp` 在本命视图初始构建与每次重建后填充该
  字段，并新增只读 LAP 状态 `state.light_translations`、
  `state.light_translations_list` 与 `state.light_collections`；不改变
  页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0185](0185-western-translation-collection-of-light.md) 的
  光线传递与收集领域 API（`translations_of_light(chart, orbs)`：
  传递者比源星/目标星都轻，与源星在容许度内分离、与目标星在容许度内
  入相；`collections_of_light(chart, orbs)`：收集者比两星都重，两星均
  与收集者入相且彼此当前不成相；七古典行星、按 `AspectOrbs` 匹配相位、
  入相/出相由双方当前速度与角距误差方向判定），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “古典参数”节光线传递/
  收集条目“尚未接入盘面或 LAP”的现状

## 背景

光线传递与收集领域 API 已由 ADR-0185 提供：只读取七古典行星的黄经与
视黄经速度，按 `AspectOrbs` 匹配相位（默认合、六合、刑、拱、冲；六个
次相位字段显式赋值时参与），按迦勒底轻重序与当前入相/出相判定传递/
收集事件；不读取外行星、宫头或地球定向，不调用星历。应用侧已有接纳、
宫神星、喜乐宫、尊贵评分与定位星链等古典参数语义视图，但光线传递与
收集仍无应用视图或 LAP；本轮沿用既有语义接入做法，只做该视图及只读
LAP 状态，不改变界面视觉。

## 决定

1. 在应用视图模型新增 `WesternLightTransferViewModel`（`summary`、
   `translations`、`translations_text`、`collections`、
   `collections_text`），并在 `WesternViewModel` 中追加可选
   `light_transfer`；新增
   `make_western_light_transfer_view_model(chart, orbs)`。
2. 计算口径：
   - 以 `orbs`（默认 `AspectOrbs{}`：合、六合、刑、拱、冲；六个次相位
     字段显式赋值时参与）调用 `translations_of_light(chart, orbs)` 与
     `collections_of_light(chart, orbs)`，任一失败即返回带
     `light transfer view` 上下文的错误；
   - `translations` 每条为 `传递者 传递 源星 源相位（源角距误差°）→
     目标星 目标相位（目标角距误差°）`，如 `月亮 传递 太阳 合相
     （7.779°）→ 火星 合相（5.221°）`；
   - `collections` 每条为 `收集者 收集 第一星 第一相位（第一角距误差°）/
     第二星 第二相位（第二角距误差°）`；空时为空列表与空文本；
   - `summary` 为 `传递 N 条 · 收集 M 条`；`translations_text` 与
     `collections_text` 分别以 ` · ` 连接。
3. `app/src/main.cpp` 在本命视图初始构建与每次重建后调用上述函数并
   填充 `WesternViewModel::light_transfer`；LAP 新增只读
   `state.light_translations`（摘要）、`state.light_translations_list`
   （传递文本）与 `state.light_collections`（收集文本）；不改页面、
   盘种、布局、绘制或截图。
4. 真实 LAP 读取（默认测试盘）：`state.light_translations` 为
   `传递 3 条 · 收集 0 条`；`state.light_translations_list` 为 3 条
   （首条 `月亮 传递 太阳 合相（7.779°）→ 火星 合相（5.221°）`，另两条
   为水星传递太阳→木星/土星的拱相）；`state.light_collections` 为空；
   启动到读取约 7.91 秒。
5. 验证：`app/tests/app_test.cpp` 在本命盘上独立调用
   `translations_of_light`/`collections_of_light(chart)` 核对 `summary`、
   传递/收集逐条文本与两个连接字段；负 `opposition_deg` 返回错误；三套
   构建零告警，CTest 19/19、20/20、20/20，文档相对链接扫描 0 缺失，
   `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命七古典行星的光线传递与收集事件（传递者/收集者、
  源/目标星、相位与角距误差）；每次本命视图重建计算一次（只用七古典
  黄经与速度，不调用星历），不进入每帧绘制；真实星历下启动到读取完成
  约 7.91 秒。
- 页面、盘种、视觉与截图不变；本视图不含象征星/宫主判断、历史/未来
  入相搜索、外行星参与、解释文本或页面。

## 来源与边界

- 光线传递/收集的定义、轻重序、相位匹配与入相/出相判定沿用
  [ADR-0185](0185-western-translation-collection-of-light.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0357](0357-app-dispositor-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
