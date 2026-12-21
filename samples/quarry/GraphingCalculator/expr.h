// Expressions: parsed once into a tree, then evaluated as often as a plot needs.
//
// Numbers (2.5, 1e-3), x and y, ans, π/pi, e; + - × ÷ * / ^, postfix ! (factorial),
// % (percent) and ²; √; functions sin cos tan asin acos atan sinh cosh tanh sqrt cbrt ln
// log log2 exp abs floor ceil round sign min max. Implicit multiplication (2x, 3sin(x),
// 2π, (x+1)(x-1)), and a function's argument without brackets (sin 30).
//
// Plain C++17 (no Qt), so it can be tested anywhere: see tests/expr_test.cpp.
#pragma once

#include <string>
#include <vector>

namespace expr {

// What an expression is evaluated with.
struct Env
{
    double x = 0;
    double y = 0;
    double ans = 0;
    bool degrees = false; // trigonometry in degrees (the calculator's DEG); plots use radians
};

enum class Kind { Num, X, Y, Ans, Neg, Bin, Call, Factorial };
enum class Op { Add, Sub, Mul, Div, Pow };
enum class Func {
    Sin, Cos, Tan, Asin, Acos, Atan, Sinh, Cosh, Tanh, Sqrt, Cbrt,
    Ln, Log, Log2, Exp, Abs, Floor, Ceil, Round, Sign, Min, Max
};

struct Node
{
    Kind kind = Kind::Num;
    double num = 0;
    Op op = Op::Add;
    Func func = Func::Sin;
    std::vector<Node> args; // operands of Neg, Bin, Call, Factorial

    double eval(const Env &env) const;
    bool usesX() const { return mentions(Kind::X); } // something to graph
    bool usesY() const { return mentions(Kind::Y); } // a surface z = f(x, y)

private:
    bool mentions(Kind var) const;
};

struct Parsed
{
    bool ok = false;
    Node node;
    std::string error; // UTF-8, says what is wrong
};

Parsed parse(const std::u32string &source);

// A result as the display shows it: up to 12 significant digits, scientific when huge
// or tiny. UTF-8.
std::string format(double v);

} // namespace expr
