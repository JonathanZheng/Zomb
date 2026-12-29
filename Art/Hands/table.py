"""Write the solved grips and the joint axes as a C++ header."""
import numpy as np, sys, os, rig, grip
from scipy.spatial.transform import Rotation as Rot
def f(x): s=f'{x:.4g}'; return s if '.' in s or 'e' in s else s+'.'
def vec(v): return '{'+', '.join(f(x) for x in v)+'}'
def quat(R): q=Rot.from_matrix(R).as_quat(); return '{'+', '.join(f'{x:.5f}' for x in (q if q[3]>=0 else -q))+'}'
def main(out):
    o=['// Written by Art/Hands/table.py. Do not edit by hand.','#pragma once','','#include "CoreMinimal.h"','','namespace Zomb','{',
       '// Where the wrist sits on an object, and how far each joint turns from the scanned relaxed pose in degrees.',
       '// Order: thumb flex, spread, flex, flex, twist, then flex, spread, flex, flex for each finger. Left hand grips are mirrored.',
       'struct FHandGrip','{','    FVector At;','    FQuat Turn;','    double Bend[21];','};','constexpr int TriggerJoint = 7; // The middle joint of the index finger.','',
       '// Hinges of the scanned hand, in its own space with the wrist at the origin.','const FVector HandElbow'+vec(rig.ELB)+';','const FVector HandFlex[5][3] = {']
    for k in rig.NAMES: o.append('    {'+', '.join(vec(a) for a in rig.AX[k])+'},')
    o+=['};','const FVector HandSpread[5] = {'+', '.join(vec(rig.AB[k]) for k in rig.NAMES)+'};','const FVector ThumbAxis'+vec(rig.u(rig.J['thumb'][1]-rig.J['thumb'][0]))+';','']
    for n in sorted(os.listdir('grips')):
        g=grip.read(n[:-5]); name=''.join(p.capitalize() for p in n[:-5].split('_'))+'Grip'; a=grip.pack(g['pose'])
        o+=[f'const FHandGrip {name}{{{vec(g["t"])}, {quat(g["R"])},','    {'+', '.join(f'{round(x,1):g}' for x in a)+'}};']
    o+=['}','']; open(out,'w').write('\n'.join(o))
main(sys.argv[1])
