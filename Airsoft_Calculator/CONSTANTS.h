// Airsoft_Calculator.h: plik dołączany dla standardowych systemowych plików dołączanych,
// lub pliki dołączane specyficzne dla projektu.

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

#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/canvas.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/terminal.hpp>

using namespace ftxui;

// ---------------------------------------------------------------------------
// Constants
// ---------------------------------------------------------------------------
constexpr double kPi = std::numbers::pi;
constexpr double kFpsToMps = 0.3048;

// Environment / model
constexpr double kGravity = 9.80665;   // m/s^2
constexpr double kAirDensity = 1.225;  // kg/m^3, sea level
constexpr double kDragCoeff = 0.47;    // sphere
// Peak Magnus lift coefficient at 100% hop-up. Tunable: this is a model
// assumption, not a measured value.
constexpr double kLiftCoeffMax = 0.035;
constexpr double kTimeStep = 0.001;    // s
constexpr double kMaxSimTime = 10.0;   // s
constexpr double kMaxSimRange = 200.0; // m

// Barrel / air-volume reference
constexpr double kRefBoreMm = 6.08;
constexpr double kRefLengthMm = 300.0;
constexpr double kRefBarrelLengthMm = 363.0;
constexpr double kRefAirVolCm3 =
0.25 * kPi * (kRefBoreMm * 1e-3) * (kRefBoreMm * 1e-3) * (kRefLengthMm * 1e-3) * 1e6;

// BB-in-bore clearance heuristics (mm)
constexpr double kLooseClearanceMm = 0.15;

// UI
constexpr int kLeftPanelWidth = 42;

// ---------------------------------------------------------------------------
// Model
// ---------------------------------------------------------------------------
struct BallisticsInput {
    int fps = 400;                    // Base muzzle velocity (FPS)
    int bb_mass_hundredths_g = 25;    // 25  -> 0.25 g
    int bb_diam_hundredths_mm = 595;  // 595 -> 5.95 mm
    int hopup_pct = 35;               // 0..100 %
    int angle_deg = 0;                // -10..15 deg
    int launch_height_cm = 150;       // height the shot leaves from (20..200 cm)

    int barrel_bore_hundredths_mm = 603;  // 603 -> 6.03 mm inner diameter
    int barrel_length_mm = 363;           // inner barrel length
    int air_vol_ratio_pct = 180;          // air volume vs. reference cylinder

    bool operator==(const BallisticsInput&) const = default;

    double mass_kg() const { return bb_mass_hundredths_g * 1e-5; }  // 0.01 g = 1e-5 kg
    double launch_height_m() const { return launch_height_cm * 0.01; }
    double bb_diam_mm() const { return bb_diam_hundredths_mm / 100.0; }
    double bore_mm() const { return barrel_bore_hundredths_mm / 100.0; }
};

struct FlightPoint {
    double t = 0.0;  // s
    double x = 0.0;  // m
    double y = 0.0;  // m
    double v = 0.0;  // m/s
};

struct PowerReport {
    double effective_fps = 0.0;
    double effective_mps = 0.0;
    double muzzle_energy_j = 0.0;
    double barrel_volume_cm3 = 0.0;
    double air_volume_cm3 = 0.0;
    double volume_ratio = 0.0;
    double clearance_mm = 0.0;  // bore - BB diameter
    double barrel_efficiency = 1.0;
};

struct BallisticsResult {
    std::vector<FlightPoint> points;
    PowerReport power;
    double range_m = 0.0;
    double flight_time_s = 0.0;
    double impact_vel_mps = 0.0;
    double peak_height_m = 0.0;
    bool landed = false;  // false if the sim hit the time/range cap first
};