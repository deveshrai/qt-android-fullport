// The expression tests of the PeroxIDE original (src/expr.rs), for the C++ port.
// Plain C++: c++ -std=c++17 -I.. expr_test.cpp ../expr.cpp && ./a.out
#include "expr.h"

#include <cmath>
#include <cstdio>
#include <string>

static int failures = 0;

static void check(bool ok, const char *what, int line)
{
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, what);
        ++failures;
    }
}
#define CHECK(cond) check((cond), #cond, __LINE__)

static double calc(const std::u32string &s)
{
    const expr::Parsed p = expr::parse(s);
    if (!p.ok) {
        std::printf("parse error: %s\n", p.error.c_str());
        ++failures;
        return NAN;
    }
    expr::Env env;
    env.degrees = true;
    env.ans = 7;
    return p.node.eval(env);
}

static std::string err(const std::u32string &s)
{
    return expr::parse(s).error;
}

int main()
{
    // Arithmetic and precedence.
    CHECK(calc(U"1 + 2 × 3") == 7);
    CHECK(calc(U"(1 + 2) × 3") == 9);
    CHECK(calc(U"2^3^2") == 512);
    CHECK(calc(U"-2^2") == -4);
    CHECK(calc(U"10 ÷ 4") == 2.5);
    CHECK(calc(U"7 − 10") == -3);
    CHECK(calc(U"5!") == 120);
    CHECK(calc(U"50%") == 0.5);
    CHECK(calc(U"3²") == 9);
    CHECK(calc(U"√16 + |−3|") == 7);
    CHECK(calc(U"ans × 2") == 14);
    CHECK(calc(U"1.5e3") == 1500);
    CHECK(calc(U"2×10^3") == 2000);
    CHECK(calc(U"max(2, 9)") == 9);

    // Implicit multiplication and constants.
    CHECK(std::fabs(calc(U"2π") - 2 * M_PI) < 1e-12);
    CHECK(std::fabs(calc(U"2e") - 2 * M_E) < 1e-12);
    CHECK(calc(U"(1+1)(2+1)") == 6);
    CHECK(calc(U"3sin(90)") == 3);
    CHECK(calc(U"sin 30") == 0.5);
    {
        const expr::Parsed p = expr::parse(U"2x + xy");
        CHECK(p.ok && p.node.usesY());
        expr::Env env;
        env.x = 3;
        env.y = 4;
        CHECK(p.node.eval(env) == 18);
        CHECK(!expr::parse(U"x^2").node.usesY());
    }

    // Trigonometry in degrees and radians.
    CHECK(calc(U"sin(180)") == 0);
    CHECK(std::fabs(calc(U"cos(60)") - 0.5) < 1e-12);
    CHECK(std::isnan(calc(U"tan(90)")));
    CHECK(std::fabs(calc(U"asin(1)") - 90) < 1e-9);
    CHECK(std::fabs(expr::parse(U"sin(pi/2)").node.eval({}) - 1) < 1e-12);

    // Errors say what is wrong.
    CHECK(err(U"(1+2") == "A `(` isn't closed");
    CHECK(err(U"1+2)") == "There's a `)` too many");
    CHECK(err(U"foo(2)") == "I don't know `foo`");
    CHECK(err(U"") == "Nothing to calculate");
    CHECK(err(U"2 +") == "It ends too soon");
    CHECK(!expr::parse(U"max(1)").ok);

    // Results read well.
    CHECK(expr::format(1024) == "1024");
    CHECK(expr::format(0.1 + 0.2) == "0.3");
    CHECK(expr::format(-2.5) == "−2.5");
    CHECK(expr::format(1.0 / 3.0) == "0.333333333333");
    CHECK(expr::format(6.02e23) == "6.02×10^23");
    CHECK(expr::format(NAN) == "Not a number");
    CHECK(expr::format(INFINITY) == "∞");

    std::printf(failures ? "%d failed\n" : "all passed\n", failures);
    return failures ? 1 : 0;
}
