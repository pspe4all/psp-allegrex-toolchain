"""Find the pitch and the latency of the instructions of the Allegrex, from measures made on a real PSP.

    python llvm-allegrex/cyclemap.py [--root FOLDER] make folder     what to copy in ms0:/PSP/GAME/
    python llvm-allegrex/cyclemap.py read cyclemap.out [--json map.json]     what the PSP wrote, as a table
    python llvm-allegrex/cyclemap.py check [--emu EMULATOR]           both, with a PSP made of cycles.py, then the emulator

The PSP only runs short sequences from a file, cyclemap.bin, and writes what its counters say of each: new sequences need no
new program. pspsdk/cyclemap.c and cyclemap_count.c do it.

The pitch is what one more copy of an instruction costs, when nothing waits for anything. The latency is the number of cycles from an
instruction to the first one that may use its result without waiting. To find it, a sequence gives k instructions "nop"
between both; the same sequence, where the last one uses another register, says what the rest costs. The wait must
lose one cycle for each nop, then stay at zero: if it does not, the table says so.
"""
import argparse
import collections
import json
import os
import pathlib
import re
import struct
import subprocess
import sys
import tempfile
import zlib

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import cycles  # the figures, and a model of the processor

COUNTERS = ["count", "system", "cpu", "internal", "memory", "fpu", "vfpu", "instruction_misses", "data_misses"]
GROUPS = 4  # how many times a sequence holds what it measures
# The VFPU may be up to six instructions behind the processor: at the end of a group, this makes the processor wait for it.
DRAIN = ["mfv $a2, S230"]

