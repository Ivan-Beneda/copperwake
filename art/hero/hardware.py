"""Mesh construction for the Copperwake courier. Run from courier.py in Blender."""

from math import cos, sin, tau, copysign

import bmesh
import bpy
from mathutils import Vector

X = Vector((1, 0, 0))
Y = Vector((0, 1, 0))
Z = Vector((0, 0, 1))
ORIGIN = Vector((0, 0, 0))

# sRGB, roughness, metallic, emissive intensity.
FINISHES = {
    'Ink':        ('182034', .46, .22, 0),
    'Soot':       ('342531', .69, .23, 0),
    'Steel':      ('49546a', .32, .76, 0),
    'Petrol':     ('155358', .28, .4, 0),
    'Jade':       ('24877c', .27, .33, 0),
    'Verdigris':  ('75b69b', .27, .39, 0),
    'Bronze':     ('7e4025', .39, .74, 0),
    'Copper':     ('b95b2b', .34, .68, 0),
    'Brass':      ('d99339', .31, .75, 0),
    'Gilt':       ('ffcd6a', .25, .66, 0),
    'Silk':       ('ffe8a6', .49, .11, 0),
    'Amber':      ('efa543', .36, .34, 0),
    'Cord':       ('772537', .85, .01, 0),
    'Scarlet':    ('db3830', .7, .01, 0),
    'Flame':      ('ff692d', .56, .06, 0),
    'Glass':      ('10172e', .14, .21, 0),
    'Glint':      ('314c6d', .22, .45, 0),
    'HoneyLight': ('ffb52e', .24, .12, .83),
    'ArcLight':   ('6df8d6', .23, .15, .81),
    'SunLight':   ('fff1a7', .2, .07, 1),
}
material_cache = {}


def material(name):
    if name in material_cache:
        return material_cache[name]
    code, roughness, metal, intensity = FINISHES[name]

    def channel(i):
        v = int(code[i:i+2], 16)/255
        return v/12.92 if v <= .04045 else ((v+.055)/1.055)**2.4

    color = tuple(channel(i) for i in (0, 2, 4)) + (1,)
    m = bpy.data.materials.new(name)
    if m.node_tree is None:
        m.use_nodes = True
    m.diffuse_color = color
    m.metallic = metal
    m.roughness = roughness
    inputs = m.node_tree.nodes.get('Principled BSDF').inputs
    inputs['Base Color'].default_value = color
    inputs['Metallic'].default_value = metal
    inputs['Roughness'].default_value = roughness
    if intensity:
        inputs['Emission Color'].default_value = color
        inputs['Emission Strength'].default_value = intensity
    material_cache[name] = m
    return m


def basis(axis, hint=X):
    w = Vector(axis).normalized()
    u = Vector(hint)
    if abs(u.dot(w)) > .985:
        u = Y if abs(w.y) < .98 else Z
    u = (u - w * u.dot(w)).normalized()
    return u, w.cross(u), w


def rounded(x, power):
    return copysign(abs(x)**power, x)


