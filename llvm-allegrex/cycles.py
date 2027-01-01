"""Cycles of each function of a listing (psp-objdump -d -M gpr-names=32), without the misses of the caches.

One instruction per cycle, in order. The figures and the rules are fitted to what cyclemap.py measured on a PSP: they give almost
all of its sequences to the cycle. A few figures were not measured (svl.q, svr.q, the branch after vcmp), or are those of a close
relative. In the VFPU: a long instruction is a series of parts, and the last number of its result comes first; nothing is written
before what precedes; three parts wait before it at most; sv and mfv hold the processor.
Not explained: one cycle more for sv just after lv, and for sv.q of what vadd.q gives when another sv.q precedes.
With branches, the longest path without a loop.  cycles.py DIS... """
import re,sys
SFX=r'\.[sptq]$'
N={'s':1,'p':2,'t':3,'q':4}
def parts(op):
    """An instruction of the VFPU is one or more parts: how many, the cycles from one to the next, and from each to its result."""
    if op.startswith('vpfx') or op=='vnop': return 1,1,0
    if op=='vsync': return 1,4,0
    if op=='vflush': return 1,5,0
    b=re.sub(SFX,'',op); n=N[op[-1]] if re.search(SFX,op) else 1
    if b in('lv','lvl','lvr','mtv','mtvc'): return 1,1,3
    if b=='vdiv': return n,14,17
    if b in('vrndi','vrndf1','vrndf2'): return n,3,5
    if b=='vmmul': return n*n,1,7
    if b in('vmmov','vmidt','vmzero','vmone'): return n,1,3
    if b=='vmscl': return n,1,5
    if re.fullmatch(r'vh?tfm[234]|vqmul',b): return n,1,7
    if b=='vcrsp': return 3,1,7
    if b=='vrot': return 2,1,7
    if b in('vrcp','vrsq','vsin','vcos','vexp2','vlog2','vsqrt','vasin','vnrcp','vnsin','vrexp2'): return n,1,7
    if b in('vdot','vhdp','vfad','vavg','vdet'): return 1,1,7
    if re.fullmatch(r'vadd|vsub|vmul|vscl|vcmov[tf]|vmin|vmax|vscmp|vsgn|vsge|vslt|vocp|vsocp|vcrs|vbfy[12]|vsrt[1-4]|vf2h|vh2f|vf2i[nzud]|vi2f|vlgb|vsb[nz]|vwbn|v[fi]im',b): return 1,1,5
    if re.fullmatch(r'vmov|vabs|vneg|vidt|vzero|vone|vcst|vsat[01]|vcmp|vi2u?[cs]|vu?[sc]2i|vt\d+',b): return 1,1,3
    raise SystemExit('unknown: '+op)
def vfpu(op):
    """pitch, latency of the whole result"""
    n,step,lat=parts(op); return n*step,(n-1)*step+lat
def columns(r):
    """The numbers of a register, by columns; [] if it is not one of the VFPU"""
    m=re.fullmatch(r'([SCRME])(\d)(\d)(\d)(?:\.([sptq]))?',r)
    if not m: return []
    k,b,c,l=m[1],int(m[2]),int(m[3]),int(m[4]); n=N[m[5] or 's']; at=lambda x,y:('v',b,x%4,y%4)
    if k=='S': return [[at(c,l)]]
    if k=='C': return [[at(c,l+i) for i in range(n)]]
    if k=='R': return [[at(c+i,l) for i in range(n)]]
    if k=='M': return [[at(c+i,l+j) for j in range(n)] for i in range(n)]
    return [[at(c+j,l+i) for j in range(n)] for i in range(n)]
