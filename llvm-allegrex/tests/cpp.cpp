// C++ without its library, exceptions or RTTI
#include "test.h"

namespace
{
    u32 made, gone;

    struct Shape
    {
        Shape() { ++made; }
        virtual ~Shape() { ++gone; }
        virtual float area() const = 0;
        virtual u32 sides() const { return 0; }
    };
    struct Named { virtual char const * name() const { return "?"; } u32 id = 7; };
    struct Square : Shape, Named
    {
        explicit Square(float s) : size(s) {}
        float area() const override { return size * size; }
        u32 sides() const override { return 4; }
        char const * name() const override { return "square"; }
        float size;
    };
    struct Circle : Shape { float r; explicit Circle(float x) : r(x) {} float area() const override { return 3.0f * r * r; } };

    // Not trivial to copy: passes by address, with a copy of its own
    struct Counted
    {
        s32 v;
        explicit Counted(s32 x) : v(x) { ++made; }
        Counted(Counted const & o) : v(o.v + 1) { ++made; }
        ~Counted() { ++gone; }
    };
    NOINLINE Counted pass(Counted a, Counted b) { a.v = a.v * 100 + b.v; return a; }

    struct Empty {};
    NOINLINE s32 empty(Empty, s32 a, Empty, float b) { return a + s32(b); }

    template< typename T, u32 N > struct Array
    {
        T items[N];
        T sum() const { T s = T(); for (T const & x : items) s = s + x; return s; }
    };
    struct Two { s64 a; float b; Two operator + (Two const & o) const { return { a + o.a, b + o.b }; } };

    struct Global { u32 v; Global() : v(next()) {} } global;

    struct Base { float f; };
    struct Derived : Base {};
    NOINLINE Derived derived(s32 n, Derived d) { d.f *= float(n); return d; }

    template< typename F > NOINLINE s32 twice(F const & f, s32 a) { return f(f(a)); }
}

NOINLINE float total(Shape const * const * shapes, u32 n) { float s = 0; for (u32 i = 0; i < n; ++i) s += shapes[i]->area() * float(shapes[i]->sides() + 1); return s; }

extern "C" void test(void)
{
    put("global", global.v);
    {
        Square s(1.5f), t(2);
        Circle c(0.5f);
        Shape const * const shapes[] = { &s, &c, &t };
        putfloat("total", total(shapes, 3));
        Named const & n = t;
        text(n.name());
        put("id", n.id);
    }
    put("counted", u32(pass(Counted(3), Counted(9)).v));
    put("made", made);
    put("gone", gone);
    put("empty", u32(empty(Empty(), 5, Empty(), 6.5f)));
    Array< Two, 5 > a = { { { 1ll << 35, 1 }, { 2, 2 }, { 3, 3 }, { 4, 4 }, { 5, 5.5f } } };
    Two const s = a.sum();
    put64("sum", u64(s.a));
    putfloat("sum", s.b);
    Derived d; d.f = 2.5f;
    putfloat("derived", derived(3, d).f);
    s32 const k = 12;
    put("lambda", u32(twice([k](s32 x) { return x * k - 1; }, 5)));
    u32 (Square::* member)() const = &Square::sides;
    Square q(1);
    put("member", (q.*member)());
}
