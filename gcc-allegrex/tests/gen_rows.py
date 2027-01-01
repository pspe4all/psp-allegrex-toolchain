"""Random programs on rows of matrices and on bit fields. Usage: gen_rows.py SEED > file.cc"""
import random,sys
R=random.Random(int(sys.argv[1])); c=R.choice; i=R.randrange
o=[]; w=o.append
w('''#include "t.h"
#include "v.h"
typedef unsigned u;
static volatile int opaque = 0;
static Q gq[16]; static M gm[4]; static float gf[16]; static u gu[16]; static unsigned char gb[16];
NI void other (void) { opaque = opaque; }''')
def lit(): return R.randint(-9,9)
class Func:
    def __init__(self,k):
        self.k=k; self.n=0; self.b=[]
        self.t=[c(['Q','Q','Q','Q','M','float','u','u']) for _ in range(R.randint(3,9))]
        self.v={'Q':[],'M':[],'float':[],'u':[]}
        for j,t in enumerate(self.t): self.v[t].append('a%d'%j)
        for t in self.v:
            if not self.v[t]: self.new(t,{'Q':'gq[%d]'%i(16),'M':'gm[%d]'%i(4),'float':'gf[%d]'%i(16),'u':'gu[%d]'%i(16)}[t],'')
    def x(self,t): return c(self.v[t])
    def new(self,t,e,ind):
        x='x%d'%self.n; self.n+=1; self.b.append('  '+ind+'%s %s = %s;'%(t,x,e)); self.v[t].append(x); return x
    def line(self,s,ind): self.b.append('  '+ind+s)
    def row(self):  # a vector that is likely to be a row
        z=R.random()
        if z<.45: return 'getr4 (%s,%d)'%(self.x('M'),i(4))
        l=i(4)
        if z<.6: m=self.x('M'); p=[0,1,2,3]; R.random()<.4 and R.shuffle(p); return '(Q){%s}'%','.join('%s[%d]'%(m,4*q+l) for q in p)
        s=[self.x('Q') for _ in range(4)]
        e=['%s[%d]'%(q,l) for q in s]
        if R.random()<.3: e[i(4)]=c(['0','1','%d'%lit(),self.x('float'),'%s[%d]'%(self.x('Q'),i(4))])
        return '(Q){%s}'%','.join(e)
    def quad(self):
        q=lambda:self.row() if R.random()<.35 else self.x('Q')
        a,b,d=q(),q(),q()
        return c(['smq (%s + %s)'%(a,b),'smq (%s - %s)'%(a,b),'smq (%s * %s)'%(a,b),'smq (%s * %s)'%(a,self.x('float')),'-%s'%a,
          'smq ((%s + %s) * %s)'%(a,b,d),'(%s < %s ? %s : %s)'%(self.x('Q'),a,b,self.x('Q')),'__builtin_shuffle (%s, (QI){%d,%d,%d,%d})'%(a,i(4),i(4),i(4),i(4)),
          '__builtin_shuffle (%s, %s, (QI){%d,%d,%d,%d})'%(a,b,i(8),i(8),i(8),i(8)),'smq (crs (%s, %s))'%(a,b),'smq (qmul (%s, %s))'%(a,b),
          'smq (tfm4 (%s, %s))'%(self.x('M'),a),'smq (htfm4 (%s, %s))'%(self.x('M'),a),'smq (tfm4 (trn (%s), %s))'%(self.x('M'),a),
          'getc4 (%s, %d)'%(self.x('M'),i(4)),'gq[%d]'%i(16),a,a,'(Q){}','(Q){1,1,1,1}'])
    def field(self,depth=0):
        """fields that share no bit, or almost"""
        cuts=sorted(R.sample(range(33),R.randint(2,5))); e=[]; src=[self.x('u') for _ in range(R.randint(1,4))]
        for lo,hi in zip(cuts,cuts[1:]):
            n=hi-lo; m=(1<<n)-1; s=c(src)
            if R.random()<.1: s='gb[%d]'%i(16)
            k=i(33-n) if R.random()<.5 else lo if R.random()<.5 else 0
            if R.random()<.05: m|=m<<1
            z=R.random()
            if z<.1: e.append('%#xu'%((i(1<<32)&m)<<lo&0xffffffff)); continue
            if hi==32 and R.random()<.5: e.append('((%s >> %d) << %d)'%(s,k,lo) if R.random()<.5 else '(%s << %d)'%(s,lo) if lo else s); continue
            if lo==0 and k+n==32: e.append('%s >> %d'%(s,k) if k else s); continue
            if k==lo and R.random()<.5: e.append('(%s & %#xu)'%(s,m<<lo&0xffffffff)); continue
            e.append(c(['((%s >> %d & %#xu) << %d)','((%s >> %d << %d) & %#xu)'])%((s,k,m,lo)) if 0 else '((%s >> %d & %#xu) << %d)'%(s,k,m,lo) if R.random()<.5 else '(((%s >> %d) << %d) & %#xu)'%(s,k,lo,m<<lo&0xffffffff))
        R.shuffle(e)
        op=c(['|','|','|','+','^']); r=e[0]
        for y in e[1:]: r='(%s %s %s)'%((r,op,y) if R.random()<.6 else (y,op,r))
        return r
    def stmt(self,ind,depth):
        z=R.random()
        if z<.08 and depth<2:
            keep={t:list(l) for t,l in self.v.items()}
            v='i%d'%self.n; self.n+=1
            self.line(c(['if (opaque + %d < %d) {'%(i(4),i(4)),'for (int %s = opaque; %s < %d; %s++) {'%(v,v,R.randint(1,3),v)]),ind)
            for _ in range(R.randint(1,5)): self.stmt(ind+'  ',depth+1)
            self.v=keep; self.line('}',ind); return
        if z<.11: self.line('other ();',ind); return
        if z<.17: # a transposition through memory
            p=4*i(4); q=4*i(4); n=self.n; self.n+=1; perm=[0,1,2,3]; R.random()<.3 and R.shuffle(perm)
            self.line('{ Q '+', '.join('t%d_%d = gq[%d]'%(n,j,p+j) for j in range(4))+';',ind)
            for j in range(4): self.line('  gq[%d] = (Q){%s};'%(q+j,','.join('t%d_%d[%d]'%(n,l,perm[j]) for l in range(4))),ind)
            self.line('}',ind); return
        if z<.22: # the same with shuffles
            q=[self.x('Q') for _ in range(4)]; s='__builtin_shuffle (%s, %s, (QI){%s})'
            a=self.new('Q',s%(q[0],q[2],'0,4,1,5'),ind); b=self.new('Q',s%(q[1],q[3],'0,4,1,5'),ind); d=self.new('Q',s%(q[0],q[2],'2,6,3,7'),ind); e=self.new('Q',s%(q[1],q[3],'2,6,3,7'),ind)
            for y,x in ((a,b),(d,e)):
                for m in ('0,4,1,5','2,6,3,7'): self.new('Q',s%(y,x,m),ind)
            return
        if z<.34: # rows set, some or all
            m=self.x('M') if R.random()<.7 else '(M){}'; rows=[0,1,2,3]; R.shuffle(rows)
            for j in rows[:c([1,2,4,4])]: m=self.new('M','setr4 (%s, %s, %d)'%(m,self.quad() if R.random()<.7 else self.x('Q'),j),ind)
            return
        if z<.38: self.new('M','mset4 (%s, %s, %s, %s)'%tuple(self.x('Q') for _ in range(4)),ind); return
        if z<.42: self.new('M',c(['smm (mmul (%s, %s))','smm (mmul (trn (%s), %s))','setc4 (%s, getc4 (%s, 2), 1)'])%(self.x('M'),self.x('M')),ind); return
        if z<.47: self.line('gq[%d] = %s;'%(i(16),self.row()),ind); return
        if z<.52: self.line(c(['gm[%d] = %s;'%(i(4),self.x('M')),'gf[%d] = %s[%d];'%(i(16),self.x('Q'),i(4)),'gu[%d] = %s;'%(i(16),self.field())]),ind); return
        if z<.60: self.new('float','sms (%s)'%c(['dotq (%s, %s)'%(self.row(),self.x('Q')),'dott (%s, %s)'%(self.x('Q'),self.row()),'hdpq (%s, %s)'%(self.row(),self.row()),'fadq (%s)'%self.row(),'(%s)[%d]'%(self.row(),i(4))]),ind); return
        if z<.72: self.new('u',self.field(),ind); return
        if z<.80:
            t=c(['Q','Q','u','M']); self.line('%s = %s;'%(self.x(t),{'Q':self.quad,'u':self.field,'M':lambda:'setr4 (%s, %s, %d)'%(self.x('M'),self.quad(),i(4))}[t]()),ind); return
        self.new('Q',self.quad() if R.random()<.7 else self.row(),ind)
    def out(self):
        for _ in range(c([5,12,25])): self.stmt('',0)
        w('NI Q f%d (%s)\n{'%(self.k,', '.join('%s a%d'%(t,j) for j,t in enumerate(self.t)))); o.extend(self.b)
        live=[(t,x) for t,l in self.v.items() for x in l]; R.shuffle(live)
        w('  float s = 0; u h = 0;')
        for t,x in live[:c([4,8,40])]:
            w({'Q':'  s += dotq (%s, (Q){1,2,1,3}); s = sms (s);','M':'  s += dotq (tfm4 (%s, (Q){1,2,1,1}), (Q){1,2,1,3}); s = sms (s);','float':'  s = sms (s + %s);','u':'  h = h * 31 + %s;'}[t]%x)
        w('  gu[%d] = h; Q r = %s; return smq (r + (Q){s,s,s,s});\n}'%(i(16),self.x('Q')))
F=[Func(k) for k in range(6)]
for f in F: f.out()
w('int main ()\n{\n  for (int i = 0; i < 64; i++) { ((float *) gq)[i] = (float) ((i * 7 + 3) % 19 - 9); ((float *) gm)[i] = (float) ((i * 5 + 1) % 17 - 8); }')
w('  for (int i = 0; i < 16; i++) { gf[i] = (float) (i - 7); gu[i] = i * 0x9e3779b9u; gb[i] = (unsigned char) (i * 77 + 5); }')
for f in F:
    w('  { Q r = f%d (%s); words ("f%d", &r, 4); }'%(f.k,', '.join({'Q':lambda:'(Q){%s}'%','.join(str(lit()) for _ in range(4)),'M':lambda:'(M){%s}'%','.join(str(lit()) for _ in range(16)),'float':lambda:'%d.f'%lit(),'u':lambda:'%#xu'%i(1<<32)}[t]() for t in f.t),f.k))
w('  words ("gq", gq, 64); words ("gm", gm, 64); words ("gf", gf, 16); words ("gu", gu, 16);\n  return 0;\n}'); print('\n'.join(o))
