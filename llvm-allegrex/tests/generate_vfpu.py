"""Make C programs at random with vectors and matrices. All the numbers are integers small enough to be exact.

Each value has a bound; what goes over it is reduced to -8...7 again. Many values stay alive until the end of a function,
some across calls, loops and branches, so that the compiler has to spill registers.
"""

WIDTH = {"float": 1, "v2": 2, "v4": 4, "m4": 16}
REDUCE = {"float": "reduce", "v2": "reduce2", "v4": "reduce4", "m4": "reducem"}
MIX = {"float": "mixf", "v2": "mix2", "v4": "mix4", "m4": "mixm"}
SMALL = {"float": "small()", "v2": "small2()", "v4": "small4()", "m4": "smallm()"}
LIMIT = 1 << 22  # exact below 1 << 24, with the sums inside a product


class Body:
    def __init__(self, r, values, functions):
        self.r, self.functions = r, functions
        self.values = [(name, kind, 8) for name, kind in values]  # name, type, bound
        self.lines, self.count = [], 0

    def pick(self, kind, limit=LIMIT):
        found = [v for v in self.values if v[1] == kind]
        if not found:
            name = f"k{self.count}"
            self.count += 1
            numbers = ", ".join(str(self.r.randint(-8, 7)) for _ in range(WIDTH[kind]))
            self.lines.insert(0, f"{kind} {name} = " + (f"{{ {numbers} }};" if kind != "float" else f"{numbers};"))
            self.values.append((name, kind, 8))
            return name, 8
        # The older ones too, to keep them alive
        name, _, bound = self.r.choice(found[-4:] if self.r.random() < 0.5 else found)
        if bound > limit:
            return f"{REDUCE[kind]}({name})", 8
        return name, bound

    def make(self, kind):
        """An expression of this type, and its bound"""
        r = self.r
        if r.random() < 0.08:
            found = [f for f in self.functions if f[1] == kind]
            if found:
                name, _, parameters = r.choice(found)
                return f"{name}(" + ", ".join(self.pick(p, 8)[0] for p in parameters) + ")", 8
        a, x = self.pick(kind, 1000)
        b, y = self.pick(kind, 1000)
        ways = ["+", "-", "*", "neg", "scale"]
        if kind == "float":
            ways += ["dot2", "dot3", "dot4", "hdp", "sum", "lane2", "lane4", "lanem", "select"]
        elif kind == "v2":
            ways += ["swap", "half", "build", "select"]
        elif kind == "v4":
            ways += ["shuffle", "blend", "build", "join", "min", "max", "qmul", "tfm", "tfmt", "column", "row", "insert", "select", "select"]
        else:
            ways += ["mul", "mul", "mult", "mulbt", "transpose", "columns", "rows", "select"]
        way = r.choice(ways)
        i, j = r.randrange(16), r.randrange(4)
        if way in "+-":
            return f"{a} {way} {b}", x + y
        if way == "*":
            return f"{a} * {b}", x * y
        if way == "neg":
            return f"-{a}", x
        if way == "scale":
            s, z = self.pick("float", 1000)
            return f"{a} * {s}", x * z
        if way == "select":
            s, _ = self.pick("float")
            t, _ = self.pick("float")
            return f"{s} {r.choice(['<', '>=', '==', '!=', '>', '<='])} {t} ? {a} : {b}", max(x, y)
        if way in ("dot2", "dot3", "dot4", "hdp", "sum", "lane2", "lane4", "lanem"):
            source = {"dot2": "v2", "lane2": "v2", "lanem": "m4"}.get(way, "v4")
            p, x = self.pick(source, 1000)
            q, y = self.pick(source, 1000)
            if way.startswith("dot"):
                return f"DOT{way[3]}({p}, {q})", x * y * 4
            if way == "hdp":
                return f"HDP4({p}, {q})", x * y * 3 + y
            if way == "sum":
                return f"SUM4({p})", x * 4
            return f"{p}[{i % WIDTH[source]}]", x
        if way == "swap":
            return f"({kind}){{ {a}[1], {a}[0] }}", x
        if way == "half":
            p, x = self.pick("v4")
            return f"(v2){{ {p}[{i % 4}], {p}[{j}] }}", x
        if way == "build":
            parts = [self.pick("float") for _ in range(WIDTH[kind])]
            return f"({kind}){{ " + ", ".join(p for p, _ in parts) + " }", max(z for _, z in parts)
        if way == "shuffle":
            signs = [r.choice(["", "", "-"]) for _ in range(4)]
            return "(v4){ " + ", ".join(f"{s}{a}[{r.randrange(4)}]" for s in signs) + " }", x
        if way == "blend":
            return "(v4){ " + ", ".join(f"{r.choice([a, b])}[{r.choice([k, k, r.randrange(4)])}]" for k in range(4)) + " }", max(x, y)
        if way == "join":
            p, x = self.pick("v2")
            q, y = self.pick("v2")
            return f"(v4){{ {p}[0], {p}[1], {q}[0], {q}[1] }}", max(x, y)
        if way in ("min", "max"):
            return f"{way.upper()}4({a}, {b})", max(x, y)
        if way == "qmul":
            return f"QMUL({a}, {b})", x * y * 4
        if way in ("tfm", "tfmt"):
            m, y = self.pick("m4", 1000)
            return f"TRANSFORM{'_T' if way == 'tfmt' else ''}({m}, {a})", x * y * 4
        if way in ("column", "row"):
            m, y = self.pick("m4")
            return "(v4){ " + ", ".join(f"{m}[{j * 4 + k if way == 'column' else k * 4 + j}]" for k in range(4)) + " }", y
        if way == "insert":
            s, z = self.pick("float")
            return f"({{ v4 t = {a}; t[{j}] = {s}; t; }})", max(x, z)
        if way in ("mul", "mult", "mulbt"):
            return f"MUL{ {'mul': '', 'mult': '_T', 'mulbt': '_BT'}[way] }({a}, {b})", x * y * 4
        if way == "transpose":
            return f"TRANSPOSE({a})", x
        parts = [self.pick("v4") for _ in range(4)]
        numbers = [f"{parts[k // 4][0]}[{k % 4}]" if way == "columns" else f"{parts[k % 4][0]}[{k // 4}]" for k in range(16)]
        return "(m4){ " + ", ".join(numbers) + " }", max(z for _, z in parts)

    def step(self, depth=1):
        r = self.r
        kind = r.choices(["float", "v2", "v4", "m4"], [3, 2, 5, 2])[0]
        name = f"x{self.count}"
        self.count += 1
        if r.random() < 0.1:
            # A loop that changes a value
            start, _ = self.pick(kind, 8)
            other, _ = self.pick(kind, 8)
            self.lines.append(f"{kind} {name} = {start};\n    for (s32 i = 0; i < {r.randint(1, 4)}; ++i) {name} = {REDUCE[kind]}({name} {r.choice('+-*')} {other});")
            self.values.append((name, kind, 8))
            return
        if r.random() < 0.1:
            # Through memory
            value, bound = self.pick(kind)
            self.lines.append(f"{kind} volatile {name}m = {value}; {kind} const {name} = {name}m;")
            self.values.append((name, kind, bound))
            return
        value, bound = self.make(kind)
        self.lines.append(f"{kind} const {name} = {value};")
        self.values.append((name, kind, bound))


