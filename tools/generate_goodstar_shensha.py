#!/usr/bin/env python3
"""Generate C++ tables for the GoodStar shensha (神煞) data."""

from __future__ import annotations

import argparse
import json
from pathlib import Path

STEM_NAMES = ["甲", "乙", "丙", "丁", "戊", "己", "庚", "辛", "壬", "癸"]
BRANCH_CHARS = "子丑寅卯辰巳午未申酉戌亥"
TRIGRAM_NAMES = ["乾", "坤", "震", "巽", "坎", "离", "艮", "兑"]
MANSION_NAMES = [
    "角", "亢", "氐", "房", "心", "尾", "箕", "斗", "牛", "女",
    "虚", "危", "室", "壁", "奎", "娄", "胃", "昴", "毕", "觜",
    "参", "井", "鬼", "柳", "星", "张", "翼", "轸",
]
INDEX_CODES = {
    "yearStem": 0,
    "yearBranch": 1,
    "monthBranch": 2,
    "sixtyCycle": 3,
    "monthBranchHourBranch": 4,
}
INDEX_LENGTHS = {0: 10, 1: 12, 2: 12, 3: 60, 4: 144}
RULE_ORDER = [
    "longLife",
    "geJiao",
    "fourKill",
    "stemRanges",
    "guaqi",
    "kongwu",
    "guxu",
]
WUXING_ORDER = ["木", "火", "土", "金", "水"]
LONG_LIFE_START_BRANCHES = [11, 2, 8, 5, 8]
FOUR_KILL_STAGES = ["绝", "墓", "死", "沐浴"]
STEM_RANGE_ORDER = [
    "壬", "癸", "艮", "甲", "乙", "巽", "丙", "丁", "坤", "庚", "辛", "乾",
]
GUAQI_TRIGRAMS = [0, 1, 6, 7, 4, 5, 2, 3, 0, 1]
GUAQI_PALACES = [11, 8, 2, 9, 0, 6, 3, 5, 11, 8]
GUAQI_METHOD_MARKERS = [
    "甲、壬乾在亥",
    "乙、癸坤在申",
    "丙艮在寅",
    "丁兑在酉",
    "戊坎在子",
    "己离在午",
    "庚震在卯",
    "辛巽在巳",
    "从卦宫逆数到昼生太阳、夜生太阴所在的宫",
]


def fail(message: str) -> None:
    raise SystemExit(f"shensha: {message}")


def value_code(value: object) -> int:
    if value is None:
        return 0
    if not isinstance(value, str):
        fail(f"invalid value {value!r}")
    if value in BRANCH_CHARS:
        return 1 + BRANCH_CHARS.index(value)
    if value in STEM_NAMES:
        return 13 + STEM_NAMES.index(value)
    if value in TRIGRAM_NAMES:
        return 23 + TRIGRAM_NAMES.index(value)
    fail(f"unknown value {value!r}")


