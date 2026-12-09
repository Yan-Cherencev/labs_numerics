#pragma once

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

#include <Eigen/Core>

using vec = Eigen::VectorXd;
using point = Eigen::Vector2d;
using matrix = Eigen::MatrixXd;
using index = Eigen::Index;

enum class status {
	SUCCESS,
	ERRORS,
	INCORRECT_INPUT,
	MAX_ITER_REACHED,
	CONVERGENCE_NOT_ACHIEVED
};

struct settings {
	double eps = 1e-6;
	index max_iter = 10000;

	double eps_line = 1e-9;     // точность золотого сечения 
	index max_iter_line = 1000;

	double grad_step = 1e-6;      
	
	double line_radius = 0.0; // 0.0 ищем по всей области, иначе ищем в line_radius от текущей точки
};

struct descent_result {
	status st = status::SUCCESS;

	double fx = 0.0;
	int iterations = 0;
	long long f_evals = 0;
	double last_step = 0.0;
	std::vector<point> path;
};

struct golden_result {
	double x = 0.0;
	double fx = 0.0;
	int iterations = 0;
	long long f_evals = 0;
};

struct golden_section {
	static constexpr double inv_phi = 0.6180339887498949;

	settings cfg;

	golden_section(settings cfg = {}) : cfg(cfg) {}

	template <typename func>
	golden_result operator () (func f, double a, double b) const {
		if (a > b) {
			std::swap(a, b);
		}

		golden_result res;
		if (b - a < cfg.eps_line) {
			res.x = 0.5 * (a + b);
			res.fx = f(res.x);
			res.f_evals = 1;
			return res;
		}

		double alpha = b - inv_phi * (b - a);
		double beta = a + inv_phi * (b - a);

		double f_alpha = f(alpha);
		double f_beta = f(beta);
		res.f_evals = 2;

		while (res.iterations < cfg.max_iter_line && (b - a) >= cfg.eps_line && alpha < beta) {
			if (!std::isfinite(f_alpha) || !std::isfinite(f_beta)) {
				res.fx = NAN;
				return res;
			}

			++res.iterations;

			if (f_alpha <= f_beta) {
				b = beta;
				if (b - a < cfg.eps_line) {
					break;
				}
				beta = alpha;
				f_beta = f_alpha;

				alpha = b - inv_phi * (b - a);
				f_alpha = f(alpha);
				++res.f_evals;
			}
			else {
				a = alpha;
				if (b - a < cfg.eps_line) {
					break;
				}
				alpha = beta;
				f_alpha = f_beta;

				beta = a + inv_phi * (b - a);
				f_beta = f(beta);
				++res.f_evals;
			}
		}

		if (!std::isfinite(f_alpha) || !std::isfinite(f_beta)) {
			res.fx = NAN;
			return res;
		}

		if (f_alpha <= f_beta) {
			res.x = alpha;
			res.fx = f_alpha;
		}
		else {
			res.x = beta;
			res.fx = f_beta;
		}

		return res;
	}
};

struct coord_descent {
	settings cfg;

	coord_descent(settings cfg = {}) : cfg(cfg) {}

