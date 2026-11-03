#!/usr/bin/env python3
# Reproduces docs/reference/b7k-ultra/verification.md: small-signal MNA of the
# linear sub-circuits read from the Black Mirror VII (B7K clone) schematic.
# Usage: python3 Tools/Analysis/b7k_clone_mna.py   (needs numpy)
import numpy as np
def solve(parts, f, out, nodes):
    idx={n:i for i,n in enumerate(nodes)}; N=len(nodes)
    vs=[p for p in parts if p[0] in ('V','O')]; M=N+len(vs)
    s=2j*np.pi*f; A=np.zeros((M,M),complex); b=np.zeros(M,complex)
    def g(a,c,y):
        for x,sg in ((a,1),(c,-1)):
            if x in idx:
                A[idx[x],idx[x]]+=y
                o=c if sg==1 else a
                if o in idx: A[idx[x],idx[o]]-=y
    k=N
    for p in parts:
        t=p[0]
        if t=='R': g(p[1],p[2],1/p[3])
        elif t=='C': g(p[1],p[2],s*p[3])
        elif t=='V':  # source node, value 1
            A[idx[p[1]],k]+=1; A[k,idx[p[1]]]=1; b[k]=1; k+=1
        elif t=='O':  # opamp: out=p[3], +=p[1], -=p[2]
            o=idx[p[3]]; A[o,k]+=1; A[k,o]=1
            for n,sg in ((p[1],-1e7),(p[2],1e7)):
                if n in idx: A[k,idx[n]]+=sg
            k+=1
    v=np.linalg.solve(A,b); return v[idx[out]]
def resp(build, freqs, out):
    parts=build(); nodes=sorted({x for p in parts for x in p[1:4] if isinstance(x,str) and x!='0'})
    return np.array([20*np.log10(abs(solve(parts,f,out,nodes))) for f in freqs])
F=np.logspace(np.log10(20),np.log10(20000),600)
def peak(db): i=np.argmax(np.abs(db-db[0]) if False else np.abs(db)); return F[i],db[i]
def pot(a,w,c,R,pos):  # pos 0..1 from a to c, wiper w
    return [('R',a,w,max(R*pos,1)),('R',w,c,max(R*(1-pos),1))]

# --- mid band stage (IC5D / IC6A): X in, L out ------------------------------
def mid(Rs, Cacross, Cw, Rfb, pos):
    def b():
        return [('V','X'),('R','X','P3',Rs),('R','P1','L',Rs),('C','P1','P3',Cacross),
                *pot('P1','W','P3',100e3,pos),('C','W','M',Cw),('R','X','M',Rfb),('R','L','M',Rfb),
                ('O','0','M','L')]
    return b
for name,Cw_list,Cac in (("LO-MID",(22e-9,10e-9),22e-9),("HI-MID",(680e-12,),6.8e-9)):
    for Cw in Cw_list:
        for pos in (0.0,1.0):
            db=resp(mid(2.2e3,Cac,Cw,220e3,pos),F,'L'); i=np.argmax(np.abs(db))
            print(f"{name} Cw={Cw*1e9:g}n pot={'end1' if pos==0 else 'end3'}: extreme {db[i]:+.1f} dB @ {F[i]:.0f} Hz")

# --- bass/treble Baxandall (IC5C) --------------------------------------------
def bt(lo,hi):
    def b():
        return [('V','IN'),('R','IN','A',10e3),*pot('B','WL','A',100e3,lo),('C','B','CL',22e-9),('C','CL','A',22e-9),
                ('R','WL','CL',1),('R','CL','N',10e3),('R','N','WH',3.3e3),
                ('C','OUT','H1',10e-9),*pot('H1','WH','H3',100e3,hi),('C','H3','IN',10e-9),('R','OUT','B',10e3),
                ('R','N','OUT',1e6),('C','N','OUT',47e-12),('O','0','N','OUT')]
    return b