# Size letters; names; operands. v: a vector of the size of the instruction. s p t q: of this size. m: a matrix. #...: as it is.
VFPU = """
sptq; vrcp vrsq vsin vcos vexp2 vlog2 vsqrt vasin vnrcp vnsin vrexp2 vocp vsgn vsat0 vsat1 vmov vabs vneg; v v
sptq; vadd vsub vmul vdiv vmin vmax vscmp vsge vslt; v v v
sptq; vf2in vf2iz vf2iu vf2id vi2f; v v #3
sptq; vcst; v #VFPU_PI
sptq; vzero vone vrndi vrndf1 vrndf2; v
sptq; vcmovt vcmovf; v v #0
sptq; vcmp; #EQ v v
pq; vidt; v
s; vfim viim; v #1
ptq; vdot vhdp; s v v
ptq; vfad vavg; s v
ptq; vscl; v v s
ptq; vrot; v s #R
s; vsbn; s s s
s; vsbz vlgb; s s
s; vwbn; s s #130
t; vcrs vcrsp; v v v
q; vqmul; v v v
p; vdet; s v v
s; vsocp vh2f vus2i vs2i; p s
p; vsocp vh2f vus2i vs2i; q p
p; vbfy1; v v
q; vbfy1 vbfy2 vsrt1 vsrt2 vsrt3 vsrt4; v v
p; vf2h vi2us vi2s; s p
q; vf2h vi2us vi2s vt4444 vt5551 vt5650; p q
s; vuc2i vc2i; q s
q; vi2uc vi2c; s q
ptq; vmmul; m m m
ptq; vmscl; m m s
ptq; vmmov; m m
ptq; vmidt vmzero vmone; m
"""
# {d}: a register to write, {a}: the one that the next instruction may use. The result; the instruction; what reads it; the same, elsewhere.
OTHERS = [
    ("vtfm2.p", "v", "vtfm2.p {d}, M000, C100"), ("vtfm3.t", "v", "vtfm3.t {d}, M000, C100"), ("vtfm4.q", "v", "vtfm4.q {d}, M000, C100"),
    ("vhtfm2.p", "v", "vhtfm2.p {d}, M000, S100"), ("vhtfm3.t", "v", "vhtfm3.t {d}, M000, C100"), ("vhtfm4.q", "v", "vhtfm4.q {d}, M000, C100"),
    ("mtv", "s", "mtv $t3, {d}"), ("lv.s", "s", "lv.s {d}, 16($a3)"), ("lv.q", "v", "lv.q {d}, 16($a3)"), ("mfv", "g", "mfv {d}, S000"),
    ("add.s", "f", "add.s {d}, $f2, $f3"), ("mul.s", "f", "mul.s {d}, $f2, $f3"), ("mov.s", "f", "mov.s {d}, $f2"), ("neg.s", "f", "neg.s {d}, $f2"),
    ("abs.s", "f", "abs.s {d}, $f2"), ("cvt.s.w", "f", "cvt.s.w {d}, $f2"), ("trunc.w.s", "f", "trunc.w.s {d}, $f2"),
    ("div.s", "f", "div.s {d}, $f2, $f20"), ("sqrt.s", "f", "sqrt.s {d}, $f20"), ("mtc1", "f", "mtc1 $t3, {d}"), ("lwc1", "f", "lwc1 {d}, 16($a3)"),
    ("mfc1", "g", "mfc1 {d}, $f2"), ("addu", "g", "addu {d}, $t2, $t2"), ("sll", "g", "sll {d}, $t2, 3"), ("sllv", "g", "sllv {d}, $t2, $t2"),
    ("slt", "g", "slt {d}, $t2, $t3"), ("lui", "g", "lui {d}, 3"), ("ext", "g", "ext {d}, $t2, 1, 5"), ("ins", "g", "ins {d}, $t2, 1, 5"),
    ("seb", "g", "seb {d}, $t2"), ("clz", "g", "clz {d}, $t2"), ("bitrev", "g", "bitrev {d}, $t2"), ("wsbh", "g", "wsbh {d}, $t2"),
    ("rotr", "g", "rotr {d}, $t2, 3"), ("max", "g", "max {d}, $t2, $t3"), ("movz", "g", "movz {d}, $t2, $zero"),
    ("lw", "g", "lw {d}, 16($a3)"), ("lb", "g", "lb {d}, 16($a3)"), ("lhu", "g", "lhu {d}, 16($a3)"), ("lwl", "g", "lwl {d}, 19($a3)"),
    ("mult", "h", "mult $t2, $t2"), ("madd", "h", "madd $t2, $t2"), ("div", "h", "div $zero, $t3, $t2"), ("divu", "h", "divu $zero, $t3, $t2"), ("div_small", "h", "div $zero, $t2, $t2"),
    ("mthi", "h", "mthi $t2"), ("mtlo", "h", "mtlo $t2"), ("c.lt.s", "c", "c.lt.s $f2, $f3"), ("vcmp.s", "cc", "vcmp.s EQ, S000, S100"),
]
# Alone, without a result to wait for: only what one more copy costs.
ALONE = {
    "nop": "nop", "vnop": "vnop", "vsync": "vsync", "vflush": "vflush", "sync": "sync", "vpfxs": "vpfxs [x,y,z,w]; vadd.q {q}, C000, C100",
    "sw": "sw $t2, 64($a3)", "sw_nop": "sw $t2, 64($a3); nop", "sw_nop2": "sw $t2, 64($a3); nop; nop", "sw_lw": "sw $t2, 64($a3); lw {g}, 128($a3)",
    "sw_lw_same": "sw $t2, 64($a3); lw {g}, 64($a3)", "lw_sw": "lw {g}, 128($a3); sw $t2, 64($a3)", "swc1": "swc1 $f2, 64($a3)",
    "sv.s": "sv.s S000, 64($a3)", "sv.q": "sv.q C000, 64($a3)", "sv.q_nop4": "sv.q C000, 64($a3); nop; nop; nop; nop", "sv.q_nop8": "sv.q C000, 64($a3)" + "; nop" * 8,
    "sv.q_lv.q": "sv.q C000, 64($a3); lv.q {q}, 64($a3)", "vadd_sv.q": "vadd.q {q}, C000, C100; sv.q {q}, 64($a3)",
    "branch": "b 1f; nop; 1:", "branch_far": "b 1f; nop; nop; nop; nop; 1:", "beq_taken": "beq $zero, $zero, 1f; nop; 1:", "bne_not": "bne $zero, $zero, 1f; nop; 1:",
    "beql_taken": "beql $zero, $zero, 1f; nop; 1:", "bnel_not": "bnel $zero, $zero, 1f; nop; 1:", "bvt": "bvt 0, 1f; nop; 1:", "bvf": "bvf 0, 1f; nop; 1:",
    "bc1t": "bc1t 1f; nop; 1:", "addu_beq": "addu $t1, $t2, $t2; beq $t1, $zero, 1f; nop; 1:", "lw_beq": "lw $t1, 16($a3); beq $t1, $zero, 1f; nop; 1:",
}
# The cache of data is empty before each of these: n lines, one instruction for each.
COLD = {"lw_miss": "lw $t1, {o}($a3)", "lv.q_miss": "lv.q C400, {o}($a3)", "sw_miss": "sw $t2, {o}($a3)", "sv.q_miss": "sv.q C000, {o}($a3)",
        "lw_miss_nop20": "lw $t1, {o}($a3)" + "; nop" * 20, "lv.q_miss_nop20": "lv.q C400, {o}($a3)" + "; nop" * 20}