	template <typename f2d>
	descent_result operator () (f2d func,const point &x0, double a, double b, double c, double d) const {
		descent_result res;

		if (!std::isfinite(a) || !std::isfinite(b) || !std::isfinite(c) || !std::isfinite(d) ||
			!std::isfinite(x0.x()) || !std::isfinite(x0.y()) ||
			!std::isfinite(cfg.eps) || !std::isfinite(cfg.eps_line) || !std::isfinite(cfg.line_radius)) {
			res.st = status::INCORRECT_INPUT;
			return res;
		}

		if (a > b) {
			std::swap(a, b);
		}
		if (c > d) {
			std::swap(c, d);
		}

		if (cfg.eps <= 0.0 || cfg.eps_line <= 0.0 || cfg.max_iter <= 0 || cfg.line_radius < 0.0 ||
			x0.x() < a || x0.x() > b || x0.y() < c || x0.y() > d || cfg.max_iter_line <= 0) {
			res.st = status::INCORRECT_INPUT;
			return res;
		}

		golden_section line_search(cfg);

		point x_cur = x0;
		res.path.push_back(x_cur);
		res.fx = func(x_cur.x(), x_cur.y());
		res.f_evals = 1;

		if (!std::isfinite(res.fx)) {
			res.st = status::ERRORS;
			return res;
		}

		while (res.iterations < cfg.max_iter) {
			++res.iterations;
			point x_prev = x_cur;
			double f_cur = res.fx; 
			// по x
			double left_x = a;
			double right_x = b;
			if (cfg.line_radius > 0.0) {
				left_x = std::max(a, x_cur.x() - cfg.line_radius);
				right_x = std::min(b, x_cur.x() + cfg.line_radius);
			}
			auto phi_x = [&](double x) { return func(x, x_cur.y()); };
			auto res_x = line_search(phi_x, left_x, right_x);
			res.f_evals += res_x.f_evals;

			if (!std::isfinite(res_x.x) || !std::isfinite(res_x.fx)) {
				res.st = status::ERRORS;
				return res;
			}
			if (res_x.fx <= f_cur) {
				x_cur.x() = res_x.x;
				f_cur = res_x.fx;
			}
			if (x_cur != res.path.back()) {
				res.path.push_back(x_cur);
			}
			// по y
			double left_y = c;
			double right_y = d;
			if (cfg.line_radius > 0.0) {
				left_y = std::max(c, x_cur.y() - cfg.line_radius);
				right_y = std::min(d, x_cur.y() + cfg.line_radius);
			}
			auto phi_y = [&](double y) { return func(x_cur.x(), y); };
			auto res_y = line_search(phi_y, left_y, right_y);
			res.f_evals += res_y.f_evals;

			if (!std::isfinite(res_y.x) || !std::isfinite(res_y.fx)) {
				res.st = status::ERRORS;
				return res;
			}
			if (res_y.fx <= f_cur) {
				x_cur.y() = res_y.x;
				f_cur = res_y.fx;
			}

			if (x_cur != res.path.back()) {
				res.path.push_back(x_cur);
			}

			//res.fx = res_y.fx;
			res.fx = f_cur;
			res.last_step = (x_cur - x_prev).norm();

			if (res.last_step < cfg.eps) {
				res.st = status::SUCCESS;
				return res;
			}
		}

		res.st = status::MAX_ITER_REACHED;
		return res;
	}
};



struct steepest_descent {
	settings cfg;

	steepest_descent(settings cfg = {}) : cfg(cfg) {}

