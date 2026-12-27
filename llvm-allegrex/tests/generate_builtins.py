"""Make a C program that compares each builtin of the VFPU with the same instruction in assembly.

    python generate_builtins.py BuiltinsMipsVFPU.def > vfpu_builtins.c

On the PC, the program only prints that all is well: it is the PSP that compares.
"""
import re

TYPES = {"f": ("float", 1), "i": ("s32", 1), "V2f": ("v2", 2), "V4f": ("v4", 4), "V16f": ("m4", 16), "V2i": ("v2i", 2), "V4i": ("v4i", 4)}
CONSTANTS = {"vcst": [1, 5, 9, 19], "vcmp": [1, 2, 3, 6, 9, 10], "vrot": [0, 1, 0x12, 0x07, 0x1B, 5], "vwbn": [0, 130], "mfvc": [0, 1, 3], "mtvc": [4]}


def types(text):
    return [("I" in t, t.replace("I", "")) for t in re.findall(r"I?(?:V\d+)?[fiv]", text)]


def program(definitions):
    out = ['#include "vfpu.h"\n', "static s32 same(char const * name, void const * a, void const * b, s32 n)", "{",
           "    u32 const * x = a, * y = b;",
           "    FOR(i, n) { s32 const k = n == 9 ? i / 3 * 4 + i % 3 : i; if (x[k] != y[k]) { put(name, (u32)k); putfloat(\"builtin\", number(x[k])); putfloat(\"assembly\", number(y[k])); return 0; } }",
           "    return 1;", "}\n"]
    calls = []
    for name, text in re.findall(r'^VFPU_BUILTIN\((\w+), "(\w+)"', definitions, re.M):
        if name in ("mfvc", "mtvc", "vrnds_s") or name.startswith("vrnd"):
            continue  # Random numbers and control registers
        instruction, size = name.rsplit("_", 1)
        (_, result), *arguments = types(text)
        kind, n = TYPES[result]
        product = instruction.startswith(("vmmul", "vtfm", "vhtfm"))
        constant = [i for i, (c, _) in enumerate(arguments) if c]
        for value in CONSTANTS.get(instruction, [1 if instruction.startswith(("vtfm", "vhtfm")) else 0] if product else [0, 3, 7]) if constant else [None]:
            parameters = [(TYPES[t][0], f"a{i}") for i, (c, t) in enumerate(arguments) if not c]
            passed = [str(value) if c else f"a{i}" for i, (c, t) in enumerate(arguments)]
            real = {"vmtrn": "vmmov"}.get(instruction, instruction)
            operands, inputs = ["%0"], []
            for i, (c, t) in enumerate(arguments):
                if c:
                    if not product:
                        operands.append(str(value))
                else:
                    operands.append(f"%{len(inputs) + 1}")
                    inputs.append(f'"C"(a{i})')
            if instruction == "vcst":
                names = ["", "HUGE", "SQRT2", "SQRT1_2", "2_SQRTPI", "2_PI", "1_PI", "PI_4", "PI_2", "PI", "E", "LOG2E", "LOG10E", "LN2", "LN10", "2PI", "PI_6", "LOG10TWO", "LOG2TEN", "SQRT3_2"]
                operands[1] = "VFPU_" + names[value]
            elif instruction == "vrot":
                places = ["0"] * 4
                sine, cosine = value >> 2 & 3, value & 3
                places = ["s"] * 4 if sine == cosine else places
                places[sine] = "s"
                places[cosine] = "c"
                if value & 16:
                    places = [p.replace("s", "-s") for p in places]
                operands[2] = "[" + ",".join(places[:{"p": 2, "t": 3, "q": 4}[size]]) + "]"
                if max(sine, cosine) >= {"p": 2, "t": 3, "q": 4}[size]:
                    continue
            head = ", ".join(f"{t} {p}" for t, p in parameters) or "void"
            function = f"{name}_{value}" if value is not None else name
            if instruction == "vcmp":
                body = f"vcmp.{size} {['FL', 'EQ', 'LT', 'LE', 'TR', 'NE', 'GE', 'GT', 'EZ', 'EN', 'EI', 'ES', 'NZ', 'NN', 'NI', 'NS'][value]}, %1, %2\\n\\tvnop\\n\\tmfvc %0, $131"
                output = '"=r"(r)'
            elif instruction == "vmtrn":
                # Column by column, from the rows
                count = {"p": 2, "t": 3, "q": 4}[size]
                body, output = None, None
            else:
                body = f"{real}.{size} " + ", ".join(operands)
                output = '"=&C"(r)'
            # "C" gives a column or a row to a vector of 4, never a matrix of 2x2: these are in C.
            plain = {"vmmul_p": "FOR(c, 2) FOR(l, 2) r[c * 2 + l] = a0[l] * a1[c * 2] + a0[2 + l] * a1[c * 2 + 1];", "vmscl_p": "r = a0 * a1;",
                     "vtfm2_p": "FOR(l, 2) r[l] = a0[l * 2] * a1[0] + a0[l * 2 + 1] * a1[1];",
                     "vhtfm2_p": "FOR(l, 2) r[l] = a0[l * 2] * a1 + a0[l * 2 + 1];"}.get(name)
            out.append("#ifdef __vfpu_enabled__")
            out.append(f"NOINLINE {kind} builtin_{function}({head}) {{ return __builtin_vfpu_{name}(" + ", ".join(passed) + "); }")
            if plain:
                out.append(f"NOINLINE {kind} assembly_{function}({head}) {{ {kind} r; {plain} return r; }}")
            elif body:
                out.append(f'NOINLINE {kind} assembly_{function}({head}) {{ {kind} r; __asm__("{body}" : {output} : {", ".join(inputs)}); return r; }}')
            else:
                out.append(f"NOINLINE {kind} assembly_{function}({head}) {{ {kind} r = a0; FOR(c, {count}) FOR(l, {count}) r[c * {2 if n == 4 else 4} + l] = a0[l * {2 if n == 4 else 4} + c]; return r; }}")
            out.append("#endif")
            count = 9 if size == "t" and n == 16 else 3 if size == "t" and n == 4 else n
            lines = []
            for t, p in parameters:
                if t in ("s32", "v2i", "v4i"):
                    width = {"s32": 1, "v2i": 2, "v4i": 4}[t]
                    lines.append(f"{t} {p}; FOR(j, {width}) ((s32 *)&{p})[j] = (s32)next();")
                else:
                    width = {"float": 1, "v2": 2, "v4": 4, "m4": 16}[t]
                    scale = "0.25f" if instruction not in ("vexp2", "vrexp2") else "0.5f"
                    if instruction in ("vasin",):
                        scale = "0.125f"
                    lines.append(f"{t} {p}; FOR(j, {width}) ((float *)&{p})[j] = small() * {scale};")
            names = ", ".join(p for _, p in parameters)
            calls.append("    {\n        s32 good = 1;\n        FOR(i, 8)\n        {\n            " + "\n            ".join(lines) + "\n#ifdef __vfpu_enabled__\n"
                         + f"            {kind} const x = builtin_{function}({names}), y = assembly_{function}({names});\n            if (good) good = same(\"{function}\", &x, &y, {count});\n#endif\n"
                         + f"        }}\n        if (good) text(\"{function} ok\");\n    }}")
    return "\n".join(out) + "\n\nvoid test(void)\n{\n" + "\n".join(calls) + "\n}\n"


if __name__ == "__main__":
    import sys
    print(program(open(sys.argv[1]).read()))
