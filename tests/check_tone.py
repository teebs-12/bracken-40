"""Independent check: small-signal tone worked out with complex-number circuit theory straight from the drawing.
Shares no code with the plugin. Idle valve voltages are solved here too."""
import math, cmath, sys
def sp(x): return x+math.log1p(math.exp(-x)) if x>0 else math.log1p(math.exp(x))
def tri(vg,va): 
    ik=2.242e-3*(sp(3.4*(va/103.2+vg))/3.4)**1.26; ig=6.177e-4*(sp(9.901*vg)/9.901)**1.314; return ik-ig
def pen(vg,v2,va):
    I0=.41519e-3*(sp(.09*(vg+v2/4.228+va/78.48-3.646))/.09)**1.8655; A=9.97e-3*va; u=A/I0; Ia=A*(1+u**9)**(-1/9)
    return Ia, 12.88e-3*(I0*10)**1.0844/(1+va/112)+.5*(I0-Ia)
def bis(f,a,b):
    fa=f(a)
    for _ in range(100):
        m=(a+b)/2; fm=f(m)
        if (fm>0)==(fa>0): a,fa=m,fm
        else: b=m
    return (a+b)/2
def d(f,x,h=1e-4): return (f(x+h)-f(x-h))/2/h
BP=270.
for _ in range(60):   # idle state
    def v1(vp): # two halves share a plate resistor
        ia=lambda: bis(lambda vk: tri(-vk,vp-vk)-vk/1800,0,10)
        vk=ia(); return vk,(BP-vp)/1e5-2*vk/1800
    vp1=bis(lambda v:v1(v)[1],5,BP); vk1=v1(vp1)[0]
    def v2(vp): vk=bis(lambda vk: tri(-vk,vp-vk-vk/1800*47)-vk/1800,0,10); return vk,(BP-vp)/220e3-vk/1800
    vp2=bis(lambda v:v2(v)[1],5,BP); vk2=v2(vp2)[0]
    i4=bis(lambda i: tri(-i*3300,BP-i*(1e5+103300))-i,0,BP/203300)
    it=2*vk1/1800+vk2/1800+i4; B2=349.6; BP=.5*BP+.5*(B2-33e3*it)
print("idle: preamp supply %.1f, V1 plates %.1f, V2A plate %.1f, splitter %.2f mA"%(BP,vp1,vp2,i4*1e3))
gm=lambda vg,va:(d(lambda g:tri(g,va),vg), d(lambda a:tri(vg,a),va))
g1,gp1=gm(-vk1,vp1-vk1); g2,gp2=gm(-vk2,vp2-vk2*(1+47/1800)); g4,gp4=gm(-i4*3300,BP-i4*203300)
Va=349.6-.0654*60; go=d(lambda g:pen(g,181.8,Va)[0],-32); gpo=d(lambda a:pen(-32,181.8,a)[0],Va)
def solve(A,b):
    n=len(b); M=[r[:]+[b[i]] for i,r in enumerate(A)]
    for c in range(n):
        p=max(range(c,n),key=lambda r:abs(M[r][c])); M[c],M[p]=M[p],M[c]
        for r in range(c+1,n):
            f=M[r][c]/M[c][c]
            if f: M[r]=[x-f*y for x,y in zip(M[r],M[c])]
    x=[0]*n
    for r in range(n-1,-1,-1): x[r]=(M[r][n]-sum(M[r][j]*x[j] for j in range(r+1,n)))/M[r][r]
    return x
