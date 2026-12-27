"""Random programs on scalars, pairs, quads and matrices. Usage: gen.py SEED > file.cc"""
import random,sys
R=random.Random(int(sys.argv[1])); c=R.choice
o=[]; w=o.append
w('#include "t.h"\n#include "v.h"\n#define SH2 __builtin_shuffle\nstatic volatile int opaque = 0;')
N=c([6,14,24]); K={'float':'s','P':'p','Q':'q','M':'m'}; funcs=[]
MEM=int(sys.argv[1])>=1000
if MEM: w('''struct __attribute__((packed)) U { char c; Q q; P p; float f; }; struct T { int i; P p; float f; Q q; M m; };
static Q gq[8]; static M gm[4]; static P gp[8]; static float gf[32]; static U gu[3]; static T gt[3];
static inline int ix (float s, int n) { return (int) s & (n - 1); }''')
MR={'s':['gf[ix(%s,32)]','gt[ix(%s,2)].f','gu[1].f','gq[ix(%s,8)][ix(%s,4)]','gm[1][ix(%s,16)]'],'p':['gp[ix(%s,8)]','gt[ix(%s,2)].p','gu[2].p'],'q':['gq[ix(%s,8)]','gt[ix(%s,2)].q','gu[1].q','gu[ix(%s,2)].q'],'m':['gm[ix(%s,4)]','gt[ix(%s,2)].m']}
def mem(v,q):
    t=c(MR[q])
    while '%s' in t: t=t.replace('%s',c(v['s']) if v['s'] else '3.f',1)
    return t
def lit(): return '%d'%R.randint(-9,9)
def expr(v,t,sc):
    x=lambda k:c(v[k]) if v[k] else {'s':'1.f','p':'(P){1,2}','q':'(Q){1,2,3,4}'}[k]
    i=lambda n:R.randrange(n)
    if MEM and R.random()<.15: return mem(v,t)
    m=v['m']
    if t=='s':
        e=['sms(%s+%s)'%(x('s'),x('s')),'sms(%s*%s)'%(x('s'),x('s')),'sms(%s-%s)'%(x('s'),x('s')),'-%s'%x('s'),
           'sms(dotq(%s,%s))'%(x('q'),x('q')),'sms(dott(%s,%s))'%(x('q'),x('q')),'sms(dotp(%s,%s))'%(x('p'),x('p')),'sms(hdpq(%s,%s))'%(x('q'),x('q')),
           '%s[%d]'%(x('q'),i(4)),'%s[%d]'%(x('p'),i(2)),'sms(fadq(%s))'%x('q'),'sms(fadp(%s))'%x('p'),
           '(%s<%s?%s:%s)'%(x('s'),x('s'),x('s'),x('s')),'(%s==%s?%s:%s)'%(x('s'),x('s'),x('s'),lit()+'.f'),'__builtin_fabsf(%s)'%x('s'),lit()+'.f',
           '(float)((int)%s%s3)'%(x('s'),c('+&|'))]
        if m: e+=['%s[%d]'%(c(m),i(16))]*2
        return c(e)
    if t in 'pq':
        n=2 if t=='p' else 4; T=t.upper(); a,b,d=x(t),x(t),x(t); I=T+'I'
        e=['sm%s(%s%s%s)'%(t,a,op,b) for op in '+-*']+['-'+a,'(%s%s%s?%s:%s)'%(a,c(['<','>','<=','>=','==','!=']),b,b,d),
           '((%s<%s&%s>%s)?%s:%s)'%(a,b,b,d,a,d),
           'sm%s(%s*%s)'%(t,a,x('s')),'(%s){%s}'%(T,','.join(c([x('s'),lit()]) for _ in range(n))),'(%s){%s}'%(T,','.join([lit() for _ in range(n)])),
           '(%s){%s}'%(T,','.join([x('s')]*n)),'(%s){%s}'%(T,','.join(c('0123') for _ in range(n))),
           'SH2(%s,(%s){%s})'%(a,I,','.join(str(i(n)) for _ in range(n))),'SH2(%s,%s,(%s){%s})'%(a,b,I,','.join(str(i(2*n)) for _ in range(n))),
           '__builtin_convertvector(__builtin_convertvector(%s,%s),%s)'%(a,I,T)]
        if t=='q':
            e+=['sm%s(crs(%s,%s))'%(t,a,b),'smq(qmul(%s,%s))'%(a,b)]
            if m: e+=['smq(tfm4(%s,%s))'%(c(m),a),'smq(htfm4(%s,%s))'%(c(m),a),'smq(tfm4(trn(%s),%s))'%(c(m),a),'getc4(%s,%d)'%(c(m),i(4)),'getr4(%s,%d)'%(c(m),i(4))]*2
        return c(e)
    if not m: return 'mset4(%s,%s,%s,%s)'%tuple(x('q') for _ in range(4))
    a,b=c(m),c(m)
    return c(['smm(mmul(%s,%s))'%(a,b),'smm(mmul(trn(%s),%s))'%(a,b),'smm(mmul(%s,trn(%s)))'%(a,b),'smm(mmul(trn(%s),trn(%s)))'%(a,b),
      'trn(%s)'%a,'smm(%s+%s)'%(a,b),'smm(%s-%s)'%(a,b),'smm(%s*%s)'%(a,b),'-%s'%a,'smm(mscl(%s,%s))'%(a,x('s')),'smm(%s*%s)'%(a,x('s')),
      'mset4(%s,%s,%s,%s)'%tuple(x('q') for _ in range(4)),'setc4(%s,%s,%d)'%(a,x('q'),i(4)),'setr4(%s,%s,%d)'%(a,x('q'),i(4)),
      'smm((M){1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1})','(M){}'])
