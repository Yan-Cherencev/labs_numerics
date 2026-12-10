#pragma once
#include <cmath>
#include <limits>
#include <string>
#include <vector>

struct test_integral_function {
    std::string name;
    //std::string formula;
    double a;
    double b;
    double default_alpha;
    double default_beta;
    bool is_improper;
    bool (*has_sing_a)(double t);
    double (*eval)(double x, double t);
};


inline bool sing_never(double t) { return false; }
inline bool sing_always(double t) { return true; }
inline bool sing_if_t_negative(double t) { return t < 0.0; }
inline bool sing_if_t_positive(double t) { return t > 0.0; }


inline double fn_def_sin_poly(double x, double t) {
    return std::sin(t * x) + x * x;
}

inline double fn_def_linear_check(double x, double t) {
    
    return t * x * x * x - x;
}

inline double fn_def_gauss(double x, double t) {
    return std::exp(-t * x * x);
}

inline double fn_def_rational_cos(double x, double t) {
    return std::cos(t * x) / (1.0 + x * x);
}


inline double fn_imp_var2(double x, double t) {
   
    return std::pow(x, t) * std::exp(-x);
}

inline double fn_imp_var1(double x, double t) {
    
    return std::exp(-t * x) / (1.0 + x * x);
}

inline double fn_imp_var4(double x, double t) {
    
    return std::pow(x, -t);
}

inline double fn_imp_var7(double x, double t) {
    
    return std::log(1.0 + t * x) / std::sqrt(x);
}

inline double mine(double x, double t) {
    return std::pow(x, t) * std::exp(-x);
}

inline std::vector<test_integral_function> get_test_functions() {
    const double inf = std::numeric_limits<double>::infinity();

    return {
        {
            "Task 1: sin(t*x) + x^2",
            0.0, 2.0,
            -4.0, 4.0,
            false,
            sing_never,
            fn_def_sin_poly
        },
        {
            " t*x^3 - x (exact: t/4 - 0.5)",
            0.0, 1.0,
            -2.0, 4.0,
            false,
            sing_never,
            fn_def_linear_check
        },
        {
            " exp(-t*x^2)",
            -1.0, 1.0,
            0.0, 5.0,
            false,
            sing_never,
            fn_def_gauss
        },
        {
            "cos(t*x) / (1 + x^2)",
            0.0, 3.14159265358979323846,
            0.0, 6.0,
            false,
            sing_never,
            fn_def_rational_cos
        },
        {
            "Task 2: x^t * exp(-x) [0, +inf)",
            0.0, inf,
            -0.6, 4.0,
            true,
            sing_if_t_negative,
            fn_imp_var2
        },
        
        {
            "mine: x^t * e^-x",
            0.0, inf,
            0.0, 4.0,
            true,
            sing_never,
            mine
        
        },
        {
            "exp(-tx) / (1 + x^2)",
            0.0, inf,
            0.0, 4.0,
            true,
            sing_never,
            fn_imp_var1
        },
        {
            "x^(-t) [0, 1]",
            0.0, 1.0,
            -0.5, 0.7,
            true,
            sing_if_t_positive,
            fn_imp_var4
        },
        {
            "ln(1 + tx) / sqrt(x) [0, 1]",
            0.0, 1.0,
            -0.5, 3.0,
            true,
            sing_always,
            fn_imp_var7
        }
    };
}