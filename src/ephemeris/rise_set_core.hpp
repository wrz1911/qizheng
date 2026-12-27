#pragma once

#include <algorithm>
#include <cmath>
#include <expected>
#include <string>
#include <utility>
#include <vector>

#include "qizheng/planetary_hours.hpp"

namespace qizheng::western::rise_set_core {

struct RiseSetSample {
    double altitude_deg = 0.0;
    double threshold_deg = 0.0;
    double signed_hour_angle_deg = 0.0;
    double lower_transit_diff_deg = 0.0;
};

struct RiseSetSearchResult {
    RiseSetWindowState window_state =
        RiseSetWindowState::HasRiseOrSet;
    std::vector<RiseSetEvent> events;
};

template <typename SampleAt>
[[nodiscard]] std::expected<RiseSetSearchResult, std::string>
search_rise_set_events(double start_jd_tdb, double end_jd_tdb,
                       SampleAt sample_at) {
    const auto difference_at =
        [&](double jd_tdb)
        -> std::expected<double, std::string> {
        const auto sample = sample_at(jd_tdb);
        if (!sample) {
            return std::unexpected(sample.error());
        }
        return sample->altitude_deg - sample->threshold_deg;
    };
    const auto upper_transit_at =
        [&](double jd_tdb)
        -> std::expected<double, std::string> {
        const auto sample = sample_at(jd_tdb);
        if (!sample) {
            return std::unexpected(sample.error());
        }
        return sample->signed_hour_angle_deg;
    };
    const auto lower_transit_at =
        [&](double jd_tdb)
        -> std::expected<double, std::string> {
        const auto sample = sample_at(jd_tdb);
        if (!sample) {
            return std::unexpected(sample.error());
        }
        return sample->lower_transit_diff_deg;
    };

    const auto refine =
        [&](double low, double high, double low_value,
            const auto& value_at)
        -> std::expected<double, std::string> {
        for (int iteration = 0; iteration < 60; ++iteration) {
            const double middle = 0.5 * (low + high);
            const auto value = value_at(middle);
            if (!value) {
                return std::unexpected(value.error());
            }
            if (*value == 0.0) {
                return middle;
            }
            if ((low_value < 0.0) != (*value < 0.0)) {
                high = middle;
            } else {
                low = middle;
                low_value = *value;
            }
        }
        return 0.5 * (low + high);
    };

    constexpr double kStepDays = 0.01;
    constexpr double kAngleTolerance = 1e-9;
    std::vector<RiseSetEvent> events;

    const auto start_sample = sample_at(start_jd_tdb);
    if (!start_sample) {
        return std::unexpected(start_sample.error());
    }
    double min_difference =
        start_sample->altitude_deg -
        start_sample->threshold_deg;
    double max_difference = min_difference;

    if (std::abs(min_difference) <= kAngleTolerance) {
        const auto after =
            sample_at(start_jd_tdb + 1e-6);
        if (!after) {
            return std::unexpected(after.error());
        }
        const double after_difference =
            after->altitude_deg - after->threshold_deg;
        if (after_difference > 0.0) {
            events.push_back(
                {RiseSetEventKind::Rise, start_jd_tdb});
        } else if (after_difference < 0.0) {
            events.push_back(
                {RiseSetEventKind::Set, start_jd_tdb});
        }
    }
    if (std::abs(start_sample->signed_hour_angle_deg) <=
        kAngleTolerance) {
        events.push_back(
            {RiseSetEventKind::UpperTransit, start_jd_tdb});
    }
    if (std::abs(start_sample->lower_transit_diff_deg) <=
        kAngleTolerance) {
        events.push_back(
            {RiseSetEventKind::LowerTransit, start_jd_tdb});
    }

    double previous_jd = start_jd_tdb;
    RiseSetSample previous = *start_sample;
    const int step_count = static_cast<int>(
        std::ceil((end_jd_tdb - start_jd_tdb) / kStepDays));
    for (int step = 1; step <= step_count; ++step) {
        const double current_jd =
            step == step_count
                ? end_jd_tdb
                : start_jd_tdb +
                      static_cast<double>(step) * kStepDays;
        const auto current = sample_at(current_jd);
        if (!current) {
            return std::unexpected(current.error());
        }
        const double previous_difference =
            previous.altitude_deg - previous.threshold_deg;
        const double current_difference =
            current->altitude_deg - current->threshold_deg;
        min_difference =
            std::min(min_difference, current_difference);
        max_difference =
            std::max(max_difference, current_difference);

        if (previous_difference < 0.0 &&
            current_difference >= 0.0) {
            double root = current_jd;
            if (current_difference > 0.0) {
                const auto found = refine(
                    previous_jd, current_jd,
                    previous_difference, difference_at);
                if (!found) {
                    return std::unexpected(found.error());
                }
                root = *found;
            }
            events.push_back(
                {RiseSetEventKind::Rise, root});
        } else if (previous_difference > 0.0 &&
                   current_difference <= 0.0) {
            double root = current_jd;
            if (current_difference < 0.0) {
                const auto found = refine(
                    previous_jd, current_jd,
                    previous_difference, difference_at);
                if (!found) {
                    return std::unexpected(found.error());
                }
                root = *found;
            }
            events.push_back(
                {RiseSetEventKind::Set, root});
        }
        if (previous.signed_hour_angle_deg < 0.0 &&
            current->signed_hour_angle_deg >= 0.0) {
            double root = current_jd;
            if (current->signed_hour_angle_deg > 0.0) {
                const auto found = refine(
                    previous_jd, current_jd,
                    previous.signed_hour_angle_deg,
                    upper_transit_at);
                if (!found) {
                    return std::unexpected(found.error());
                }
                root = *found;
            }
            events.push_back(
                {RiseSetEventKind::UpperTransit, root});
        }
        if (previous.lower_transit_diff_deg < 0.0 &&
            current->lower_transit_diff_deg >= 0.0) {
            double root = current_jd;
            if (current->lower_transit_diff_deg > 0.0) {
                const auto found = refine(
                    previous_jd, current_jd,
                    previous.lower_transit_diff_deg,
                    lower_transit_at);
                if (!found) {
                    return std::unexpected(found.error());
                }
                root = *found;
            }
            events.push_back(
                {RiseSetEventKind::LowerTransit, root});
        }
        previous_jd = current_jd;
        previous = *current;
    }

    std::vector<RiseSetEvent> transits;
    for (const auto& event : events) {
        if (event.kind == RiseSetEventKind::UpperTransit ||
            event.kind == RiseSetEventKind::LowerTransit) {
            transits.push_back(event);
        }
    }
    for (const auto& transit : transits) {
        const double transit_jd = transit.jd_tdb;
        const auto at_transit = sample_at(transit_jd);
        if (!at_transit) {
            return std::unexpected(at_transit.error());
        }
        const double transit_difference =
            at_transit->altitude_deg -
            at_transit->threshold_deg;
        min_difference =
            std::min(min_difference, transit_difference);
        max_difference =
            std::max(max_difference, transit_difference);
        const bool is_lower =
            transit.kind == RiseSetEventKind::LowerTransit;
        if (is_lower && transit_difference >= 0.0) {
            continue;
        }
        if (!is_lower && transit_difference <= 0.0) {
            continue;
        }
        const double left_jd =
            std::max(start_jd_tdb,
                     transit_jd - kStepDays);
        const double right_jd =
            std::min(end_jd_tdb,
                     transit_jd + kStepDays);
        if (left_jd < transit_jd) {
            const auto left = sample_at(left_jd);
            if (!left) {
                return std::unexpected(left.error());
            }
            const double left_difference =
                left->altitude_deg - left->threshold_deg;
            min_difference =
                std::min(min_difference, left_difference);
            max_difference =
                std::max(max_difference, left_difference);
            const bool crossing =
                is_lower ? left_difference > 0.0
                         : left_difference < 0.0;
            if (crossing) {
                const auto root = refine(
                    left_jd, transit_jd, left_difference,
                    difference_at);
                if (!root) {
                    return std::unexpected(root.error());
                }
                events.push_back(
                    {is_lower ? RiseSetEventKind::Set
                              : RiseSetEventKind::Rise,
                     *root});
            }
        }
        if (right_jd > transit_jd) {
            const auto right = sample_at(right_jd);
            if (!right) {
                return std::unexpected(right.error());
            }
            const double right_difference =
                right->altitude_deg - right->threshold_deg;
            min_difference =
                std::min(min_difference, right_difference);
            max_difference =
                std::max(max_difference, right_difference);
            const bool crossing =
                is_lower ? right_difference > 0.0
                         : right_difference < 0.0;
            if (crossing) {
                const auto root = refine(
                    transit_jd, right_jd,
                    transit_difference, difference_at);
                if (!root) {
                    return std::unexpected(root.error());
                }
                events.push_back(
                    {is_lower ? RiseSetEventKind::Rise
                              : RiseSetEventKind::Set,
                     *root});
            }
        }
    }

    std::sort(
        events.begin(), events.end(),
        [](const RiseSetEvent& left,
           const RiseSetEvent& right) {
            if (left.jd_tdb != right.jd_tdb) {
                return left.jd_tdb < right.jd_tdb;
            }
            return static_cast<unsigned>(left.kind) <
                   static_cast<unsigned>(right.kind);
        });
    std::vector<RiseSetEvent> deduplicated;
    deduplicated.reserve(events.size());
    for (const auto& event : events) {
        bool duplicate = false;
        for (const auto& existing : deduplicated) {
            if (existing.kind == event.kind &&
                std::abs(existing.jd_tdb -
                         event.jd_tdb) <= 1e-9) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) {
            deduplicated.push_back(event);
        }
    }

    bool has_rise_or_set = false;
    for (const auto& event : deduplicated) {
        if (event.kind == RiseSetEventKind::Rise ||
            event.kind == RiseSetEventKind::Set) {
            has_rise_or_set = true;
            break;
        }
    }
    RiseSetWindowState window_state =
        RiseSetWindowState::HasRiseOrSet;
    if (!has_rise_or_set) {
        if (max_difference <= 0.0) {
            window_state =
                RiseSetWindowState::BelowThresholdThroughout;
        } else if (min_difference >= 0.0) {
            window_state =
                RiseSetWindowState::AboveThresholdThroughout;
        } else {
            return std::unexpected(
                "rise/set search did not resolve a threshold "
                "crossing");
        }
    }
    return RiseSetSearchResult{
        window_state, std::move(deduplicated)};
}

}  // namespace qizheng::western::rise_set_core
