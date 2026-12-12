"""Build the five rendering materials in a new Copperwake project directory.

The project includes the cooked-source assets. This script describes their
graphs and is useful for regenerating them in a clean workspace.
"""
from pathlib import Path
import unreal as ue

tools = ue.AssetToolsHelpers.get_asset_tools()
library = ue.MaterialEditingLibrary
assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
path = '/Game/Finishes'


def prop(obj, **fields):
    for key, value in fields.items():
        obj.set_editor_property(key, value)
    return obj


class Surface:
    def __init__(self, name, unlit=False, blend=None, two=False):
        self.name = name
        self.address = path + '/' + name
        if assets.does_asset_exist(self.address):
            raise RuntimeError('Generate in a clean directory, existing asset ' + self.address)
        self.material = tools.create_asset(name, path, ue.Material, ue.MaterialFactoryNew())
        if not self.material:
            raise RuntimeError('Could not create ' + name)
        prop(self.material, two_sided=two)
        if unlit:
            prop(self.material, shading_model=ue.MaterialShadingModel.MSM_UNLIT)
        if blend:
            prop(self.material, blend_mode=getattr(ue.BlendMode, 'BLEND_' + blend))

    def expression(self, key, x, y, **settings):
        typ = getattr(ue, 'MaterialExpression' + key)
        expr = library.create_material_expression(self.material, typ, x, y)
        if not expr:
            raise RuntimeError('Could not create ' + key)
        return prop(expr, **settings)

    def gain(self, name, x, y, initial=1.0):
        return self.expression('ScalarParameter', x, y, parameter_name=name, default_value=initial)

    @staticmethod
    def connect(output, target, inlet):
        source, pin = output if type(output) is tuple else (output, '')
        if not library.connect_material_expressions(source, pin, target, inlet):
            raise RuntimeError('Connection failed at ' + inlet + ' from pin ' + pin)

    def custom(self, text, x, y, dim=3, **signals):
        fields = [prop(ue.CustomInput(), input_name=key) for key in signals]
        kind = getattr(ue.CustomMaterialOutputType, 'CMOT_FLOAT' + str(dim))
        node = self.expression('Custom', x, y, inputs=fields, output_type=kind, code=text)
        for key, output in signals.items():
            self.connect(output, node, key)
        return node

    def send(self, value, target):
        source, pin = value if type(value) is tuple else (value, '')
        field = getattr(ue.MaterialProperty, 'MP_' + target)
        if not library.connect_material_property(source, pin, field):
            raise RuntimeError('Material property ' + target)

    def save(self):
        library.recompile_material(self.material)
        if not assets.save_loaded_asset(self.material, False):
            raise RuntimeError('Save failed at ' + self.address)
        if not assets.does_asset_exist(self.address):
            raise RuntimeError('Could not verify ' + self.address)
        ue.log('COPPER: material ' + self.address)


def brass():
    # The procedural meshes store colour as display-space RGB and use two
    # independent pairs of texture coordinates for light, metal and roughness.
    s = Surface('M_Enamel')
    color = s.expression('VertexColor', -970, -285)
    detail = s.expression('TextureCoordinate', -970, -60, coordinate_index=0)
    structure = s.expression('TextureCoordinate', -970, 130, coordinate_index=1)
    gain = s.gain('Radiance', -970, 310)
    rim = s.expression('Fresnel', -976, 492, exponent=3.0, base_reflect_fraction=.0)
    s.send(s.custom('return Tint * Tint;', -437, -336, Tint=color), 'BASE_COLOR')
    s.send(s.custom('return Details.y;', -437, -111, 1, Details=detail), 'METALLIC')
    s.send(s.custom('return Finish.x;', -437, 64, 1, Finish=structure), 'ROUGHNESS')
    s.send(s.expression('Constant', -421, 229, r=.30), 'SPECULAR')
    s.send(s.custom(
        '''float3 pigment = Tint * Tint;
        float3 ambient = float3(.225, .274, .379) + float3(.05,.037,.02) * Finish.y;
        float3 edge = float3(.037,.055,.086) * Rim * (.5 + Details.y);
        return pigment * (ambient + Details.x * Power) + edge;''',
        -442, 400, Tint=color, Details=detail, Finish=structure, Power=gain, Rim=rim), 'EMISSIVE_COLOR')
    s.save()


def glow(name, blend=None):
    s = Surface(name, unlit=True, blend=blend, two=True)
    color = s.expression('VertexColor', -840, -35)
    detail = s.expression('TextureCoordinate', -840, 143, coordinate_index=0)
    gain = s.gain('Radiance', -840, 352)
    s.send(s.custom('return Tint * Tint * Details.x * Power;', -415, 0,
                    Tint=color, Details=detail, Power=gain), 'EMISSIVE_COLOR')
    if blend:
        s.send((color, 'A'), 'OPACITY')
    s.save()


def sky():
    shader = (Path(__file__).parent / 'orbital.hlsl').read_text(encoding='utf-8')
    address = path + '/M_OrbitalSky'
    if assets.does_asset_exist(address):
        material = assets.load_asset(address)
        nodes = [expr for expr in library.get_material_expressions(material)
                 if isinstance(expr, ue.MaterialExpressionCustom)]
        if len(nodes) != 1:
            raise RuntimeError('Unexpected sky graph')
        old = nodes[0].get_editor_property('code')
        if shader != old:
            prop(nodes[0], code=shader)
            library.recompile_material(material)
            if not assets.save_loaded_asset(material, False):
                raise RuntimeError('Update failed at ' + address)
            if nodes[0].get_editor_property('code') != shader:
                raise RuntimeError('Unexpected sky code')
        ue.log('COPPER: checked sky material')
        return
    s = Surface('M_OrbitalSky', unlit=True, two=True)
    prop(s.material, is_sky=True)
    view = s.expression('CameraVectorWS', -945, -65)
    day = s.gain('Sunrise', -944, 138, .0)
    time = s.gain('Wind', -943, 318, .0)
    s.send(s.custom(shader, -400, 0, Eye=view, Dawn=day, Breeze=time), 'EMISSIVE_COLOR')
    s.save()


if not assets.does_asset_exist(path + '/M_Enamel'):
    brass()
for label, mode in [('M_Pigment', None), ('M_Mist', 'TRANSLUCENT'), ('M_Firefly', 'ADDITIVE')]:
    if not assets.does_asset_exist(path + '/' + label):
        glow(label, mode)
sky()
ue.log('COPPER: all finishes ready')
