# Bike power board: perfboard layout of the protected 12V->5V chain that
# bike-power-chain.py draws schematically (reverse-polarity Schottky ->
# load-dump TVS -> mini560 buck -> XL74610 ideal-diode -> 5V to the board).
# Its 12V input is fed BY the signal board's transit terminal (split point S2);
# F1 is inline in the harness, not on this board, and this board sources nothing
# back. Separate board from the signal board (switcher noise/current). Parts +
# ratings in bike-power-chain.bom.md / firmware/docs/reference/bike-power-injection.md.
#
# Board format changed from 24x12 to 18x24 (50x70mm, same stock as the signal
# board). The old 24x12 could not work: the measured mini560 is 30mm long and a
# 24x12 board is only 27.9mm across its short axis, and a single-lane run of the
# whole chain needs ~63mm of a 58.4mm hole field.
#
# Both modules are SURFACE-MOUNTED, not pressed into the grid: the mini560's
# pad pairs and the XL74610's 3-hole terminals do not land on 2.54mm centres.
# They sit on the board face (double-sided tape / hot glue + cable tie) and are
# joined to the landing holes shown here with short wire links.
#
# matplotlib, NOT schemdraw. Regenerate: python3 bike_power_perfboard.py (needs matplotlib).
import matplotlib
matplotlib.use("Agg")
# Fixed salt + no Date stamp so a re-render with no source change is byte-identical
# and real drift shows up in a plain git diff. Covers the matplotlib drawings only.
matplotlib.rcParams["svg.hashsalt"] = "zeppl-schematics"
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, Rectangle, Circle
import matplotlib.patheffects as pe

def X(c): return c
def Y(r): return -r
LBL=[pe.withStroke(linewidth=2.2,foreground="white")]

RED="#d1242f"; GRN="#2da44e"; BLU="#1f6feb"; AMB="#e3a008"

fig, ax = plt.subplots(figsize=(11.5,15.0))
fig.patch.set_facecolor("white"); ax.set_facecolor("white")
ax.set_xlim(-1.6, 22.4); ax.set_ylim(-29.6, 3.4); ax.axis("off")

NC, NR = 18, 24
# 50x70mm stock: the 17x23 step hole field is 43.2 x 58.4mm, so the border is
# 3.4mm on the long edges and 5.8mm on the short ones. Drawn to scale.
ax.add_patch(Rectangle((-0.34,-26.28),19.68,27.56,facecolor="#fbfaf6",edgecolor="#cfc9b4",lw=1.2,zorder=0))
for r in range(1,NR+1):
    for c in range(1,NC+1):
        ax.add_patch(Circle((X(c),Y(r)),0.10,facecolor="white",edgecolor="#c9c2ac",lw=0.55,zorder=1))

def used(c,r,col="#e7dfbf"):
    ax.add_patch(Circle((X(c),Y(r)),0.12,facecolor=col,edgecolor="#9a9068",lw=0.45,zorder=5))

def bus(c0,r0,c1,r1,label,lx,ly,ha="center"):
    ax.plot([X(c0),X(c1)],[Y(r0),Y(r1)],color=BLU,lw=4.6,solid_capstyle="round",zorder=2)
    if label:
        t=ax.text(lx,ly,label,ha=ha,va="center",fontsize=7.6,fontweight="bold",color=BLU,zorder=6)
        t.set_path_effects(LBL)

def part(c1,r1,c2,r2,label,color,loff=(0.32,0),fs=7.2):
    ax.plot([X(c1),X(c2)],[Y(r1),Y(r2)],color=color,lw=5.4,solid_capstyle="round",zorder=3,alpha=0.92)
    used(c1,r1); used(c2,r2)
    t=ax.text((X(c1)+X(c2))/2+loff[0],(Y(r1)+Y(r2))/2+loff[1],label,ha="left",va="center",
              fontsize=fs,fontweight="bold",color="#222",zorder=6)
    t.set_path_effects(LBL)

def link(c1,r1,c2,r2,color="#b9b090",lw=1.7):
    ax.plot([X(c1),X(c2)],[Y(r1),Y(r2)],color=color,lw=lw,zorder=4,solid_capstyle="round")
    used(c1,r1); used(c2,r2)

