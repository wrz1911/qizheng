# ADR-0508：西洋恒星黄道命名动态 ayanamsa（真 Revati 与真 Pushya）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western_stars.hpp` 新增
  `true_revati_ayanamsa_deg(provider, jd_tdb)` 与
  `true_pushya_ayanamsa_deg(provider, jd_tdb)`；
  `src/ephemeris/western_stars.cpp` 将 `fixed_star_position` 的视位置核心
  提取为内部 `star_position_from_record`，并为 ζ Psc（HR 361）与 δ Cnc
  （HR 3461）各保存一条内部 BSC5 记录；`tests/chart_jpl_test.cpp` 增加
  真实 DE440s 测试；不改 `AyanamsaSystem`、核心 `ayanamsa` 函数、`Chart`、
  60 颗公开固定恒星目录、既有固定恒星视图/LAP 计数、应用或页面
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增星历、公开数据表、依赖或页面
- 承接：[ADR-0442](0442-western-spica-defined-ayanamsa.md) 的 Spica 特例、
  [ADR-0448](0448-western-star-defined-ayanamsa.md) 的通用恒星定义、
  [ADR-0507](0507-western-named-true-ayanamsas.md) 的命名动态入口模式

## 背景

Swiss Ephemeris 公开文档把 “True Revati” 定义为 ζ Psc 恰在双鱼 29°50′
（黄经 359°50′），“True Pushya（PVRN Rao）”定义为 δ Cnc 恰在巨蟹 16°
（黄经 106°）。本库固定恒星目录（60 颗 BSC5 子集）不含 ζ Psc 与 δ Cnc；
若直接加入公开目录，全部固定恒星视图、相位、主限、入相/出相与 LAP
摘要的条数都会变化，牵动大量既有计数与文档示例。本轮把这些星位作为
命名动态 ayanamsa 的内部记录实现，保持公开目录与既有固定恒星功能不变。

## 决定

1. 新增 `true_revati_ayanamsa_deg(provider, jd_tdb)`：
   `normalize(ζ Psc 视黄经 − 359°50′)`，使 ζ Psc 的恒星黄经恒为
   359°50′（双鱼 29°50′）。
2. 新增 `true_pushya_ayanamsa_deg(provider, jd_tdb)`：
   `normalize(δ Cnc 视黄经 − 106°)`，使 δ Cnc 的恒星黄经恒为 106°
   （巨蟹 16°）。
3. ζ Psc 与 δ Cnc 使用内部 BSC5 记录（Yale Bright Star Catalogue, 5th
   Revised Ed.；公开数据，来源与既有固定恒星目录相同）：HR 361
   01h13m43.9s +07°34′31″、pm +0.144/−0.056 角秒/年；HR 3461
   08h44m41.1s +18°09′15″、pm −0.018/−0.228 角秒/年。两条记录不进入
   `FixedStar` 枚举与公开目录，因此既有固定恒星 API/视图/LAP 的 60 颗
   计数与示例保持不变。
4. 视位置核心（自行、太阳引力偏折、周年光行差、岁差与章动）由
   `fixed_star_position` 的内部提取函数复用，原函数行为与错误文本不变；
   两个新函数要求 `jd_tdb` 有限且星位成功，错误分别带
   `true revati ayanamsa` 与 `true pushya ayanamsa` 上下文；不修改
   `Chart`、`AyanamsaSystem`，不新增应用视图或 LAP 状态；因星位不在公开
   目录，`--star-defined-ayanamsa` 不能表达这两个命名体系。

## 边界

公开 60 颗星表扩充（把 ζ Psc 与 δ Cnc 加入目录并同步全部计数）留作另行
里程碑；Galactic Center/Equator 等需银心/银极数据的体系未实现；
True Citra 与 True Mula 仍由 ADR-0507 提供。

## 验证

- `tests/chart_jpl_test.cpp` 真实 DE440s：J2000 处 True Revati 约
  20.044°、True Pushya 约 22.722°（±0.05°）；J2000→J2100 变化约
  1.3972°（±0.02°，P03 百年进动）；本命日期值在预期范围
  （20°–21.5° / 22.5°–24°）；NaN TDB 返回错误；`qizheng.chart_jpl`
  4.35 秒通过。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过；LAP 冒烟通过。