CONSUMERS = {"s": ("vmov.s {t}, {a}", "vmov.s {t}, S200"), "g": ("addu {g}, {a}, $t2", "addu {g}, $t3, $t2"), "f": ("add.s {f}, {a}, $f3", "add.s {f}, $f2, $f3"),
             "h": ("mflo {g}", "addu {g}, $t3, $t2"), "c": ("bc1t 1f; nop; 1:", None), "cc": ("vcmovt.s {t}, S200, 0", "vadd.s {t}, S200, S200")}  # vcmovt takes as long as vadd
# Pairs: what a result costs may depend on who reads it, and a short instruction may wait behind a long one.
PRODUCERS = "vmov.q vadd.q vmul.t vmin.q vdot.q vscl.q vcrsp.t vqmul.q vrot.q vrcp.s vrcp.q vsin.q vsqrt.s vdiv.s vcst.s vfim.s vi2f.q vuc2i.s vmmul.t vmmul.q vmmov.q vmidt.q vtfm3.t vtfm4.q mtv lv.s lv.q".split()
READERS = {"vmov.s": "vmov.s {t}, {a}", "vadd.s": "vadd.s {t}, {a}, S200", "vadd.s_2": "vadd.s {t}, S200, {a}", "vmin.s": "vmin.s {t}, {a}, S200",
           "vdot.q": "vdot.q {t}, {A}, C200", "vscl.q": "vscl.q {T}, C200, {a}", "vrcp.s": "vrcp.s {t}, {a}", "vdiv.s": "vdiv.s {t}, {a}, S200", "vtfm4.q": "vtfm4.q {T}, M200, {A}",
           "vtfm4.q_m": "vtfm4.q {T}, {M}, C200", "vcrsp.t": "vcrsp.t {T}, {A}, C200", "vcmp.s": "vcmp.s EQ, {a}, S200", "mfv": "mfv $t0, {a}", "sv.s": "sv.s {a}, 64($a3)",
           "sv.q": "sv.q {A}, 64($a3)"}

LANES = {"s": 1, "p": 2, "t": 3, "q": 4}
Test = collections.namedtuple("Test", "kind name reader k n dependent cold text")


def instructions():
    """name -> (kind of its result, text with {d})"""
    found = {}
    for line in filter(None, VFPU.split("\n")):
        sizes, names, operands = (x.split() for x in line.split(";"))
        for name in names:
            for size in sizes[0]:
                texts = []
                for i, o in enumerate(operands):
                    if o == "#R":
                        o = "#[" + ",".join("cs00"[:LANES[size]]) + "]"
                    if o[0] == "#":
                        texts.append(o[1:])
                    elif i == 0:
                        texts.append("{d}")
                    else:
                        texts.append(("M" if o == "m" else "C" if (size if o == "v" else o) != "s" else "S") + "012"[i - (operands[0][0] != "#")] + "00")
                found[f"{name}.{size}"] = ("cc" if name == "vcmp" else "m" if operands[0] == "m" else "v" if operands[0] == "v" else operands[0], f"{name}.{size} " + ", ".join(texts))
    for name, result, text in OTHERS:
        found[name] = (result, text)
    return found


def width(name, result):
    """How many numbers are in a column of the result."""
    return LANES[result] if result in LANES else LANES.get(name[-1], 1) if result in "vm" else 1


def register(name, result, i):
    """The i-th register to write."""
    if result == "m":
        return f"M{4 + i % 4}00"
    if result in ("v", "s", "p", "t", "q"):
        return ("S" if width(name, result) == 1 else "C") + f"{4 + i // 4 % 4}{i % 4}0"
    return ["$t0", "$t1", "$t4", "$t5", "$t6", "$t7"][i % 6] if result == "g" else f"$f{4 + i % 14}"


