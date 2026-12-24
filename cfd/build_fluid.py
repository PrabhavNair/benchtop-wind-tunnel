"""
Build the CFD air volume for the benchtop wind tunnel as one solid STEP file.

SimScale's flow-volume extraction kept failing on the SolidWorks assembly
(gaps between parts, a straightener face flush with the inlet), so this script
builds the fluid region directly:

    fluid = tunnel bore  - honeycomb straightener  + fan opening  - car

Coordinates are in mm, in the SolidWorks assembly frame. Air flows in -Z,
from the inlet (Z = 1458.32) to the fan end (Z = 1258.32).

Usage:
    python -I build_fluid.py car.stl Tunnel_Air_Car.step [car_face_count]

    car.stl         watertight car mesh, nose at x=0, y up, bottom at y=0,
                    centred in z (the 1:65 E-12 model was 75 x 33.6 x 17.4 mm)
    car_face_count  optional: decimate the car to this many faces first
                    (6000 kept meshing time reasonable)

Requires: cadquery-ocp (OCP), trimesh, numpy
"""
import sys, time, numpy as np, trimesh
from OCP.gp import gp_Pnt, gp_Ax2, gp_Dir
from OCP.BRepPrimAPI import BRepPrimAPI_MakeBox, BRepPrimAPI_MakeCylinder
from OCP.BRepAlgoAPI import BRepAlgoAPI_Cut, BRepAlgoAPI_Fuse
from OCP.BRepBuilderAPI import (BRepBuilderAPI_MakePolygon, BRepBuilderAPI_MakeFace,
                                BRepBuilderAPI_Sewing, BRepBuilderAPI_MakeSolid)
from OCP.TopoDS import TopoDS
from OCP.TopExp import TopExp_Explorer
from OCP.TopAbs import TopAbs_SOLID, TopAbs_FACE, TopAbs_SHELL
from OCP.GProp import GProp_GProps
from OCP.BRepGProp import BRepGProp
from OCP.BRepCheck import BRepCheck_Analyzer
from OCP.ShapeFix import ShapeFix_Solid
from OCP.STEPControl import STEPControl_Writer, STEPControl_AsIs
from OCP.Interface import Interface_Static

t0 = time.time()
# ---- assembly-frame geometry (mm) ----
BX0, BY0 = 544.5536, 860.3230      # bore min corner (tunnel outer corner + 3)
B = 114.0                          # bore size
ZF, ZI = 1258.32, 1458.32          # fan end, inlet end
CX, CY = BX0 + B/2, BY0 + B/2      # bore centre
S_Z0, S_Z1 = ZI - 35.0, ZI - 5.0   # straightener recessed 5 mm
HOLE, PITCH, N = 8.0, 13.5, 8
OUT_D, PLATE = 100.0, 5.0
CAR_ORIGIN = np.array([CX, BY0 + 1.0, 1380.82])  # nose-bottom-centre

def vol(s):
    p = GProp_GProps(); BRepGProp.VolumeProperties_s(s, p); return p.Mass()
def count(s, t):
    e = TopExp_Explorer(s, t); n = 0
    while e.More(): n += 1; e.Next()
    return n

# bore air
fluid = BRepPrimAPI_MakeBox(gp_Pnt(BX0, BY0, ZF), B, B, ZI - ZF).Shape()

# straightener solid = block minus holes
blk = BRepPrimAPI_MakeBox(gp_Pnt(BX0, BY0, S_Z0), B, B, S_Z1 - S_Z0).Shape()
straightener = blk
for i in range(N):
    for j in range(N):
        hx = CX + (i - (N-1)/2) * PITCH - HOLE/2
        hy = CY + (j - (N-1)/2) * PITCH - HOLE/2
        h = BRepPrimAPI_MakeBox(gp_Pnt(hx, hy, S_Z0 - 1), HOLE, HOLE, S_Z1 - S_Z0 + 2).Shape()
        straightener = BRepAlgoAPI_Cut(straightener, h).Shape()
print("straightener vol", round(vol(straightener), 1), "expected", round(B*B*30 - N*N*HOLE*HOLE*30, 1))

fluid = BRepAlgoAPI_Cut(fluid, straightener).Shape()

# outlet: Ø100 x 5 mm through the fan plate, attached at fan end
cyl = BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(CX, CY, ZF - PLATE), gp_Dir(0, 0, 1)), OUT_D/2, PLATE + 0.5).Shape()
fluid = BRepAlgoAPI_Fuse(fluid, cyl).Shape()
print("fluid before car vol", round(vol(fluid), 1), "t", round(time.time()-t0, 1))

# car: STL file frame x=length(nose at 0), y=up(bottom 0), z=width(centred)
m = trimesh.load(sys.argv[1])
if len(sys.argv) > 3:
    m = m.simplify_quadric_decimation(face_count=int(sys.argv[3]))
V = m.vertices
W = np.column_stack([CAR_ORIGIN[0] + V[:, 2], CAR_ORIGIN[1] + V[:, 1], CAR_ORIGIN[2] - V[:, 0]])
# mapping (x,y,z)->(z,y,-x) is a proper rotation (det=+1), so winding stays valid
sew = BRepBuilderAPI_Sewing(1e-4)
for f in m.faces:
    p = BRepBuilderAPI_MakePolygon(gp_Pnt(*W[f[0]]), gp_Pnt(*W[f[1]]), gp_Pnt(*W[f[2]]), True)
    sew.Add(BRepBuilderAPI_MakeFace(p.Wire(), True).Face())
sew.Perform()
sh = sew.SewedShape()
e = TopExp_Explorer(sh, TopAbs_SHELL); shell = TopoDS.Shell(e.Current())
ms = BRepBuilderAPI_MakeSolid(shell); car = ms.Solid()
fx = ShapeFix_Solid(car); fx.Perform(); car = fx.Solid()
cv = vol(car)
print("car faces", count(car, TopAbs_FACE), "car vol", round(cv, 1), "(STL vol %.1f)" % m.volume, "t", round(time.time()-t0, 1))
if cv < 0:
    car.Reverse(); print("reversed car")

before = vol(fluid)
fluid = BRepAlgoAPI_Cut(fluid, car).Shape()
after = vol(fluid)
print("fluid vol", round(after, 1), "removed", round(before - after, 1), "t", round(time.time()-t0, 1))
print("solids", count(fluid, TopAbs_SOLID), "faces", count(fluid, TopAbs_FACE), "valid", BRepCheck_Analyzer(fluid).IsValid())

Interface_Static.SetCVal_s("write.step.unit", "MM")
w = STEPControl_Writer(); w.Transfer(fluid, STEPControl_AsIs); w.Write(sys.argv[2])
print("written", sys.argv[2], "t", round(time.time()-t0, 1))
