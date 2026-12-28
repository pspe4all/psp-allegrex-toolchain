"""Random programs on the lanes of vectors: signs, constants, triplets, columns, comparisons. Usage: gen_lanes.py SEED > file.cc"""
import random,sys
R=random.Random(int(sys.argv[1])); c=R.choice; i=R.randrange
o=[]; w=o.append
w('''#include "t.h"
#include "v.h"
static volatile int opaque = 0;
static Q gq[16], gn[8]; static M gm[4]; static float gf[32];
NI void other (void) { opaque = opaque; }''')
CONST=['0','0','0','1','-1','2','-2','3','4','-7']
class Func:
    """Q, M and float hold small whole numbers; N holds any bits, which only change place and sign."""
    def __init__(self,k):
        self.k=k; self.n=0; self.b=[]
        self.t=[c(['Q','Q','Q','N','M','float']) for _ in range(R.randint(2,7))]
        self.v={'Q':[],'N':[],'M':[],'float':[]}
        for j,t in enumerate(self.t): self.v[t].append('a%d'%j)
        for t in self.v:
            if not self.v[t]: self.new(t,{'Q':'gq[%d]'%i(16),'N':'gn[%d]'%i(8),'M':'gm[%d]'%i(4),'float':'gf[%d]'%i(32)}[t],'')
    def x(self,t): return c(self.v[t][-6:]) if R.random()<.7 else c(self.v[t])
    def new(self,t,e,ind):
        x='x%d'%self.n; self.n+=1; self.b.append('  '+ind+'%s %s = %s;'%({'N':'Q'}.get(t,t),x,e)); self.v[t].append(x); return x
    def line(self,s,ind): self.b.append('  '+ind+s)
    def sign(self,e):
        z=R.random()
        return '-'+e if z<.33 else '__builtin_fabsf (%s)'%e if z<.4 else '-__builtin_fabsf (%s)'%e if z<.45 else e
    def build(self,t='Q'):
        base=self.x(t); other=self.x(t); m=self.x('M') if t=='Q' else None; col=4*i(4); same=R.random()<.4; e=[]
        for l in range(4):
            z=R.random()
            if z<.6: x='%s[%d]'%(base,l if same else i(4))
            elif z<.7: x='%s[%d]'%(other,i(4))
            elif z<.76 and m: x='%s[%d]'%(m,col+i(4))
            elif z<.9: e.append(c(CONST) if t=='Q' else c(CONST+['-0.0f','.5f','-1/3.f','1/6.f','.1f'])); continue
            else: x=self.x('float') if t=='Q' else 'gf[%d]'%i(32)
            e.append(self.sign(x))
        return '(Q){%s}'%', '.join(e)
    def load3(self):
        p=i(29); return '(Q){gf[%d], gf[%d], gf[%d], %s}'%(p,p+1,p+2,c(['0','0','1']))
    def quad(self):
        q=lambda:(self.build() if R.random()<.5 else self.load3()) if R.random()<.4 else self.x('Q')
        a,b=q(),q()
        return c(['smq (%s + %s)'%(a,b),'smq (%s - %s)'%(a,b),'smq (%s * %s)'%(a,b),'smq (%s * %s)'%(a,self.x('float')),'-%s'%a,self.build(),self.build(),self.build(),self.load3(),
          '__builtin_shuffle (%s, (QI){%d,%d,%d,%d})'%(a,i(4),i(4),i(4),i(4)),'__builtin_shuffle (%s, %s, (QI){%d,%d,%d,%d})'%(a,b,i(8),i(8),i(8),i(8)),
          '__builtin_shuffle (%s, %s, (QI){%s})'%(a,b,c(['0,1,2,7','4,1,2,3','0,1,6,7','4,5,2,3','0,5,6,7','2,3,4,5'])),
          'smq (crs (%s, %s))'%(a,b),'smq (qmul (%s, %s))'%(a,b),'smq (tfm4 (%s, %s))'%(self.x('M'),a),'smq (tfm4 (trn (%s), %s))'%(self.x('M'),a),'getc4 (%s, %d)'%(self.x('M'),i(4))])
    def number(self):
        return 'sms (%s)'%c(['dott (%s, %s)'%(self.load3(),self.load3()),'dott (%s, %s)'%(self.x('Q'),self.build()),'dotq (%s, %s)'%(self.x('Q'),self.x('Q')),'fadq (%s)'%self.build(),'hdpq (%s, %s)'%(self.load3(),self.x('Q')),'%s[%d]'%(self.x('Q'),i(4)),'%s'%self.sign(self.x('float'))])
    def test(self):
        a=c(['dott (%s, %s)','dotq (%s, %s)'])%(self.x('Q'),self.x('Q')); b=c(['0','0','0','1','-3',self.x('float'),'fadq (%s)'%self.x('Q')])
        if R.random()<.2: a='-'+a
        s='%s %s %s'%(a,c(['==','!=','<','<=','>','>=']),b); return '!(%s)'%s if R.random()<.2 else s
    def stmt(self,ind,depth):
        z=R.random()
        if z<.12 and depth<2:
            keep={t:list(l) for t,l in self.v.items()}
            if R.random()<.6: self.line('if (%s) {'%self.test(),ind)
            else: v='i%d'%self.n; self.n+=1; self.line('for (int %s = opaque; %s < %d; %s++) {'%(v,v,R.randint(1,3),v),ind)
            for _ in range(R.randint(1,4)): self.stmt(ind+'  ',depth+1)
            t=c(['Q','float','M']); t2=[x for x in keep[t]]
            self.line('%s = %s;'%(c(t2),self.x(t)),ind+'  ')
            self.v=keep; self.line('}',ind); return
        if z<.15: self.line('other ();',ind); return
        if z<.22:
            r=self.new('float',self.number(),ind); self.new('float',c(['%s == 0 ? 0 : %s'%(r,self.sign(r)),'%s < 0 ? -%s : %s'%(r,r,r),'%s ? %s : %s'%(self.test(),r,self.x('float'))]),ind); return
        if z<.32: self.new('float',self.number(),ind); return
        if z<.44: self.new('N',self.build('N') if R.random()<.8 else '-%s'%self.x('N'),ind); return
        if z<.50: self.line('gn[%d] = %s;'%(i(8),self.x('N')),ind); return
        if z<.60: self.new('M','mset4 (%s)'%', '.join(self.quad() if R.random()<.6 else self.x('Q') for _ in range(4)),ind); return
        if z<.66: self.new('M','setc4 (%s, %s, %d)'%(self.x('M'),self.quad(),i(4)),ind); return
        if z<.70: self.new('M','smm (mmul (%s, %s))'%(self.x('M'),self.x('M')),ind); return
        if z<.75: self.line(c(['gm[%d] = %s;'%(i(4),self.x('M')),'gq[%d] = %s;'%(i(16),self.x('Q')),'gf[%d] = %s;'%(i(32),self.x('float'))]),ind); return
        if z<.82: self.line('%s[%d] = %s;'%(self.x('Q'),i(4),self.sign(self.x('float'))),ind); return
        if z<.87: self.line('%s = %s;'%(self.x('Q'),self.build()),ind); return
        self.new('Q',self.quad(),ind)
    def out(self):
        for _ in range(c([4,10,20])): self.stmt('',0)
        w('NI Q f%d (%s)\n{'%(self.k,', '.join('%s a%d'%({'N':'Q'}.get(t,t),j) for j,t in enumerate(self.t)))); o.extend(self.b)
        live=[(t,x) for t,l in self.v.items() for x in l]; R.shuffle(live)
        w('  float s = 0;')
        for t,x in live[:c([3,8,40])]:
            w({'Q':'  s = sms (s + dott (%s, (Q){1,2,3}));' if R.random()<.5 else '  s = sms (s + dotq (%s, (Q){1,2,1,3}));','N':'  gn[%d] = (Q){%s[3], -%s[1], %s[2], %s[0]};'%(i(8),x,x,x,x)+' // %s',
               'M':'  s = sms (s + dotq (tfm4 (%s, (Q){1,2,1,1}), (Q){1,2,1,3}));','float':'  s = sms (s + %s);'}[t]%x)
        w('  Q r = %s; return smq (r + (Q){s,s,s,s});\n}'%self.x('Q'))