def element(name, result, i, last):
    """One number of this register: the first, or the last that the instruction writes."""
    r = register(name, result, i)
    if r[0] == "$":
        return r
    n = width(name, result) - 1 if last else 0
    return f"S{r[1]}{n if result == 'm' else r[2]}{n}"


def tests():
    found, all_tests = instructions(), []
    for n in (0, 1, 2, 4, 8, 16):
        all_tests.append(Test("empty", "nop", "", 0, n, False, False, ["nop"] * n))
    for name, (result, text) in found.items():
        for n in (1, 2, 4, 8, 16):
            all_tests.append(Test("copies", name, "", 0, n, False, False, [text.format(d=register(name, result, i)) for i in range(n)]))
        chain = {"v": "v", "s": "s", "f": "f", "g": "g"}.get(result)
        lanes = [True, False] if width(name, result) > 1 or result == "m" else [True]
        reader, other = CONSUMERS["s" if result in "vmspqt" and result != "" and result not in ("f", "g", "h", "c") else result]
        if other is None:
            continue
        guess = expected(name)[1]
        steps = sorted(set(range(13)) | set(range(max(0, guess - 3), guess + 3)))
        for last in lanes:
            for k in steps:
                for dependent in ((True, False) if last else (True,)):  # The other is the same for both.
                    lines = []
                    for i in range(GROUPS):
                        lines += [text.format(d=register(name, result, i))] + ["nop"] * k
                        lines.append((reader if dependent else other).format(t=f"S3{i}0", g=["$t8", "$t9", "$v0", "$v1"][i], f=f"$f{24 + i}", a=element(name, result, i, last)))
                        lines += DRAIN if reader[0] == "v" else []
                    all_tests.append(Test("wait", name, "last" if last else "first", k, GROUPS, dependent, False, lines))
    for name in PRODUCERS:
        result, text = found[name]
        for reader, line in READERS.items():
            need = 4 if "{A}" in line or "{M}" in line else 1
            if need == 4 and ("{M}" in line) != (result == "m") and "{M}" in line or need == 4 and width(name, result) < 4 - (reader == "vcrsp.t"):
                continue
            for dependent in (True, False):
                lines = []
                for i in range(GROUPS):
                    r = register(name, result, i)
                    column = r.replace("M", "C") if dependent else "C100"
                    lines += [text.format(d=r), line.format(a=element(name, result, i, True) if dependent else "S100", A=column, M=r if dependent else "M100", t=f"S3{i}0", T=f"C3{i}0"), *DRAIN]
                all_tests.append(Test("pair", name, reader, 0, GROUPS, dependent, False, lines))
    for name, text in ALONE.items():
        for n in (1, 2, 4, 8, 16):
            all_tests.append(Test("copies", name, "", 0, n, False, False, [x for i in range(n) for x in text.format(g=register("", "g", i), q=register("lv.q", "v", i)).split("; ")]))
    for name, text in COLD.items():
        for n in (0, 1, 2, 4, 8, 16):
            all_tests.append(Test("cold", name, "", 0, n, False, True, [x for i in range(n) for x in text.format(o=256 + 64 * i).split("; ")]))
    return all_tests


def expected(name):
    """The pitch and the latency that we believe today, to choose how many instructions "nop" are worth trying."""
    if re.match(r"(v(?!sync|flush|nop)|lv|mtv)", name) and not name.endswith(("nop20", "_miss")) and "_" not in name:
        try:
            return cycles.vfpu(name)
        except SystemExit:
            return (2 if name.startswith("vmone") else 1), 5
    if name in cycles.FPU:
        return cycles.FPU[name]
    if name == "div_small":  # as measured: the time of a division depends on the numbers
        return 18, 18
    if name == "mfv":
        return 6, 3
    return 1, cycles.HILO.get(name) or (3 if name in ("lw", "lb", "lhu", "lwl", "lwc1", "mtc1", "mfc1") else 1)


# ---------------------------------------------------------------- the file of the PSP

