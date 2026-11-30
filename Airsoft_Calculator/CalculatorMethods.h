#pragma once

#include <iostream>

#include <algorithm>
#include <cmath>
#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/canvas.hpp>
#include <ftxui/dom/elements.hpp>
#include <iomanip>
#include <numbers>
#include <sstream>
#include <string>
#include <vector>


#include "CONSTANTS.h"

PowerReport computePower(const BallisticsInput& in) {
    const double bore_m = in.bore_mm() * 1e-3;
    const double len_m = in.barrel_length_mm * 1e-3;

    const double barrel_vol_cm3 = 0.25 * kPi * bore_m * bore_m * len_m * 1e6;
    const double air_vol_cm3 = kRefAirVolCm3 * (in.air_vol_ratio_pct / 100.0);
    const double vol_ratio = barrel_vol_cm3 > 1e-9 ? air_vol_cm3 / barrel_vol_cm3 : 1.0;

    // Under-voluming (ratio < 1) costs velocity; over-voluming gives no bonus.
    const double under_vol = vol_ratio < 1.0 ? std::pow(std::max(0.25, vol_ratio), 0.35) : 1.0;
    // Tighter bore -> slightly better seal (clamped to +/-4 %).
    const double bore_seal = std::clamp(kRefBoreMm / in.bore_mm(), 0.96, 1.04);
    // Longer barrel -> slightly more acceleration distance (about +/-4 % over the slider range).
    const double length_factor = 0.95 + 0.05 * (in.barrel_length_mm / kRefBarrelLengthMm);

    const double mult = under_vol * bore_seal * length_factor;
    const double eff_fps = in.fps * mult;
    const double eff_mps = eff_fps * kFpsToMps;

    PowerReport p;
    p.effective_fps = eff_fps;
    p.effective_mps = eff_mps;
    p.muzzle_energy_j = 0.5 * in.mass_kg() * eff_mps * eff_mps;
    p.barrel_volume_cm3 = barrel_vol_cm3;
    p.air_volume_cm3 = air_vol_cm3;
    p.volume_ratio = vol_ratio;
    p.clearance_mm = in.bore_mm() - in.bb_diam_mm();
    p.barrel_efficiency = mult;
    return p;
}

BallisticsResult simulate(const BallisticsInput& in) {
    BallisticsResult res;
    res.power = computePower(in);

    const double radius = in.bb_diam_mm() * 0.5e-3;
    const double area = kPi * radius * radius;
    const double mass = in.mass_kg();
    const double hop = std::clamp(in.hopup_pct / 100.0, 0.0, 1.0);
    const double theta = in.angle_deg * (kPi / 180.0);

    double t = 0.0, x = 0.0, y = in.launch_height_m();
    double vx = res.power.effective_mps * std::cos(theta);
    double vy = res.power.effective_mps * std::sin(theta);

    res.points.reserve(static_cast<std::size_t>(kMaxSimTime / kTimeStep) + 2);
    res.points.push_back({ t, x, y, res.power.effective_mps });

    while (t < kMaxSimTime && x < kMaxSimRange) {
        const double speed = std::hypot(vx, vy);
        const double q = 0.5 * kAirDensity * area * speed * speed;  // dynamic pressure * area

        double ax = 0.0;
        double ay = -kGravity;
        if (speed > 1e-6) {
            const double ux = vx / speed, uy = vy / speed;
            const double drag_acc = kDragCoeff * q / mass;
            const double lift_acc = kLiftCoeffMax * hop * q / mass;
            // Drag opposes velocity; Magnus lift (backspin) is perpendicular to it.
            ax += -drag_acc * ux - lift_acc * uy;
            ay += -drag_acc * uy + lift_acc * ux;
        }

        const FlightPoint prev = res.points.back();

        // Semi-implicit Euler
        vx += ax * kTimeStep;
        vy += ay * kTimeStep;
        x += vx * kTimeStep;
        y += vy * kTimeStep;
        t += kTimeStep;
        const double v = std::hypot(vx, vy);

        if (y <= 0.0) {
            // Interpolate the ground crossing instead of using the overshoot step.
            const double f = prev.y / (prev.y - y);
            res.points.push_back({ prev.t + f * (t - prev.t), prev.x + f * (x - prev.x), 0.0,
                                  prev.v + f * (v - prev.v) });
            res.landed = true;
            break;
        }
        res.points.push_back({ t, x, y, v });
    }

    const FlightPoint& last = res.points.back();
    res.flight_time_s = last.t;
    res.range_m = last.x;
    res.impact_vel_mps = last.v;
    for (const auto& p : res.points) {
        res.peak_height_m = std::max(res.peak_height_m, p.y);
    }
    return res;
}