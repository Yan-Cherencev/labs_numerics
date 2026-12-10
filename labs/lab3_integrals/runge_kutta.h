#include <cmath>

#include <Eigen/Core>

using vec = Eigen::VectorXd;
using point = Eigen::Vector2d;
using matrix = Eigen::MatrixXd;
using index = Eigen::Index;

using std::abs;

enum class STATUS {
	SUCCES, DIVERGES, REACHED_MAX_ITER, INVALID_INPUT
};

enum class METHOS_TYPE {
	LEFT_EULER, RIGHT_EULER, MID_EULER, TRAPEZOID, PARABOLOID
};

struct  result{
	STATUS stat;

	double value;
	index n;
};

class integrals {
	double eps;
	index max_iter;
	//index n;
	
	
public:
	integrals(double eps = 1e-6, index max_iter = 24) :eps(eps), max_iter(max_iter){};

	template<typename func>
	double left_euler(func f, double a, double b, index n) {
		double integral = 0.0;
		double step = (b - a) / n;
		for(index i = 0; i < n; ++i) {
			double x = a + i * step;
			integral += f(x);
		}
		return integral * step;
	}

	template<typename func>
	double rigth_euler(func f, double a, double b, index n) {
		double integral = 0.0;
		double step = (b - a) / n;

		for (index i = 0; i < n; ++i) {
			double x = a + (i + 1) *step;
			integral += f(x);	
		}
		return integral * step;
	}

	template<typename func>
	double mid_euler(func f, double a, double b, index n) {
		double integral = 0.0;
		double step = (b - a) / n;
		for (index i = 0; i < n; ++i) {
			double x = a + (i + 0.5) * step;
			integral += f(x);	
		}
		return integral * step;
	}

	template<typename func>
	double trapezoid(func f, double a, double b, index n) {
		double integral = 0.0;
		double step = (b - a) / n;
		
		for (index i = 0; i < n; ++i) {
			double x1 = a + i * step;
			double x2 = a + (i + 1) * step;
			integral += 0.5 * (f(x1) + f(x2));
		}

		return integral * step;
	}

	template<typename func>
	double parabaloid(func f, double a, double b, index n) {
		double integral = 0.0;
		double step = (b - a) / n;

		for (index i = 0; i < n; ++i) {
			double x1 = a + i * step;
			double x2 = a + (i + 0.5) * step;
			double x3 = a + (i + 1) * step;
			integral += (f(x1) + 4 * f(x2) + f(x3));
		}

		return integral * step / 6.0;
	}


	template<typename func>
	result runge(func f, double a, double b, METHOS_TYPE meth, index n) {

		result res{STATUS::SUCCES,0.0, n};

		if (abs(b-a) < 1e-15) {
			return res;
		}

		if (n < 1) {
			res.n = 1;
		}

		double denom = 1.0;
		auto eval_step = [&](index n) {
			switch (meth) {
			case METHOS_TYPE::LEFT_EULER:
				return left_euler(f, a, b,n);
			case METHOS_TYPE::RIGHT_EULER:
				return rigth_euler(f, a, b,n);
			case METHOS_TYPE::MID_EULER:
				denom = 3.0;
				return mid_euler(f, a, b,n);
			case METHOS_TYPE::TRAPEZOID:
				denom = 3.0;
				return trapezoid(f, a, b,n);
			case METHOS_TYPE::PARABOLOID:
				denom = 15.0;
				return parabaloid(f, a, b,n);
			}
			return 0.0;
		};

		double pred = eval_step(res.n);
		for (index i = 0; i < max_iter; ++i) {
			double curent = eval_step(res.n*=2);
			if (abs(curent - pred) / denom < eps) {
				
				res.value = curent;
				return res;
			}
			pred = curent;
		}

		res.stat = STATUS::REACHED_MAX_ITER;
		res.value = pred;
		return res;
	}


	double get_eps() const { return eps; }	
};

struct nonself_integral {
	integrals solver;
	index max_iter;

	nonself_integral(double eps = 1e-6, index max_iter = 50) :solver(eps, 22), max_iter(max_iter) {}

	template<typename func> 
	result operator () (func f,double a, double b, METHOS_TYPE meth  = METHOS_TYPE::PARABOLOID	, index n  = 10,  bool sing_a = false, bool sing_b = false) {
		if (std::isinf(b) && b > 0) {
			if(sing_a) {
				return a_sng_b_inf(f, a, b, meth, n);
			}
			else {
				return b_inf(f, a, meth, n);
			}
		}
		else {
			if (sing_a) {
				return a_sng_b_final(f, a, b, meth, n);
			}
			else {
				return solver.runge(f, a, b, meth, n);
			}
		}
	}

private:
	template<typename func> 
	result b_inf(func f, double a, METHOS_TYPE meth, index n) {
		double b = a > 1.0 ? a * 2.0 : 2.0;
		bool converged = false;

		for (index i = 0; i < max_iter; ++i) {
			result tail = solver.runge(f, b, b * 2.0, meth, n);

			if (tail.stat != STATUS::SUCCES || !std::isfinite(tail.value)) {
				return result{ STATUS::DIVERGES,0.0,0 };
			}

			if (std::abs(tail.value) < solver.get_eps()) {
				converged = true;
				break;
			}
			else {
				b *= 2;
			}
		}

		if (converged) {
			return solver.runge(f, a, b, meth, n);
		}

		return result{ STATUS::DIVERGES,0.0,0 };
	}

	template<typename func> 
	result a_sng_b_final(func f, double a, double b, METHOS_TYPE meth, index n) {
		double delta = 0.1 * (b - a);
		bool converged = false;

		for (index i = 0; i < max_iter; ++i) {
			result tail = solver.runge(f, a + delta/2.0, a + delta, meth, n);

			if (tail.stat != STATUS::SUCCES || !std::isfinite(tail.value)) {
				return result{ STATUS::DIVERGES,0.0,0 };
			}

			if (std::abs(tail.value) < solver.get_eps()) {
				converged = true;
				break;
			}
			else {
				delta /= 2.0;
			}

			if (delta <  1e-15) {
				break;
			}
		}

		if (converged) {
			return solver.runge(f, a + delta, b, meth, n);
		}
		return { STATUS::DIVERGES, 0.0, 0 };
	}
	template<typename func> 
	result a_sng_b_inf(func f,double a, double b, METHOS_TYPE meth  = METHOS_TYPE::PARABOLOID	, index n  = 10) {
		nonself_integral half_solver{ solver.get_eps() * 0.5, max_iter };
		
		result left = half_solver.a_sng_b_final(f, a, a+1.0, meth, n);
		result right = half_solver.b_inf(f, a+1.0, meth, n);

		if (left.stat == STATUS::SUCCES && right.stat == STATUS::SUCCES) {
			return { STATUS::SUCCES, left.value + right.value, left.n + right.n };
		}
		return {STATUS::DIVERGES, 0.0, 0};
	}
};