def build(root, folder):
    """cyclemap.bin: "CYCLEMAP", the number of tests, the size of the code, then for each its place and 1 if the cache must be empty."""
    all_tests = tests()
    source = [".set noreorder", ".set noat", ".set nomacro", ".text"]
    for i, t in enumerate(all_tests):
        source += [".balign 64, 0", f"t{i}:", *t.text, "jr $ra", "nop", f"e{i}:"]
    source += [".balign 64, 0", "all_end:"]
    with tempfile.TemporaryDirectory() as temporary:
        s, o, b = (pathlib.Path(temporary) / f"tests.{x}" for x in ("s", "o", "bin"))
        s.write_text("\n".join(source) + "\n")
        tools = root / "build/bin"
        p = subprocess.run([tools / "llvm-mc.exe", "--triple=mipsallegrexel-sony-psp", "--mattr=+vfpu,+vfpu-raw", "--filetype=obj", s, "-o", o], capture_output=True, text=True)
        if p.returncode or p.stderr:
            sys.exit("the sequences were not assembled:\n" + p.stderr[:3000])
        subprocess.run([tools / "llvm-objcopy.exe", "-O", "binary", "-j", ".text", o, b], check=True)
        code = b.read_bytes()
        symbols = {n: int(a, 16) for a, _, n in (x.split() for x in subprocess.run([tools / "llvm-nm.exe", o], capture_output=True, text=True, check=True).stdout.splitlines())}
    for i, t in enumerate(all_tests):  # The assembler must add nothing, against the defects of the VFPU for example.
        if symbols[f"e{i}"] - symbols[f"t{i}"] != 4 * (2 + sum(not x.endswith(":") for x in t.text)):
            sys.exit(f"the assembler changed {t}")
    table = b"".join(struct.pack("<II", symbols[f"t{i}"], t.cold) for i, t in enumerate(all_tests))
    body = table + code
    data = b"CYCLEMAP" + struct.pack("<III", len(all_tests), len(code), zlib.crc32(body)) + body
    folder.mkdir(parents=True, exist_ok=True)
    (folder / "cyclemap.bin").write_bytes(data)
    return all_tests, zlib.crc32(body)


def make(root, folder):
    all_tests, crc = build(root, folder)
    link = [sys.executable, HERE / "psplink.py", "--root", root]
    with tempfile.TemporaryDirectory() as temporary:
        t = pathlib.Path(temporary)
        subprocess.run([*link, HERE / "pspsdk/cyclemap.c", "-o", t / "EBOOT.PBP", "-l", "psppower", "--title", "Cycles"], check=True)
        subprocess.run([*link, HERE / "pspsdk/cyclemap_count.c", "-o", t / "cyclemap_count.prx", "--module"], check=True)
        for name in ("EBOOT.PBP", "cyclemap_count.prx"):
            (folder / name).write_bytes((t / name).read_bytes())
    (folder / "cyclemap.json").write_text(json.dumps(dict(crc=crc, tests=[t._asdict() for t in all_tests])))  # for "read", if this file changes one day
    return all_tests


# ---------------------------------------------------------------- what the PSP wrote

HEADER = struct.Struct("<8s7I")


def load(file):
    data = file.read_bytes()
    magic, count, crc, passes, hardware, firmware, clock0, clock1 = HEADER.unpack_from(data)
    if magic != b"CYCLEOUT" or len(data) != HEADER.size + 4 * len(COUNTERS) * count * passes:
        sys.exit(f"{file} is not a whole file of cyclemap.c")
    values = struct.unpack_from(f"<{count * passes * len(COUNTERS)}I", data, HEADER.size)
    rows = [values[i:i + len(COUNTERS)] for i in range(0, len(values), len(COUNTERS))]
    return dict(crc=crc, hardware=hardware, firmware=firmware, clocks=(clock0, clock1)[:passes]), [rows[i * count:(i + 1) * count] for i in range(passes)]


def signed(x):
    return x - (1 << 32) if x >> 31 else x


