"""Unreal Python commandlet. Write the held meshes as JSON to ZOMB_STAGE for grips.py."""

import json, os
import unreal

S = os.environ["ZOMB_STAGE"]
os.makedirs(S, exist_ok=True)
L = {
    "Pistol": ["PistolFrame", "PistolSlide", "PistolMagazine", "PistolHammer", "PistolTrigger"],
    "Shotgun": ["ShotgunBody", "ShotgunCarrier", "ShotgunTrigger", "ShotgunShell"],
    "Axe": ["WoodenAxe"],
}
for d, ns in L.items():
    for n in ns:
        m = unreal.load_asset(f"/Game/{d}/SM_{n}")
        secs = []
        for s in range(m.get_num_sections(0)):
            v, t, nn, uv, tg = unreal.ProceduralMeshLibrary.get_section_from_static_mesh(m, 0, s)
            secs.append(dict(v=[[p.x, p.y, p.z] for p in v], t=list(t)))
        json.dump(secs, open(f"{S}/{n}.json", "w"))
        unreal.log(f'EXPORTED {n} {[len(x["v"]) for x in secs]}')