def node(c,r,color,label="",dx=0.0,dy=0.55,fs=6.8,ha="center"):
    ax.add_patch(Circle((X(c),Y(r)),0.17,facecolor=color,edgecolor="#333",lw=0.8,zorder=6))
    if label:
        t=ax.text(X(c)+dx,Y(r)+dy,label,ha=ha,va="center",fontsize=fs,fontweight="bold",color=color,zorder=7)
        t.set_path_effects(LBL)

def landing(c,r,label,color,dx=0.34,ha="left"):
    ax.add_patch(Circle((X(c),Y(r)),0.20,facecolor="#ffd33d",edgecolor="#555",lw=0.8,zorder=6))
    t=ax.text(X(c)+dx,Y(r),label,ha=ha,va="center",fontsize=6.2,fontweight="bold",color=color,zorder=7)
    t.set_path_effects(LBL)

def terminal(x0,y0,w,h,name,nx,ny,pins):
    ax.add_patch(FancyBboxPatch((x0,y0),w,h,boxstyle="round,pad=0.03,rounding_size=0.15",
        facecolor="#e8e2d0",edgecolor="#444",lw=1.4,zorder=5.5))
    t=ax.text(nx,ny,name,ha="center",va="center",fontsize=7.4,fontweight="bold",zorder=7)
    t.set_path_effects(LBL)
    for c,r,pl,co in pins:
        ax.add_patch(Circle((X(c),Y(r)),0.24,facecolor=co,edgecolor="#333",lw=1.0,zorder=6.5))
        ax.text(X(c),Y(r),pl,ha="center",va="center",fontsize=6.0,fontweight="bold",color="white",zorder=7)

# ---------------------------------------------------------------- GND network
# One spine down the free left column plus two rungs. Nothing crosses it: the
# +12V riser (col 12) and the 5V riser (col 16) both sit right of bus A's end.
bus(2,6,10,6,"GND bus A (bare wire)",6.0,Y(6)-0.45)
bus(2,6,2,23,"",0,0)
bus(2,23,18,23,"GND bus B (bare wire)",10.0,Y(23)+0.5)

# ---------------------------------------------------------------- input side
terminal(0.55,-4.85,2.55,3.75,"IN 2p\n(from signal\nboard transit)",1.85,Y(3.0)-0.15,
         [(2,2,"12V",RED),(2,4,"GND",BLU)])
ax.text(0.4,Y(24.4),"F1 2A blade fuse: inline in the HARNESS, upstream of the signal board — NOT on this board.",
        ha="left",va="center",fontsize=6.4,color="#8a6d3b",fontweight="bold")
link(2,4,2,6,BLU)

# D2 reverse-polarity Schottky, band/cathode to the right (output side)
link(2,2,4,2,RED)
part(4,2,9,2,"D2 SB560","#cf4b2a",loff=(-1.9,0.62),fs=7.2)
ax.text(8.7,Y(2)-0.52,"band →",ha="center",fontsize=5.8,color="#8a2a12")

# protected 12V node
link(9,2,10,2,RED)
node(10,2,RED,"protected 12V",dx=0.0,dy=0.62)

# TVS1 load-dump clamp: band/cathode UP to the +rail, body down to GND bus A
link(10,2,10,3,RED)
part(10,3,10,6,"TVS1 P6KE16A","#e3a008",loff=(0.3,0),fs=6.6)
ax.add_patch(Rectangle((X(10)-0.16,Y(3)-0.05),0.32,0.10,facecolor="#7a5c00",zorder=4.5))
ax.text(9.35,Y(4.1),"band UP = to +12V\nreversing it shorts the rail",ha="right",va="center",
        fontsize=5.8,color="#8a6d3b")

# +12V riser to the buck input, clear of bus A (which stops at col 10)
link(10,2,12,2,RED); link(12,2,12,8,RED); link(12,8,11,8,RED)

# ---------------------------------------------------------------- mini560 buck
ax.add_patch(FancyBboxPatch((X(4)-0.5,Y(21)-0.5),X(11)-X(4)+1.0,Y(9)-Y(21)+1.0,
    boxstyle="round,pad=0.02,rounding_size=0.18",facecolor="#e7eef7",edgecolor="#3b6ea5",lw=1.4,zorder=3))
