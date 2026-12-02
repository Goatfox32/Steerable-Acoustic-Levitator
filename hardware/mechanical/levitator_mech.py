"""Steerable acoustic levitator: mechanical parts (CadQuery).
All dimensions in mm. Edit the PARAMETERS block and re-run; outputs go to ./out
Coordinate frame: trap centre = origin, +Z up, +Y = FRONT (matches the schematic's '▲ FRONT')."""
import math, os, sys
import cadquery as cq

# ---------------- PARAMETERS ----------------
R        = 60.0    # sphere radius to transducer front faces (trap centre = sphere centre)
SHELL    = 9.0     # shell thickness (seat depth + ledge)
BORE_D   = 10.2    # transducer seat diameter (matches the test jig)
SEAT     = 7.0     # seat depth = transducer body height (7.0 +/-0.3)
PIN_D    = 7.0     # through-hole behind the seat for the pins (5.0 mm pin spacing)
RINGS    = [  # (count, polar angle deg, azimuth of first element deg)  -> OUT numbering
    (6,  11.5, 90.0),   # OUT1-6   : OUT1 at FRONT, clockwise seen from above
    (12, 23.0, 90.0),   # OUT7-18  : OUT7 at FRONT
    (18, 34.5, 80.0),   # OUT19-36 : OUT19 just right of FRONT (OUT36 just left)
]
RIM_DEG  = 42.5    # polar angle where the bowl is cut flat
FLANGE_T = 4.0     # rim flange thickness
FLANGE_RI= 44.0    # flange inner radius (kept clear of ring-3 holes)
FLANGE_RO= 70.0    # flange outer radius
ROD_R    = 60.0    # pillar circle radius
ROD_D    = 5.5     # clearance for M5 threaded rod
ROD_AZ   = [30.0, 150.0, 270.0]   # front-right, front-left, back -> front 120 deg left open
SPACER_OD= 10.0
DECK_GAP = 30.0    # clearance from bowl back (apex) to deck, for pins + ribbon solder
PLATE_T  = 6.0     # laser-cut plate thickness
CAVITY   = 50.0    # electronics height between base plate and deck
PLATE_W, PLATE_D = 300.0, 200.0
# --------------------------------------------

ZR = R*math.cos(math.radians(RIM_DEG))          # rim plane distance from centre
RO = R + SHELL
def u(theta, phi):
    t, p = math.radians(theta), math.radians(phi)
    return cq.Vector(math.sin(t)*math.cos(p), math.sin(t)*math.sin(p), -math.cos(t))

def transducer_positions():
    out=[]; n=1
    for cnt, th, az0 in RINGS:
        for k in range(cnt):
            phi = az0 - k*360.0/cnt            # clockwise when viewed from above
            out.append((n, th, phi)); n+=1
    return out

def bowl():
    """Bottom-bowl orientation (concave up). The top bowl is the same part rotated 180 deg about Y."""
    big = cq.Solid.makeSphere(RO, angleDegrees1=-90, angleDegrees2=90)
    small = cq.Solid.makeSphere(R, angleDegrees1=-90, angleDegrees2=90)
    shell = cq.Workplane().add(big).cut(cq.Workplane().add(small))
    keep = cq.Workplane("XY").box(4*RO, 4*RO, 2*RO, centered=(True,True,False)).translate((0,0,-ZR-2*RO))
    shell = shell.intersect(keep)
    flange = (cq.Workplane("XY").workplane(offset=-ZR-FLANGE_T)
              .circle(FLANGE_RO).circle(FLANGE_RI).extrude(FLANGE_T))
    body = shell.union(flange)
    cutters=[]
    for n, th, phi in transducer_positions():
        d = u(th, phi)
        cutters.append(cq.Solid.makeCylinder(BORE_D/2, SEAT+1.0, cq.Vector(0,0,0)+d*(R-1.0), d))
        cutters.append(cq.Solid.makeCylinder(PIN_D/2, SHELL, cq.Vector(0,0,0)+d*(R+SEAT-0.5), d))
    for az in ROD_AZ:
        a=math.radians(az)
        cutters.append(cq.Solid.makeCylinder(ROD_D/2, 20, cq.Vector(ROD_R*math.cos(a), ROD_R*math.sin(a), -ZR-15), cq.Vector(0,0,1)))
    # FRONT notch in flange edge at +Y
    notch = (cq.Workplane("XY").workplane(offset=-ZR-FLANGE_T-1)
             .polyline([(-4,FLANGE_RO+1),(4,FLANGE_RO+1),(0,FLANGE_RO-5)]).close().extrude(FLANGE_T+2))
    body = body.cut(cq.Workplane().add(cq.Compound.makeCompound(cutters))).cut(notch)
    return body

def spacer(length):
    return cq.Workplane("XY").circle(SPACER_OD/2).circle(ROD_D/2).extrude(length)

# vertical stack (z of key surfaces)
Z_BOT_FLANGE_TOP = -ZR
Z_BOT_FLANGE_BOT = -ZR - FLANGE_T
Z_TOP_FLANGE_BOT = +ZR
Z_DECK_TOP = -RO - DECK_GAP
UPPER_SPACER = Z_TOP_FLANGE_BOT - Z_BOT_FLANGE_TOP
LOWER_SPACER = Z_BOT_FLANGE_BOT - Z_DECK_TOP
Z_BASE_TOP = Z_DECK_TOP - PLATE_T - CAVITY
ROD_LEN = (ZR + FLANGE_T + 8) - (Z_DECK_TOP - PLATE_T - 8)   # nut+washer allowance each end

if __name__ == "__main__":
    os.makedirs("out", exist_ok=True)
    b = bowl()
    cq.exporters.export(b, "out/bowl.step"); cq.exporters.export(b, "out/bowl.stl", tolerance=0.05, angularTolerance=0.1)
    cq.exporters.export(spacer(round(UPPER_SPACER,1)), "out/spacer_upper.stl")
    cq.exporters.export(spacer(round(LOWER_SPACER,1)), "out/spacer_lower.stl")
    with open("out/transducer_positions.csv","w") as f:
        f.write("OUT,ring,polar_deg,azimuth_deg_CCW_from_+X,x_mm,y_mm,z_mm (bottom bowl face centre)\n")
        for n,th,phi in transducer_positions():
            v=u(th,phi)*R; ring=1 if n<=6 else (2 if n<=18 else 3)
            f.write(f"{n},{ring},{th},{phi%360:.1f},{v.x:.2f},{v.y:.2f},{v.z:.2f}\n")
    print(f"rim plane +/-{ZR:.2f}; upper spacer {UPPER_SPACER:.1f}; lower spacer {LOWER_SPACER:.1f}; "
          f"deck top z={Z_DECK_TOP:.1f}; base top z={Z_BASE_TOP:.1f}; M5 rod length ~{ROD_LEN:.0f}")
    bb=b.val().BoundingBox(); print("bowl bbox", round(bb.xlen,1), round(bb.ylen,1), round(bb.zlen,1), "vol cm3", round(b.val().Volume()/1000,1))
