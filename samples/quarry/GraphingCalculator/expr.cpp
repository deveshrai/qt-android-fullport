#include "expr.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace expr {

namespace {

const double kPi = 3.14159265358979323846;
const double kE = 2.71828182845904523536;
const double kNaN = std::numeric_limits<double>::quiet_NaN();

struct FuncInfo
{
    const char *name;
    Func func;
    size_t arity;
};

const FuncInfo kFuncs[] = {
    {"sin", Func::Sin, 1},     {"cos", Func::Cos, 1},     {"tan", Func::Tan, 1},
    {"asin", Func::Asin, 1},   {"acos", Func::Acos, 1},   {"atan", Func::Atan, 1},
    {"sinh", Func::Sinh, 1},   {"cosh", Func::Cosh, 1},   {"tanh", Func::Tanh, 1},
    {"sqrt", Func::Sqrt, 1},   {"cbrt", Func::Cbrt, 1},   {"ln", Func::Ln, 1},
    {"log", Func::Log, 1},     {"log2", Func::Log2, 1},   {"exp", Func::Exp, 1},
    {"abs", Func::Abs, 1},     {"floor", Func::Floor, 1}, {"ceil", Func::Ceil, 1},
    {"round", Func::Round, 1}, {"sign", Func::Sign, 1},   {"min", Func::Min, 2},
    {"max", Func::Max, 2},
};

std::string utf8(const std::u32string &s)
{
    std::string out;
    for (char32_t c : s) {
        if (c < 0x80) {
            out += char(c);
        } else if (c < 0x800) {
            out += char(0xC0 | (c >> 6));
            out += char(0x80 | (c & 0x3F));
        } else if (c < 0x10000) {
            out += char(0xE0 | (c >> 12));
            out += char(0x80 | ((c >> 6) & 0x3F));
            out += char(0x80 | (c & 0x3F));
        } else {
            out += char(0xF0 | (c >> 18));
            out += char(0x80 | ((c >> 12) & 0x3F));
            out += char(0x80 | ((c >> 6) & 0x3F));
            out += char(0x80 | (c & 0x3F));
        }
    }
    return out;
}

std::string utf8(char32_t c) { return utf8(std::u32string(1, c)); }

bool isDigit(char32_t c) { return c >= '0' && c <= '9'; }
bool isLetter(char32_t c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
bool isSpace(char32_t c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == 0xA0; }

struct Tok
{
    enum Type { Num, Ident, Sym } type;
    double num = 0;
    std::string ident;
    char32_t sym = 0;
};

struct Error
{
    std::string message;
};

// xsin → x, sin; pi, ans, function names; single letters x, y, e.
std::vector<Tok> splitWord(const std::string &word)
{
    std::vector<std::string> names;
    for (const FuncInfo &f : kFuncs)
        names.emplace_back(f.name);
    names.emplace_back("pi");
    names.emplace_back("ans");
    std::stable_sort(names.begin(), names.end(),
                     [](const std::string &a, const std::string &b) { return a.size() > b.size(); });

    std::vector<Tok> out;
    size_t pos = 0;
    while (pos < word.size()) {
        bool found = false;
        for (const std::string &n : names) {
            if (word.compare(pos, n.size(), n) == 0) {
                out.push_back({Tok::Ident, 0, n, 0});
                pos += n.size();
                found = true;
                break;
            }
        }
        if (found)
            continue;
        const char c = word[pos];
        if (c == 'x' || c == 'y' || c == 'e') {
            out.push_back({Tok::Ident, 0, std::string(1, c), 0});
            ++pos;
        } else {
            throw Error{"I don't know `" + word + "`"};
        }
    }
    return out;
}

std::vector<Tok> tokens(const std::u32string &src)
{
    std::vector<Tok> out;
    size_t i = 0;
    while (i < src.size()) {
        const char32_t c = src[i];
        if (isSpace(c)) {
            ++i;
        } else if (isDigit(c) || c == '.') {
            const size_t start = i;
            while (i < src.size() && (isDigit(src[i]) || src[i] == '.'))
                ++i;
            // An exponent: 1e5, 2.5E-3 (but not `2e` alone, which is 2 × e).
            if (i + 1 < src.size() && (src[i] == 'e' || src[i] == 'E')
                && (isDigit(src[i + 1])
                    || ((src[i + 1] == '-' || src[i + 1] == '+') && i + 2 < src.size()
                        && isDigit(src[i + 2])))) {
                i += 2;
                while (i < src.size() && isDigit(src[i]))
                    ++i;
            }
            const std::string text = utf8(src.substr(start, i - start));
            char *end = nullptr;
            const double n = std::strtod(text.c_str(), &end);
            if (end != text.c_str() + text.size() || text == ".")
                throw Error{"`" + text + "` isn't a number"};
            out.push_back({Tok::Num, n, {}, 0});
        } else if (isLetter(c)) {
            std::string word;
            while (i < src.size() && (isLetter(src[i]) || isDigit(src[i]))) {
                char ch = char(src[i]);
                if (ch >= 'A' && ch <= 'Z')
                    ch = char(ch - 'A' + 'a');
                word += ch;
                ++i;
            }
            for (Tok &t : splitWord(word))
                out.push_back(std::move(t));
        } else {
            char32_t sym = c;
            if (c == U'×' || c == U'·')
                sym = '*';
            else if (c == U'÷')
                sym = '/';
            else if (c == U'−' || c == U'–')
                sym = '-';
            const std::u32string allowed = U"+-*/^()!%²√π,|";
            if (allowed.find(sym) == std::u32string::npos)
                throw Error{"`" + utf8(c) + "` isn't something I can calculate"};
            out.push_back({Tok::Sym, 0, {}, sym});
            ++i;
        }
    }
    return out;
}

Node num(double v)
{
    Node n;
    n.kind = Kind::Num;
    n.num = v;
    return n;
}

Node bin(Op op, Node a, Node b)
{
    Node n;
    n.kind = Kind::Bin;
    n.op = op;
    n.args.push_back(std::move(a));
    n.args.push_back(std::move(b));
    return n;
}

Node unaryNode(Kind kind, Node a)
{
    Node n;
    n.kind = kind;
    n.args.push_back(std::move(a));
    return n;
}

Node call(Func f, std::vector<Node> args)
{
    Node n;
    n.kind = Kind::Call;
    n.func = f;
    n.args = std::move(args);
    return n;
}

class Parser
{
public:
    explicit Parser(std::vector<Tok> toks) : m_toks(std::move(toks)) {}

    const Tok *peek() const { return m_pos < m_toks.size() ? &m_toks[m_pos] : nullptr; }

    bool eat(char32_t c)
    {
        const Tok *t = peek();
        if (t && t->type == Tok::Sym && t->sym == c) {
            ++m_pos;
            return true;
        }
        return false;
    }

    Node expr()
    {
        Node left = term();
        for (;;) {
            if (eat('+'))
                left = bin(Op::Add, std::move(left), term());
            else if (eat('-'))
                left = bin(Op::Sub, std::move(left), term());
            else
                return left;
        }
    }

private:
    // Whether the next token can start a factor: for implicit multiplication.
    bool startsFactor() const
    {
        const Tok *t = peek();
        if (!t)
            return false;
        if (t->type != Tok::Sym)
            return true;
        return t->sym == '(' || t->sym == U'√' || t->sym == U'π';
    }

    Node term()
    {
        Node left = unary();
        for (;;) {
            if (eat('*'))
                left = bin(Op::Mul, std::move(left), unary());
            else if (eat('/'))
                left = bin(Op::Div, std::move(left), unary());
            else if (startsFactor())
                left = bin(Op::Mul, std::move(left), power());
            else
                return left;
        }
    }

    Node unary()
    {
        if (eat('-'))
            return unaryNode(Kind::Neg, unary());
        if (eat('+'))
            return unary();
        return power();
    }

    Node power()
    {
        Node base = postfix();
        if (eat('^')) // right-associative: 2^3^2 = 2^9
            return bin(Op::Pow, std::move(base), unary());
        return base;
    }

    Node postfix()
    {
        Node e = primary();
        for (;;) {
            if (eat('!'))
                e = unaryNode(Kind::Factorial, std::move(e));
            else if (eat('%'))
                e = bin(Op::Div, std::move(e), num(100));
            else if (eat(U'²'))
                e = bin(Op::Pow, std::move(e), num(2));
            else
                return e;
        }
    }

    Node primary()
    {
        const Tok *pt = peek();
        if (!pt)
            throw Error{"It ends too soon"};
        const Tok t = *pt;
        ++m_pos;
        switch (t.type) {
        case Tok::Num:
            return num(t.num);
        case Tok::Sym:
            if (t.sym == '(') {
                Node e = expr();
                if (!eat(')'))
                    throw Error{"A `(` isn't closed"};
                return e;
            }
            if (t.sym == '|') {
                Node e = expr();
                if (!eat('|'))
                    throw Error{"A `|` isn't closed"};
                std::vector<Node> args;
                args.push_back(std::move(e));
                return call(Func::Abs, std::move(args));
            }
            if (t.sym == U'√') {
                std::vector<Node> args;
                args.push_back(postfix());
                return call(Func::Sqrt, std::move(args));
            }
            if (t.sym == U'π')
                return num(kPi);
            throw Error{"`" + utf8(t.sym) + "` is in the wrong place"};
        case Tok::Ident:
            break;
        }
        const std::string &name = t.ident;
        if (name == "x") {
            Node n;
            n.kind = Kind::X;
            return n;
        }
        if (name == "y") {
            Node n;
            n.kind = Kind::Y;
            return n;
        }
        if (name == "e")
            return num(kE);
        if (name == "pi")
            return num(kPi);
        if (name == "ans") {
            Node n;
            n.kind = Kind::Ans;
            return n;
        }
        const FuncInfo *info = nullptr;
        for (const FuncInfo &f : kFuncs) {
            if (name == f.name)
                info = &f;
        }
        if (!info)
            throw Error{"I don't know `" + name + "`"};
        std::vector<Node> args;
        if (eat('(')) {
            args.push_back(expr());
            while (eat(','))
                args.push_back(expr());
            if (!eat(')'))
                throw Error{"`" + name + "(` isn't closed"};
        } else {
            // sin 30, sin x: the argument without brackets.
            args.push_back(power());
        }
        if (args.size() != info->arity) {
            throw Error{"`" + name + "` takes " + std::to_string(info->arity) + " value"
                        + (info->arity == 1 ? "" : "s")};
        }
        return call(info->func, std::move(args));
    }

    std::vector<Tok> m_toks;
    size_t m_pos = 0;
};

double factorial(double n)
{
    if (n < 0 || n != std::floor(n) || n > 170)
        return kNaN;
    double acc = 1;
    for (int k = 1; k <= int(n); ++k)
        acc *= k;
    return acc;
}

// sin(180°) is 0, not 1.2e-16, and sin(30°) is 0.5, not 0.49999999999999994.
double snap(double v)
{
    if (std::fabs(v) < 1e-12)
        return 0;
    return std::round(v * 1e14) / 1e14;
}

std::string trimZeros(std::string s)
{
    if (s.find('.') == std::string::npos)
        return s;
    while (!s.empty() && s.back() == '0')
        s.pop_back();
    if (!s.empty() && s.back() == '.')
        s.pop_back();
    return s;
}

} // namespace

Parsed parse(const std::u32string &source)
{
    Parsed result;
    try {
        std::vector<Tok> toks = tokens(source);
        if (toks.empty())
            throw Error{"Nothing to calculate"};
        Parser p(std::move(toks));
        Node e = p.expr();
        if (const Tok *t = p.peek()) {
            if (t->type == Tok::Sym && t->sym == ')')
                throw Error{"There's a `)` too many"};
            throw Error{"Something's missing between the values"};
        }
        result.ok = true;
        result.node = std::move(e);
    } catch (const Error &err) {
        result.error = err.message;
    }
    return result;
}

double Node::eval(const Env &env) const
{
    const auto toRad = [&](double a) { return env.degrees ? a * (kPi / 180.0) : a; };
    const auto fromRad = [&](double a) { return env.degrees ? a * (180.0 / kPi) : a; };
    switch (kind) {
    case Kind::Num:
        return num;
    case Kind::X:
        return env.x;
    case Kind::Y:
        return env.y;
    case Kind::Ans:
        return env.ans;
    case Kind::Neg:
        return -args[0].eval(env);
    case Kind::Factorial:
        return factorial(args[0].eval(env));
    case Kind::Bin: {
        const double a = args[0].eval(env);
        const double b = args[1].eval(env);
        switch (op) {
        case Op::Add: return a + b;
        case Op::Sub: return a - b;
        case Op::Mul: return a * b;
        case Op::Div: return a / b;
        case Op::Pow: return std::pow(a, b);
        }
        return kNaN;
    }
    case Kind::Call: {
        const double v = args[0].eval(env);
        switch (func) {
        case Func::Sin: return snap(std::sin(toRad(v)));
        case Func::Cos: return snap(std::cos(toRad(v)));
        case Func::Tan: {
            const double r = toRad(v);
            // tan(90°) is undefined, not 1.6e16.
            return snap(std::cos(r)) == 0 ? kNaN : snap(std::tan(r));
        }
        case Func::Asin: return fromRad(std::asin(v));
        case Func::Acos: return fromRad(std::acos(v));
        case Func::Atan: return fromRad(std::atan(v));
        case Func::Sinh: return std::sinh(v);
        case Func::Cosh: return std::cosh(v);
        case Func::Tanh: return std::tanh(v);
        case Func::Sqrt: return std::sqrt(v);
        case Func::Cbrt: return std::cbrt(v);
        case Func::Ln: return std::log(v);
        case Func::Log: return std::log10(v);
        case Func::Log2: return std::log2(v);
        case Func::Exp: return std::exp(v);
        case Func::Abs: return std::fabs(v);
        case Func::Floor: return std::floor(v);
        case Func::Ceil: return std::ceil(v);
        case Func::Round: return std::round(v);
        case Func::Sign: return v == 0 ? 0 : (v > 0 ? 1 : (v < 0 ? -1 : kNaN));
        case Func::Min: return std::fmin(v, args[1].eval(env));
        case Func::Max: return std::fmax(v, args[1].eval(env));
        }
        return kNaN;
    }
    }
    return kNaN;
}

bool Node::mentions(Kind var) const
{
    if (kind == var)
        return true;
    return std::any_of(args.begin(), args.end(), [var](const Node &a) { return a.mentions(var); });
}

std::string format(double v)
{
    if (std::isnan(v))
        return "Not a number";
    if (std::isinf(v))
        return v > 0 ? "∞" : "−∞";
    if (v == 0)
        return "0";
    const double a = std::fabs(v);
    std::string s;
    char buf[64];
    if (!(a >= 1e-6 && a < 1e15)) {
        std::snprintf(buf, sizeof buf, "%.10e", v);
        const std::string full = buf;
        const size_t e = full.find('e');
        const std::string mantissa = trimZeros(full.substr(0, e));
        const int exponent = std::atoi(full.c_str() + e + 1);
        s = mantissa + "×10^" + std::to_string(exponent);
    } else {
        const int digits = std::clamp(12 - (int(std::floor(std::log10(a))) + 1), 0, 12);
        std::snprintf(buf, sizeof buf, "%.*f", digits, v);
        s = trimZeros(buf);
    }
    std::string out;
    for (char c : s) {
        if (c == '-')
            out += "−";
        else
            out += c;
    }
    return out;
}

} // namespace expr
