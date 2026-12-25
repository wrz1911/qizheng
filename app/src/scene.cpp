#include "scene.hpp"

#include <cstddef>
#include <string>
#include <utility>

namespace qizheng::app {
namespace {

using libliui::ui::TextRole;
using libliui::ui::ThemeColor;
using libliui::xun::Align;
using libliui::xun::Insets;
using libliui::xun::Kind;
using libliui::xun::Length;
using libliui::xun::Node;
using libliui::xun::Role;
using libliui::xun::SizeSpec;

[[nodiscard]] Node text_node(std::string id, Role role, std::string text,
                             SizeSpec width) {
    Node node;
    node.id = std::move(id);
    node.kind = Kind::text;
    node.role = role;
    node.layout.width = width;
    node.text = std::move(text);
    return node;
}

[[nodiscard]] Node spacer(std::string id, float width, float height) {
    Node node;
    node.id = std::move(id);
    node.kind = Kind::text;
    node.layout.width = SizeSpec::fixed(Length::px(width));
    node.layout.height = SizeSpec::fixed(Length::px(height));
    return node;
}

[[nodiscard]] Node body_row(const ChartViewModel& view, std::size_t index) {
    const BodyRow& row = view.rows[index];
    Node result;
    result.id = "body.row." + std::to_string(index);
    result.kind = Kind::row;
    result.layout.width = SizeSpec::fill();
    result.layout.height = SizeSpec::fixed(Length::px(34.0f));
    result.layout.gap = Length::px(8.0f);
    result.layout.align_y = Align::center;

    Node dot;
    dot.id = "body.dot." + std::to_string(index);
    dot.kind = Kind::custom;
    dot.leaf = "qizheng.dot." + std::to_string(index);
    dot.layout.width = SizeSpec::fixed(Length::px(12.0f));
    dot.layout.height = SizeSpec::fixed(Length::px(12.0f));

    Node name = text_node("body.name." + std::to_string(index), Role::body,
                          row.name, SizeSpec::fixed(Length::px(24.0f)));
    name.style.text_role = TextRole::heading;
    name.style.text_align = Align::center;

    Node house = text_node("body.house." + std::to_string(index), Role::body,
                           row.house + " · " + row.branch,
                           SizeSpec::fixed(Length::px(104.0f)));

    Node dignity =
        text_node("body.dignity." + std::to_string(index), Role::caption,
                  row.dignity, SizeSpec::fixed(Length::px(76.0f)));
    dignity.style.text_align = Align::center;

    Node longitude =
        text_node("body.longitude." + std::to_string(index), Role::caption,
                  row.longitude, SizeSpec::fixed(Length::px(80.0f)));
    longitude.style.text_align = Align::end;

    Node mansion = text_node("body.mansion." + std::to_string(index),
                             Role::body, row.mansion + " " + row.mansion_degree,
                             SizeSpec::fill());
    mansion.style.text_align = Align::end;

    result.children.push_back(std::move(dot));
    result.children.push_back(std::move(name));
    result.children.push_back(std::move(house));
    result.children.push_back(std::move(dignity));
    result.children.push_back(std::move(longitude));
    result.children.push_back(std::move(mansion));
    return result;
}

[[nodiscard]] Node rule_item(const RuleRow& row, std::string prefix,
                             std::size_t index, float label_width,
                             float height) {
    const std::string suffix = "." + std::to_string(index);
    Node item;
    item.id = prefix + ".row" + suffix;
    item.kind = Kind::row;
    item.layout.width = SizeSpec::fill();
    item.layout.height = SizeSpec::fixed(Length::px(height));
    item.layout.gap = Length::px(6.0f);
    item.layout.align_y = Align::center;
    item.children.push_back(text_node(
        prefix + ".label" + suffix, Role::caption, row.label,
        SizeSpec::fixed(Length::px(label_width))));
    Node value = text_node(prefix + ".value" + suffix, Role::body,
                           row.value, SizeSpec::fill());
    if (row.alert) {
        value.style.text_color = ThemeColor::danger;
    }
    item.children.push_back(std::move(value));
    return item;
}

[[nodiscard]] Node rule_heading(std::string id, std::string text) {
    Node heading =
        text_node(std::move(id), Role::caption, std::move(text),
                  SizeSpec::fill());
    heading.layout.height = SizeSpec::fixed(Length::px(22.0f));
    heading.style.text_role = TextRole::heading;
    return heading;
}

[[nodiscard]] Node build_rule_sidebar(const ChartViewModel& view) {
    Node card;
    card.id = "rule.side";
    card.kind = Kind::column;
    card.role = Role::panel;
    card.layout.width = SizeSpec::fixed(Length::px(360.0f));
    card.layout.height = SizeSpec::fixed(Length::px(600.0f));
    card.layout.padding = Insets::all(Length::px(22.0f));
    card.layout.gap = Length::px(2.0f);
    card.style.radius = 20.0f;

    card.children.push_back(
        text_node("rule.title", Role::title, "化曜 · 神煞",
                  SizeSpec::fill()));
    card.children.push_back(text_node("rule.subtitle", Role::caption,
                                      view.rule_subtitle,
                                      SizeSpec::fill()));

    card.children.push_back(
        rule_heading("rule.heading.huayao", "年干化曜"));
    Node huayao;
    huayao.id = "huayao.grid";
    huayao.kind = Kind::row;
    huayao.layout.width = SizeSpec::fill();
    huayao.layout.gap = Length::px(6.0f);
    constexpr std::size_t kHuayaoColumns = 3;
    constexpr std::size_t kHuayaoPerColumn =
        kHuayaoRowCount / kHuayaoColumns;
    for (std::size_t column = 0; column < kHuayaoColumns; ++column) {
        Node column_node;
        column_node.id =
            "huayao.column." + std::to_string(column);
        column_node.kind = Kind::column;
        column_node.layout.width = SizeSpec::fill();
        column_node.layout.gap = Length::px(2.0f);
        for (std::size_t offset = 0; offset < kHuayaoPerColumn;
             ++offset) {
            const std::size_t index =
                column * kHuayaoPerColumn + offset;
            column_node.children.push_back(rule_item(
                view.huayao_rows[index], "huayao", index, 34.0f,
                20.0f));
        }
        huayao.children.push_back(std::move(column_node));
    }
    card.children.push_back(std::move(huayao));

    card.children.push_back(
        rule_heading("rule.heading.huayao_rules", "化曜规则"));
    Node huayao_rules;
    huayao_rules.id = "huayao.rule.grid";
    huayao_rules.kind = Kind::row;
    huayao_rules.layout.width = SizeSpec::fill();
    huayao_rules.layout.gap = Length::px(10.0f);
    Node huayao_rule_left;
    huayao_rule_left.id = "huayao.rule.column.0";
    huayao_rule_left.kind = Kind::column;
    huayao_rule_left.layout.width = SizeSpec::fill();
    huayao_rule_left.layout.gap = Length::px(2.0f);
    Node huayao_rule_right;
    huayao_rule_right.id = "huayao.rule.column.1";
    huayao_rule_right.kind = Kind::column;
    huayao_rule_right.layout.width = SizeSpec::fill();
    huayao_rule_right.layout.gap = Length::px(2.0f);
    const std::size_t rules_per_column = kHuayaoRuleCount / 2;
    for (std::size_t index = 0; index < kHuayaoRuleCount; ++index) {
        Node item = rule_item(view.huayao_rules[index], "huayao.rule",
                              index, 34.0f, 20.0f);
        if (index < rules_per_column) {
            huayao_rule_left.children.push_back(std::move(item));
        } else {
            huayao_rule_right.children.push_back(std::move(item));
        }
    }
    huayao_rules.children.push_back(std::move(huayao_rule_left));
    huayao_rules.children.push_back(std::move(huayao_rule_right));
    card.children.push_back(std::move(huayao_rules));

    card.children.push_back(rule_heading("rule.heading.shensha", "神煞"));
    Node shensha;
    shensha.id = "shensha.column";
    shensha.kind = Kind::column;
    shensha.layout.width = SizeSpec::fill();
    shensha.layout.gap = Length::px(2.0f);
    for (std::size_t index = 0; index < kRuleShenshaRuleCount; ++index) {
        shensha.children.push_back(rule_item(
            view.shensha_rules[index], "shensha.rule", index, 48.0f,
            20.0f));
    }
    for (std::size_t index = 0; index < kRuleShenshaTableCount; ++index) {
        shensha.children.push_back(rule_item(
            view.shensha_tables[index], "shensha.table", index, 100.0f,
            20.0f));
    }
    card.children.push_back(std::move(shensha));
    card.children.push_back(text_node("rule.note", Role::caption,
                                      "摘要 · 完整 99 表见领域 API",
                                      SizeSpec::fill()));
    return card;
}

[[nodiscard]] Node build_sidebar(const ChartViewModel& view) {
    Node side;
    side.id = "chart.side";
    side.kind = Kind::column;
    side.role = Role::panel;
    side.layout.width = SizeSpec::fixed(Length::px(480.0f));
    side.layout.height = SizeSpec::fixed(Length::px(600.0f));
    side.layout.padding = Insets::all(Length::px(22.0f));
    side.layout.gap = Length::px(6.0f);
    side.style.radius = 20.0f;

    side.children.push_back(
        text_node("side.heading", Role::title, "十一曜", SizeSpec::fill()));
    side.children.push_back(text_node(
        "side.subtitle", Role::caption, "宫位 · 黄经 · 授时历宿度",
        SizeSpec::fill()));

    Node columns;
    columns.id = "side.columns";
    columns.kind = Kind::row;
    columns.layout.width = SizeSpec::fill();
    columns.layout.gap = Length::px(8.0f);
    columns.layout.align_y = Align::center;

    columns.children.push_back(spacer("columns.spacer", 12.0f, 12.0f));
    Node name_head =
        text_node("columns.name", Role::caption, "曜",
                  SizeSpec::fixed(Length::px(24.0f)));
    name_head.style.text_align = Align::center;
    columns.children.push_back(std::move(name_head));
    columns.children.push_back(text_node(
        "columns.house", Role::caption, "宫位",
        SizeSpec::fixed(Length::px(104.0f))));
    Node dignity_head =
        text_node("columns.dignity", Role::caption, "庙旺",
                  SizeSpec::fixed(Length::px(76.0f)));
    dignity_head.style.text_align = Align::center;
    columns.children.push_back(std::move(dignity_head));
    Node longitude_head =
        text_node("columns.longitude", Role::caption, "黄经",
                  SizeSpec::fixed(Length::px(80.0f)));
    longitude_head.style.text_align = Align::end;
    columns.children.push_back(std::move(longitude_head));
    Node mansion_head =
        text_node("columns.mansion", Role::caption, "宿 / 古度",
                  SizeSpec::fill());
    mansion_head.style.text_align = Align::end;
    columns.children.push_back(std::move(mansion_head));
    side.children.push_back(std::move(columns));

    for (std::size_t index = 0; index < kChartBodyCount; ++index) {
        side.children.push_back(body_row(view, index));
    }
    return side;
}

}  // namespace

libliui::ui::ThemeColor chart_body_color(ChartBody body) noexcept {
    switch (body) {
        case ChartBody::Sun: return ThemeColor::fire;
        case ChartBody::Moon: return ThemeColor::water;
        case ChartBody::Mercury: return ThemeColor::water;
        case ChartBody::Venus: return ThemeColor::metal;
        case ChartBody::Mars: return ThemeColor::fire;
        case ChartBody::Jupiter: return ThemeColor::wood;
        case ChartBody::Saturn: return ThemeColor::earth;
        case ChartBody::LuoHou: return ThemeColor::danger;
        case ChartBody::JiDu: return ThemeColor::danger;
        case ChartBody::YueBei: return ThemeColor::accent;
        case ChartBody::ZiQi: return ThemeColor::accent;
    }
    return ThemeColor::text;
}

libliui::xun::Scene build_scene(const ChartViewModel& view) {
    using Scene = libliui::xun::Scene;
    Scene scene;
    scene.root.id = "root";
    scene.root.kind = Kind::column;
    scene.root.layout.width = SizeSpec::fill();
    scene.root.layout.height = SizeSpec::fill();
    scene.root.layout.padding = Insets::all(Length::px(24.0f));
    scene.root.layout.gap = Length::px(16.0f);

    Node header;
    header.id = "header";
    header.kind = Kind::column;
    header.layout.width = SizeSpec::fill();
    header.layout.gap = Length::px(4.0f);
    header.children.push_back(
        text_node("title", Role::title, view.title, SizeSpec::fill()));
    header.children.push_back(text_node("subtitle", Role::caption,
                                        view.subtitle, SizeSpec::fill()));

    Node content;
    content.id = "content";
    content.kind = Kind::row;
    content.layout.width = SizeSpec::fill();
    content.layout.height = SizeSpec::fill();
    content.layout.gap = Length::px(16.0f);
    content.layout.align_x = Align::center;
    content.layout.align_y = Align::center;

    Node wheel;
    wheel.id = "chart.wheel";
    wheel.kind = Kind::custom;
    wheel.role = Role::panel;
    wheel.leaf = "qizheng.wheel";
    wheel.layout.width = SizeSpec::fixed(Length::px(600.0f));
    wheel.layout.height = SizeSpec::fixed(Length::px(600.0f));
    wheel.style.radius = 20.0f;

    content.children.push_back(std::move(wheel));
    content.children.push_back(build_sidebar(view));
    content.children.push_back(build_rule_sidebar(view));

    Node footer =
        text_node("footer", Role::caption, view.footer, SizeSpec::fill());

    scene.root.children.push_back(std::move(header));
    scene.root.children.push_back(std::move(content));
    scene.root.children.push_back(std::move(footer));
    return scene;
}

}  // namespace qizheng::app
