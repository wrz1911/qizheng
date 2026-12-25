#!/usr/bin/env python3
"""Generate C++ tables for the GoodStar huayao (化曜) data."""

from __future__ import annotations

import argparse
import json
from pathlib import Path

BODY_NAMES = ["日", "月", "水", "金", "火", "木", "土", "罗", "计", "孛", "炁"]
BRANCH_CHARS = "子丑寅卯辰巳午未申酉戌亥"

ROW_ORDER = [
    "天禄",
    "天暗",
    "天福",
    "天耗",
    "天荫",
    "天贵",
    "天刑",
    "天印",
    "天囚",
    "天权",
    "食神",
    "伤官",
    "偏才",
    "正财",
    "七杀",
    "天官",
    "枭神",
    "印绶",
]

TABLE_ORDER = [
    ("wenxing", "文星", "yearStem", 10),
    ("kuixing", "魁星", "yearStem", 10),
    ("guanxing", "官星", "yearStem", 10),
    ("shengguan", "生官", "yearStem", 10),
    ("yinxing", "印星", "yearStem", 10),
    ("cuiguan", "催官", "yearStem", 10),
    ("lushen", "禄神", "yearStem", 10),
    ("xishen", "喜神", "yearStem", 10),
    ("keming", "科名", "yearStem", 10),
    ("tiansi", "天嗣", "yearStem", 10),
    ("juexing", "爵星", "yearBranch", 12),
    ("tianma", "天马", "yearBranch", 12),
    ("diyi", "地驿", "yearBranch", 12),
    ("xuezhi", "血支", "yearBranch", 12),
    ("xueji", "血忌", "yearBranch", 12),
    ("chanxing", "产星", "yearBranch", 12),
    ("zhinan", "值难", "monthBranch", 12),
    ("diwei", "地纬", "lifeBranch", 12),
    ("zhiyuan", "职元", "yearStemLifeBranch", 120),
    ("juzhu", "局主", "yearStemLifeBranch", 120),
    ("tianjing", "天经", "yearStemLifeBranch", 120),
    ("tianyuan", "天元", "yearStemLifeBranch", 120),
    ("diyuan", "地元", "yearStemLifeBranch", 120),
    ("renyuan", "人元", "yearStemLifeBranch", 120),
]

RULE_ORDER = [("kejia", "科甲"), ("shouyuan", "寿元"), ("luyuan", "禄元"),
              ("mayuan", "马元")]

INDEX_CODES = {
    "yearStem": 0,
    "yearBranch": 1,
    "monthBranch": 2,
    "lifeBranch": 3,
    "yearStemLifeBranch": 4,
}


def fail(message: str) -> None:
    raise SystemExit(f"huayao: {message}")


def star_mask(value: object) -> int:
    if not isinstance(value, str) or not value:
        fail(f"invalid star value {value!r}")
    mask = 0
    for character in value:
        if character not in BODY_NAMES:
            fail(f"unknown star {character!r} in {value!r}")
        mask |= 1 << BODY_NAMES.index(character)
    return mask


def branch_star_mapping(method: object) -> tuple[str, list[str]]:
    if not isinstance(method, str):
        fail("expected a method string")
    marker = "地支所配之曜："
    if marker not in method:
        fail("branch-star mapping marker missing")
    mapping_text = method.split(marker, 1)[1].strip().rstrip("。")
    mapping: dict[str, str] = {}
    for group in mapping_text.split("，"):
        if len(group) < 2:
            fail(f"invalid branch-star group {group!r}")
        star = group[-1]
        if star not in BODY_NAMES:
            fail(f"unknown star {star!r} in branch-star group")
        for branch in group[:-1]:
            if branch not in BRANCH_CHARS:
                fail(f"unknown branch {branch!r} in branch-star group")
            if branch in mapping:
                fail(f"duplicate branch {branch!r}")
            mapping[branch] = star
    if set(mapping) != set(BRANCH_CHARS):
        fail("branch-star mapping does not cover all branches")
    return mapping_text, [mapping[branch] for branch in BRANCH_CHARS]


def cxx_bool(value: bool) -> str:
    return "true" if value else "false"