def vregs(r): return {x for c in columns(r) for x in c}
def sources(op,args):
    """Each number that the instruction reads, and the part that needs it first."""
    b=re.sub(SFX,'',op); w=[] if b in('vcmp','mfv') or op[:2]=='sv' else [0]
    if b=='mtv': return []
    A=[a for i,a in enumerate(args) if i not in w or b.startswith('vcmov')]
    if b=='vscl' and columns(A[-1]): # its number is waited for as if it were the whole column
        x=columns(A[-1])[0][0]; return [(y,0) for y in vregs(A[0])]+[(('v',x[1],x[2],i),0) for i in range(N[op[-1]])]
    if re.match('vh?tfm',b): # a part for each column
        C=columns(A[0]); return [(x,len(C)-1-i) for i,c in enumerate(C) for x in c]+[(x,0) for x in vregs(A[1])]
    return [(x,0) for a in A for x in vregs(a)]
def results(op,r):
    """Each number that the instruction writes, and its part: the last number comes first."""
    C=columns(r); n=parts(op)[0]
    if op.startswith('vrot'): return [(x,1-i if i<2 else 0) for i,x in enumerate(C[0])]
    if len(C)>1:  # a part is a column, but vmmul goes row by row, one number at a time
        return [(x,n-1-(c if n==len(C) else l*len(C)+c)) for c,col in enumerate(C) for l,x in enumerate(col)]
    flat=[x for c in C for x in c]
    return [(x,len(flat)-1-i if n>1 else 0) for i,x in enumerate(flat)]
def regs(o):
    o=o.strip(); m=re.search(r'\((\w+)\)',o)
    if m: return {m[1]}-{'zero'}
    if re.match(r'[SCRME]\d\d\d',o): return vregs(o)
    if re.fullmatch(r'\$f\d+|[astvk][0-9]|sp|ra|at|gp|fp|s8',o): return {o}
    return set()
ISV=re.compile(r'(v\w+(\.[sptq])?|lv[lr]?\.\w|sv[lr]?\.\w|m[tf]vc?|bv[tf]l?)$')
def split(op,args):
    """registers read, written"""
    A=[regs(a) for a in args]; every=set().union(*A) if A else set(); b=re.sub(SFX,'',op)
    if op.startswith(('sv','sw','sb','sh')) and op not in('sltu','slt'): return every,set()
    if op in('mtv','mtc1'): return A[0],A[1]
    if op in('mfv','mfc1'): return A[1],A[0]
    if b in('vcmp',): return every,{'cc'}
    if op in HILO: return every|({'hilo'} if op[1] in'as' else set()),{'hilo'}
    if op in('mflo','mfhi'): return {'hilo'},every
    if op.startswith('c.'): return every,{'fcc'}
    if op.startswith('bv'): return {'cc'},set()
    if op.startswith('bc1'): return {'fcc'},set()
    if op[0]in'bj' and op!='bitrev': return every,set()
    if op=='nop' or op.startswith('vpfx') or op in('vnop','vsync','vflush'): return set(),set()
    r=set().union(*A[1:]) if len(A)>1 else set()
    if op in('ins','movz','movn') or b.startswith('vcmov'): r=r|A[0]
    if b.startswith('vcmov'): r=r|{'cc'}
    return r,A[0]
FPU={**dict.fromkeys('add.s sub.s mul.s mov.s neg.s abs.s cvt.s.w cvt.w.s trunc.w.s round.w.s ceil.w.s floor.w.s'.split(),(1,5)),'div.s':(30,31),'sqrt.s':(29,30)}
HILO={'mult':3,'multu':3,'madd':3,'maddu':3,'msub':3,'msubu':3,'div':34,'divu':34} # for a small rt, and a dividend of more than 16 bits
def span(op,args,old):
    """(lowest, highest) value, as a signed number, of what an instruction writes, if it says it by itself; old: that of the registers"""
    a=args[-1] if args else ''; imm=lambda x:int(x,0); known=lambda x:(0,0) if x=='zero' else old.get(x)
    if op in LOADED: return LOADED[op]
    if op=='li': v=imm(a)&0xffffffff; return (v-(v>>31<<32),)*2
    if op=='lui': v=(imm(a)&0xffff)<<16; return (v-(v>>31<<32),)*2
    if op=='move': return known(a)
    if op in('addiu','addi','ori') and known(args[1]) and known(args[1])[0]==known(args[1])[1]:
        v=known(args[1])[0]; v=v+imm(a) if op!='ori' else v|imm(a)&0xffff; return v,v
    if op=='andi': return 0,imm(a)&0xffff
    if op=='ext' and imm(a)<32: return 0,(1<<imm(a))-1
    if op in('seb','seh'): return LOADED['lb' if op=='seb' else 'lh']
    if op in('slt','sltu','slti','sltiu'): return 0,1
    if op=='srl' and 0<imm(a)<32: return 0,(1<<32-imm(a))-1
