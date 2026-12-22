"""Writes the demo's .yy files and GMImageFormats.yyp by hand (never gm-cli resourcetool): python tools/gen_demo_yy.py"""
import os, sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
G = os.path.join(ROOT, 'source', 'GMImageFormats_gml')
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from demo_templates import *

# event file -> (number, type)
EV = {"Create_0": (0, 0), "Step_0": (0, 3), "Draw_0": (0, 8), "Draw_64": (64, 8), "Draw_75": (75, 8), "CleanUp_0": (0, 12), "Other_72": (72, 7)}
d = os.path.join(G, 'objects', 'obj_if_app')
write(os.path.join(d, 'obj_if_app.yy'), object_yy('obj_if_app', [EV[f[:-4]] for f in sorted(os.listdir(d)) if f.endswith('.gml')], None))
SCRIPTS = ["scr_if_demo", "scr_if_tests"]
for s in SCRIPTS + ['GMImageFormats_Tools']:
    write(os.path.join(G, 'scripts', s, s + '.yy'), script_yy(s))
write(os.path.join(G, 'rooms', 'rm_if_demo', 'rm_if_demo.yy'), room_yy('rm_if_demo', ['obj_if_app']))

res = [("ExtensionCore", "extensions/ExtensionCore/ExtensionCore.yy"), ("GMImageFormats", "extensions/GMImageFormats/GMImageFormats.yy")]
res += [(s, f"scripts/{s}/{s}.yy") for s in ["ExtensionCore_api", "ExtensionCore_exports", "GMImageFormats_API", "GMImageFormats_Tools"] + SCRIPTS]
res += [("obj_if_app", "objects/obj_if_app/obj_if_app.yy"), ("rm_if_demo", "rooms/rm_if_demo/rm_if_demo.yy")]
res += [(f, f"fonts/{f}/{f}.yy") for f in ["fnt_if", "fnt_if_mono"]]  # tools/make_fonts.py
files = [(f, n) for f in ["gmif_tests"] for n in sorted(os.listdir(os.path.join(G, 'datafiles', f)))]
write(os.path.join(G, 'GMImageFormats.yyp'), project_yy('GMImageFormats', res, ['rm_if_demo'], files))
print('ok', len(res), 'resources')
