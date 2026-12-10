#include <SFML/Graphics.hpp>
#include <imgui.h>
#include <imgui-SFML.h>
#include <implot.h>

#include <cmath>
#include <string>
#include <vector>

#include "runge_kutta.h"
#include "test.h"

int main() {
    
    sf::RenderWindow window(sf::VideoMode(1280, 720), "Numerical Integration Lab");
    window.setFramerateLimit(60);

    if (!ImGui::SFML::Init(window)) {
        return -1;
    }
    ImPlot::CreateContext();

    const std::vector<test_integral_function> test_funcs = get_test_functions();
    int selected_func_idx = 0;

    const char* method_names[] = {
        "Left Euler (Rect)",
        "Right Euler (Rect)",
        "Mid Euler (Rect)",
        "Trapezoid",
        "Paraboloid (Simpson)"
    };
    int method_idx = 4;

    double limit_a = test_funcs[selected_func_idx].a;
    double limit_b = test_funcs[selected_func_idx].b;
    double alpha = test_funcs[selected_func_idx].default_alpha;
    double beta = test_funcs[selected_func_idx].default_beta;
    double eps = 1e-4;
    int start_n = 10;
    int plot_points = 120;
    bool need_fit  = true;

    std::vector<double> t_vals;
    std::vector<double> y_vals;
    std::string status_msg = "Ready.";

    auto recompute_plot = [&]() {
        t_vals.clear();
        y_vals.clear();

        if (alpha >= beta || eps <= 0.0 || plot_points < 2 || start_n < 1) {
            status_msg = "Error: check alpha < beta, eps > 0, points >= 2, start_n >= 1.";
            return;
        }

        const test_integral_function& cur_fn = test_funcs[selected_func_idx];
        const METHOS_TYPE meth = static_cast<METHOS_TYPE>(method_idx);

        integrals solver(eps, 22);
        nonself_integral improper_solver(eps, 50);

        t_vals.reserve(static_cast<std::size_t>(plot_points));
        y_vals.reserve(static_cast<std::size_t>(plot_points));

        int skipped_points = 0;
        const double step_t = (beta - alpha) / static_cast<double>(plot_points - 1);

        for (int i = 0; i < plot_points; ++i) {
            const double t = alpha + static_cast<double>(i) * step_t;
            auto f_x = [&cur_fn, t](double x) {
                return cur_fn.eval(x, t);
            };

            result res{ STATUS::INVALID_INPUT, 0.0, 0 };
            if (cur_fn.is_improper) {
                const bool sing_a = cur_fn.has_sing_a(t);
                res = improper_solver(f_x, cur_fn.a, cur_fn.b, meth, start_n, sing_a, false);
            }
            else {
                res = solver.runge(f_x, limit_a, limit_b, meth, start_n);
            }

            if (res.stat == STATUS::SUCCES && std::isfinite(res.value)) {
                t_vals.push_back(t);
                y_vals.push_back(res.value);
            }
            else {
                ++skipped_points;
            }
        }

        if (t_vals.empty()) {
            status_msg = "All points diverged or failed! Check t range (e.g. t > -1 for Variant 2).";
        }
        else if (skipped_points > 0) {
            status_msg = "Computed " + std::to_string(t_vals.size()) + " pts, skipped "
                       + std::to_string(skipped_points) + " (diverged / max iter).";
        }
        else {
            status_msg = "OK! Computed " + std::to_string(t_vals.size()) + " points.";
        }

        need_fit = true;
    };

    recompute_plot();

    sf::Clock delta_clock;
    while (window.isOpen()) {
        
        sf::Event event;
        while (window.pollEvent(event)) {
            ImGui::SFML::ProcessEvent(window, event);
            if (event.type == sf::Event::Closed) {
                window.close();
            }
        }

        ImGui::SFML::Update(window, delta_clock.restart());

        ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(380.0f, 480.0f), ImGuiCond_FirstUseEver);
        ImGui::Begin("Settings");

        if (ImGui::BeginCombo("Function", test_funcs[selected_func_idx].name.c_str())) {
            for (int i = 0; i < static_cast<int>(test_funcs.size()); ++i) {
                const bool is_selected = (selected_func_idx == i);
                if (ImGui::Selectable(test_funcs[i].name.c_str(), is_selected)) {
                    selected_func_idx = i;
                    limit_a = test_funcs[i].a;
                    limit_b = test_funcs[i].b;
                    alpha = test_funcs[i].default_alpha;
                    beta = test_funcs[i].default_beta;
                }
                if (is_selected) {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }
        // Настройки
        const test_integral_function& cur_fn = test_funcs[selected_func_idx];
        //ImGui::TextWrapped("Formula: %s", cur_fn.formula.c_str());
        ImGui::Text("Mode: %s", cur_fn.is_improper ? "Unself (Task 2)" : "Definite (Task 1)");
        ImGui::Separator();

        ImGui::Combo("Method", &method_idx, method_names, 5);

        if (!cur_fn.is_improper) {
            ImGui::InputDouble("a (lower)", &limit_a, 0.1, 1.0, "%.4f");
            ImGui::InputDouble("b (upper)", &limit_b, 0.1, 1.0, "%.4f");
        }

        ImGui::InputDouble("alpha (min t)", &alpha, 0.1, 1.0, "%.4f");
        ImGui::InputDouble("beta (max t)", &beta, 0.1, 1.0, "%.4f");
        ImGui::InputDouble("epsilon", &eps, 0.0, 0.0, "%.2e");
        ImGui::InputInt("start n", &start_n);
        ImGui::InputInt("plot points", &plot_points);
        ImGui::Checkbox("Cetrization", &need_fit);

        if (ImGui::Button("Compute & Plot", ImVec2(-1.0f, 36.0f))) {
            recompute_plot();
        }

        ImGui::Spacing();
        ImGui::TextWrapped("Status: %s", status_msg.c_str());
        ImGui::End();

        //График
        ImGui::SetNextWindowPos(ImVec2(400.0f, 10.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(860.0f, 700.0f), ImGuiCond_FirstUseEver);
        ImGui::Begin("Graph I(t)");

        const ImPlotAxisFlags axis_flags = need_fit ? ImPlotAxisFlags_AutoFit : ImPlotAxisFlags_None;
        if (need_fit) {
            ImPlot::SetNextAxesToFit();
            need_fit = false;
        }
        if (ImPlot::BeginPlot("I(t)", ImVec2(-1.0f, -1.0f))) {
            ImPlot::SetupAxes("t", "I(t)");
            if (!t_vals.empty()) {
                ImPlot::PlotLine("I(t)", t_vals.data(), y_vals.data(), static_cast<int>(t_vals.size()));
            }
            ImPlot::EndPlot();
        }

        ImGui::End();

        window.clear(sf::Color(30, 30, 30));
        ImGui::SFML::Render(window);
        window.display();
    }

    ImPlot::DestroyContext();
    ImGui::SFML::Shutdown();
    return 0;
}