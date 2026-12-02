#pragma once

#include "CONSTANTS.h"
#include <ftxui/screen/terminal.hpp>

using namespace ftxui;

// ---------------------------------------------------------------------------
// Formatting
// ---------------------------------------------------------------------------
std::string fmt(double val, int precision = 2) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(precision) << val;
    return oss.str();
}

// ---------------------------------------------------------------------------
// Plotting
// ---------------------------------------------------------------------------
enum class XAxis { Time, Distance };
enum class YAxis { Velocity, Height };

struct PlotStyle {
    XAxis x = XAxis::Time;
    YAxis y = YAxis::Velocity;
    bool mark_impact = false;  // draw an X on the baseline at the y = 0 crossing
};

// Fraction of the x-range shown beyond the impact point so the X isn't on the border.
constexpr double kImpactAxisOvershoot = 0.25;

Canvas makePlot(const std::vector<FlightPoint>& pts, const PlotStyle& style, int w, int h) {
    Canvas c(w, h);
    if (pts.size() < 2 || w < 16 || h < 8) {
        return c;
    }

    const bool vel = style.y == YAxis::Velocity;
    auto xval = [&](const FlightPoint& p) { return style.x == XAxis::Distance ? p.x : p.t; };
    auto yval = [&](const FlightPoint& p) { return vel ? p.v : p.y; };

    const double x_min = xval(pts.front());
    double x_end = xval(pts.back());
    if (x_end <= x_min) {
        x_end = x_min + 1.0;
    }
    const double x_max =
        style.mark_impact ? x_min + (x_end - x_min) * (1.0 + kImpactAxisOvershoot) : x_end;

    double y_max = 0.0;
    for (const auto& p : pts) {
        y_max = std::max(y_max, yval(p));
    }
    y_max = vel ? std::max(10.0, std::ceil(y_max / 10.0) * 10.0)   // round up to 10 m/s
        : std::max(2.0, std::ceil(y_max * 2.0) / 2.0);     // round up to 0.5 m

    auto to_px = [&](double xv) {
        return std::clamp(static_cast<int>(std::lround((xv - x_min) / (x_max - x_min) * (w - 1))), 0,
            w - 1);
        };
    auto to_py = [&](double yv) {
        return std::clamp(static_cast<int>(std::lround((1.0 - yv / y_max) * (h - 1))), 0, h - 1);
        };

    // Baseline (v = 0 / ground level).
    if (style.mark_impact) {
        c.DrawPointLine(0, h - 1, w - 1, h - 1, Color::GrayDark);
    }

    for (std::size_t i = 1; i < pts.size(); ++i) {
        c.DrawPointLine(to_px(xval(pts[i - 1])), to_py(yval(pts[i - 1])), to_px(xval(pts[i])),
            to_py(yval(pts[i])), Color::Cyan);
    }

    // Labels (pixel coords: one text cell is 2x4 px).
    const int bottom_row_y = (h / 4 - 1) * 4;
    const std::string x_unit = style.x == XAxis::Distance ? " m" : " s";
    c.DrawText(0, 0, vel ? fmt(y_max, 0) + " m/s" : fmt(y_max, 1) + " m", Color::GrayLight);
    c.DrawText(0, bottom_row_y, "0", Color::GrayLight);

    const std::string end_label = fmt(x_max, style.mark_impact ? 0 : 2) + x_unit;
    c.DrawText(std::max(0, w - 2 * static_cast<int>(end_label.size())), bottom_row_y, end_label,
        Color::GrayLight);

    // X on the baseline at the point of impact, with its distance just above.
    if (style.mark_impact) {
        const int mx = std::clamp(to_px(x_end), 3, w - 4);
        c.DrawPointLine(mx - 3, h - 7, mx + 3, h - 1, Color::Red);
        c.DrawPointLine(mx + 3, h - 7, mx - 3, h - 1, Color::Red);
        const std::string label = "impact " + fmt(x_end - x_min, 1) + x_unit;
        c.DrawText(std::max(0, mx - 6 - 2 * static_cast<int>(label.size())), bottom_row_y - 4, label,
            Color::Red);
    }
    return c;
}