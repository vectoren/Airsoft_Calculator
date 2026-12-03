#include "CalculatorMethods.h"
#include "Plotter.h"

namespace {

    // ---------------------------------------------------------------------------
    // UI
    // ---------------------------------------------------------------------------
    struct SliderRow {
        int* value;
        int min, max, step;
        std::string(*format)(int);
        std::string label;  // refreshed every frame
    };

    std::string fmtFps(int v) { return "Base FPS   : " + std::to_string(v); }
    std::string fmtMass(int v) { return "BB Weight  : " + fmt(v / 100.0) + " g"; }
    std::string fmtDiam(int v) { return "BB Diameter: " + fmt(v / 100.0) + " mm"; }
    std::string fmtBore(int v) { return "Barrel In. Diam.: " + fmt(v / 100.0) + " mm"; }
    std::string fmtLen(int v) { return "Barrel Length : " + std::to_string(v) + " mm"; }
    std::string fmtAir(int v) { return "Air Supply : " + std::to_string(v) + "%"; }
    std::string fmtHop(int v) { return "Hop-up Perc: " + std::to_string(v) + "%"; }
    std::string fmtAngle(int v) { return "Angle      : " + std::to_string(v) + " deg"; }
    std::string fmtHeight(int v) { return "Shoot Height: " + fmt(v / 100.0) + " m"; }

    std::string fitStatus(double clearance_mm) {
        if (clearance_mm < 0.0) return "BB > BORE (JAM)";
        if (clearance_mm > kLooseClearanceMm) return "LOOSE";
        return "OK";
    }
}

int main() {
    BallisticsInput input;

    std::vector<SliderRow> rows = {
        { &input.fps, 150, 650, 1, fmtFps,{} },
        { &input.bb_mass_hundredths_g, 12, 50, 1, fmtMass,{} },
        { &input.bb_diam_hundredths_mm, 585, 610, 1, fmtDiam,{} },
        { &input.barrel_bore_hundredths_mm, 598, 623, 1, fmtBore,{} },
        { &input.barrel_length_mm, 90, 650, 1, fmtLen,{} },
        { &input.air_vol_ratio_pct, 50, 300, 5, fmtAir,{} },
        { &input.hopup_pct, 0, 100, 5, fmtHop,{} },
        { &input.angle_deg, -10, 15, 1, fmtAngle,{} },
        { &input.launch_height_cm, 20, 200, 5, fmtHeight,{} },
    };

    Components sliders;
    for (auto& r : rows) {
        r.label = r.format(*r.value);
        sliders.push_back(Slider(&r.label, r.value, r.min, r.max, r.step) | bold);
    }
    auto controls = Container::Vertical(sliders);

    // Re-simulation on input change.
    BallisticsInput cached_input;
    BallisticsResult cached;
    bool cache_valid = false;

    auto renderer = Renderer(controls, [&] {
        for (auto& r : rows) {
            r.label = r.format(*r.value);
        }

        if (!cache_valid || !(cached_input == input)) {
            cached = simulate(input);
            cached_input = input;
            cache_valid = true;
        }
        const BallisticsResult& res = cached;

        const auto term = Terminal::Size();
        const int plot_w = std::max(16, (term.dimx - kLeftPanelWidth - 2) * 2);
        const int plot_h = std::max(8, ((term.dimy - 6) / 3) * 4);
        auto canvas_traj = makePlot(
            res.points, PlotStyle{ XAxis::Distance, YAxis::Height, res.landed }, plot_w, plot_h);
        auto canvas_vt = makePlot(res.points, PlotStyle{ XAxis::Time, YAxis::Velocity }, plot_w, plot_h);
        auto canvas_vx =
            makePlot(res.points, PlotStyle{ XAxis::Distance, YAxis::Velocity }, plot_w, plot_h);

        const std::string vol_status = res.power.volume_ratio < 1.0 ? "UNDER-VOLUMED" : "OK";
        const std::string range_text =
            (res.landed ? "" : "> ") + fmt(res.range_m) + " m" + (res.landed ? "" : " (no landing)");

        Elements slider_elems;
        for (auto& s : sliders) {
            slider_elems.push_back(s->Render());
        }

        Elements left_rows = std::move(slider_elems);
        left_rows.push_back(separator());
        left_rows.push_back(text("Eff. Muzzle   : " + fmt(res.power.effective_fps) + " FPS (" +
            fmt(res.power.effective_mps) + " m/s)") | bold);
        left_rows.push_back(text("Muzzle Energy : " + fmt(res.power.muzzle_energy_j) + " J"));
        left_rows.push_back(text("Barrel Vol    : " + fmt(res.power.barrel_volume_cm3) + " cm3"));
        left_rows.push_back(text("Air Vol       : " + fmt(res.power.air_volume_cm3) + " cm3"));
        left_rows.push_back(
            text("Air/Barrel    : " + fmt(res.power.volume_ratio) + "x [" + vol_status + "]"));
        left_rows.push_back(text("Bore Clearance: " + fmt(res.power.clearance_mm) + " mm [" +
            fitStatus(res.power.clearance_mm) + "]"));
        left_rows.push_back(text("Peak Height   : " + fmt(res.peak_height_m) + " m"));
        left_rows.push_back(text("Flight Time   : " + fmt(res.flight_time_s) + " s"));
        left_rows.push_back(text("Range (y=0)   : " + range_text));
        left_rows.push_back(text("Impact Speed  : " + fmt(res.impact_vel_mps) + " m/s"));
        left_rows.push_back(filler());
        left_rows.push_back(text("←/→: adjust | ↑/↓: select | q: quit"));

        auto left_panel = window(text(" Power & Barrel Setup ") | bold, vbox(std::move(left_rows))) |
            size(WIDTH, EQUAL, kLeftPanelWidth);

        auto right_panel = vbox({
            window(text(" Trajectory: Height vs. Distance [peak " + fmt(res.peak_height_m) + " m] ") |
                       bold,
                   canvas(std::move(canvas_traj)) | flex) |
                flex,
            window(text(" Velocity vs. Time [0.." + fmt(res.flight_time_s) + " s] ") | bold,
                   canvas(std::move(canvas_vt)) | flex) |
                flex,
            window(text(" Velocity vs. Distance [0.." + fmt(res.range_m) + " m] ") | bold,
                   canvas(std::move(canvas_vx)) | flex) |
                flex,
            }) | flex;

        return hbox({ left_panel, right_panel }) | flex;
        });

    auto screen = ScreenInteractive::Fullscreen();
    
    auto app = CatchEvent(renderer, [&](Event e) {
        if (e == Event::Character('q') || e == Event::Character('Q')) {
            screen.Exit();
            return true;
        }
        return false;
        });
    screen.Loop(app);
    return 0;
}