def bytes_of(what,signed):
    """How many bytes a multiplication looks at, from 1 to 4; 1 if nobody knows the number, so that the time is never too long"""
    if not what: return 1
    low,high=what if signed or what[0]>=0 else (0,0xffffffff) if what[1]>=0 else (what[0]&0xffffffff,what[1]&0xffffffff)
    n=max(abs(low),abs(high)); return 1+(n>0xff)+(n>0xffff)+(n>0xffffff)
LOADED={'lbu':(0,0xff),'lb':(-0x80,0x7f),'lhu':(0,0xffff),'lh':(-0x8000,0x7fff)}
class State:
    def __init__(s): s.next=0; s.ready={}; s.vnext=0; s.vback=0; s.vissue=0; s.vheld=[]; s.vlast=[-9]*3; s.fdiv=0; s.store=-9; s.madd=0; s.written={}; s.span={}; s.divide=0
    def copy(s): t=State(); t.__dict__.update(s.__dict__); t.ready=dict(s.ready); t.vlast=list(s.vlast); t.written=dict(s.written); t.span=dict(s.span); return t
    def step(s,op,args):
        r,w=split(op,args); t=s.next; R=s.ready
        if ISV.match(op) and not op.startswith('bv'):
            for x in r:
                if isinstance(x,str) and x!='cc': t=max(t,R.get(x,0)) # an address, mtv: read by the processor
            if op[0]!='m' and '(' in (args[-1] if args else ''): t=max(t,s.store+3)
            # vdiv and vrnd stop all that is behind them, even the empty places, of which each part that starts removes one.
            gap=max(0,min(3,t-s.vheld[0]-1)-sum(x>t+2 for x in s.vheld[1:])) if s.vheld else 0
            t=max(t,s.vissue,s.vlast[-3]-3)                      # three parts wait before the VFPU, no more
            e=max([t+6,s.vnext+gap]+[R.get(x,0)-i for x,i in sources(op,args)]+[R.get(x,0) for x in r if x=='cc'])
            if op.startswith('sv') or op in('mfv','mfvc'):
                sv=op.startswith('sv')
                s.next=e-1 if sv else e; s.vissue=s.next; s.vnext=e+1; s.vheld=[]; s.vlast=s.vlast[1:]+[e]
                if sv: s.store=e-2
                for x in w: R[x]=s.next+2
                return
            b=re.sub(SFX,'',op); n,step,lat=parts(op); cc='cc' in w
            if lat and not cc: e=max(e,s.vback+1-(lat-step+1)); s.vback=e+(n-1)*step+lat
            s.vnext=e+n*step; s.vheld=[t]+[e+i*step for i in range(1,n)] if step>1 and b[:2]!='vs' and b!='vflush' else []; s.vissue=t
            for i in range(n): s.vissue=max(s.vissue,s.vlast[-3]-3)+1; s.vlast=s.vlast[1:]+[e+i*step]
            if cc: R['cc']=e+1
            elif w:
                for x,i in results(op,args[-1 if b[:3]=='mtv' else 0]): R[x]=e+i*step+lat
            s.next=t+1; return
        if op.startswith('bv'): t=max(t,R.get('cc',-9)+1)        # seven instructions after vcmp
        else: t=max([t]+[R.get(x,0) for x in r])
        lat=1
        if op[:4] in('mult','madd','msub'):                       # only the size of rt counts
            n=bytes_of((0,0) if args[-1]=='zero' else s.span.get(args[-1]),op[-1]!='u')
            if op[:4]!='mult': t=max(t,s.madd); s.madd=t+min(3+n,6)
        if op in FPU:
            p,lat=FPU[op]; t=max(t,s.fdiv)                                       # which holds the whole FPU
        elif op in('lw','lh','lhu','lb','lbu','lwc1','mtc1','mfc1'): lat=3
        elif op.startswith('c.'): lat=1
        elif op[:3]=='div':
            n=s.span.get(args[-2]); lat=18 if n and n[0]>=0 and n[1]<=(0x7fff if op=='div' else 0xffff) else 34
        elif op in HILO: lat=2+n
        elif not re.fullmatch(r'nop|mf(?:hi|lo)|move|lui|li|addiu?|addu|subu|and|andi|x?ori?|nor|s[lr][la]v?|sltu?|sltiu?|ins|ext|mov[zn]|max|min|se[bh]|cl[zo]|bitrev|wsb[hw]|rotrv?|s[wbh]|swc1|j|jr|b\w*',op): raise SystemExit('unknown: '+op)
        F=[x for x in w if x.startswith('$f')]
        for x in F: t=max(t,s.written.get(x,0))                   # written after five cycles at least, even if mtc1 gives it after three
        if '(' in args[-1] if args else False: t=max(t,s.store+3)     # a load or a store just after a store
        if op in('sw','sh','sb','swc1'): s.store=t
        if op=='mfhi': t=max(t,s.divide)                          # the remainder comes one cycle after the quotient
        if op in HILO: s.divide=t+lat+1 if op[:3]=='div' else 0
        for x in w: R[x]=t+lat
        if w and not F and op not in HILO:
            n=span(op,args,s.span)
            for x in w:
                if n: s.span[x]=n
                else: s.span.pop(x,None)
        for x in F: s.written[x]=t+max(5,lat)
        if op in FPU and FPU[op][0]>1: s.fdiv=t+FPU[op][0]
        s.next=t+1
