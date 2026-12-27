"""mix.py SEED GCC.cc CLANG.cc : a random program in two halves, one for each compiler, that call each other."""
import pathlib, re, subprocess, sys

here = pathlib.Path(__file__).parent
text = subprocess.run([sys.executable, here / 'gen.py', sys.argv[1]], capture_output=True, text=True, check=True).stdout
start = text.index('NI ')
head, rest = text[:start], text[start:]
functions = re.split(r'(?m)^(?=NI |int main)', rest)[1:] if not rest.startswith('NI ') else [x for x in re.split(r'(?m)^(?=NI |int main)', rest) if x]
prototypes = ''.join(f.split('\n')[0] + ';\n' for f in functions if f.startswith('NI '))
objects = [l for l in head.split('\n') if l.startswith('static') and '(' not in l]
for l in objects:
    head = head.replace(l, '@@' + l)
# Clang has no __builtin_shuffle with two arguments like GCC's, and the functions of the VFPU are in C there.
clang = '''#undef __vfpu_enabled__
#define __builtin_shuffle shuffle
template <class V, class I> static inline V shuffle (V a, I i) { V r; int n = sizeof (V) / 4; for (int k = 0; k < n; k++) r[k] = a[i[k] & (n - 1)]; return r; }
template <class V, class I> static inline V shuffle (V a, V b, I i) { V r; int n = sizeof (V) / 4; for (int k = 0; k < n; k++) { int j = i[k] & (2 * n - 1); r[k] = j < n ? a[j] : b[j - n]; } return r; }
'''
for k, path in enumerate(sys.argv[2:4]):
    h = head
    for l in objects:
        shared = l.replace('static ', '')
        if k:
            shared = ''.join('extern ' + x.split('=')[0].strip() + ';' for x in shared.split(';') if x.strip())
        h = h.replace('@@' + l, shared)
    body = ''.join(f for i, f in enumerate(functions) if (i % 2 if f.startswith('NI ') else 0) == k)
    pathlib.Path(path).write_text((clang if k else '') + h + prototypes + body, newline='\n')
