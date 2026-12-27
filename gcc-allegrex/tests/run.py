"""run.py EMULATOR FOLDER : runs every program of the folder with the interpreter and with the dynarec.

A program must print the content of its .want file, or END alone. EMULATOR is pspe4all-run."""
import concurrent.futures, pathlib, subprocess, sys
import scan

emulator = pathlib.Path(sys.argv[1]).resolve()
folder = pathlib.Path(sys.argv[2]).resolve()

def run(job):
    elf, mode = job
    try:
        p = subprocess.run([emulator, '--use-interpreter=' + mode, '--test-prx=' + elf.as_posix()], cwd=emulator.parent,
                           capture_output=True, timeout=60, stdin=subprocess.DEVNULL)
    except subprocess.TimeoutExpired:
        return elf, mode, 'too long'
    got = [l for l in p.stdout.decode('latin-1').replace('\r', '').split('\n') if l and not l.startswith('E_')]
    want = elf.with_suffix('.want')
    if want.exists():
        want = want.read_text().split('\n')[:-1]
    else:
        want, got = ['END'], [l for l in got if not l.startswith('m ')]
    if got == want:
        return elf, mode, ''
    return elf, mode, '\n'.join('  want %s\n  got  %s' % x for x in zip(want, got) if x[0] != x[1])[:300] or 'not the same length'

jobs = [(f, m) for f in sorted(folder.glob('*.elf')) for m in ('slow', 'none')]
bad = 0
with concurrent.futures.ThreadPoolExecutor(6) as pool:
    for elf, mode, error in pool.map(run, jobs):
        if error:
            bad += 1
            print(elf.stem, mode, error)
missing = [f.stem for f in folder.glob('*.want') if not f.with_suffix('.elf').exists()]
print(len(jobs) - bad, 'runs passed,', bad, 'failed;', len(missing), 'programs not built', *missing[:9])
faults = scan.main([str(f.with_suffix('.s')) for f in sorted(folder.glob('*.elf')) if not f.stem.startswith('asm')])
sys.exit(bool(bad or missing or faults or not jobs))