F=[Func(k) for k in range(6)]
for f in F: f.out()
bits=[0,0x80000000,1,0x80000001,0x7f800000,0xff800000,0x7fc00000,0xffc12345,0x7f812345,0x3f800000,0x007fffff,0x7f7fffff]
w('static const unsigned some[32] = {%s};'%', '.join('%#xu'%c(bits) for _ in range(32)))
w('int main ()\n{\n  for (int i = 0; i < 64; i++) { ((float *) gq)[i] = (float) ((i * 7 + 3) % 19 - 9); ((float *) gm)[i] = (float) ((i * 5 + 1) % 17 - 8); }')
w('  for (int i = 0; i < 32; i++) { gf[i] = (float) (i * 11 % 23 - 11); ((unsigned *) gn)[i] = some[i]; }')
lit=lambda:str(R.randint(-9,9))
for f in F:
    w('  { Q r = f%d (%s); words ("f%d", &r, 4); }'%(f.k,', '.join({'Q':lambda:'(Q){%s}'%','.join(lit() for _ in range(4)),'N':lambda:'gn[%d]'%i(8),'M':lambda:'(M){%s}'%','.join(lit() for _ in range(16)),'float':lambda:lit()+'.f'}[t]() for t in f.t),f.k))
w('  words ("gq", gq, 64); words ("gn", gn, 32); words ("gm", gm, 64); words ("gf", gf, 32);\n  return 0;\n}'); print('\n'.join(o))
