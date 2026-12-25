# GoodStar qizheng-data 导入记录

本文件记录从 [GoodStar qizheng-data](https://github.com/goodstar-app/qizheng-data)
导入到本仓库的数据、来源版本、许可与修改。

## 已导入：ΔT 年表

- 来源版本：1.0.0（2026-12-22），提交
  `cca4d5b4c23e5298b96c6f4dbe46bf5dfd566bf3`
- DOI：<https://doi.org/10.5281/zenodo.25520779>
- 许可：CC BY 4.0，许可文本见
  [`../licenses/CC-BY-4.0.txt`](../licenses/CC-BY-4.0.txt)
- 署名：GoodStar（<https://goodstar.app>）
- 原始文件：[`../third_party/goodstar/delta-t.json`](../third_party/goodstar/delta-t.json)
  （源仓库 `data/delta-t.json` 的未修改副本；SHA-256
  `923b9578eb44e90131c2f2677bdcd1aeaff08d3cc153b6224b2dc2abcd4f1033`）
- 派生文件：[`../src/ephemeris/goodstar_delta_t.inc`](../src/ephemeris/goodstar_delta_t.inc)
  ，由 [`../tools/generate_goodstar_delta_t.py`](../tools/generate_goodstar_delta_t.py)
  生成。
- 修改说明：仅把 JSON 的 `values` 数组转换成 C++ 常量数组；数值未改动。

该年表在源文件中记录的数据来源为：1973 年及以前用 NASA
Espenak–Meeus 多项式，1974 年起用美国海军天文台的实测与预报。原始文件包含
完整的 `firstYear`、`lastYear`、
`method`、`sources` 与 `values`。

## 使用约定

- 本仓库的 `qizheng::CivilTimeBasis::Ut1` 路径使用该年表计算
  ΔT = TT − UT1，并按 GoodStar 规定做 Catmull-Rom 年内插值；实现见
  `src/ephemeris/time.cpp`。
- 当前公共接口支持 1..3000 年；1582-10-15 以前按儒略历，之后按格里历。
- UTC 换算（1972-01-01 起）使用 IERS 闰秒表，不通过 ΔT 反推。
- `delta-t.json` 中的年表本身覆盖 −1000..3000 年；本仓库目前不对外暴露
  1 年以前的日期。

更新数据时，在仓库根目录运行
`python3 tools/generate_goodstar_delta_t.py` 重新生成派生表。

## 尚未导入

以下 GoodStar 数据尚未纳入本仓库，不能视为已实现：

- 授时历二十八宿宿度与十二宫过宫度数，以及二十八宿距星（含历史异说）；
- 量天尺、命宫、命度与紫气起法；
- 《郑氏星案》四十盘、大限年数、用恩仇难、庙旺、神煞、化曜、星格等。

何柏良《中国古代天文基本参考星表》（CC BY 4.0，DOI 10.12149/100877）
也尚未导入；导入距星数据时需同时署名原星表。
