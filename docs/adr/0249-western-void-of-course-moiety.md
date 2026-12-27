# ADR-0249：西洋月空亡的 Lilly 分离与半容许度模型

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`VoidOfCourseModel` 追加
  `LillySeparating` 与 `LillyMoiety`；`VoidOfCourseOptions` 追加
  `moon_separating_orb_deg`（默认 8.5°）；`VoidOfCourseResult` 追加
  `previous_aspect`；位于 `qizheng::western` 核心库；不修改
  `Perfection`、`LillyOrb` 的结果与名称、`Chart`、星历、盘种、应用
  界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0218](0218-western-void-of-course-moon.md) 与
  [ADR-0228](0228-western-void-of-course-lilly-orb.md) 的后续说明；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0218](0218-western-void-of-course-moon.md) 的精确成相
  月空亡与
  [ADR-0228](0228-western-void-of-course-lilly-orb.md) 的 Lilly 容许度
  变体
- 决定：以独立模型追加 8.5° 分离容许度条件与 Lilly 半容许度（joint
  moiety）判断，不改写既有 `Perfection`/`LillyOrb` 口径

## 背景

[ADR-0228](0228-western-void-of-course-lilly-orb.md) 只实现了 Lilly
容许度解释中的“后 12°对另一星座首十度行星、12.5° 应用容许度”部分，
并明确记录尚缺“8.5° 分离条件”与“moiety/半容许度”。公开讨论对 Lilly
月空亡存在多种解释：