def func(k):
    t=[c(['float','P','Q','Q','M']) for _ in range(R.randint(1,9))]; r=c(['float','P','Q','M'])
    v={k2:[] for k2 in 'spqm'}
    for j,a in enumerate(t): v[K[a]].append('a%d'%j)
    w('NI %s f%d (%s)\n{'%(r,k,', '.join('%s a%d'%(a,j) for j,a in enumerate(t))))
    n=0
    def stmt(ind,depth):
        nonlocal n
        z=R.random()
        if z<.1 and depth<2:
            keep={q:list(l) for q,l in v.items()}
            w(ind+c(['if (opaque + %d < %d) {'%(i(4),i(4)),'for (int i%d = opaque; i%d < %d; i%d++) {'%(n,n,R.randint(1,3),n)])); n+=1
            for _ in range(R.randint(1,4)): stmt(ind+'  ',depth+1)
            for q in v: v[q][:]=keep[q]
            w(ind+'}'); return
        if MEM and .22<z<.34:
            q=c('spqm'); w(ind+'%s = %s;'%(mem(v,q),expr(v,q,0))); return
        if z<.22 and funcs:
            k2,r2,t2=c(funcs); args=','.join(expr(v,K[a],0) for a in t2); e='f%d(%s)'%(k2,args); ty=r2
        elif z<.4 and any(v.values()):
            q=c([q for q in v if v[q]]); w(ind+'%s = %s;'%(c(v[q]),expr(v,q,0))); return
        else: ty=c(['float','P','Q','Q','M']); e=expr(v,K[ty],0)
        w(ind+'%s x%d = %s;'%(ty,n,e)); v[K[ty]].append('x%d'%n); n+=1
    i=R.randrange
    for _ in range(N): stmt('  ',0)
    e=[]
    for q,l in v.items(): # everything stays alive to the end
        for a in l:
            if q=='s': e.append('  s += %s; s = sms(s);'%a)
            elif q=='p': e.append('  s += dotp(%s,(P){1,2}); s = sms(s);'%a)
            elif q=='q': e.append('  s += dotq(%s,(Q){1,2,1,3}); s = sms(s);'%a)
            else: e.append('  s += dotq(tfm4(%s,(Q){1,2,1,1}),(Q){1,2,1,3}); s = sms(s);'%a)
    R.shuffle(e); w('  float s = 0;'); o.extend(e)
    w('  %s r = %s;'%(r,expr(v,K[r],0)))
    w('  return %s;\n}'%({'float':'sms(r + s)','P':'smp(r + (P){s,s})','Q':'smq(r + (Q){s,s,s,s})','M':'smm(setc4(r,(Q){s,1,2,3},1))'}[r]))
    funcs.append((k,r,t))
for k in range(6): func(k)
w('int main ()\n{')
for k,r,t in funcs:
    w('  { %s r = f%d (%s) ; words ("f%d", &r, sizeof r / 4); }'%(r,k,', '.join(
      lit()+'.f' if a=='float' else '(%s){%s}'%(a,','.join(lit() for _ in range({'P':2,'Q':4,'M':16}[a]))) for a in t),k))
MEM and w('  words("gq",gq,32); words("gm",gm,64); words("gp",gp,16); words("gf",gf,32); for (int i = 0; i < 3; i++) { Q q = gu[i].q; P p = gu[i].p; float f = gu[i].f; words("u",&q,4); words("u",&p,2); words("u",&f,1); q = gt[i].q; M m = gt[i].m; words("t",&q,4); words("t",&m,16); }')
w('  return 0;\n}'); print('\n'.join(o))
