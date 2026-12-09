
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

#include <SFML/Graphics.hpp>
#include <imgui.h>
#include <imgui-SFML.h>
#include <implot.h>

#include "optimisation.h"
#include "test_functions.h"

struct contour_segment {
	double x1, y1, x2, y2;
	ImU32 color;
};

const char* status_to_str(status st) {
	switch (st) {
		case status::SUCCESS:                  return "SUCCESS";
		case status::ERRORS:                   return "ERRORS";
		case status::INCORRECT_INPUT:          return "INCORRECT_INPUT";
		case status::MAX_ITER_REACHED:         return "MAX_ITER_REACHED";
		case status::CONVERGENCE_NOT_ACHIEVED: return "CONVERGENCE_NOT_ACHIEVED";
		default:                               return "UNKNOWN";
	}
}

// отрезки линий уровня на сетке
std::vector<contour_segment> build_contours(const test_function& tf,double a, double b, 
	double c, double d,	int grid_n = 110, int num_levels = 22) {

	std::vector<contour_segment> segments;
	if (a >= b || c >= d || grid_n < 2) return segments;

	std::vector<double> vals(grid_n * grid_n);
	double f_min = tf.eval(a, c);
	double f_max = f_min;

	for (int iy = 0; iy < grid_n; ++iy) {
		double y = c + (d - c) * iy / (grid_n - 1);
		for (int ix = 0; ix < grid_n; ++ix) {
			double x = a + (b - a) * ix / (grid_n - 1);
			double v = tf.eval(x, y);
			vals[iy * grid_n + ix] = v;
			if (std::isfinite(v)) {
				if (v < f_min) f_min = v;
				if (v > f_max) f_max = v;
			}
		}
	}

	if (!std::isfinite(f_min) || !std::isfinite(f_max) || f_max <= f_min) {
		return segments;
	}

	auto interp = [](double p1, double p2, double v1, double v2, double lvl) {
		if (std::abs(v2 - v1) < 1e-15) return 0.5 * (p1 + p2);
		return p1 + (lvl - v1) / (v2 - v1) * (p2 - p1);
	};

	const double dx = (b - a) / (grid_n - 1);
	const double dy = (d - c) / (grid_n - 1);

	for (int k = 1; k <= num_levels; ++k) {
		double t = static_cast<double>(k) / (num_levels + 1);
		
		double lvl = f_min + (f_max - f_min) * (t * t * t);

		// Цвет от синего (синий будет самым нижним) к оранжевому 
		int r = static_cast<int>(60 + 195 * t);
		int g = static_cast<int>(130 + 100 * (1.0 - std::abs(2.0 * t - 1.0)));
		int bl = static_cast<int>(230 - 170 * t);
		ImU32 colore = IM_COL32(r, g, bl, 170);

		for (int iy = 0; iy < grid_n - 1; ++iy) {
			double y0 = c + iy * dy;
			double y1 = y0 + dy;
			for (int ix = 0; ix < grid_n - 1; ++ix) {
				double x0 = a + ix * dx;
				double x1 = x0 + dx;

				double v0 = vals[iy * grid_n + ix];
				double v1 = vals[iy * grid_n + ix + 1];
				double v2 = vals[(iy + 1) * grid_n + ix + 1];
				double v3 = vals[(iy + 1) * grid_n + ix];
				if (!std::isfinite(v0) || !std::isfinite(v1) ||
					!std::isfinite(v2) || !std::isfinite(v3)) {
					continue;
				}

				double px[4], py[4];
				int cnt = 0;

				if ((v0 < lvl) != (v1 < lvl)) { px[cnt] = interp(x0, x1, v0, v1, lvl); py[cnt] = y0; ++cnt; }
				if ((v1 < lvl) != (v2 < lvl)) { px[cnt] = x1; py[cnt] = interp(y0, y1, v1, v2, lvl); ++cnt; }
				if ((v2 < lvl) != (v3 < lvl)) { px[cnt] = interp(x1, x0, v2, v3, lvl); py[cnt] = y1; ++cnt; }
				if ((v3 < lvl) != (v0 < lvl)) { px[cnt] = x0; py[cnt] = interp(y1, y0, v3, v0, lvl); ++cnt; }

				if (cnt == 2) {
					segments.push_back({ px[0], py[0], px[1], py[1], colore });
				}
				else if (cnt == 4) {
					double vc = 0.25 * (v0 + v1 + v2 + v3);
					if ((vc >= lvl) == (v0 >= lvl)) {
						segments.push_back({ px[0], py[0], px[1], py[1], colore });
						segments.push_back({ px[2], py[2], px[3], py[3], colore });
					}
					else {
						segments.push_back({ px[0], py[0], px[3], py[3], colore });
						segments.push_back({ px[1], py[1], px[2], py[2], colore });
					}
				}
			}
		}
	}
	return segments;
}