def analyse(all_tests, rows, hardware):
    """name -> pitch, latency of the first and last number of the result, what it waits for, and remarks."""
    clock = COUNTERS.index("cpu" if hardware else "count")
    empty = rows[0]
    value = {}
    for t, r in zip(all_tests, rows):
        value[t[:7]] = [signed((a - b) & 0xFFFFFFFF) for a, b in zip(r, empty)]
    found = {}
    names = list(dict.fromkeys(t.name for t in all_tests if t.kind == "copies"))
    for name in names:
        x = {n: value["copies", name, "", 0, n, False, False] for n in (1, 2, 4, 8, 16)}
        entry = found[name] = dict(pitch=(x[16][clock] - x[8][clock]) / 8, alone=x[1][clock], latency={}, steps={}, waits={}, remarks=[])
        if (x[8][clock] - x[4][clock]) / 4 != entry["pitch"]:
            entry["remarks"].append(f"from 4 to 8 copies: {(x[8][clock] - x[4][clock]) / 4:g} each")
        if hardware:
            for c in ("internal", "memory", "fpu", "vfpu"):
                i = COUNTERS.index(c)
                if x[16][i] != x[8][i]:
                    entry["waits"][c] = (x[16][i] - x[8][i]) / 8
            if x[16][COUNTERS.index("instruction_misses")] > 0:
                entry["remarks"].append("misses in the cache of instructions")
        for lane in ("last", "first"):
            steps = sorted(t.k for t in all_tests if t.kind == "wait" and t.name == name and t.reader == lane and t.dependent)
            if not steps:
                continue
            wait = {k: (value["wait", name, lane, k, GROUPS, True, False][clock] - value["wait", name, "last", k, GROUPS, False, False][clock]) / GROUPS for k in steps}
            zero = [k for k in steps if all(abs(wait[j]) < 0.5 for j in steps if j >= k)]
            if not zero:
                entry["remarks"].append(f"{lane}: still {wait[steps[-1]]:g} cycles after {steps[-1]} nop")
                continue
            latency = zero[0] + 1
            before = [k for k in steps if k < zero[0]]
            if before and before[-1] != zero[0] - 1:
                entry["remarks"].append(f"{lane}: between {before[-1] + 2} and {latency}")
            entry["latency"][lane] = latency
            entry["steps"][lane] = [wait[k] for k in steps]
            # The other sequence may wait too, behind the instruction measured: less than one cycle for each nop is right, more is not.
            if any(wait[a] < wait[b] - 0.5 or wait[a] - wait[b] > b - a + 0.5 for a, b in zip(steps, steps[1:])):
                entry["remarks"].append(f"{lane}: strange waits, " + " ".join(f"{k}:{wait[k]:g}" for k in before))
    pairs = {}
    for t in all_tests:
        if t.kind == "pair" and t.dependent:
            with_, without = value[t[:7]], value[t._replace(dependent=False)[:7]]
            pairs[t.name, t.reader] = with_[clock] / GROUPS, without[clock] / GROUPS
    cold = {}
    for name in dict.fromkeys(t.name for t in all_tests if t.kind == "cold"):
        x = {n: value["cold", name, "", 0, n, False, True] for n in (0, 1, 2, 4, 8, 16)}
        cold[name] = dict(first=x[1][clock] - x[0][clock], next=(x[16][clock] - x[8][clock]) / 8, misses=(x[16][-1] - x[8][-1]) / 8)
    return found, pairs, cold


def show(info, results, all_tests):
    found, pairs, cold = results[0]
    known = {t.name for t in all_tests} - {t.name for t in all_tests if t.kind != "pair" and model(t) is None}
    ours, our_pairs, _ = analyse(all_tests, modelled(all_tests), True)
    print(f"Firmware {info['firmware']:08x}, {', '.join(map(str, info['clocks']))} MHz, "
          + ("with the counters of the processor." if info["hardware"] else "WITHOUT the counters of the processor: Count only."))
    print(f"\n{'instruction':<16}{'pitch':>7}{'latency':>9}{'first':>7}   {'cycles.py':<15} waits for one more copy; remarks")
    for name, e in found.items():
        last, first = e["latency"].get("last"), e["latency"].get("first")
        m = ours[name]
        believed = " ".join(f"{x:g}" for x in (m["pitch"], *(m["latency"].get(x, "") for x in ("last", "first"))) if x != "") if name in known else ""
        differs = name in known and (e["pitch"], e["latency"]) != (m["pitch"], m["latency"])
        waits = " ".join(f"{k} {v:g}" for k, v in e["waits"].items())
        print(f"{name:<16}{e['pitch']:>7g}{last if last is not None else '':>9}{first if first not in (None, last) else '':>7}   "
              f"{believed:<14}{'*' if differs else ' '} {waits}{'; ' if waits and e['remarks'] else ''}{'; '.join(e['remarks'])}")
    print("\n*: not what cycles.py gives.\nThe pitch and the latency here are differences: in the VFPU, the other sequence may wait too, because results are written "
          "in order.\nWhat an instruction really takes is in cycles.py, which gives the cycles of whole sequences.\n\nPairs, in cycles: the reader uses the result / it does not. "
          f"Only those that cycles.py does not predict, of {len(pairs)}:")
    for (name, reader), values in pairs.items():
        if values != our_pairs[name, reader]:
            print(f"  {name:<9} -> {reader:<10} {values[0]:>6g} / {values[1]:<6g} predicted {' / '.join(f'{x:g}' for x in our_pairs[name, reader])}")
    print("\nWith an empty cache of data, in cycles:")
    for i, clock in enumerate(info["clocks"]):
        for name, c in results[i][2].items():
            print(f"  {clock} MHz  {name:<16} first {c['first']:>4}, each of many {c['next']:g}, misses counted {c['misses']:g}")
    if len(results) > 1:
        other = [n for n in found if found[n]["pitch"] != results[1][0][n]["pitch"] or found[n]["latency"] != results[1][0][n]["latency"]]
        print("\nNot the same at the second clock: " + (", ".join(other) or "none"))