def read(f):
    F={};n=None
    for l in open(f):
        m=re.match(r'([0-9a-f]+) <([\w.$]+)>:',l)
        if m: n=m[2]; F[n]=[]; continue
        m=re.match(r'\s+([0-9a-f]+):\s+[0-9a-f]{8}\s+(\S+)\s*(.*)',l)
        if m and n: F[n].append((int(m[1],16),m[2],re.sub(r'\s*<.*','',m[3])))
    return F
def paths(code):
    at={a:i for i,(a,_,_) in enumerate(code)}; done=[]
    def go(i,s,seen):
        while True:
            a,op,ar=code[i]; args=ar.split(',') if ar else []
            jump=op in('j','jr','b') ; br=op[0]=='b' and op!='b' and op!='bitrev'
            s.step(op,args)
            if not(jump or br): i+=1; continue
            if i in seen: return
            seen=seen|{i}; _,o2,a2=code[i+1]; A2=a2.split(',') if a2 else []
            if br:
                n=s.copy()
                if op.endswith('l') and op!='bal': n.next+=1     # the delay slot is dropped
                else: n.step(o2,A2)
                go(i+2,n,seen)
            s.step(o2,A2)
            if op=='jr': done.append(s.next+1); return
            s.next+=2 if br or op=='b' else 1
            i=at[int(args[-1],16)]
    go(0,State(),frozenset()); return done
if __name__=='__main__':
    O=[read(f) for f in sys.argv[1:]]; names=[re.sub(r'.*/|\.dis','',f) for f in sys.argv[1:]]
    print('%-24s'%'cycles',*['%6s'%n for n in names]); tot=[0]*len(O)
    for n in O[0]:
        r=[max(paths(o[n])) for o in O]; tot=[a+b for a,b in zip(tot,r)]; print('%-24s'%n,*['%6d'%x for x in r])
    print('%-24s'%'total',*['%6d'%x for x in tot])
