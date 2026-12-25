# ADR-0011：干神起止宿度与落宫

- 状态：已接受（2026-12-25）
- 范围：`ShenshaPlacement`、`ShenshaTableEntry::placement`、
  `shensha_palaces`、`stemRanges`
- 承接：[ADR-0010](0010-shensha-tables-and-rules.md)

> 后续：[ADR-0019](0019-four-pillars-and-solar-month.md) 已实现四柱与
> 节气月领域历法层；神煞输入仍由调用方显式提供，应用的四柱用时接入见
> [ADR-0020](0020-app-four-pillars-integration.md)。

## 背景

GoodStar `shensha.json` 的 `stemRanges` 给出十二干神的起止宿度，规则是
“十二干神各跨两宫交界的起止宿度。神煞取值是干神的，落在这段宿度经过的
宫。”表值中的天干或卦名因此不仅能作为名称显示，还可以落到具体宫位。
[ADR-0010](0010-shensha-tables-and-rules.md) 当时暂缓该规则，先保留表值，
并要求后续明确口径。

## 决定

1. 生成器提取 `stemRanges` 的十二个条目，保留数据顺序（壬、癸、艮、甲、
   乙、巽、丙、丁、坤、庚、辛、乾）与起止宿度；起止度仍为古度（宿度）。
2. 落宫使用授时历黄道宿度尺上的十二宫界，即与
   `kShoushiPalaces`/`shoushi_mansion_start_from_ji_deg` 相同的宫界；
   不使用量天尺宫界，也不定义第二套宿制。
3. 对每个干神范围求其起止度之间经过的宫；顺序是从起度到止度沿授时历
   宿度方向经过的先后，不是地支编号顺序。经核对，当前十二段范围都恰跨
   一座宫界、落两宫。
4. 公开 `ShenshaPlacement`（两个地支位置与有效计数）和
   `shensha_palaces`；`ShenshaTableEntry::placement` 由表值调用
   `shensha_palaces` 得出。地支值直接落一宫，空值不落宫，没有匹配干神
   范围的天干/卦名也不落宫。
5. `ShenshaValue` 继续保留原始表值与类别；干神落宫是附加结果，不改写
   表值，也不改变 99 张表的顺序或索引。
6. `guaqi`（卦气）仍暂缓：其方法需要年干、昼生/夜生以及太阳或太阴所在
   宫，且“逆数到……数过几宫”的计数口径尚需确认；`otherReadings` 与
   四柱/节气月推算也尚未实现。

## 依据

- `shensha.json` 的 `rules[stemRanges]`：方法文字与
  《星学大成》卷二《星曜图例·论干神妙用》的“危六乃壬之半，女至八度为癸
  之半”等起止宿度；
- `shensha.json` 的十二段起止数据；
- 本仓库授时历宫界与宿度实现（`kShoushiPalaces`、
  `shoushi_mansion_start_from_ji_deg`、`kDegreesPerAncientDegree`）；
- [ADR-0010](0010-shensha-tables-and-rules.md) 的类型化表值与显式输入约定。

## 后果

- 天干/卦名表值（如天德贵人、月德贵人、月空）可经
  `ShenshaTableEntry::placement` 得到经过的宫；地支值直接落宫；
- 落宫顺序是经过顺序，调用方若需要按地支编号排序须自行处理；
- `ShenshaPlacement` 当前容量为两宫，与当前十二段范围各跨两宫相符；
  若上游数据改变宫数或宿制，需重新评估该类型与宫界口径；
- 卦气、四柱/节气月推算、神煞进入 `Chart` 或应用界面仍需后续里程碑；
- 生成器继续校验干神名称/顺序、起止字段与方法文字，数据升级时若结构
  变化会失败并要求人工复核。