	template <typename f2d>
	descent_result operator () (f2d func,const point &x0, double a, double b, double c, double d) const {
		descent_result res;

		if (!std::isfinite(a) || !std::isfinite(b) || !std::isfinite(c) || !std::isfinite(d) ||
			!std::isfinite(x0.x()) || !std::isfinite(x0.y()) ||
			!std::isfinite(cfg.eps) || !std::isfinite(cfg.eps_line) ||
			!std::isfinite(cfg.grad_step) || !std::isfinite(cfg.line_radius)) {
			res.st = status::INCORRECT_INPUT;
			return res;
		}

		if (a > b) {
			std::swap(a, b);
		}
		if (c > d) {
			std::swap(c, d);
		}

		if (cfg.eps <= 0.0 || cfg.eps_line <= 0.0 || cfg.grad_step <= 0.0 ||
			cfg.max_iter <= 0 || cfg.line_radius < 0.0 ||
			x0.x() < a || x0.x() > b || x0.y() < c || x0.y() > d || cfg.max_iter_line <= 0) {
			res.st = status::INCORRECT_INPUT;
			return res;
		}

		golden_section line_search(cfg);

		point x_cur = x0;
		res.path.push_back(x_cur);
		res.fx = func(x_cur.x(), x_cur.y());
		res.f_evals = 1;

		if (!std::isfinite(res.fx)) {
			res.st = status::ERRORS;
			return res;
		}

		const double h = cfg.grad_step;

		while (res.iterations < cfg.max_iter) {
			++res.iterations;

			double gx = 0.0; // g ~~ (f(x+h,y)+f(x-h,y))/2h
			if (x_cur.x() - h >= a && x_cur.x() + h <= b) {
				gx = (func(x_cur.x() + h, x_cur.y()) - func(x_cur.x() - h, x_cur.y())) / (2.0 * h);
				res.f_evals += 2;
			}
			else if (x_cur.x() + h <= b) {
				gx = (func(x_cur.x() + h, x_cur.y()) - res.fx) / h;
				res.f_evals += 1;
			}
			else if (x_cur.x() - h >= a) {
				gx = (res.fx - func(x_cur.x() - h, x_cur.y())) / h;
				res.f_evals += 1;
			}

			if (!std::isfinite(gx)) {
				res.st = status::ERRORS;
				return res;
			}

			double gy = 0.0;
			if (x_cur.y() - h >= c && x_cur.y() + h <= d) {
				gy = (func(x_cur.x(), x_cur.y() + h) - func(x_cur.x(), x_cur.y() - h)) / (2.0 * h);
				res.f_evals += 2;
			}
			else if (x_cur.y() + h <= d) {
				gy = (func(x_cur.x(), x_cur.y() + h) - res.fx) / h;
				res.f_evals += 1;
			}
			else if (x_cur.y() - h >= c) {
				gy = (res.fx - func(x_cur.x(), x_cur.y() - h)) / h;
				res.f_evals += 1;
			}

			if (!std::isfinite(gy)) {
				res.st = status::ERRORS;
				return res;
			}

			const double border_tol = 1e-12;
			if ((x_cur.x() <= a+border_tol && gx > 0.0) || (x_cur.x() >= b-border_tol && gx < 0.0)) {
				gx = 0.0;
			}
			if ((x_cur.y() <= c+border_tol && gy > 0.0) || (x_cur.y() >= d-border_tol && gy < 0.0)) {
				gy = 0.0;
			}

			point grad(gx, gy);
			double grad_norm = grad.norm();
			if (grad_norm < 1e-15) {
				res.last_step = 0.0;
				res.st = status::SUCCESS;
				return res;
			}

			point dir = -grad / grad_norm;

			double max_step = std::hypot(b - a, d - c);
			if (dir.x() > 0.0) {
				max_step = std::min(max_step, (b - x_cur.x()) / dir.x());
			}
			else if (dir.x() < 0.0) {
				max_step = std::min(max_step, (a - x_cur.x()) / dir.x());
			}

			if (dir.y() > 0.0) {
				max_step = std::min(max_step, (d - x_cur.y()) / dir.y());
			}
			else if (dir.y() < 0.0) {
				max_step = std::min(max_step, (c - x_cur.y()) / dir.y());
			}

			if (cfg.line_radius > 0.0) {
				max_step = std::min(max_step, cfg.line_radius);
			}
			max_step = std::max(0.0, max_step);

			auto phi_f = [&](double step) {
				double x = std::clamp(x_cur.x() + step * dir.x(), a, b);
				double y = std::clamp(x_cur.y() + step * dir.y(), c, d);
				return func(x, y);
			};

			auto line_res = line_search(phi_f, 0.0, max_step);
			res.f_evals += line_res.f_evals;

			if (max_step > 0.0) {
				double f_end = phi_f(max_step);

				++res.f_evals;
				if (std::isfinite(f_end) && (!std::isfinite(line_res.fx) || f_end <= line_res.fx)) {
					line_res.x = max_step;
					line_res.fx = f_end;
				}
			}


			if (!std::isfinite(line_res.x) || !std::isfinite(line_res.fx)) {
				res.st = status::ERRORS;
				return res;
			}

			if (line_res.fx > res.fx) {
				res.last_step = 0.0;
				res.st = (line_res.x < cfg.eps) ? status::SUCCESS : status::CONVERGENCE_NOT_ACHIEVED;
				return res;
			}

			point x_next(
				std::clamp(x_cur.x() + line_res.x * dir.x(), a, b),
				std::clamp(x_cur.y() + line_res.x * dir.y(), c, d)
			);

			res.last_step = (x_next - x_cur).norm();
			x_cur = x_next;
			res.fx = line_res.fx;
			res.path.push_back(x_cur);

			if (res.last_step < cfg.eps) {
				res.st = status::SUCCESS;
				return res;
			}

			bool hit_wall = (max_step > 0.0 && line_res.x == max_step && (cfg.line_radius == 0.0 || max_step < cfg.line_radius));
			if (!hit_wall && res.last_step < cfg.eps) {
				res.st = status::SUCCESS;
				return res;
			}
		}

		res.st = status::MAX_ITER_REACHED;
		return res;
	}
};