class Part:
    """One local pivot and one mesh. Parts use absolute construction coordinates."""

    def __init__(self, builder, name, center, parent):
        self.builder = builder
        self.name = name
        self.center = Vector(center)
        self.parent = parent
        self.vertices = []
        self.faces = []
        self.tags = []
        self.finishes = {}
        self.obj = None

    def points(self, pts):
        base = len(self.vertices)
        self.vertices.extend(Vector(p) - self.center for p in pts)
        return list(range(base, len(self.vertices)))

    def face(self, ids, paint, smooth=False):
        self.tags.append((self.finishes.setdefault(paint, len(self.finishes)), smooth))
        self.faces.append(ids)

    def skin(self, rows, color, *, loop=False, cap=None, smooth=True, bands=None):
        """Join corresponding vertices of circular cross sections."""
        ids = [self.points(row) for row in rows]
        if not loop:
            self.face(ids[0][::-1], cap or color)
            self.face(ids[-1], cap or color)
        for k in range(len(rows) - (0 if loop else 1)):
            a = ids[k]
            b = ids[(k+1) % len(ids)]
            paint = bands[k] if bands else color
            for i in range(len(a)):
                self.face([a[i-1], a[i], b[i], b[i-1]], paint, smooth)

    def lathe(self, center, axis, profile, color, n=16, power=1, **options):
        u, v, w = basis(axis)
        c = Vector(center)
        section = [(rounded(cos(tau*i/n), power), rounded(sin(tau*i/n), power))
                   for i in range(n)]
        rows = []
        for sample in profile:
            h, rx = sample[:2]
            ry = rx if len(sample) < 3 else sample[2]
            rows.append([c + w*h + u*(x*rx) + v*(y*ry) for x, y in section])
        self.skin(rows, color, **options)

    def oval(self, center, radius, color, n=12, steps=7, power=1):
        a,b,c = (radius,)*3 if isinstance(radius, (float, int)) else radius
        profile = []
        for i in range(steps):
            t = (i+1)*tau/(2*(steps+1))
            profile.append((-c*cos(t), a*sin(t), b*sin(t)))
        self.lathe(center, Z, profile, color, n, power)

    def rod(self, start, end, radius, color, n=10, *, r2=None, rim=0, cap=None, smooth=True):
        a, b = Vector(start), Vector(end)
        h = (b-a).length
        tail = radius if r2 is None else r2
        if rim:
            t = min(h*.3, rim, min(radius, tail)*.37)
            profile = [(0,radius-t), (t,radius), (h-t,tail), (h,tail-t)]
        else:
            profile = [(0,radius), (h,tail)]
        self.lathe(a, b-a, profile, color, n, cap=cap, smooth=smooth)

    def ring(self, center, axis, radius, gauge, color, n=20, sides=6, ratio=1):
        u, v, w = basis(axis)
        c = Vector(center)
        rows = []
        for i in range(n):
            t = tau*i/n
            normal = (u*cos(t)*ratio + v*sin(t)).normalized()
            base = c + radius*(u*cos(t) + ratio*v*sin(t))
            rows.append([base + gauge*(normal*cos(tau*j/sides) + w*sin(tau*j/sides))
                         for j in range(sides)])
        self.skin(rows, color, loop=True)

    def tube(self, path, radius, color, n=7, hint=Z):
        pts = [Vector(p) for p in path]
        rows = []
        for i, p in enumerate(pts):
            direction = pts[min(len(pts)-1,i+1)] - pts[max(i-1,0)]
            u,v,_ = basis(direction,hint)
            rows.append([p+radius*(u*cos(tau*j/n)+v*sin(tau*j/n)) for j in range(n)])
        self.skin(rows,color)

    def prism(self, vertices, offset, color, edge=None):
        pts = [Vector(v) for v in vertices]
        self.skin([pts,[v+Vector(offset) for v in pts]],edge or color,cap=color,smooth=False)

    def plate(self, x, y, z, outline, depth, color, edge=None):
        self.prism([(x+u,y,z+v) for u,v in outline],(0,depth,0),color,edge)

    def bolt(self, center, axis, radius=.009, color='Gilt'):
        c = Vector(center)
        end = c + Vector(axis).normalized() * (radius*.5)
        self.rod(c, end, radius, 'Bronze', 6, r2=radius*.9, cap=color, smooth=False)

    def assemble(self):
        mesh = bpy.data.meshes.new(self.name)
        mesh.from_pydata([tuple(v) for v in self.vertices], [], self.faces)
        for name in self.finishes:
            mesh.materials.append(material(name))
        for poly, (index, smooth) in zip(mesh.polygons, self.tags):
            poly.material_index = index
            poly.use_smooth = smooth
        mesh.update()
        bm = bmesh.new()
        bm.from_mesh(mesh)
        bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
        bmesh.ops.triangulate(bm, faces=list(bm.faces), quad_method='BEAUTY', ngon_method='BEAUTY')
        assert all(face.calc_area() > 1e-12 for face in bm.faces), self.name
        assert all(edge.is_manifold for edge in bm.edges), self.name
        bm.to_mesh(mesh)
        bm.free()
        if mesh.validate(verbose=True):
            raise ValueError('Invalid geometry on ' + self.name)
        mesh.update()
        self.obj = bpy.data.objects.new(self.name, mesh)
        self.builder.collection.objects.link(self.obj)
        parent_center = ORIGIN
        if self.parent is not None:
            self.obj.parent = self.parent.obj
            parent_center = self.parent.center
        self.obj.location = self.center - parent_center
        self.obj.select_set(True)
        return len(mesh.polygons)


class Builder:
    def __init__(self):
        self.parts = {}
        self.collection = bpy.data.collections.new('The messenger')
        bpy.context.scene.collection.children.link(self.collection)

    def add(self, name, center, parent='Body'):
        assert name not in self.parts
        root = self.parts[parent] if parent else None
        self.parts[name] = Part(self, name, center, root)
        return self.parts[name]

    def assemble(self):
        bpy.ops.object.select_all(action='DESELECT')
        count = sum(p.assemble() for p in self.parts.values())
        bpy.context.view_layer.objects.active = self.parts['Body'].obj
        bpy.context.view_layer.update()
        print('Courier', len(self.parts), 'rigid meshes and', count, 'triangles')
