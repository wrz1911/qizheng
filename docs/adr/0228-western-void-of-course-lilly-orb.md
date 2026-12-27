# ADR-0228：西洋月空亡的 Lilly 容许度变体

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `VoidOfCourseModel`（`Perfection`、
  `LillyOrb`）与 `void_of_course_model_name`；`VoidOfCourseOptions`
  追加 `model`、`moon_applying_orb_deg`；`VoidOfCourseResult` 追加
  `model`、`next_aspect_after_sign_exit`、`sign_mitigation`；位于
  `qizheng::western` 核心库；不修改 `Chart`、星历、盘种、应用界面、
  LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、相关 ADR 的后续说明；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0218](0218-western-void-of-course-moon.md) 的月空亡
  `void_of_course_moon`
- 决定：以模型选项追加 Lilly 容许度变体；默认 `Perfection` 保持
  ADR-0218 的全部结果与行为不变

## 背景

ADR-0218 的 `void_of_course_moon` 只判断月亮在离开当前星座前是否会
完成某个托勒密精确相位（合/六合/刑/拱/冲）。它明确不包含 Lilly 的
容许度口径、四星座例外或其他历史变体。

公开讨论对 Lilly 的月空亡口径存在不同解释：

- 一种公开解释按月亮在星座内的位置区分：在前 18° 时仍以“离开星座前
  完成精确相位”为准；在后 12°（星座内度数不小于 18°）时，若月亮在
  12.5° 应用容许度内对另一星座首十度（星座内度数小于 10°）的行星有
  应用相位，即使精确相位发生在离开星座之后，也不称空亡；
- 同一公开解释还提到月亮“分离”条件与 8.5° 分离容许度，并引用 Lilly
  对金牛、巨蟹、射手、双鱼四星座的“somewhat she performs it void of
  course”表述；
- 另有公开工具坚持只有“精确成相”才结束空亡，不以“已进入应用容许度”
  结束。

这些解释并不一致，不能称为唯一的 Lilly 规则。本轮只实现其中可明确
定义、可单测的“后 12°应用容许度”部分，并把四星座例外保留为信息
标记，不擅自改变空亡判定。

## 决定

1. 新增 `VoidOfCourseModel`：
   - `Perfection`：沿用 ADR-0218，只有当月亮在离开当前星座前会完成
     精确托勒密相位时才非空亡；
   - `LillyOrb`：在 `Perfection` 搜索无结果且月亮星座内度数不小于
     18°（星座后 12°）时，追加检查月亮对“另一星座且位于该星座前
     10°（星座内黄经按 `[0, 10)`）”的参与星体是否在
     `moon_applying_orb_deg`（默认 12.5°）内存在应用中的托勒密相位；
     存在时取最早精确者并判非空亡，其精确时刻可以在月亮离开当前
     星座之后。
2. `VoidOfCourseOptions` 追加：
   - `model`，默认 `Perfection`，保持旧调用结果不变；
   - `moon_applying_orb_deg`，默认 `12.5`，须有限、非负且小于 180°。
3. `VoidOfCourseResult` 追加：
   - `model`：实际使用的口径；
   - `next_aspect_after_sign_exit`：`next_aspect` 的精确时刻是否在
     离开当前星座之后（仅 `LillyOrb` 可能为真；`Perfection` 恒为假）；
   - `sign_mitigation`：月亮是否位于金牛、巨蟹、射手或双鱼；这只
     记录 Lilly 的例外语境，不改变 `void_of_course` 判定。
4. `void_of_course_model_name` 返回“精确成相”“Lilly 容许度”，未知
   枚举值返回空串。
5. 不包含：8.5° 分离条件、moiety/半容许度、月亮其他容许度数值、
   四星座改变空亡判定、次相位、交点/莉莉丝、行星其他历史变体、
   解释文本、盘面或 LAP；`LillyOrb` 下的应用判断仍按恒定黄经速度
   线性推算，不调用星历、不修改 `Chart`。

## 验证

- 桩测试覆盖：默认模型下月亮在后 12° 的容许度内应用仍为空亡；Lilly
  模型下同图非空亡、相位为太阳合相且 `next_aspect_after_sign_exit`
  为真；月亮星座内 17.9° 时两模型均为空亡、18.0° 时 Lilly 模型
  非空亡；应用容许度 11.9° 不命中、12.0° 命中、0° 不命中；
  目标在星座 9.9° 命中、10.0° 不命中；月亮在巨蟹时
  `sign_mitigation` 为真而白羊时为假；模型未知、容许度为负/180°/
  非有限时返回错误。
- 真实 DE440s 测试对真实本命盘与月亮改到 27° 巨蟹的构造盘，独立
  重算默认与 Lilly 两种口径下的最早相位、容许度弧距、首十度/另一
  星座条件与 `next_aspect_after_sign_exit`，逐项核对结果；
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面；本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 来源

- Lilly 对月空亡与金牛、巨蟹、射手、双鱼“somewhat she performs it
  void of course”的表述参考
  [The Astrology Podcast — Defining the Void of Course Moon](https://theastrologypodcast.com/transcripts/ep-292-transcript-defining-the-void-of-course-moon/)；
- 前 18°/后 12°、12.5° 应用容许度、另一星座首十度与“分离”条件的
  公开解释参考
  [VOID OF COURSE MOON](https://geocities.restorativland.org/Athens/Delphi/1601/void.html)；
- 只以精确成相结束空亡的相反口径参考
  [void-of-course Moon](https://api.asktian.com/systems/voidMoon)；
- 本仓库只按上述公开描述与自身 `Chart` 黄经/速度数据独立设计模型、
  边界与验证，不复制其代码、数据表、字符串表或软件资源；不包含
  上述未实现条件、其他作者差异或 `Chart`/界面/LAP 接入。

## 后续

- 8.5° 分离条件与 Lilly 共同半容许度（moiety）模型由
  [ADR-0249](0249-western-void-of-course-moiety.md) 的
  `LillySeparating` 与 `LillyMoiety` 提供；本 ADR 的 `LillyOrb`
  口径不变。
