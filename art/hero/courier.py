"""Build the rigid courier hierarchy using Blender's background Python."""

from pathlib import Path
import sys

import bpy

SOURCE = Path(__file__).resolve().parent
sys.path.insert(0, str(SOURCE))
sys.dont_write_bytecode = True

import flight
import linkage
import shell
from hardware import Builder
from verify import inspect


def make():
    model = Builder()
    shell.chassis(model)
    shell.helmet(model)
    shell.engine(model)
    flight.scarf(model)
    for side, s in (('L', -1), ('R', 1)):
        linkage.arms(model, side, s)
        linkage.legs(model, side, s)
        flight.wing(model, side, s)
    model.assemble()
    return model


def export(path):
    path.parent.mkdir(parents=True, exist_ok=True)
    if path.exists() and path.read_bytes()[:4] != b'glTF':
        raise ValueError('Expected an existing GLB or a new file')
    result = bpy.ops.export_scene.gltf(
        filepath=str(path),
        use_selection=True,
        export_format='GLB',
        export_yup=True,
        export_materials='EXPORT',
        export_normals=True,
        export_tangents=False,
        export_texcoords=False,
        export_apply=False,
        export_cameras=False,
        export_lights=False,
        export_animations=False,
        export_skins=False,
        export_morph=False,
        export_extras=False,
        export_shared_accessors=False,
        check_existing=False,
    )
    if 'FINISHED' not in result:
        raise RuntimeError('GLB export failed')
    inspect(path)


if __name__ == '__main__':
    args = sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
    target = Path(args[0]).resolve() if args else SOURCE.parents[1] / 'Content/Messenger/Courier.glb'
    if target.suffix.lower() != '.glb':
        raise ValueError('Output must be a GLB')
    make()
    export(target)