def gain(f,vol,tre,bas,rh):
    s=2j*math.pi*f; T=lambda x:(81**x-1)/80; a,t,bb=T(vol),T(tre),T(bas)
    names="ga gb ka kb p t c r w k fb q g4 k4 low p4 l1 g1 l2 g2 a1 a2 ps sec sp m rr nf bp i1 i2".split(); N={n:i for i,n in enumerate(names)}; n=len(names)
    A=[[0j]*n for _ in range(n)]; b=[0j]*n
    def Y(x,y,v):
        i,j=N.get(x),N.get(y)
        if i is not None: A[i][i]+=v
        if j is not None: A[j][j]+=v
        if i is not None and j is not None: A[i][j]-=v; A[j][i]-=v
    R=lambda x,y,r:Y(x,y,1/r); C=lambda x,y,c:Y(x,y,s*c); L=lambda x,y,l:Y(x,y,1/(s*l))
    def VT(p,g,k,m,gp):   # current p->k = m*(g-k)+gp*(p-k)
        for node,sg in ((p,1),(k,-1)):
            i=N.get(node)
            if i is None: continue
            for x,v in ((g,m),(k,-m-gp),(p,gp)):
                j=N.get(x)
                if j is not None: A[i][j]+=sg*v
    src='gb' if rh else 'ga'; b[N[src]]+=1/(11e3-0) if False else 1/(10e3+1)  # 10k source
    R('ga','0',10e3); R('gb','0',10e3); R('ga','0',1e5); R('gb','0',1e5)
    R('ka','0',1800); C('ka','0',25e-6); R('kb','0',1800); C('kb','0',.047e-6)
    VT('p','ga','ka',g1,gp1); VT('p','gb','kb',g1,gp1); R('bp','p',1e5); C('p','t',.02e-6); C('ga','p',1.7e-12); C('gb','p',1.7e-12)
    e=150; R('t','c',t*1e6+e); C('c','0',1e-9); R('t','r',(1-t)*1e6+e); C('r','w',560e-12); R('t','w',(1-a)*1e6+e); R('w','0',a*1e6+e)
    VT('q','w','k',g2,gp2); R('k','fb',1800); C('k','fb',25e-6); R('fb','0',47); R('bp','q',220e3); C('w','q',1.7e-12); C('w','0',8e-12); C('q','0',12e-12)
    C('q','g4',.02e-6); R('g4','low',470e3); R('k4','low',3300); R('low','0',1e5); R('bp','p4',1e5); C('g4','p4',1.7e-12); VT('p4','g4','k4',g4,gp4)
    C('p4','l1',.1e-6); C('low','l2',.1e-6); R('l1','0',470e3); R('l2','0',470e3); R('l1','g1',1e4); R('l2','g2',1e4)
    C('g1','0',16e-12); C('g2','0',16e-12); C('g1','a1',.55e-12); C('g2','a2',.55e-12)
    R('bp','0',33e3); C('bp','0',8e-6); VT('a1','g1','0',go,gpo); VT('a2','g2','0',go,gpo)
    nt=math.sqrt(3300/7.5); h=nt/2; C('a1','a2',600e-12); R('a1','a2',60e3)
    # halves: a1 -60R- [i1] supply ; winding sense gives negative feedback
    i1,i2=N['i1'],N['i2']
    A[N['a1']][i1]+=1; A[N['a2']][i2]+=1
    A[i1][N['a1']]+=1; A[i1][i1]-=60; A[i1][N['ps']]+=h
    A[i2][N['a2']]+=1; A[i2][i2]-=60; A[i2][N['ps']]-=h
    A[N['ps']][i1]+=h; A[N['ps']][i2]-=h
    L('ps','0',22/nt**2); L('ps','sec',9e-3/nt**2); R('sec','sp',.35)
    R('sp','m',6.4); L('m','rr',.45e-3); R('m','rr',28); w=2*math.pi*55; cs=4/(w*32); R('rr','0',32); C('rr','0',cs); L('rr','0',1/(w*w*cs))
    R('sp','nf',bb*1e5+5); C('sp','nf',.047e-6); R('nf','fb',3300)
    return 20*math.log10(abs(solve(A,b)[N['sp']]))
worst=0; cur=None; rows=[]
for l in open(sys.argv[1]):
    q=l.split()
    if q[0]=="set": cur=tuple(map(float,q[1:])); print("\nvolume %g treble %g bass %g %s"%(*[10*x for x in cur[:3]],"RHYTHM" if cur[3] else "BASS input"))
    else:
        f,y=float(q[0]),float(q[1]); z=gain(f,*cur); worst=max(worst,abs(z-y)); print("  %6.0f Hz  plugin %6.2f dB  by hand %6.2f dB  diff %+.2f"%(f,y,z,y-z))
print("\nworst difference %.2f dB"%worst)
