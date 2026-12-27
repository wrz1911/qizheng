#include "qizheng/western_progressions.hpp"

#include <cmath>
#include <string>
#include <string_view>

#include "qizheng/time.hpp"

namespace qizheng::western {
namespace {

template <typename Moment>
[[nodiscard]] std::expected<Chart, std::string>
build_progressed_chart(
    const EphemerisProvider& provider,
    const Chart& natal,
    const Moment& moment,
    double age,
    std::string_view feature) {
    double ut1 = natal.request.jd_ut1;
    double tt = natal.request.jd_tt;
    if (age != 0.0) {
        const auto derived_ut1 =
            qizheng::ut1_jd_from_tdb(
                moment.progressed_jd_tdb);
        if (!derived_ut1) {
            return std::unexpected(
                std::string(feature) +
                ": UT1: " + derived_ut1.error());
        }
        const auto derived_tt =
            qizheng::tt_jd_from_tdb(
                moment.progressed_jd_tdb);
        if (!derived_tt) {
            return std::unexpected(
                std::string(feature) +
                ": TT: " + derived_tt.error());
        }
        ut1 = *derived_ut1;
        tt = *derived_tt;
    }
    const auto chart = build_chart(
        provider,
        ChartRequest{
            moment.progressed_jd_tdb,
            ut1,
            tt,
            natal.request.location,
            natal.request.options});
    if (!chart) {
        return std::unexpected(
            std::string(feature) + ": " +
            chart.error());
    }
    return *chart;
}

}  // namespace

std::expected<SecondaryProgressionChart, std::string>
build_secondary_progression_chart(
    const EphemerisProvider& provider,
    const Chart& natal,
    double target_jd_tdb,
    const SecondaryProgressionOptions& options) {
    constexpr std::string_view kFeature =
        "secondary progression chart";
    if (!std::isfinite(target_jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) +
            ": target jd_tdb must be finite");
    }
    const auto moment =
        secondary_progression_moment(
            natal.request.jd_tdb,
            target_jd_tdb, options);
    if (!moment) {
        return std::unexpected(
            std::string(kFeature) + ": " +
            moment.error());
    }
    const auto chart =
        build_progressed_chart(
            provider, natal, *moment,
            moment->age_years, kFeature);
    if (!chart) {
        return std::unexpected(chart.error());
    }
    return SecondaryProgressionChart{
        *moment, *chart};
}

std::expected<TertiaryProgressionChart, std::string>
build_tertiary_progression_chart(
    const EphemerisProvider& provider,
    const Chart& natal,
    double target_jd_tdb,
    const TertiaryProgressionOptions& options) {
    constexpr std::string_view kFeature =
        "tertiary progression chart";
    if (!std::isfinite(target_jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) +
            ": target jd_tdb must be finite");
    }
    const auto moment =
        tertiary_progression_moment(
            natal.request.jd_tdb,
            target_jd_tdb, options);
    if (!moment) {
        return std::unexpected(
            std::string(kFeature) + ": " +
            moment.error());
    }
    const auto chart =
        build_progressed_chart(
            provider, natal, *moment,
            moment->age_months, kFeature);
    if (!chart) {
        return std::unexpected(chart.error());
    }
    return TertiaryProgressionChart{
        *moment, *chart};
}

std::expected<TertiaryIIProgressionChart, std::string>
build_tertiary_ii_progression_chart(
    const EphemerisProvider& provider,
    const Chart& natal,
    double target_jd_tdb,
    const TertiaryIIProgressionOptions& options) {
    constexpr std::string_view kFeature =
        "tertiary II progression chart";
    if (!std::isfinite(target_jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) +
            ": target jd_tdb must be finite");
    }
    const auto moment =
        tertiary_ii_progression_moment(
            natal.request.jd_tdb,
            target_jd_tdb, options);
    if (!moment) {
        return std::unexpected(
            std::string(kFeature) + ": " +
            moment.error());
    }
    const auto chart =
        build_progressed_chart(
            provider, natal, *moment,
            moment->age_years, kFeature);
    if (!chart) {
        return std::unexpected(chart.error());
    }
    return TertiaryIIProgressionChart{
        *moment, *chart};
}

}  // namespace qizheng::western