def program(r):
    functions, text = [], ['#include "vfpu.h"\n']
    for f in range(r.randint(2, 4)):
        kind = r.choice(["float", "v2", "v4", "v4", "m4"])
        parameters = r.choices(["float", "v2", "v4", "m4"], [3, 2, 4, 1], k=r.randint(1, 12))
        body = Body(r, [(f"p{i}", p) for i, p in enumerate(parameters)], functions)
        for _ in range(r.choice([5, 10, 20, 40, 80])):
            body.step()
        result, _ = body.pick(kind, 8)
        head = f"NOINLINE {kind} f{f}(" + ", ".join(f"{p} p{i}" for i, p in enumerate(parameters)) + ")"
        # All the values take part in the result. In most functions they go to memory, which needs no other register.
        tail = [f"{kind} result = {result};", "u32 h = 0;"]
        apart = r.random() < 0.7
        for name, k, _ in body.values:
            if r.random() < 0.7:
                if apart:
                    tail.append(f"out_{k}[used_{k}++ & 31] = {name};")
                else:
                    tail.append(f"h = {MIX[k]}(h, {name});")
        tail.append("check = mix(check, h);")
        tail.append(f"return {REDUCE[kind]}(result);")
        text.append(head + "\n{\n    " + "\n    ".join(body.lines + tail) + "\n}\n")
        functions.append((f"f{f}", kind, parameters))
    text.insert(1, "static u32 check;\n" + "".join(f"static {k} out_{k}[32];\nstatic u32 used_{k};\n" for k in WIDTH))
    calls = []
    for name, kind, parameters in functions:
        lines = [f"{p} const a{i} = {SMALL[p]};" for i, p in enumerate(parameters)]
        lines.append(f"h = {MIX[kind]}(h, {name}(" + ", ".join(f"a{i}" for i in range(len(parameters))) + "));")
        calls.append("        {\n            " + "\n            ".join(lines) + f"\n            put(\"{name}\", h ^ check);\n        }}")
    calls += [f"        FOR(k, 32) h = {MIX[k]}(h, out_{k}[k]);" for k in WIDTH] + ["        put(\"kept\", h);"]
    text.append("void test(void)\n{\n    u32 h = 0;\n    FOR(i, 4)\n    {\n" + "\n".join(calls) + "\n    }\n}\n")
    return "\n".join(text)


if __name__ == "__main__":
    import random
    import sys
    print(program(random.Random(int(sys.argv[1]) if len(sys.argv) > 1 else 1)))