def read(file, output):
    info, rows = load(file)
    all_tests = tests()
    kept = file.with_name("cyclemap.json")
    if kept.exists():
        kept = json.loads(kept.read_text())
        all_tests = [Test(**t) for t in kept["tests"]] if kept["crc"] == info["crc"] else []
    if len(rows[0]) != len(all_tests):
        sys.exit(f"{file} was made with other sequences: put the cyclemap.json of its folder beside it")
    results = [analyse(all_tests, r, info["hardware"]) for r in rows]
    show(info, results, all_tests)
    clock = COUNTERS.index("cpu" if info["hardware"] else "count")
    exact = [(rows[0][i][clock] - rows[0][0][clock], round_up(m)) for i, m in enumerate(map(model, all_tests)) if m is not None]
    print(f"\ncycles.py gives the exact cycles of {sum(a == b for a, b in exact)} sequences of {len(exact)}; it does not know the {len(all_tests) - len(exact)} others")
    if info["hardware"]:
        count, cpu = (COUNTERS.index(x) for x in ("count", "cpu"))
        bad = sum(r[count] - rows[0][0][count] != r[cpu] - rows[0][0][cpu] for r in rows[0])
        print(f"\nCount and the counter of the processor disagree on {bad} sequences of {len(rows[0])}")
    if output:
        found, pairs, cold = results[0]
        output.write_text(json.dumps(dict(info=info, instructions=found, pairs=[[*k, *v] for k, v in pairs.items()],
                                          cold=dict(zip(map(str, info["clocks"]), [r[2] for r in results]))), indent=1))


# ---------------------------------------------------------------- without a PSP

def model(t):
    """What cycles.py believes that this sequence takes; None if it does not know it."""
    state = cycles.State()
    results = {f.split()[0]: result for _, (result, f) in instructions().items()}
    if t.cold or t.name.startswith("div") and t.name[3:4] in "u_":  # It has no pitch for the integer divisions.
        return None
    for line in t.text:
        op, _, rest = line.partition(" ")
        if op.endswith(":") or op[0] == "b" and op != "bitrev" or not rest and op not in ("nop", "vnop"):
            return None
        rest = re.sub(r"\$(?!f\d)", "", rest)
        size = op[-1] if op[-2:-1] == "." and op[0] in "vls" else "s"
        rest = re.sub(r"\b([CM]\d\d\d)\b", lambda m: m[1] + "." + size, rest)
        if results.get(op) in LANES:  # A result that has not the size of the instruction
            first, _, others = rest.partition(", ")
            rest = first.split(".")[0] + "." + results[op] + ", " + others
        try:
            state.step(op, [x.strip() for x in re.split(r",(?![^\[]*\])", rest)] if rest else [])
        except SystemExit:
            return None
    return state.next


def round_up(cycles_):
    return cycles_ + cycles_ % 2  # The counters of the PSP go two by two


def modelled(all_tests):
    """What the PSP would write, if it were cycles.py."""
    return [[100 + round_up(model(t) or 0)] * 3 + [0] * 6 for t in all_tests]


def simulate(file, all_tests, crc):
    rows = modelled(all_tests)
    file.write_bytes(HEADER.pack(b"CYCLEOUT", len(rows), crc, 1, 1, 0x06060010, 333, 0) + b"".join(struct.pack("<9I", *r) for r in rows))


