"""scan.py FILE.s... : looks for the VFPU instructions that the hardware forbids, and counts the others"""
import re,sys,collections
SEVERE={'vcrsp','vqmul','vrot','vmmul','vtfm2','vtfm3','vtfm4','vhtfm2','vhtfm3','vhtfm4'}
SAME={'vdiv','vrcp','vnrcp','vrsq','vsqrt','vsin','vnsin','vcos','vexp2','vrexp2','vlog2','vasin','vmscl','vmmov'}
def regs(t,sz):
    m=re.match(r'-?\|?([SCRME])(\d)(\d)(\d)',t)
    if not m: return None
    k,a,b,c=m[1],*map(int,m.groups()[1:]); n={'s':1,'p':2,'t':3,'q':4}[sz]
    if k=='S': return {(a,b,c)}
    if k=='C': return {(a,b,(c+i)&3) for i in range(n)}
    if k=='R': return {(a,(b+i)&3,c) for i in range(n)}
    return {(a,i,j) for i in range(4) for j in range(4)}
def split(s):
    out,d,cur=[],0,''
    for ch in s:
        d+=(ch=='[')-(ch==']')
        if ch==',' and not d: out.append(cur.strip()); cur=''
        else: cur+=ch
    return out+[cur.strip()]
count=collections.Counter()
def check(l):
    m=re.match(r'\s+([a-z]\w*)(?:\.([a-z]+))?\s*(.*)',l)
    if not m: return None
    op,sz,rest=m.groups(); ops=split(rest.split('#')[0])
    if not (op.startswith('v') or op in ('lv','sv','lvl','lvr','svl','svr','mtv','mfv','bvt','bvf')): return None
    count[op+('.'+sz if sz else '')]+=1
    if op in('lvl','lvr','svl','svr') or (op=='vdiv' and sz!='s') or (op=='sv' and 'wb' in rest): return 'forbidden'
    if op in('lv','sv'):
        off=re.match(r'(-?\d+)\(',ops[1])
        if off and int(off[1])%(16 if sz=='q' else 4): return 'offset'
        if ops[0][0]=='C' and ops[0][3]!='0': return 'column'
        if ops[0][0]=='R' and ops[0][2]!='0': return 'row'
    r=[regs(x,sz) for x in ops] if sz in ('s','p','t','q') and ops!=[''] else []
    if op in SEVERE:
        if any(x and x&r[0] for x in r[1:]): return 'overlap'
    if op in SAME and op!='vdiv':
        for x in r[1:]:
            if x and x&r[0] and (x!=r[0] or 'E' in rest): return 'partial overlap'
    if op=='vdiv' and any(x and x&r[0] and x!=r[0] for x in r[1:]): return 'partial overlap'
def main(files):
    bad=0
    for f in files:
        noreorder=byhand=False; last=''
        for i,l in enumerate(open(f,encoding='latin-1')):
            if '.set\tnoreorder' in l: noreorder=True
            if '.set\treorder' in l: noreorder=False
            if '#APP' in l: byhand=True
            if '#NO_APP' in l: byhand=False
            e=check(l)
            if byhand and e=='forbidden': e=None  # written in an asm of the test, not by the compiler
            # an instruction with a prefix is two: it cannot be in a delay slot (the brackets of vrot are not a prefix)
            if noreorder and '[' in l and 'vrot.' not in l and re.match(r'\s+(j|b)[a-z]*\s',last): e='prefix in a delay slot'
            if e: bad+=1; print(f,i+1,e,l.strip())
            if l.strip() and not l.strip().startswith(('.','#')): last=l
    print(bad,'bad;',', '.join('%s %d'%x for x in count.most_common(70)))
    return bad
if __name__=='__main__': sys.exit(main(sys.argv[1:])!=0)
