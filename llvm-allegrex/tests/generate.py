"""Make C programs at random, whose result is the same on any machine: no undefined behaviour, no denormal, no NaN.

Each has functions with many arguments of several types, that call each other and keep many values alive.
"""

INTS = {"u32": 32, "s32": 32, "u64": 64, "s64": 64, "u16": 16, "s8": 8}
TYPES = ["u32", "u32", "s32", "s32", "float", "float", "u64", "s64", "double", "u16", "s8", "struct P", "struct F", "struct L", "struct B"]
STRUCTS = """struct P { s32 a, b; };
struct F { float f; };
struct L { s64 l; };
struct B { u32 a; float f; s16 h; u8 c[5]; };
"""
FIELDS = {"struct P": [("a", "s32"), ("b", "s32")], "struct F": [("f", "float")], "struct L": [("l", "s64")],
          "struct B": [("a", "u32"), ("f", "float"), ("h", "s16"), ("c[3]", "u8")]}


class Function:
    def __init__(self, r, name, result, parameters):
        self.r, self.name, self.result, self.parameters = r, name, result, parameters

    def head(self):
        return f"NOINLINE {self.result} {self.name}(" + ", ".join(f"{t} p{i}" for i, t in enumerate(self.parameters)) + ")"


class Body:
    """An expression of each type out of the values at hand."""

    def __init__(self, r, values, functions):
        self.r, self.values, self.functions = r, values, functions

    def leaf(self, kind):
        r = self.r
        found = [n for n, t in self.values if t == kind]
        found += [f"{n}.{f}" for n, t in self.values if t in FIELDS for f, ft in FIELDS[t] if ft == kind]
        if found and r.random() < 0.9:
            return r.choice(found)
        if kind == "float":
            return f"{r.choice([0.5, 1.25, 3.0, -2.5, 7.75, 100.0])}f"
        if kind == "double":
            return f"{r.choice([0.5, 1.25, 3.0, -2.5, 1e6])}"
        value = r.choice([0, 1, 2, 7, 31, 255, 0x7FFF, 0x8000, 0x12345678, r.getrandbits(32)])
        return f"(({kind}){value}u)"

    def integer(self, kind, depth):
        r = self.r
        u = "u64" if INTS.get(kind, 32) == 64 else "u32"
        s = "s64" if u == "u64" else "s32"
        a, b = self.make(kind, depth - 1), self.make(kind, depth - 1)
        way = r.randrange(16)
        bits = 64 if u == "u64" else 32
        if way < 7:
            e = f"({u}){a} {r.choice('+-*^&|+')} ({u}){b}"
        elif way == 7:
            e = f"({r.choice([u, s])}){a} {r.choice(['<<', '>>'])} (({u}){b} & {bits - 1})"
            e = e.replace(f"({s}){a} <<", f"({u}){a} <<")
        elif way == 8:
            e = f"({u}){a} {r.choice('/%')} (({u}){b} | 1)"
        elif way == 9:
            e = f"({s}){a} {r.choice('/%')} (({s})(({u}){b} >> 1) | 1)"
        elif way == 10:
            t = r.choice(["float", "s32", "u32", "double", "s64"])
            c = f"{self.make(t, depth - 1)} {r.choice(['<', '<=', '>', '>=', '==', '!='])} {self.make(t, depth - 1)}"
            e = f"({c}) ? ({u}){a} : ({u}){b}"
        elif way == 11:
            e = f"~({u}){a}"
        elif way == 12:
            e = f"(s32)limit({self.make('float', depth - 1)})"
        elif way == 13:
            e = f"({s})({u}){a} < ({s})({u}){b} ? ({u}){a} : ({u}){b}"
        elif way == 14:
            e = f"(u32)({self.make('u64', depth - 1)} >> {r.randrange(1, 40)})"
        else:
            e = f"(s64)(s32){self.make('s32', depth - 1)} * (s32){self.make('s32', depth - 1)}"
        return f"(({kind})({e}))"

    def floating(self, kind, depth):
        r = self.r
        a, b = self.make(kind, depth - 1), self.make(kind, depth - 1)
        way = r.randrange(9)
        limit = "limit" if kind == "float" else "limit_double"
        if way < 6:
            return f"{limit}({a} {r.choice('+-*')} {b})"
        if way == 6:
            other = "double" if kind == "float" else "float"
            return f"(({kind}){self.make(other, depth - 1)})"
        if way == 7:
            return f"(({kind})(s32){self.make('s32', depth - 1)} * ({kind})0.0009765625)"
        return f"({self.make('s32', depth - 1)} > {self.make('s32', depth - 1)} ? {a} : {b})"

    def make(self, kind, depth):
        r = self.r
        if kind in FIELDS:
            found = [n for n, t in self.values if t == kind]
            if found and (depth <= 0 or r.random() < 0.6):
                return r.choice(found)
            parts = ", ".join(self.make(t, depth - 2) if "[" not in f else f"{{ 1, 2, 3, {self.make(t, depth - 2)}, 5 }}" for f, t in FIELDS[kind])
            return f"(({kind}){{ {parts} }})"
        if depth <= 0:
            return self.leaf(kind)
        good = [f for f in self.functions if f.result == kind]
        if good and r.random() < 0.12:
            return self.call(r.choice(good), depth - 1)
        return self.floating(kind, depth) if kind in ("float", "double") else self.integer(kind, depth)

    def call(self, f, depth):
        return f"{f.name}(" + ", ".join(self.make(t, min(depth, 1)) for t in f.parameters) + ")"