void draw_path(const char* name, const descent_result& res, ImVec4 color) {
	if (res.path.empty()) return;

	std::vector<double> xs, ys;
	xs.reserve(res.path.size());
	ys.reserve(res.path.size());
	for (const point& p : res.path) {
		xs.push_back(p.x());
		ys.push_back(p.y());
	}

	ImPlot::PlotLine(name, xs.data(), ys.data(), static_cast<int>(xs.size()),
		ImPlotSpec(ImPlotProp_LineColor, color, ImPlotProp_LineWeight, 2.2f));

	// Финиш
	double end_x = xs.back();
	double end_y = ys.back();
	std::string min_label = std::string("Min (") + name + ")";
	ImPlot::PlotScatter(min_label.c_str(), &end_x, &end_y, 1, ImPlotSpec(ImPlotProp_Marker, ImPlotMarker_Asterisk,ImPlotProp_MarkerSize, 8.0f, 
			ImPlotProp_MarkerFillColor, color, ImPlotProp_MarkerLineColor, color));
}

int main() {
	sf::RenderWindow window(sf::VideoMode(1280, 720), "2D Min");
	window.setFramerateLimit(60);
	if (!ImGui::SFML::Init(window)) return 1;
	ImPlot::CreateContext();

	const std::vector<test_function> funcs = get_test_functions();
	int func_idx = 1; 
	int method_idx = 0;
	bool show_advanced = false;
	bool refit_axes = true;

	double a = funcs[func_idx].a, b = funcs[func_idx].b;
	double c = funcs[func_idx].c, d = funcs[func_idx].d;
	double x0 = funcs[func_idx].default_x0;
	double y0 = funcs[func_idx].default_y0;
	settings cfg;

	std::vector<contour_segment> contours;
	descent_result res_coord;
	descent_result res_steep;
	std::string ui_error;

	auto recompute_contours = [&]() {
		if (a < b && c < d) {
			contours = build_contours(funcs[func_idx], a, b, c, d);
		}
		else {
			contours.clear();
		}
	};

	auto recompute_paths = [&]() {
		ui_error.clear();
		res_coord = {};
		res_steep = {};

		if (a >= b || c >= d) {
			ui_error = "Bounds error: need a < b and c < d";
			return;
		}
		if (cfg.eps <= 0.0 || cfg.eps_line <= 0.0 || cfg.grad_step <= 0.0 || cfg.max_iter <= 0) {
			ui_error = "Settings error: tolerances and max_iter must be > 0";
			return;
		}
		if (x0 < a || x0 > b || y0 < c || y0 > d) {
			ui_error = "Start point (x0, y0) is outside [a, b] x [c, d]";
			return;
		}

		point start(x0, y0);
		if (method_idx == 0 || method_idx == 2) {
			coord_descent cd(cfg);
			res_coord = cd(funcs[func_idx].eval, start, a, b, c, d);
		}
		if (method_idx == 1 || method_idx == 2) {
			steepest_descent sd(cfg);
			res_steep = sd(funcs[func_idx].eval, start, a, b, c, d);
		}
	};

	recompute_contours();
	recompute_paths();

	const float panel_w = 360.0f;
	sf::Clock clock;

	while (window.isOpen()) {
		sf::Event e;
		while (window.pollEvent(e)) {
			ImGui::SFML::ProcessEvent(window, e);
			if (e.type == sf::Event::Closed) {
				window.close();
			}
			if (e.type == sf::Event::Resized) {
				window.setView(sf::View(sf::FloatRect(0.f, 0.f,
					static_cast<float>(e.size.width), static_cast<float>(e.size.height))));
			}
		}
		if (!window.isOpen()) break;

		ImGui::SFML::Update(window, clock.restart());

		// ------------------------------------- GIU
		ImGui::SetNextWindowPos(ImVec2(0, 0));
		ImGui::SetNextWindowSize(ImVec2(panel_w, static_cast<float>(window.getSize().y)));
		ImGui::Begin("Controls", nullptr,
			ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);

		if (ImGui::BeginCombo("Function", funcs[func_idx].name.c_str())) {
			for (int i = 0; i < static_cast<int>(funcs.size()); ++i) {
				bool selected = (i == func_idx);
				if (ImGui::Selectable(funcs[i].name.c_str(), selected)) {
					func_idx = i;
					a = funcs[i].a; b = funcs[i].b;
					c = funcs[i].c; d = funcs[i].d;
					x0 = funcs[i].default_x0;
					y0 = funcs[i].default_y0;
					recompute_contours();
					recompute_paths();
					refit_axes = true;
				}
			}
			ImGui::EndCombo();
		}
		ImGui::TextWrapped("f(x,y) = %s", funcs[func_idx].formula.c_str());
		ImGui::Separator();

		const char* methods[] = { "Coordinate descent", "Steepest descent", "Compare both" };
		if (ImGui::Combo("Method", &method_idx, methods, 3)) {
			recompute_paths();
		}

		ImGui::InputDouble("eps", &cfg.eps, 0.0, 0.0, "%.2e");
		ImGui::InputDouble("x0", &x0, 0.1, 1.0, "%.4f");
		ImGui::InputDouble("y0", &y0, 0.1, 1.0, "%.4f");

		if (ImGui::Button("Run")) {
			recompute_paths();
		}
		ImGui::SameLine();
		if (ImGui::Button("Reset view")) {
			refit_axes = true;
		}
		ImGui::TextDisabled("Tip: click on plot to set (x0, y0)");

		ImGui::Checkbox("Bounds & extra settings", &show_advanced);
		if (show_advanced) {
			bool bounds_changed = false;
			bounds_changed |= ImGui::InputDouble("a (x min)", &a, 0.5, 1.0, "%.2f");
			bounds_changed |= ImGui::InputDouble("b (x max)", &b, 0.5, 1.0, "%.2f");
			bounds_changed |= ImGui::InputDouble("c (y min)", &c, 0.5, 1.0, "%.2f");
			bounds_changed |= ImGui::InputDouble("d (y max)", &d, 0.5, 1.0, "%.2f");
			if (bounds_changed) {
				recompute_contours();
				refit_axes = true;
			}
			ImGui::InputDouble("eps_line", &cfg.eps_line, 0.0, 0.0, "%.2e");
			ImGui::InputDouble("grad_step", &cfg.grad_step, 0.0, 0.0, "%.2e");
			ImGui::InputDouble("line_radius", &cfg.line_radius, 0.1, 1.0, "%.2f");
			int max_it = static_cast<int>(cfg.max_iter);
			if (ImGui::InputInt("max_iter", &max_it)) {
				cfg.max_iter = std::max(1, max_it);
			}
		}

		ImGui::Separator();
		if (!ui_error.empty()) {
			ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "%s", ui_error.c_str());
		}

		auto print_res = [](const char* title, const descent_result& r) {
			ImGui::Text("%s:", title);
			ImGui::Text("  status: %s", status_to_str(r.st));
			if (!r.path.empty()) {
				const point& p = r.path.back();
				ImGui::Text("  x* = (%.6f, %.6f)", p.x(), p.y());
				ImGui::Text("  f(x*) = %.8g", r.fx);
			}
			ImGui::Text("  iters: %d, f_evals: %lld", r.iterations, r.f_evals);
			ImGui::Text("  last_step: %.3e", r.last_step);
		};

		if (ui_error.empty()) {
			if (method_idx == 0 || method_idx == 2) print_res("Coordinate descent", res_coord);
			if (method_idx == 1 || method_idx == 2) print_res("Steepest descent", res_steep);
		}

		ImGui::End();

		// -------------------- Красивые картинки и пути
		ImGui::SetNextWindowPos(ImVec2(panel_w, 0));
		ImGui::SetNextWindowSize(ImVec2(static_cast<float>(window.getSize().x) - panel_w,
			static_cast<float>(window.getSize().y)));
		ImGui::Begin("Contour Plot", nullptr,
			ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
			ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar);

		if (ImPlot::BeginPlot(funcs[func_idx].name.c_str(), ImVec2(-1, -1), ImPlotFlags_Equal)) {
			ImPlot::SetupAxes("x", "y");
			if (refit_axes && a < b && c < d) {
				ImPlot::SetupAxesLimits(a, b, c, d, ImPlotCond_Always);
				refit_axes = false;
			}

			
			ImPlot::PushPlotClipRect();
			ImDrawList* draw_list = ImPlot::GetPlotDrawList();
			for (const contour_segment& seg : contours) {
				ImVec2 p1 = ImPlot::PlotToPixels(seg.x1, seg.y1);
				ImVec2 p2 = ImPlot::PlotToPixels(seg.x2, seg.y2);
				draw_list->AddLine(p1, p2, seg.color, 1.2f);
			}
			ImPlot::PopPlotClipRect();

			// Пути спуска
			if (ui_error.empty()) {
				if (method_idx == 0 || method_idx == 2) {
					draw_path("Coordinate", res_coord, ImVec4(0.2f, 0.9f, 0.4f, 1.0f));
				}
				if (method_idx == 1 || method_idx == 2) {
					draw_path("Steepest", res_steep, ImVec4(1.0f, 0.45f, 0.2f, 1.0f));
				}
				// Стартовая точка
				ImPlot::PlotScatter("Start (x0, y0)", &x0, &y0, 1,
					ImPlotSpec(ImPlotProp_Marker, ImPlotMarker_Circle,
						ImPlotProp_MarkerSize, 6.0f, ImPlotProp_MarkerFillColor, ImVec4(1.0f, 1.0f, 1.0f, 1.0f)));
			}

			
			/*if (ImPlot::IsPlotHovered() && ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
				ImVec2 drag = ImGui::GetMouseDragDelta(ImGuiMouseButton_Left);
				if (drag.x * drag.x + drag.y * drag.y < 9.0f) {
					ImPlotPoint mouse = ImPlot::GetPlotMousePos();
					if (mouse.x >= a && mouse.x <= b && mouse.y >= c && mouse.y <= d) {
						x0 = mouse.x;
						y0 = mouse.y;
						recompute_paths();
					}
				}
			}*/

			ImPlot::EndPlot();
		}
		ImGui::End();

		window.clear(sf::Color(25, 25, 28));
		ImGui::SFML::Render(window);
		window.display();
	}

	ImPlot::DestroyContext();
	ImGui::SFML::Shutdown();
	return 0;
}





















