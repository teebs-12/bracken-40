#!/usr/bin/env python3
"""Fit a smooth 6DQ6A model to points read off the GE data sheet ET-T1449 (Dec 1956).
Points were read by eye from the curves: expect a few per cent of reading error."""
import math, random
I=[] # Va,Vg2,Vg1,Ia(mA)
def tr(v2,pts):
    for vg,i in pts: I.append((250,v2,vg,i))
tr(175,[(-50,12),(-40,26),(-35,41),(-30,64),(-25,93),(-20,131),(-15,181),(-10,247),(-5,330),(0,415)])
tr(150,[(-48,3),(-40,10),(-30,35),(-25,57),(-20,88),(-15,128),(-10,183),(-5,255),(0,340)])
tr(125,[(-30,14),(-20,49),(-10,125),(0,265)]); tr(100,[(-20,22),(-10,78),(0,195)]); tr(75,[(-10,37),(0,133)])
for va,i in [(10,95),(20,200),(27,280),(40,350),(60,367),(100,382),(200,408),(400,440)]: I.append((va,175,0,i))
for va,i in [(10,95),(20,200),(27,270),(40,290),(60,300),(100,312),(200,334),(400,363)]: I.append((va,150,0,i))
for va,i in [(30,140),(40,150),(60,157),(100,166),(200,180),(350,194)]: I.append((va,150,-10,i))
for va,i in [(25,63),(60,66),(100,75),(200,87),(400,97)]: I.append((va,150,-20,i))
for va,i in [(100,27),(200,32),(400,37)]: I.append((va,150,-30,i))
S=[]
for vg,i in [(0,19.5),(-10,11.9),(-20,5.7),(-30,2.3),(-40,1.0)]: S.append((250,175,vg,i))
for vg,i in [(0,14),(-10,7.6),(-20,3.0),(-30,1.1)]: S.append((250,150,vg,i))
for va,i in [(30,78),(40,42),(60,36),(100,30),(200,21.5)]: S.append((va,175,0,i))
for va,i in [(23,76),(40,30),(60,27),(100,24),(200,16)]: S.append((va,150,0,i))
def sp(x): return x+math.log1p(math.exp(-x)) if x>0 else math.log1p(math.exp(x))
def model(p,va,v2,vg):
    mu,mua,C,G,ga,g,n,s,V1,q,b,off=p
    E=sp(C*(vg+v2/mu+va/mua+off))/C
    I0=G*E**ga; u=g*va/max(I0,1e-9)
    Ia=I0*u/(1+u**n)**(1/n)
    return Ia, s*(I0/100)**q/(1+va/V1)+b*(I0-Ia), I0
def err(p):
    if min(p[:11])<=0 or p[2]>3 or p[6]<1.5 or p[6]>12 or p[4]<1 or p[10]>1: return 1e9
    e=0
    try:
        for va,v2,vg,i in I: m=model(p,va,v2,vg)[0]; e+=((m-i)/(i+12))**2
        for va,v2,vg,i in S: m=model(p,va,v2,vg)[1]; e+=.35*((m-i)/(i+1.5))**2
    except OverflowError: return 1e9
    return e
def nm(f,x,it=6000):
    n=len(x); s=[x]+[[v*(1.12 if i==j else 1)+(0.5 if i==j and v==0 else 0) for i,v in enumerate(x)] for j in range(n)]
    s=sorted((f(a),a) for a in s)
    for _ in range(it):
        c=[sum(a[1][i] for a in s[:-1])/n for i in range(n)]; w=s[-1][1]
        r=[2*c[i]-w[i] for i in range(n)]; fr=f(r)
        if fr<s[0][0]:
            e=[3*c[i]-2*w[i] for i in range(n)]; fe=f(e); s[-1]=(fe,e) if fe<fr else (fr,r)
        elif fr<s[-2][0]: s[-1]=(fr,r)
        else:
            k=[.5*(c[i]+w[i]) for i in range(n)]; fk=f(k)
            if fk<s[-1][0]: s[-1]=(fk,k)
            else: s=[s[0]]+[(lambda z:(f(z),z))([.5*(s[0][1][i]+a[1][i]) for i in range(n)]) for a in s[1:]]
        s.sort(key=lambda t:t[0])
    return s[0]
random.seed(1); best=(1e9,None)
for k in range(8):
    x0=[4.1,120,.12,1.2,1.5,10,4,9,90,1.3,.3,0.5]; x0=[v*random.uniform(.7,1.4) for v in x0]
    r=nm(err,x0); r=nm(err,r[1],3000); best=min(best,r,key=lambda t:t[0])
p=best[1]; names="mu mua C G ga g n s V1 q b off".split()
print("err",round(best[0],4)); print({a:round(v,5) for a,v in zip(names,p)})
for lab,D,k in (("plate",I,0),("screen",S,1)):
    print(lab); rel=[]
    for va,v2,vg,i in D:
        m=model(p,va,v2,vg)[k]; rel.append(abs(m-i)/i if i>(20 if k==0 else 2) else 0); print(f"  Va{va:4} Vg2{v2:4} Vg1{vg:4}  sheet {i:6}  model {m:7.1f}")
    print("  mean error %.1f%%  worst %.1f%%"%(100*sum(rel)/len(rel),100*max(rel)))
h=.05; gm=(model(p,250,150,-22.5+h)[0]-model(p,250,150,-22.5-h)[0])/(2*h); rp=1/((model(p,255,150,-22.5)[0]-model(p,245,150,-22.5)[0])/10/1000)
print("spec point 250/150/-22.5: Ia %.1f (75)  Ig2 %.2f (2.4)  gm %.2f mA/V (6.6)  rp %.0f (20000)"%(*model(p,250,150,-22.5)[:2],gm,rp))