def string_list(values: list[str]) -> str:
    return "    " + ", ".join(f'"{value}"' for value in values) + ","


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "source",
        nargs="?",
        type=Path,
        default=Path("third_party/goodstar/shensha.json"),
    )
    parser.add_argument(
        "output",
        nargs="?",
        type=Path,
        default=Path("src/goodstar_shensha.inc"),
    )
    args = parser.parse_args()

    data = json.loads(args.source.read_text(encoding="utf-8"))
    if data.get("id") != "shensha":
        fail("unexpected id")
    tables = data.get("tables")
    if not isinstance(tables, list) or len(tables) != 99:
        fail("unexpected table count")
    rules = data.get("rules")
    if not isinstance(rules, list) or [
        rule.get("id") for rule in rules
    ] != RULE_ORDER:
        fail("unexpected rule order")

    table_ids: list[str] = []
    table_names: list[str] = []
    table_codes: list[int] = []
    table_lengths: list[int] = []
    table_values: list[list[int]] = []
    seen_ids: set[str] = set()
    for table in tables:
        table_id = table.get("id")
        name = table.get("name")
        index = table.get("index")
        values = table.get("values")
        if (
            not isinstance(table_id, str)
            or not isinstance(name, str)
            or index not in INDEX_CODES
            or table_id in seen_ids
        ):
            fail(f"invalid table metadata for {table_id!r}")
        seen_ids.add(table_id)
        code = INDEX_CODES[index]
        if not isinstance(values, list) or len(values) != INDEX_LENGTHS[code]:
            fail(f"table {table_id} has unexpected values")
        table_ids.append(table_id)
        table_names.append(name)
        table_codes.append(code)
        table_lengths.append(len(values))
        table_values.append([value_code(value) for value in values])

    rules_by_id = {rule["id"]: rule for rule in rules}

    long_life = rules_by_id["longLife"].get("values")
    if not isinstance(long_life, list) or len(long_life) != 12:
        fail("longLife values changed")
    long_life_method = rules_by_id["longLife"].get("method")
    if (
        not isinstance(long_life_method, str)
        or "木在亥，火在寅，土、水在申，金在巳" not in long_life_method
    ):
        fail("longLife start branches changed")

    ge_jiao = rules_by_id["geJiao"].get("values")
    if not isinstance(ge_jiao, list) or len(ge_jiao) != 8:
        fail("geJiao values changed")
    ge_jiao_branches = []
    for branch in ge_jiao:
        if branch not in BRANCH_CHARS:
            fail(f"invalid geJiao branch {branch!r}")
        ge_jiao_branches.append(BRANCH_CHARS.index(branch))

    four_kill = rules_by_id["fourKill"].get("values")
    if not isinstance(four_kill, dict) or set(four_kill) != set(WUXING_ORDER):
        fail("fourKill elements changed")
    four_kill_mansions: list[list[int]] = []
    four_kill_degrees: list[list[int]] = []
    for element in WUXING_ORDER:
        stages = four_kill[element]
        if not isinstance(stages, dict) or set(stages) != set(FOUR_KILL_STAGES):
            fail(f"fourKill stages changed for {element}")
        mansions: list[int] = []
        degrees: list[int] = []
        for stage in FOUR_KILL_STAGES:
            position = stages[stage]
            mansion = position.get("mansion") if isinstance(position, dict) else None
            degree = position.get("degree") if isinstance(position, dict) else None
            if mansion not in MANSION_NAMES or not isinstance(degree, int):
                fail(f"invalid fourKill position for {element}/{stage}")
            mansions.append(MANSION_NAMES.index(mansion))
            degrees.append(degree)
        four_kill_mansions.append(mansions)
        four_kill_degrees.append(degrees)

    for rule_id in ("kongwu", "guxu"):
        if not isinstance(rules_by_id[rule_id].get("method"), str):
            fail(f"missing {rule_id} method")

    stem_ranges = rules_by_id["stemRanges"].get("values")
    if not isinstance(stem_ranges, dict) or list(stem_ranges) != STEM_RANGE_ORDER:
        fail("stemRanges names or order changed")
    stem_range_method = rules_by_id["stemRanges"].get("method")
    if (
        not isinstance(stem_range_method, str)
        or "各跨两宫交界" not in stem_range_method
        or "落在这段宿度经过的宫" not in stem_range_method
    ):
        fail("stemRanges method changed")
    stem_range_codes: list[int] = []
    stem_range_from_mansions: list[int] = []
    stem_range_from_degrees: list[int] = []
    stem_range_to_mansions: list[int] = []
    stem_range_to_degrees: list[int] = []
    for name in STEM_RANGE_ORDER:
        value = stem_ranges[name]
        if not isinstance(value, dict) or set(value) != {"from", "to"}:
            fail(f"invalid stemRanges entry for {name}")
        for end in ("from", "to"):
            position = value[end]
            if not isinstance(position, dict):
                fail(f"invalid stemRanges {end} for {name}")
            mansion = position.get("mansion")
            degree = position.get("degree")
            if mansion not in MANSION_NAMES or not isinstance(degree, int):
                fail(f"invalid stemRanges {end} for {name}")
            if end == "from":
                stem_range_from_mansions.append(MANSION_NAMES.index(mansion))
                stem_range_from_degrees.append(degree)
            else:
                stem_range_to_mansions.append(MANSION_NAMES.index(mansion))
                stem_range_to_degrees.append(degree)
        stem_range_codes.append(value_code(name))

    guaqi_method = rules_by_id["guaqi"].get("method")
    if not isinstance(guaqi_method, str):
        fail("missing guaqi method")
    for marker in GUAQI_METHOD_MARKERS:
        if marker not in guaqi_method:
            fail(f"guaqi method changed: missing {marker!r}")
    luxun_table = next(
        (table for table in tables if table.get("id") == "luxun"), None
    )
    if luxun_table is None or luxun_table.get("index") != "yearStem":
        fail("luxun table missing or changed")
    luxun_values = luxun_table.get("values")
    if not isinstance(luxun_values, list) or len(luxun_values) != 10:
        fail("luxun values changed")
    luxun_branches: list[int] = []
    for value in luxun_values:
        if value not in BRANCH_CHARS:
            fail(f"invalid luxun branch {value!r}")
        luxun_branches.append(BRANCH_CHARS.index(value))

    lines = [
        "// Generated by tools/generate_goodstar_shensha.py. "
        "Do not edit by hand.",
        f"// Source: GoodStar qizheng-data v{data.get('version', '?')}, "
        "data/shensha.json",
        "// Repository: https://github.com/goodstar-app/qizheng-data",
        "// Attribution: GoodStar (https://goodstar.app)",
        "// License: CC BY 4.0; see licenses/CC-BY-4.0.txt",
        "// Modification: table values are encoded as branch/stem/trigram",
        "// codes, table metadata and the geJiao/fourKill/longLife/stemRanges",
        "// data are extracted as C++ constants. Values and relations are",
        "// unchanged. guaqi's year-stem to trigram/palace mapping comes",
        "// from the method text and its luxun branches from the luxun table.",
        "#pragma once",
        "",
        "namespace qizheng::detail {",
        "// Table order follows data/shensha.json. Index codes:",
        "// 0 yearStem, 1 yearBranch, 2 monthBranch, 3 sixtyCycle,",
        "// 4 monthBranchHourBranch. Value codes: 0 none, 1..12 branches,",
        "// 13..22 stems, 23..30 trigrams (乾,坤,震,巽,坎,离,艮,兑).",
        "inline constexpr std::string_view kShenshaTableIds[99] = {",
        "    " + ", ".join(f'"{table_id}"' for table_id in table_ids) + ",",
        "};",
        "inline constexpr std::string_view kShenshaTableNames[99] = {",
        "    " + ", ".join(f'"{name}"' for name in table_names) + ",",
        "};",
        "inline constexpr std::uint8_t kShenshaTableIndexCodes[99] = {",
        "    " + ", ".join(str(code) for code in table_codes) + ",",
        "};",
        "inline constexpr std::uint8_t kShenshaTableLengths[99] = {",
        "    " + ", ".join(str(length) for length in table_lengths) + ",",
        "};",
        "inline constexpr std::uint8_t kShenshaTableValues[99][144] = {",
    ]
    for table_id, name, values in zip(
        table_ids, table_names, table_values, strict=True
    ):
        lines.append(
            "    { " + ", ".join(str(value) for value in values)
            + f" }},  // {name} ({table_id})"
        )
    lines.extend(
        [
            "};",
            "// 十二长生 stages: 长生, 沐浴, 冠带, 临官, 帝旺, 衰, 病, 死,",
            "// 墓, 绝, 胎, 养.",
            "inline constexpr std::string_view kShenshaLongLifeNames[12] = {",
            string_list(long_life),
            "};",
            "// Long-life start branches in 木, 火, 土, 金, 水 order.",
            "inline constexpr std::uint8_t kShenshaLongLifeStartBranches[5] = {",
            "    " + ", ".join(str(branch) for branch in LONG_LIFE_START_BRANCHES) + ",",
            "};",
            "// 隔角 branches in data order.",
            "inline constexpr std::uint8_t kShenshaGeJiao[8] = {",
            "    " + ", ".join(str(branch) for branch in ge_jiao_branches) + ",",
            "};",
            "// 四煞宫度: element order 木, 火, 土, 金, 水; stage order",
            "// 绝, 墓, 死, 沐浴. Degrees are ancient degrees (宿度).",
            "inline constexpr std::uint8_t kShenshaFourKillMansions[5][4] = {",
        ]
    )
    for element, mansions in zip(
        WUXING_ORDER, four_kill_mansions, strict=True
    ):
        lines.append(
            "    { " + ", ".join(str(mansion) for mansion in mansions)
            + f" }},  // {element}"
        )
    lines.extend(
        [
            "};",
            "inline constexpr std::uint8_t kShenshaFourKillDegrees[5][4] = {",
        ]
    )
    for element, degrees in zip(
        WUXING_ORDER, four_kill_degrees, strict=True
    ):
        lines.append(
            "    { " + ", ".join(str(degree) for degree in degrees)
            + f" }},  // {element}"
        )
    lines.extend(
        [
            "};",
            "// 干神起止宿度: names in data order 壬, 癸, 艮, 甲, 乙, 巽, 丙,",
            "// 丁, 坤, 庚, 辛, 乾; codes use the same value encoding as tables.",
            "// from/to are mansion index and ancient degree (宿度).",
            "inline constexpr std::string_view kShenshaStemRangeNames[12] = {",
            "    " + ", ".join(f'"{name}"' for name in STEM_RANGE_ORDER) + ",",
            "};",
            "inline constexpr std::uint8_t kShenshaStemRangeCodes[12] = {",
            "    " + ", ".join(str(code) for code in stem_range_codes) + ",",
            "};",
            "inline constexpr std::uint8_t kShenshaStemRangeFromMansions[12] = {",
            "    "
            + ", ".join(str(m) for m in stem_range_from_mansions)
            + ",",
            "};",
            "inline constexpr std::uint8_t kShenshaStemRangeFromDegrees[12] = {",
            "    "
            + ", ".join(str(d) for d in stem_range_from_degrees)
            + ",",
            "};",
            "inline constexpr std::uint8_t kShenshaStemRangeToMansions[12] = {",
            "    " + ", ".join(str(m) for m in stem_range_to_mansions) + ",",
            "};",
            "inline constexpr std::uint8_t kShenshaStemRangeToDegrees[12] = {",
            "    " + ", ".join(str(d) for d in stem_range_to_degrees) + ",",
            "};",
            "// 卦气: year-stem order 甲..癸; trigram and starting palace from",
            "// the method text, and the luxun branches used for the final",
            "// guaqi palace.",
            "inline constexpr std::uint8_t kShenshaGuaqiTrigrams[10] = {",
            "    " + ", ".join(str(trigram) for trigram in GUAQI_TRIGRAMS) + ",",
            "};",
            "inline constexpr std::uint8_t kShenshaGuaqiPalaces[10] = {",
            "    " + ", ".join(str(palace) for palace in GUAQI_PALACES) + ",",
            "};",
            "inline constexpr std::uint8_t kShenshaLuxunBranches[10] = {",
            "    " + ", ".join(str(branch) for branch in luxun_branches) + ",",
            "};",
            "}  // namespace qizheng::detail",
            "",
        ]
    )
    args.output.write_text("\n".join(lines), encoding="utf-8")


if __name__ == "__main__":
    main()