def show(name, value, kind):
    if kind in FIELDS:
        return "".join(show(f"{name}.{f}", f"{value}.{f}", t) for f, t in FIELDS[kind])
    if kind == "float":
        return f'    putfloat("{name}", {value});\n'
    if kind == "double":
        return f'    putdouble("{name}", {value});\n'
    return f'    put64("{name}", (u64){value});\n'


def program(r):
    out = ['#include "test.h"\n', STRUCTS]
    # Keeps the numbers where nothing overflows or becomes denormal
    out.append("static inline float limit(float x) { return __builtin_fabsf(x) < 65536.0f ? (__builtin_fabsf(x) > 0.0000152587890625f ? x : 0.5f) : 3.25f; }\n")
    out.append("static inline double limit_double(double x) { return __builtin_fabs(x) < 1e9 ? (__builtin_fabs(x) > 1e-6 ? x : 0.5) : 3.25; }\n")
    functions = []
    for i in range(r.randrange(3, 7)):
        f = Function(r, f"f{i}", r.choice(TYPES), [r.choice(TYPES) for _ in range(r.randrange(1, 13))])
        values = [(f"p{j}", t) for j, t in enumerate(f.parameters)]
        lines = []
        for j in range(r.randrange(4, 22)):
            t = r.choice(TYPES)
            lines.append(f"    {t} v{j} = {Body(r, values, functions).make(t, r.randrange(1, 4))};\n")
            values.append((f"v{j}", t))
        body = Body(r, values, functions)
        # A loop that keeps the values alive
        changed = [(n, t) for n, t in values if t not in FIELDS]
        if changed and r.random() < 0.7:
            lines.append(f"    for (u32 i = 0; i < {r.randrange(1, 6)}; ++i)\n    {{\n")
            for n, t in r.sample(changed, min(len(changed), r.randrange(1, 9))):
                lines.append(f"        {n} = {body.floating(t, 2) if t in ('float', 'double') else body.integer(t, 2)};\n")
            lines.append("    }\n")
        # All of them count in the result
        lines.append("    u32 h = 0;\n")
        for n, t in values:
            for part, pt in [(f"{n}.{x}", y) for x, y in FIELDS[t]] if t in FIELDS else [(n, t)]:
                lines.append(f"    h = mix(h, {f'bits((float){part})' if pt in ('float', 'double') else f'(u32){part}'});\n")
        kind = f.result
        if kind == "float":
            result = "(float)(h & 0xFFFF) + 1.0f"
        elif kind == "double":
            result = "(double)h * 0.25 + 1.0"
        elif kind == "struct P":
            result = "(struct P){ (s32)h, (s32)(h >> 7) }"
        elif kind == "struct F":
            result = "(struct F){ (float)(h >> 12) + 0.5f }"
        elif kind == "struct L":
            result = "(struct L){ (s64)((u64)h << 20) }"
        elif kind == "struct B":
            result = "(struct B){ h, (float)(h >> 14) + 0.5f, (s16)h, { 1, 2, 3, (u8)h, 5 } }"
        else:
            result = f"({kind})h"
        out.append(f"{f.head()}\n{{\n" + "".join(lines) + f"    return {result};\n}}\n")
        functions.append(f)
    out.append("void test(void)\n{\n")
    for f in functions:
        for k in range(3):
            arguments = Body(r, [], []).call(f, 0)
            out.append(f"    {{ {f.result} r = {arguments};\n" + show(f"{f.name}.{k}", "r", f.result) + "    }\n")
    out.append("}\n")
    return "".join(out)
