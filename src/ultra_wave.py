"""Render four native-resolution Cycles passes. From the project directory:
blender -b --factory-startup -t 10 --python-exit-code 1 -P src/ultra_wave.py -- 16000 5.0 12
"""
from pathlib import Path
import sys, math
import numpy as np

src = Path(__file__).resolve().parent
sys.path.insert(0, str(src))
import echo

width, density, samples = sys.argv[sys.argv.index('--') + 1:]
bands = 4
dest = [echo.work / f'ultra-band-{i}.png' for i in range(bands)]
if any(p.exists() for p in dest):
    raise FileExistsError('Remove intermediate render bands before starting a new render')

# Reuse the camera, exact AgX response, optix setup and pressure shader of the
# production renderer. Only the camera position and tile bounds differ.
source = (src / 'echo_render.py').read_text(encoding='utf-8')
setup, draw = source.split('for sign in (1,-1):\n', 1)
attach, render = draw.split('bpy.ops.render.render(write_still=True)')
assert not render.strip()
attach = 'for sign in (1,-1):\n' + attach.replace('data=echo.points(sign,D)', 'data=band(sign)')
for code in ['data=band(sign)', 'sc.render.filepath']:
    assert code in setup + attach

# Preserve the entire existing point set and interleave a second independent
# stratified set. Halving projected grain area keeps the optical depth.
d = float(density)
grain = d**(-.29)
field = {}
for side in (1,-1):
    first = echo.points(side, d)
    extra = [echo.wave(side, int(d*360000), 909+25*i+side, grain) for i in range(12,24)]
    extra.append(echo.signal(side, int(d*120000), 1979+side, grain))
    field[side] = np.concatenate([first]+extra, axis=0)
    del first, extra
    field[side][:,3] *= math.sqrt(.5)
    print('Unique spheres', side, len(field[side]), flush=True)

for i, out in enumerate(dest):
    exec(compile(setup, 'echo_render.py', 'exec'))
    sc.render.resolution_y = W*3//(2*bands)
    sc.render.filepath = str(out)
    cam.ortho_scale = 1.0
    span = 1.5/bands
    top = .75 - i*span
    sc.camera.location = (0,top-span*.5,2)
    def band(sign):
        cloud = field[sign]
        # Keep the entire footprint of any sphere straddling the boundary.
        y, radius = cloud[:,1], cloud[:,3]+2/W
        return cloud[(y+radius>top-span) & (y-radius<top)]
    exec(compile(attach, 'echo_render.py', 'exec'))
    bpy.ops.render.render(write_still=True)
    assert out.exists()
