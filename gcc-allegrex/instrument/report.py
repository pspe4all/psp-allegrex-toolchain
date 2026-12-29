"""report.py ELF times FILE : the table of the functions, from the file that -finstrument-functions made.
report.py ELF where [FILE] : the same text, with the place in the source after each address of the program.

NM and ADDR2LINE change the programs of binutils (psp-nm and psp-addr2line)."""
import bisect, os, re, subprocess, sys

elf, what, *rest = sys.argv[1:]
nm, a2l = os.environ.get('NM', 'psp-nm'), os.environ.get('ADDR2LINE', 'psp-addr2line')
symbols = sorted((int(a, 16), n) for a, t, n in (l.split(None, 2) for l in subprocess.run([nm, '-C', '--defined-only', elf], capture_output=True, text=True, check=True).stdout.splitlines()) if t in 'tTwW')
starts = [a for a, _ in symbols]

def name(address):
    i = bisect.bisect(starts, address) - 1
    return symbols[i][1] if i >= 0 else hex(address)

if what == 'times':
    (origin, lost), *lines = [[int(x) for x in l.split()] for l in open(rest[0])]
    move = origin - next(a for a, n in symbols if n == 'psp_times_dump')          # where the module was loaded
    print('%10s %12s %12s %10s  %s' % ('calls', 'total us', 'self us', 'us/call', 'function'))
    for a, calls, total, own in sorted(lines, key=lambda l: -l[3]):
        print('%10d %12d %12d %10.2f  %s' % (calls, total, own, total / calls, name(a - move)))
    if lost: print(lost, 'calls were not counted: too many functions, threads or calls inside calls')
elif what == 'where':
    text = (open(rest[0], errors='replace') if rest else sys.stdin).read()
    def place(m):
        a = int(m[1], 16)
        r = subprocess.run([a2l, '-Cfpe', elf, hex(a - 8)], capture_output=True, text=True).stdout.strip() if starts and starts[0] <= a <= starts[-1] + 65536 else ''
        return m[0] + (' (%s)' % r if r and not r.startswith('??') else '')
    sys.stdout.write(re.sub(r'(?:from|through) 0x([0-9a-f]+)', place, text))
else:
    sys.exit(__doc__)