t=ax.text(7.5,Y(10.1),"IN end  (IN+ / IN−)",ha="center",va="center",fontsize=6.6,
          fontweight="bold",color="#26456e",zorder=5); t.set_path_effects(LBL)
t=ax.text(7.5,Y(14.0),"mini560\n12V → 5V",ha="center",va="center",fontsize=8.4,
          fontweight="bold",color="#26456e",zorder=5); t.set_path_effects(LBL)
t=ax.text(7.5,Y(16.6),"FIXED output\nno trimpot, no marking\nit can only be accepted\nor rejected, never set",
          ha="center",va="center",fontsize=6.6,fontweight="bold",color="#9a2233",zorder=5); t.set_path_effects(LBL)
t=ax.text(7.5,Y(18.7),"17.9 × 30.0 mm (caliper)",ha="center",va="center",fontsize=6.6,
          fontweight="bold",color="#26456e",zorder=5); t.set_path_effects(LBL)
t=ax.text(7.5,Y(19.5),"surface-mounted — pads are NOT on the 2.54 grid",ha="center",va="center",
          fontsize=5.6,color="#26456e",style="italic",zorder=5); t.set_path_effects(LBL)
t=ax.text(7.5,Y(20.4),"OUT end  (OUT+ / OUT−)",ha="center",va="center",fontsize=6.6,
          fontweight="bold",color="#26456e",zorder=5); t.set_path_effects(LBL)
landing(11,8,"IN+",RED,dx=-0.34,ha="right")
landing(5,8,"IN−",BLU,dx=-0.34,ha="right")
link(5,8,5,6,BLU)
landing(11,22,"OUT+",GRN,dx=-0.34,ha="right")
landing(5,22,"OUT−",BLU,dx=-0.34,ha="right")
link(5,22,5,23,BLU)
# Which long edge carries the + pads is an assumption, not a measurement: it
# decides the whole left/right assignment of this board and must be read off
# the module before any wire is cut.
t=ax.text(7.5,Y(11.6),"ASSUMED: with the IN end up, the + pads sit\non the RIGHT long edge. Read the silkscreen\nfirst — if they are on the left this whole board\nmirrors and has to be redrawn, not bodged.",
        ha="center",va="center",fontsize=5.8,color="#9a2233",fontweight="bold",zorder=7)
t.set_path_effects(LBL)

# ---------------------------------------------------------------- D4 keep-out
# The XL74610's L x W is not measured yet, so what is drawn is an ALLOCATION,
# not a footprint. Terminals are one at each short end (3 holes each) and there
# is NO ground pad on either side of the module - the LM74610 is groundless by
# design and the physical part matches. Nothing here ties to the GND network.
ax.add_patch(Rectangle((X(13)-0.5,Y(21)-0.5),X(17)-X(13)+1.0,Y(12)-Y(21)+1.0,
    facecolor="#f4f0e4",edgecolor="#8a6d3b",lw=1.4,ls=(0,(5,3)),zorder=3))
t=ax.text(15,Y(12.9),"OUT end = cathode\n(the end with the mounting hole)",ha="center",va="center",
          fontsize=6.2,fontweight="bold",color="#1a7f37",zorder=5); t.set_path_effects(LBL)
t=ax.text(15,Y(15.4),"D4  XL74610\nideal-diode",ha="center",va="center",fontsize=8.0,
          fontweight="bold",color="#7a5c00",zorder=5); t.set_path_effects(LBL)
t=ax.text(15,Y(17.2),"RESERVED AREA\nnot a measured footprint\nL × W: MEASURE:",ha="center",va="center",
          fontsize=6.4,fontweight="bold",color="#7a5c00",zorder=5); t.set_path_effects(LBL)
t=ax.text(15,Y(19.0),"NO GND PAD on either side.\nNothing on D4 ties to the\nGND network — by design.",
          ha="center",va="center",fontsize=6.2,fontweight="bold",color="#9a2233",zorder=6); t.set_path_effects(LBL)
t=ax.text(15,Y(20.5),"IN end = anode",ha="center",va="center",fontsize=6.2,
          fontweight="bold",color="#9a2233",zorder=5); t.set_path_effects(LBL)