for lo,hi,tag in ((1,0.5,'bass end3'),(0,0.5,'bass end1'),(0.5,1,'treble end3'),(0.5,0,'treble end1'),(0.5,0.5,'flat')):
    db=resp(bt(lo,hi),F,'OUT')
    sel=lambda f: db[np.argmin(abs(F-f))]
    print(f"BASS/TREBLE {tag:12}: 40Hz {sel(40):+.1f}  100Hz {sel(100):+.1f}  1k {sel(1000):+.1f}  5k {sel(5000):+.1f}  10k {sel(10000):+.1f} dB")

# --- Grunt: series coupling cap into the 4049 inverting stage ---------------
for tag,C in (("4n7 only",4.7e-9),("4n7+47n",51.7e-9),("4n7+220n",224.7e-9)):
    fc=1/(2*np.pi*6.8e3*C); print(f"GRUNT {tag:9}: HP corner into CMOS stage ~ {fc:.0f} Hz")
print(f"CMOS stage small-signal gain -R18/R16 = {330e3/6.8e3:.1f} ({20*np.log10(330/6.8):.1f} dB), C14 LP at {1/(2*np.pi*330e3*220e-12):.0f} Hz")
for d in (0,0.5,1):
    R=100e3*(1-d)+1e3  # drive as rheostat (C taper ignored here)
    print(f"DRIVE rheostat {d:.1f}: IC2A gain {1+330e3/(3.3e3+R):.1f}x ({20*np.log10(1+330e3/(3.3e3+R)):.1f} dB)")

# --- post-clip Sallen-Key lowpasses ----------------------------------------
def sk():
    return [('V','I'),('R','I','a',10e3),('R','a','b',22e3),('C','a','o1',1e-9),('C','b','0',1e-9),('O','b','o1','o1'),
            ('R','o1','c',22e3),('R','c','d',47e3),('C','c','o2',2.2e-9),('C','d','0',1e-9),('O','d','o2','o2')]
db=resp(sk,F,'o2'); 
for f in (1000,2000,3000,5000,8000):
    print(f"SK lowpass x2 @ {f} Hz: {db[np.argmin(abs(F-f))]:+.1f} dB")

# --- front voicing net + Ultra-Hi (JFET drain node A treated as source) -----
def front(ultra):
    p=[('V','A'),('C','A','B',22e-9),('R','B','0',6.8e3),('C','B','C',22e-9),('R','C','0',22e3),('C','C','D',22e-9),
       ('R','A','D',200e3),('R','D','F',470e3),('R','F','0',470e3),('C','F','G',100e-9),('R','G','0',1e6)]
    p.append(('C','D','F',220e-12) if ultra else ('C','F','0',220e-12))
    return lambda: p
for ultra in (1,0):
    db=resp(front(ultra),F,'G'); sel=lambda f: db[np.argmin(abs(F-f))]
    print(f"FRONT net Ultra-Hi {'on ' if ultra else 'off'}: 100Hz {sel(100):+.1f} 500 {sel(500):+.1f} 1k {sel(1000):+.1f} 3k {sel(3000):+.1f} 8k {sel(8000):+.1f} dB")

print("--- extra ---")
for Cw in (2.2e-9,):
    db=resp(mid(2.2e3,22e-9,Cw,220e3,1.0),F,'L'); i=np.argmax(np.abs(db)); print(f"LO-MID Cw=2.2n: {db[i]:+.1f} dB @ {F[i]:.0f} Hz")
for Cw in (3.3e-9,2.2e-9,1e-9,0.5e-9):
    db=resp(mid(2.2e3,6.8e-9,Cw,220e3,1.0),F,'L'); i=np.argmax(np.abs(db)); print(f"HI-MID Cw={Cw*1e9:g}n: {db[i]:+.1f} dB @ {F[i]:.0f} Hz")
for tag,C in (("backup 4n7+22n",26.7e-9),):
    print(f"GRUNT {tag}: HP ~ {1/(2*np.pi*6.8e3*C):.0f} Hz")