//#include <cmath>
//#include <iostream>
//#include <vector>
//
//#include <SFML/Graphics.hpp>
//#include <imgui.h>
//#include <imgui-SFML.h>
//#include <implot.h>
//#include <Eigen/Core>
//
//#include "paths.h"
//#include "optimisation.h"
//
////struct settings {
////	double eps = 1e-6;
////    double x0;
////    double y0;
////};
//
//int main() {
//
//	using namespace lab_utils;
//
//    const auto cfg = lab_utils::find_file("hello.txt");
//    std::cout << "config: " << (cfg.empty() ? "NOT FOUND" : cfg.string()) << "\n";
//
//    sf::RenderWindow window(sf::VideoMode(900, 600), "Smoke test");
//    window.setFramerateLimit(60);
//    if (!ImGui::SFML::Init(window)) return 1;
//    ImPlot::CreateContext();
//
//    std::vector<double> xs, ys;
//    for (int i = 0; i <= 200; ++i) {
//        xs.push_back(i * 0.05);
//        ys.push_back(std::sin(xs.back()));
//    }
//    Eigen::Vector3d v(1, 2, 3);
//
//    sf::Clock clock;
//    while (window.isOpen()) {
//        sf::Event e;
//        while (window.pollEvent(e)) {
//            ImGui::SFML::ProcessEvent(window, e);
//            if (e.type == sf::Event::Closed) window.close();
//        }
//        ImGui::SFML::Update(window, clock.restart());
//
//        ImGui::Begin("Libs");
//        ImGui::Text("SFML, ImGui, ImPlot, Eigen: OK  (|v| = %.3f)", v.norm());
//        ImGui::Text("config: %s", cfg.empty() ? "NOT FOUND" : cfg.string().c_str());
//        ImGui::End();
//
//        ImGui::Begin("Plot");
//        if (ImPlot::BeginPlot("sin")) {
//            ImPlot::PlotLine("sin", xs.data(), ys.data(), static_cast<int>(xs.size()));
//            ImPlot::EndPlot();
//        }
//        ImGui::End();
//
//        window.clear();
//        ImGui::SFML::Render(window);
//        window.display();
//    }
//    ImPlot::DestroyContext();
//    ImGui::SFML::Shutdown();
//    return 0;
//}
