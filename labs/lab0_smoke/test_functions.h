#pragma once
#include <cmath>
#include <string>
#include <vector>

struct test_function {
	std::string name;
	std::string formula;
	double a, b, c, d;
	double default_x0;
	double default_y0;
	double (*eval)(double, double);
};

inline double fn_circle(double x, double y) {
	return (x - 1.5) * (x - 1.5) + (y + 0.5) * (y + 0.5);
}

inline double fn_ellipse(double x, double y) {
	const double dx = x - 1.0;
	const double dy = y + 1.0;
	return 2.0 * dx * dx + 2.0 * dx * dy + 5.0 * dy * dy;
}

inline double fn_rosenbrock(double x, double y) {
	const double t1 = 1.0 - x;
	const double t2 = y - x * x;
	return t1 * t1 + 10.0 * t2 * t2; 
}

inline double fn_himmelblau(double x, double y) {
	const double t1 = x * x + y - 11.0;
	const double t2 = x + y * y - 7.0;
	return t1 * t1 + t2 * t2;
}

inline double fn_multi_min(double x, double y) {
	return 0.1 * (x * x + y * y) - std::cos(2.0 * x) * std::cos(2.0 * y);
}

inline double cool_func_1(double x, double y) {
	return std::sin(x) * std::cos(y) + 0.1 * (x * x + y * y);
}

inline double cool_func_2(double x, double y) {
	double res;
	for (int i = 10; i > 0; --i) {
		res = (11 - i) * pow(x, i) - (11 - i) * pow(y, i);
	}

	return res;
}

inline double super_thurbulent_func(double x, double y){
	return std::sin(x * y * 3);
}

inline std::vector<test_function> get_test_functions() {
	return {
		{
			"Circle (1-step check)",
			"(x - 1.5)^2 + (y + 0.5)^2",
			-4.0, 4.0, -4.0, 4.0,
			-2.5, 2.5,
			fn_circle
		},
		{
			"Ellipse",
			"2(x-1)^2 + 2(x-1)(y+1) + 5(y+1)^2",
			-4.0, 4.0, -4.0, 4.0,
			-3.0, 2.5,
			fn_ellipse
		},
		{
			"Rosenbrock",
			"(1 - x)^2 + 10(y - x^2)^2",
			-2.0, 2.0, -1.0, 3.0,
			-1.2, 1.5,
			fn_rosenbrock
		},
		{
			"Himmelblau (4 minima)",
			"(x^2 + y - 11)^2 + (x + y^2 - 7)^2",
			-5.0, 5.0, -5.0, 5.0,
			-0.5, -0.5,
			fn_himmelblau
		},
		{
			"Ripples (local minima)",
			"0.1(x^2 + y^2) - cos(2x)*cos(2y)",
			-4.0, 4.0, -4.0, 4.0,
			2.7, 0.5,
			fn_multi_min
		},
		{
			"Cool Function 1",
			"sin(x) * cos(y) + 0.1 * (x^2 + y^2)",
			-4.0, 4.0, -4.0, 4.0,
			0.0, 0.0,
			cool_func_1
		},
		{
			"Cool function 2",
			"x^10 - y^10 + 2x^9 - 2y^9 + x^8 - ...",
			-10.0, 10.0, -10.0, 10.0,
			0,0,
			cool_func_2
			
		},
		{
			"super thurbulent func",
			"std::sin(x * y * 3)",
			-1,1,-1,1,
			0,0,
			super_thurbulent_func
		}
	};
}