# J1850 transmit path and receiver timing with KiCad's bundled ngspice.
import ctypes as C,sys
L=C.CDLL("/Applications/KiCad/KiCad.app/Contents/PlugIns/sim/libngspice.0.dylib")
out=[]
SC=C.CFUNCTYPE(C.c_int,C.c_char_p,C.c_int,C.c_void_p); EX=C.CFUNCTYPE(C.c_int,C.c_int,C.c_bool,C.c_bool,C.c_int,C.c_void_p)
s=SC(lambda m,i,u:(out.append(m.decode(errors='replace')),0)[1]); e=EX(lambda *a:0)
L.ngSpice_Init(s,s,e,None,None,None,None)
def run(vin,temp,cbus,rbus,r23,r25,old=False):
    clamp=("R25 drv bus %g\nD6 0 bus DZ\n"%r25) if old else ("R25 drv z %g\nD9 z y DN\nD6 0 y DZ68\nD7 z bus DS\nCd8 bus 0 400p\n"%r25)
    # The bike-tested perfboard: IRLZ44N behind R3/Rg and a bare 10k/4.7k receiver.
    # FET capacitances are the datasheets' Ciss/Coss/Crss, taken as constant.
    fet=("R3 g g1 1k\nRg g1 0 10k\nM1 b2 g1 0 0 NMIRL\nCgs g1 0 1.55n\nCgd g1 b2 150p\nCds b2 0 250p" if old
         else "M1 b2 g 0 0 NM\nCgs g 0 42p\nCgd g b2 8p\nCds b2 0 17p")
    rx=("R27 n 0 4.7k" if old else "R27 n 0 3.3k\nC23 n 0 1n")
    n=f"""* tx
VB vin 0 {vin}
Vg g 0 PULSE(0 3.3 20u 20n 20n 64u 400u)
{fet}
R23 b b2 {r23}
R24 vin b 10k
Q2 drv b vin QP
{clamp}Rb bus 0 {rbus}
Cb bus 0 {cbus}
R26 bus n 10k
{rx}
.model NMIRL NMOS(LEVEL=1 VTO=1.8 KP=25)
.model NM NMOS(LEVEL=1 VTO=1.2 KP=0.3)
.model QP PNP(IS=6.5e-16 BF=230 VAF=115 IKF=1.08 ISE=5.5e-14 NE=1.83 BR=3.56 VAR=20 IKR=.0 RC=.7 RB=10 CJE=19.8p CJC=14.8p TF=600p TR=111n XTF=1.7 VTF=5 ITF=.65)
.model DZ D(IS=1e-14 RS=2 BV=7.5 IBV=5m CJO=300p N=1.2)
.model DZ68 D(IS=1e-14 RS=2 BV=6.8 IBV=5m CJO=300p N=1.2)
.model DN D(IS=2.5e-9 RS=.6 N=1.75 CJO=4p BV=100)
.model DS D(IS=1e-6 RS=.05 N=1.05 CJO=300p BV=100)
.options temp={temp}
.tran 0.05u 200u
.meas tran vhi max v(bus)
.meas tran tr trig v(g) val=1.6 rise=1 targ v(bus) val=3.87 rise=1
.meas tran tf trig v(g) val=1.6 fall=1 targ v(bus) val=3.87 fall=1
.meas tran nr trig v(g) val=1.6 rise=1 targ v(n) val=1.01 rise=1
.meas tran nf trig v(g) val=1.6 fall=1 targ v(n) val=0.886 fall=1
.meas tran iq max i(VB)
.meas tran iqm min i(VB)
.end""".split("\n")
    a=(C.c_char_p*(len(n)+1))(*[x.encode() for x in n],None); out.clear(); L.ngSpice_Circ(a); L.ngSpice_Command(b"run")
    r={}
    for l in out:
        l=l.replace("stdout ","")
        for k in("vhi","tr","tf","nr","nf","iqm"):
            if l.strip().startswith(k+" ") and "=" in l:
                try:r[k]=float(l.split("=")[1].split()[0])
                except: pass
    return r
print("vin temp  bus cap load |  bus V | pulse stretch at bus us | rise/fall delay seen by receiver us")
for name,kw in(("OLD proven board",dict(r23=10e3,r25=100,old=True)),("NEW rev A",dict(r23=10e3,r25=150))):
    print(name)
    for vin,t,c,r in((12.5,25,4e-9,1.5e3),(14.2,25,4e-9,1.5e3),(9,-20,4e-9,1.5e3),(14.5,70,1e-9,5e3),(14.5,70,10e-9,1.5e3),(12.5,0,10e-9,900)):
        m=run(vin,t,c,r,**kw)
        print(vin,t,c*1e9,r,"|",round(m.get("vhi",0),2),"|",round((m["tf"]-m["tr"])*1e6,2),"|",*(("-","-") if kw.get("old") else (round(m["nr"]*1e6,2),round(m["nf"]*1e6,2))),"| peak mA",round(-m["iqm"]*1e3))


def lost_ground(diode, icc=0.25, rbus=1500):
    """Harness ground open: the board's supply current looks for another way home."""
    path = "D9 z y DN\nD6 g y DZ68" if diode else "D6 g z DZ"
    n = f"""* lost ground
VB vin 0 14.2
Iload vin g PWL(0 0 1m {icc})
Rload vin g 200
{path}
D7 z bus DS
R26 bus n 10k
R27 n g 3.3k
D5 g n DN
Rb bus 0 {rbus}
.model DZ D(IS=1e-14 RS=2 BV=7.5 IBV=5m N=1.2)
.model DZ68 D(IS=1e-14 RS=2 BV=6.8 IBV=5m N=1.2)
.model DN D(IS=2.5e-9 RS=.6 N=1.75 BV=100)
.model DS D(IS=1e-6 RS=.05 N=1.05 BV=100)
.model SW D
Dcl g vin DN
.tran 10u 2m
.meas tran vhi max v(bus)
.end""".split("\n")
    a = (C.c_char_p * (len(n) + 1))(*[x.encode() for x in n], None); out.clear(); L.ngSpice_Circ(a); L.ngSpice_Command(b"run")
    for l in out:
        l = l.replace("stdout ", "")
        if l.strip().startswith("vhi ") and "=" in l: return float(l.split("=")[1].split()[0])


print("lost ground, bus held at: old clamp %.2f V, with D9 %.2f V" % (lost_ground(False), lost_ground(True)))