def cxx_mask_list(masks: list[int]) -> str:
    return ", ".join(f"0x{mask:04X}" for mask in masks)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "huayao",
        nargs="?",
        type=Path,
        default=Path("third_party/goodstar/huayao.json"),
    )
    parser.add_argument(
        "shensha",
        nargs="?",
        type=Path,
        default=Path("third_party/goodstar/shensha.json"),
    )
    parser.add_argument(
        "output",
        nargs="?",
        type=Path,
        default=Path("src/goodstar_huayao.inc"),
    )
    args = parser.parse_args()

    huayao = json.loads(args.huayao.read_text(encoding="utf-8"))
    shensha = json.loads(args.shensha.read_text(encoding="utf-8"))
    if huayao.get("id") != "huayao":
        fail("unexpected huayao id")
    if shensha.get("id") != "shensha":
        fail("unexpected shensha id")

    rows = huayao.get("rows")
    if not isinstance(rows, list) or [row.get("name") for row in rows] != ROW_ORDER:
        fail("unexpected row names or order")
    tables = huayao.get("tables")
    if not isinstance(tables, list) or len(tables) != len(TABLE_ORDER):
        fail("unexpected table count")

    row_masks: list[list[int]] = []
    for row in rows:
        if row.get("index") != "yearStem":
            fail(f"row {row.get('name')} is not yearStem")
        values = row.get("values")
        if not isinstance(values, list) or len(values) != 10:
            fail(f"row {row.get('name')} has unexpected values")
        row_masks.append([star_mask(value) for value in values])

    table_names: list[str] = []
    table_codes: list[int] = []
    table_lengths: list[int] = []
    table_masks: list[list[int]] = []
    for table, (expected_id, expected_name, expected_index, expected_count) in zip(
        tables, TABLE_ORDER, strict=True
    ):
        if (
            table.get("id") != expected_id
            or table.get("name") != expected_name
            or table.get("index") != expected_index
        ):
            fail(f"table {expected_id} metadata changed")
        values = table.get("values")
        if not isinstance(values, list) or len(values) != expected_count:
            fail(f"table {expected_id} has unexpected values")
        table_names.append(expected_name)
        table_codes.append(INDEX_CODES[expected_index])
        table_lengths.append(expected_count)
        table_masks.append([star_mask(value) for value in values])

    xiong = huayao.get("xiong")
    if not isinstance(xiong, list) or len(xiong) != 1:
        fail("unexpected xiong data")
    xiong_values = xiong[0].get("values")
    if not isinstance(xiong_values, list) or len(xiong_values) != 4:
        fail("unexpected xiong values")
    if any(name not in ROW_ORDER for name in xiong_values):
        fail("xiong contains an unknown row")
    row_inauspicious = [name in xiong_values for name in ROW_ORDER]

    rules = huayao.get("rules")
    if not isinstance(rules, list) or [
        (rule.get("id"), rule.get("name")) for rule in rules
    ] != RULE_ORDER:
        fail("unexpected rule order")
    rules_by_id = {rule["id"]: rule for rule in rules}

    mapping_text, branch_stars = branch_star_mapping(
        rules_by_id["kejia"].get("method")
    )
    for rule_id in ("luyuan", "mayuan"):
        other_text, other_stars = branch_star_mapping(
            rules_by_id[rule_id].get("method")
        )
        if other_text != mapping_text or other_stars != branch_stars:
            fail(f"{rule_id} branch-star mapping differs")
    branch_star_masks = [star_mask(star) for star in branch_stars]

    shensha_tables = {table.get("id"): table for table in shensha.get("tables", [])}
    if len(shensha_tables) != len(shensha.get("tables", [])):
        fail("duplicate shensha table id")
    if "luxun" not in shensha_tables or "yima" not in shensha_tables:
        fail("shensha auxiliaries luxun/yima missing")
    luxun = shensha_tables["luxun"]
    yima = shensha_tables["yima"]
    if luxun.get("index") != "yearStem" or len(luxun.get("values", [])) != 10:
        fail("shensha luxun shape changed")
    if yima.get("index") != "yearBranch" or len(yima.get("values", [])) != 12:
        fail("shensha yima shape changed")
    luxun_branches = []
    for branch in luxun["values"]:
        if branch not in BRANCH_CHARS:
            fail(f"invalid luxun branch {branch!r}")
        luxun_branches.append(BRANCH_CHARS.index(branch))
    yima_branches = []
    for branch in yima["values"]:
        if branch not in BRANCH_CHARS:
            fail(f"invalid yima branch {branch!r}")
        yima_branches.append(BRANCH_CHARS.index(branch))

    # The Zhang Guo Xingzong source text of luyuan lists the ten resulting
    # stars directly; it must agree with 禄勋 branch + branch-star mapping.
    luyuan_text = None
    for source in rules_by_id["luyuan"].get("sources", []):
        text = source.get("text", "")
        if isinstance(text, str) and text.startswith("禄元："):
            luyuan_text = text.split("：", 1)[1]
            break
    if luyuan_text is None:
        fail("luyuan source sequence missing")
    expected_luyuan = "".join(branch_stars[index] for index in luxun_branches)
    if luyuan_text != expected_luyuan:
        fail("luyuan source sequence disagrees with luxun mapping")

    books = sorted(
        {
            source["book"]
            for item in [*rows, *tables, *rules]
            for source in item.get("sources", [])
            if source.get("book")
        }
    )
    books_line = "、".join(f"《{book}》" for book in books)
    lines = [
        "// Generated by tools/generate_goodstar_huayao.py. "
        "Do not edit by hand.",
        f"// Sources: GoodStar qizheng-data v{huayao.get('version', '?')}, "
        "data/huayao.json and data/shensha.json",
        "// Repository: https://github.com/goodstar-app/qizheng-data",
        "// Attribution: GoodStar (https://goodstar.app)",
        f"// Additional attribution: the source books cited in the JSON "
        f"({books_line})",
        "// License: CC BY 4.0; see licenses/CC-BY-4.0.txt",
        "// Modification: huayao rows/tables, xiong flags, branch-star mapping,",
        "// and shensha luxun/yima tables extracted and emitted as C++",
        "// constants and ChartBody masks. Values and relations are unchanged.",
        "#pragma once",
        "",
        "namespace qizheng::detail {",
        "// Rows: 天禄, 天暗, 天福, 天耗, 天荫, 天贵, 天刑, 天印, 天囚, 天权,",
        "// 食神, 伤官, 偏才, 正财, 七杀, 天官, 枭神, 印绶.",
        "inline constexpr std::string_view kHuayaoRowNames[18] = {",
        "    " + ", ".join(f'"{name}"' for name in ROW_ORDER) + ",",
        "};",
        "inline constexpr std::uint16_t kHuayaoRowMasks[18][10] = {",
    ]
    for name, masks in zip(ROW_ORDER, row_masks, strict=True):
        lines.append(f"    {{ {cxx_mask_list(masks)} }},  // {name}")
    lines.extend(
        [
            "};",
            "inline constexpr bool kHuayaoRowInauspicious[18] = {",
            "    " + ", ".join(cxx_bool(flag) for flag in row_inauspicious) + ",",
            "};",
            "// Table order: 文星, 魁星, 官星, 生官, 印星, 催官, 禄神, 喜神,",
            "// 科名, 天嗣, 爵星, 天马, 地驿, 血支, 血忌, 产星, 值难, 地纬,",
            "// 职元, 局主, 天经, 天元, 地元, 人元.",
            "// Index codes: 0 yearStem, 1 yearBranch, 2 monthBranch,",
            "// 3 lifeBranch, 4 yearStemLifeBranch.",
            "inline constexpr std::string_view kHuayaoTableNames[24] = {",
            "    " + ", ".join(f'"{name}"' for name in table_names) + ",",
            "};",
            "inline constexpr std::uint8_t kHuayaoTableIndexCodes[24] = {",
            "    " + ", ".join(str(code) for code in table_codes) + ",",
            "};",
            "inline constexpr std::uint8_t kHuayaoTableLengths[24] = {",
            "    " + ", ".join(str(length) for length in table_lengths) + ",",
            "};",
            "inline constexpr std::uint16_t kHuayaoTableMasks[24][120] = {",
        ]
    )
    for (table_id, name, index, length), masks in zip(
        TABLE_ORDER, table_masks, strict=True
    ):
        lines.append(
            f"    {{ {cxx_mask_list(masks)} }},  // {name} ({index}, {length})"
        )
    lines.extend(
        [
            "};",
            "// Branch-star mapping from the kejia/luyuan/mayuan method:",
            f"// {mapping_text}",
            "// Order: 子, 丑, 寅, 卯, 辰, 巳, 午, 未, 申, 酉, 戌, 亥.",
            "inline constexpr std::uint16_t kHuayaoBranchStars[12] = {",
            "    " + cxx_mask_list(branch_star_masks) + ",",
            "};",
            "inline constexpr std::uint8_t kHuayaoLuxunBranches[10] = {",
            "    " + ", ".join(str(branch) for branch in luxun_branches) + ",",
            "};",
            "inline constexpr std::uint8_t kHuayaoYimaBranches[12] = {",
            "    " + ", ".join(str(branch) for branch in yima_branches) + ",",
            "};",
            "inline constexpr std::string_view kHuayaoRuleNames[4] = {",
            "    " + ", ".join(f'"{name}"' for _, name in RULE_ORDER) + ",",
            "};",
            "}  // namespace qizheng::detail",
            "",
        ]
    )
    args.output.write_text("\n".join(lines), encoding="utf-8")


if __name__ == "__main__":
    main()