def visible(name):
    """The pitch, and the latencies that "analyse" must find with a PSP made of cycles.py: those that nothing hides."""
    pitch, latency = expected(name)
    if name not in cycles.FPU and name[0] in "vlm" and re.match(r"v|lv|mtv", name):
        parts, step, one = cycles.parts(name)
        if step > 1 or name.startswith("vcmp"):  # The other sequence waits too; vcmp gives no number.
            return pitch, {}
        return pitch, {"last": max(1, one)} if parts == 1 else {"first": latency}
    if name.startswith(("madd", "msub")):
        return 4, {}
    if name in ("div.s", "sqrt.s"):
        return pitch, {}
    return pitch, {"last": max(1, latency)}


def wrong(found, name, pitch, latency):
    """What "analyse" found and that is not what it had to find."""
    e = found[name]
    return e["pitch"] != pitch or any(e["latency"].get(lane, value) != value for lane, value in latency.items())


def other_figures(all_tests, folder):
    """A PSP that is not as we believe: the figures found must be its own. How many are wrong."""
    believed, bad = cycles.parts, 0
    strange = {"vadd.q": (1, 1, 7), "vmov.q": (1, 1, 5), "vmin.t": (1, 1, 2), "vdot.q": (1, 1, 9), "vmmul.q": (14, 1, 7), "vrcp.s": (1, 1, 10),
               "vdiv.s": (1, 15, 18), "vtfm4.q": (4, 1, 8)}
    cycles.parts = lambda op: strange.get(op) or believed(op)
    try:
        simulate(folder / "cyclemap.out", all_tests, 0)
        found, _, _ = analyse(all_tests, load(folder / "cyclemap.out")[1][0], True)
        for name in strange:
            pitch, latency = visible(name)
            if wrong(found, name, pitch, latency):
                bad += 1
                print(f"with other figures, {name}: found {found[name]}, not {pitch}, {latency}")
    finally:
        cycles.parts = believed
    print(f"with other figures: {len(strange)} instructions, {bad} wrong")
    return bad


def check(root, emulator):
    bad = 0
    with tempfile.TemporaryDirectory() as temporary:
        folder = pathlib.Path(temporary) / "cyclemap"
        all_tests = make(root, folder)
        crc = struct.unpack_from("<I", (folder / "cyclemap.bin").read_bytes(), 16)[0]
        simulate(folder / "cyclemap.out", all_tests, crc)
        _, rows = load(folder / "cyclemap.out")
        found, _, _ = analyse(all_tests, rows[0], True)
        seen = 0
        for name in instructions():
            if any(model(t) is None for t in all_tests if t.name == name and t.kind != "pair"):
                continue
            seen += 1
            pitch, latency = visible(name)
            if wrong(found, name, pitch, latency):
                bad += 1
                e = found[name]
                print(f"{name}: found {e['pitch']:g}, {e['latency']}, and the model has {pitch}, {latency}  {e['remarks']}")
        print(f"with the model: {seen} instructions, {bad} wrong, {len(all_tests)} sequences")
        bad += other_figures(all_tests, folder)
        if emulator:
            (folder / "cyclemap.out").unlink()
            subprocess.run([emulator, "--use-interpreter=slow", f"--test-prx={folder / 'EBOOT.PBP'}", f"--ms0={folder}"], stdin=subprocess.DEVNULL,
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=300)
            info, rows = load(folder / "cyclemap.out")
            good = info["crc"] == crc and [len(r) for r in rows] == [len(all_tests)] * 2 and not info["hardware"]
            print("in the emulator:", "every sequence ran" if good else f"wrong: {info}")
            bad += not good
    return bad


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--root", type=pathlib.Path, default=os.environ.get("PSP_LLVM"), required="PSP_LLVM" not in os.environ)
    commands = parser.add_subparsers(dest="command", required=True)
    one = commands.add_parser("make")
    one.add_argument("folder", type=pathlib.Path)
    one = commands.add_parser("read")
    one.add_argument("file", type=pathlib.Path)
    one.add_argument("--json", type=pathlib.Path)
    one = commands.add_parser("check")
    one.add_argument("--emu", type=pathlib.Path)
    args = parser.parse_args()
    if args.command == "make":
        print(len(make(args.root, args.folder)), "sequences")
    elif args.command == "read":
        read(args.file, args.json)
    else:
        sys.exit(bool(check(args.root, args.emu.resolve() if args.emu else None)))


if __name__ == "__main__":
    main()
