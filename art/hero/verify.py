"""Check the model contract without requiring Blender or a third-party parser."""

from pathlib import Path
import json
import math
import struct
import sys


def hierarchy():
    tree = {'Body': None, 'Head': 'Body', 'Pack': 'Body', 'Rotor': 'Pack',
            'ScarfA': 'Body', 'ScarfB': 'ScarfA', 'ScarfC': 'ScarfB'}
    for side in ('_L', '_R'):
        tree['Eye'+side] = 'Head'
        tree['UpperArm'+side] = 'Body'
        tree['Forearm'+side] = 'UpperArm'+side
        tree['Hand'+side] = 'Forearm'+side
        tree['Thigh'+side] = 'Body'
        tree['Shin'+side] = 'Thigh'+side
        tree['Foot'+side] = 'Shin'+side
        tree['Wing'+side] = 'Pack'
        tree['WingTip'+side] = 'Wing'+side
    return tree


def faces_outward(points, normals, indices):
    """The renderer derives its triangle winding from the vertex normals."""
    for i in range(0, len(indices), 3):
        a, b, c = (j[0] for j in indices[i:i+3])
        ux, uy, uz = (x-y for x, y in zip(points[b], points[a]))
        vx, vy, vz = (x-y for x, y in zip(points[c], points[a]))
        cross = (uy*vz - uz*vy, uz*vx - ux*vz, ux*vy - uy*vx)
        if max(map(abs, cross)) <= 1e-8:
            return False
        normal = (sum(coords) for coords in zip(normals[a], normals[b], normals[c]))
        if sum(x*y for x, y in zip(cross, normal)) <= 0:
            return False
    return True


def inspect(path):
    if not __debug__:
        raise RuntimeError('Run the verifier with Python assertions enabled')
    data = path.read_bytes()
    magic, version, length, size, tag = struct.unpack_from('<4sIII4s', data)
    assert magic == b'glTF' and version == 2 and length == len(data) and tag == b'JSON'
    payload_size, tag = struct.unpack_from('<I4s', data, 20 + size)
    assert tag == b'BIN\x00' and payload_size + size + 28 == len(data)
    scene = json.loads(data[20:20+size])
    buffer = memoryview(data)[28+size:]
    assert len(scene['buffers']) == 1 and 'uri' not in scene['buffers'][0]
    assert 0 <= payload_size - scene['buffers'][0]['byteLength'] <= 3
    assert not any(k in scene for k in ('images', 'textures', 'animations', 'skins'))
    assert len(data) < 2500000, 'Model exceeded its byte budget'
    nodes = scene['nodes']
    names = [node['name'] for node in nodes]
    expected = hierarchy()
    assert set(names) == set(expected) and len(nodes) == len(expected), names
    assert len(scene['meshes']) == len(expected)
    assert sorted(n['mesh'] for n in nodes) == list(range(len(nodes)))
    assert len(scene['scenes']) == 1 and scene['scenes'][0]['nodes'] == [names.index('Body')]
    parents = {names[c]: n['name'] for n in nodes for c in n.get('children', [])}
    assert sum(len(n.get('children', [])) for n in nodes) == len(expected) - 1
    assert all(parents.get(k) == v for k, v in expected.items()), parents

    lights = set()
    for material in scene['materials']:
        pbr = material['pbrMetallicRoughness']
        color = pbr['baseColorFactor']
        assert len(color) == 4 and color[3] == 1 and all(0 <= c <= 1 for c in color)
        if 'emissiveFactor' in material:
            assert max(material['emissiveFactor']) > 0
            lights.add(material['name'])
    assert lights == {'ArcLight', 'SunLight', 'HoneyLight'}

    def values(index, vector=False):
        a = scene['accessors'][index]
        view = scene['bufferViews'][a['bufferView']]
        assert view['buffer'] == 0 and 'sparse' not in a and 0 < a['count'] <= 500000
        if vector:
            assert a['type'] == 'VEC3' and a['componentType'] == 5126
            layout = struct.Struct('<3f')
        else:
            assert a['type'] == 'SCALAR'
            layout = struct.Struct({5121: '<B', 5123: '<H', 5125: '<I'}[a['componentType']])
        offset = a.get('byteOffset', 0)
        step = view.get('byteStride', layout.size)
        assert offset >= 0 and step >= layout.size
        assert offset + (a['count'] - 1) * step + layout.size <= view['byteLength']
        start = view.get('byteOffset', 0)
        assert start >= 0 and start + view['byteLength'] <= scene['buffers'][0]['byteLength']
        return [layout.unpack_from(buffer, start + offset + i*step) for i in range(a['count'])]

    def position(name):
        delta = nodes[names.index(name)].get('translation', [0, 0, 0])
        assert len(delta) == 3 and all(math.isfinite(x) for x in delta)
        base = position(parents[name]) if name in parents else (0,0,0)
        return [x+y for x,y in zip(delta,base)]

    # These rest pivots drive the leg solver in CourierPose.h.
    assert math.dist(position('Body'), (0, .425, 0)) < 1e-5
    for suffix, x in (('_L', -.09), ('_R', .09)):
        for name, y in (('Thigh', .425), ('Shin', .25), ('Foot', .075)):
            assert math.dist(position(name + suffix), (x, y, 0)) < 1e-5

    low, high, triangles, primitives = 1e4, -1e4, 0, 0
    for node in nodes:
        assert not any(key in node for key in ('matrix', 'rotation', 'scale'))
        height = position(node['name'])[1]
        batches = scene['meshes'][node['mesh']]['primitives']
        assert batches
        for prim in batches:
            assert prim.get('mode', 4) == 4 and 0 <= prim['material'] < len(scene['materials'])
            attrs = prim['attributes']
            assert set(attrs) == {'POSITION', 'NORMAL'}
            points = values(attrs['POSITION'], vector=True)
            normals = values(attrs['NORMAL'], vector=True)
            idx = values(prim['indices'])
            assert idx and len(idx) % 3 == 0 and max(idx)[0] < len(points)
            assert all(math.isfinite(x) for v in points for x in v)
            assert len(normals) == len(points)
            assert all(.99 < sum(x*x for x in v) < 1.01 for v in normals), node['name']
            assert faces_outward(points, normals, idx), node['name']
            low = min(low, height+min(p[1] for p in points))
            high = max(high, height+max(p[1] for p in points))
            triangles += len(idx)//3
            primitives += 1
    assert abs(low) < .001 and 1.14 < high < 1.16, (low, high)
    print(f'{len(nodes)} joints, {primitives} batches, {triangles} triangles, '
          f'{len(data)} bytes, {high-low:.3f} metres')


if __name__ == '__main__':
    default = Path(__file__).resolve().parents[2] / 'Content/Messenger/Courier.glb'
    inspect(Path(sys.argv[1]) if len(sys.argv)>1 else default)