landing(15,22,"IN",RED,dx=0.34,ha="left")
landing(15,11,"OUT",GRN,dx=-0.34,ha="right")
ax.text(12.65,Y(9.4),"D4 orientation comes only\nfrom the silkscreen bar.\nConfirm with a DMM diode\ntest (~0.3-0.5 V IN→OUT)\nand paint-pen the OUT end.",
        ha="left",va="center",fontsize=5.0,color="#7a5c00",zorder=7)

# ---------------------------------------------------------------- 5V output
link(11,22,15,22,GRN,lw=2.6)
link(15,11,16,11,GRN,lw=2.6); link(16,11,16,2,GRN,lw=2.6)
node(16,4,GRN,"VCC_5V",dx=-0.36,dy=0.0,ha="right")
terminal(14.7,-3.05,4.6,2.6,"OUT 2p → P4",17.0,Y(0.55),
         [(16,2,"5V",GRN),(18,2,"GND",BLU)])
ax.text(19.6,Y(2),"→ Waveshare J8 pin 40 = 5V\n   (powers all of the P4)",
        ha="left",va="center",fontsize=6.2,color="#666")
link(18,2,18,23,BLU)

# Bulk cap on the 5V rail: the BOM leaves the value unspecified on purpose, so
# the holes are reserved and deliberately left empty rather than guessed at.
ax.add_patch(Rectangle((X(17)-0.45,Y(7)-0.45),0.9,2.9,facecolor="none",
    edgecolor="#999",lw=1.0,ls=(0,(3,3)),zorder=4))
ax.add_patch(Circle((X(17),Y(5)),0.13,facecolor="#eee",edgecolor="#999",lw=0.7,zorder=5))
ax.add_patch(Circle((X(17),Y(7)),0.13,facecolor="#eee",edgecolor="#999",lw=0.7,zorder=5))
ax.plot([17.5,19.5],[Y(6),Y(6)],color="#999",lw=0.8,ls=(0,(2,2)),zorder=4)
ax.text(19.6,Y(6),"C_bulk on VCC_5V\n5.08 mm holes reserved\nVALUE NOT SPECIFIED\nin the BOM — leave\nthese two holes empty",
        ha="left",va="center",fontsize=5.8,color="#777")

# ---------------------------------------------------------------- titles
ax.text(9.0,2.9,"Zeppl power board — protected 12V→5V, 18×24 perfboard (50×70 mm)",
        ha="center",fontsize=12.0,fontweight="bold")
ax.text(9.0,2.0,"same stock as the signal board  ·  chain: [F1 in harness] → D2 reverse-polarity → TVS load-dump → mini560 buck → D4 ideal-diode → P4",
        ha="center",fontsize=7.2,color="#666")

ax.text(-1.5,-27.2,
 "Measured (caliper): mini560 17.9 x 30.0 mm; its pad holes start at the short edge, pad length 4.6 mm; two holes per pad; separate 1-hole EN pad, left unconnected.\n"
 "Not measured yet: XL74610 L x W and hole pitch (its reserved area allows ~14 mm across and 27.9 mm between the landings); mini560 in-pad and pad-to-pad centres.  Neither module's pads land on 2.54 mm centres, so BOTH are surface-mounted\n"
 "(double-sided tape or hot glue + a cable tie against vibration) and joined to the yellow landing holes with short wire links.  D4 also gets a screw through its mounting hole.\n"
 "The mini560 has NO trimpot and NO voltage marking: its output cannot be set, only accepted or rejected.  Measure 4.75-5.25 V after D4 at no load, ~1 A and briefly ~2 A\n"
 "BEFORE the P4 is ever connected — that measurement is the only thing standing between a 9 V/12 V module and a dead board.  ~1.0 A cont / ~2.0 A peak @5 V; parts >=2x.\n"
 "TVS1 P6KE16A: 16 V standoff / ~26 V clamp, band UP to the +rail.  The SS34 fallback for D4 is dead — it needed the buck set to 5.35 V, which a fixed module cannot do.",
 ha="left",va="top",fontsize=6.4,color="#555",linespacing=1.5)

plt.tight_layout()
fig.savefig("bike_power_perfboard.png", dpi=150, facecolor="white", bbox_inches="tight")
fig.savefig("bike_power_perfboard.svg", facecolor="white", bbox_inches="tight", metadata={"Date": None})
print("ok")