- 一份公开说明称 Lilly 对月亮允许 12.5° 应用容许度与 8.5° 分离
  容许度，并强调月亮须先“分离”于上一个相位（
  [VOID OF COURSE MOON](https://geocities.restorativland.org/Athens/Delphi/1601/void.html)）；
- 另一类讨论把“apply to”定义为进入两颗星体的共同半容许度（joint
  moiety），并认为月亮只有走出上一个相位的共同半容许度才算“separated”
  （[Considerations Before Judgement - Void of Course](https://web.archive.org/web/20210615013350/http://www.horary.com/sward/Consids.html#2)）；
- 同一讨论还区分“在离开星座前进入容许度”与“在离开星座前完成精确
  相位”，二者并不等价。

这些解释并不合并为唯一的普遍规则。本轮把两个可明确单测的条件分别
做成独立模型，避免改动既有结果。

## 决定

1. `VoidOfCourseModel` 追加：
   - `LillySeparating`：在 `LillyOrb` 的精确成相与后 12°应用规则
     基础上，若月亮仍处于上一个已过精确相位的分离容许度
     `moon_separating_orb_deg`（默认 8.5°）内，记录
     `previous_aspect` 并判非空亡；
   - `LillyMoiety`：采用与 ADR-0200 默认一致的 Lilly 七政容许度
     （日 15、月 12、水 7、金 7、火 8、木 9、土 9；三王 0），以两颗
     星体的半容许度之和 `(moon_orb + body_orb)/2` 作为共同容许度；
     任一星体容许度为 0 时不参与该模型。月亮若仍处于上一个已过精确
     相位的共同容许度内，记录 `previous_aspect`；若在离开当前星座前
     进入下一次相位的共同容许度（`next_exact_days − orb / |相对速度|
     < sign_exit_days`），即使精确相位发生在离开星座之后，也判非
     空亡。该模型不使用后 12°首十度特别规则，也不使用
     `moon_applying_orb_deg` 与 `moon_separating_orb_deg`。
2. `VoidOfCourseOptions` 追加 `moon_separating_orb_deg`（默认 8.5°）；
   它只由 `LillySeparating` 使用，须有限、非负且 <180°（与
   `moon_applying_orb_deg` 同样在每次调用时校验）。
3. `VoidOfCourseResult` 追加 `previous_aspect`：记录最近一次尚未离开
   的已过相位（`LillySeparating` 用分离容许度，`LillyMoiety` 用共同
   容许度）；`days_from_chart` 为负的已过天数（0 表示当前正处精确
   相位）。`LillySeparating`/`LillyMoiety` 的 `void_of_course` 等于
   `!next_aspect && !previous_aspect`；`Perfection`/`LillyOrb` 保持
   `void_of_course == !next_aspect`，且 `previous_aspect` 为空。
4. 新模型的 `next_aspect` 仍取合格相位中精确时刻最早者；
   `next_aspect_after_sign_exit` 在精确时刻不早于离开星座时时为真
   （`LillyMoiety` 可在“已进入容许度但尚未精确”时出现）。
5. `void_of_course_model_name` 追加“Lilly 分离容许度”“Lilly 半容许度”；
   未知枚举值仍返回空串。
6. 不调用星历、不修改 `Chart`、既有模型结果、盘种、界面或 LAP；
   不包含次相位、交点/莉莉丝、其他作者的历史差异、偶然尊贵或解释
   文本。`LillyMoiety` 的星体容许度为固定 Lilly 默认值，不提供逐星
   覆写。

## 验证

- 桩测试：
  - 既有模型名称与非法枚举值检查更新为 4 个模型；
  - 月亮 20° 白羊、其余星体放到远离主要相位容许度的位置：
    - 太阳 11.5°（分离 8.5°）：`LillySeparating` 与 `LillyMoiety`
      均由 `previous_aspect`（太阳合相，`days_from_chart=-8.5/12`）
      判非空亡，且无 `next_aspect`；`Perfection`/`LillyOrb` 为空亡；
      分离容许度改为 8.4° 时 `LillySeparating` 为空亡；
    - 太阳 11.4°（分离 8.6°）：`LillySeparating` 为空亡，
      `LillyMoiety` 由共同半容许度 13.5° 判非空亡；分离容许度改为
      8.6° 后 `LillySeparating` 也非空亡；
    - 太阳 6.5°/6.4°（分离 13.5°/13.6°）：`LillyMoiety` 在 13.5°
      判非空亡、13.6° 判空亡；
    - 太阳 34°（14° 间隔、精确在离开星座后 14/12 天）：
      `Perfection`/`LillyOrb`/`LillySeparating` 为空亡，
      `LillyMoiety` 由“离开星座前进入共同半容许度”判非空亡，
      `next_aspect` 为太阳合相、`next_aspect_after_sign_exit` 为真；
      将 `moon_applying_orb_deg` 改为 0 不影响 `LillyMoiety`；
    - 太阳 43°（23° 间隔、进入容许度也在离开星座后）：四个模型均
      为空亡；
  - 已有 Lilly 夹具（月亮 27°、太阳 39°）：`LillySeparating` 与
    `LillyMoiety` 均沿用后 12°应用规则的太阳合相并判非空亡；
    `LillySeparating` 把 `moon_applying_orb_deg` 改为 11.9° 后转
    为空亡；
  - 验证 `moon_separating_orb_deg` 为 -1°/180°/非有限值时返回错误。
- 真实 DE440s：
  - 对真实本命盘以 `Traditional`/`Modern` 两范围、对月亮改到 117° 的
    构造盘以 `Traditional` 范围，分别独立重算 `LillySeparating` 与
    `LillyMoiety` 的 `next_aspect`、`previous_aspect`、精确天数、
    `next_aspect_after_sign_exit` 与 `void_of_course`，逐字段比较。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；本轮未改动应用代码，界面与截图未改动；本地 Markdown 链接
  无缺失。

## 来源

- Lilly 月亮 12.5° 应用容许度与 8.5° 分离容许度的公开说明参考
  [VOID OF COURSE MOON](https://geocities.restorativland.org/Athens/Delphi/1601/void.html)；
- “applying to” 即处于两颗星体共同半容许度（joint moiety）的公开
  讨论参考
  [Considerations Before Judgement - Void of Course](https://web.archive.org/web/20210615013350/http://www.horary.com/sward/Consids.html#2)
  与 [Void of Course, when is it actually VOC?](https://skyscript.co.uk/forums/viewtopic.php?t=7399)；
- Lilly 七政容许度沿用 [ADR-0200](0200-western-phased-aspects-body-orbs.md)
  的默认表；既有月空亡口径见
  [ADR-0218](0218-western-void-of-course-moon.md) 与
  [ADR-0228](0228-western-void-of-course-lilly-orb.md)；
- 本仓库按上述公开描述与自身 `Chart` 黄经/速度数据独立设计模型、边界
  与验证，不复制其代码、数据表、字符串表或软件资源；不把上述模型
  描述为唯一的历史 Lilly 做法，也不包含未实现的差异口径。
