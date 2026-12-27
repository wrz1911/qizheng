# ADR-0305：西洋月空亡 Lilly 半容许度的逐星容许度覆写

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`VoidOfCourseOptions` 末尾追加
  `std::array<double, kBodyCount> lilly_body_orbs_deg`（默认 Lilly 七政
  容许度：日 15、月 12、水 7、金 7、火 8、木 9、土 9，三王 0）；
  `void_of_course_moon` 校验每项有限、非负且小于 180°，并只在
  `VoidOfCourseModel::LillyMoiety` 的逐星容许度中采用；其余模型与默认
  结果不变；不修改 `Chart`、星历、盘种、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0218](0218-western-void-of-course-moon.md) 的月空亡定义、
  [ADR-0228](0228-western-void-of-course-lilly-orb.md) 的 Lilly 容许度
  变体、[ADR-0249](0249-western-void-of-course-moiety.md) 的
  `LillyMoiety` 共同半容许度模型，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 18 域“月空亡其他历史
  变体（逐星容许度覆写、其他作者差异等）”
- 决定：`LillyMoiety` 的逐星 Lilly 容许度从固定表改为可由选项显式覆写，
  默认值与既有表完全一致；月亮或某星的容许度为 0 时该星不参与 moiety
  匹配；只影响 `LillyMoiety`

## 背景

月空亡的 `LillyMoiety`（ADR-0249）以 Lilly 七政容许度的共同半容许度
`(moon_orb + body_orb) / 2` 判断分离与入相，其中各星容许度固定取自
Lilly 表（日 15、月 12、水 7、金 7、火 8、木 9、土 9，三王 0）。
缺口清单第 18 域仍记“月空亡其他历史变体（逐星容许度覆写、其他作者
差异等）未实现”。本仓库既有的 `PhasedAspectOptions` 已允许调用方覆写
星体容许度；为保持同一口径的可配置性，本轮为 `LillyMoiety` 追加以
`kBodyOrder` 顺序排列的逐星容许度覆盖，默认值仍为上述 Lilly 表。

## 决定

1. 在 `VoidOfCourseOptions` 末尾追加：
   - `std::array<double, kBodyCount> lilly_body_orbs_deg`，默认
     `{15, 12, 7, 7, 8, 9, 9, 0, 0, 0}`（顺序按 `kBodyOrder`：日、月、
     水、金、火、木、土、天王、海王、冥王）。
2. 每项须有限、非负且小于 180°，否则 `void_of_course_moon` 返回
   `void of course lilly body orbs must be finite, non-negative and
   less than 180 degrees`；校验在进入计算前始终进行，与所用模型无关。
3. `LillyMoiety` 使用 `options.lilly_body_orbs_deg`：
   - 月亮容许度为该项索引 1 的值；星体容许度按 `kBodyOrder` 索引；
   - 共同半容许度仍为 `(moon_orb + body_orb) / 2`；月亮或某星为 0 时
     该星不参与 moiety 匹配（共同半容许度为 0 的判定沿用既有逻辑）；
   - `LillyOrb`/`LillySeparating` 仍只用 `moon_applying_orb_deg` 与
     `moon_separating_orb_deg`，`Perfection` 不使用容许度；三者的结果
     不因 `lilly_body_orbs_deg` 改变。
4. 默认值与原固定表一致，既有月空亡结果、错误前缀与其它字段均不变；
   仅 `LillyMoiety` 的逐星容许度可被调用方显式调整。

## 测试

`tests/western_test.cpp`（`qizheng.western`）在既有月空亡分离/半容许度
测试块中新增（以太阳 11.5°、月亮 20°、相对速度 12°/日、8.5° 分离桩盘）：

- 太阳 Lilly 容许度覆写为 0（共同半容许度 6°）或月亮覆写为 1°（共同
  半容许度 8°）时，`LillyMoiety` 在 8.5° 分离下判空亡且无
  `previous_aspect`（默认 13.5° 下非空亡的既有测试保持）；
- 只把水星 Lilly 容许度改为 0 时结果不变（仍由太阳的
  `previous_aspect` 判非空亡）；
- 逐星容许度为负、180° 或 NaN 时返回错误；
- 既有 `Perfection`/`LillyOrb`/`LillySeparating`/`LillyMoiety` 与真实
  DE440s 测试继续通过。

## 后果

- 月空亡 `LillyMoiety` 的星体容许度可显式配置，默认仍与 Lilly 表一致；
  不改变其他模型、`Chart`、盘种、界面或 LAP。
- 未实现：其他作者的月空亡口径、逐星应用/分离容许度覆写、逐相位分层
  容许度、四星座影响判定、次相位、交点/莉莉丝参与、页面或 LAP。

## 来源与边界

`LillyMoiety` 的共同半容许度与默认 Lilly 七政容许度沿用
[ADR-0228](0228-western-void-of-course-lilly-orb.md) 与
[ADR-0249](0249-western-void-of-course-moiety.md)；逐星覆写只是把同一
公开 Lilly 表参数化，不复制第三方代码、数据表或字符串。
