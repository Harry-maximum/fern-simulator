"""Blender 4.5 LTS. Rebuild the studio and the botanical surfaces from FRN1."""
import sys
from pathlib import Path
import math
import json
import bpy
import numpy as np
from mathutils import Vector

args = sys.argv[sys.argv.index("--")+1:]
source, target = map(Path, args[:2])
source, target = source.resolve(), target.resolve()
target.mkdir(parents=True, exist_ok=True)
quick = "--draft" in args
views = next((a.split("=")[1].split(",") for a in args if a.startswith("--views=")), ["portrait"])
record = json.loads((source/"sample.json").read_text())
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = "CYCLES"
scene.cycles.samples = 5 if quick else 32
scene.cycles.max_bounces = 5
scene.cycles.use_denoising = True
scene.cycles.seed = 514
scene.view_settings.view_transform = "AgX"
scene.view_settings.look = "AgX - Medium High Contrast"
scene.render.image_settings.file_format = "PNG"
scene.render.film_transparent = False
scene.render.resolution_percentage = 100
scene.render.use_stamp_filename = False
scene.world = bpy.data.worlds.new("Atrium")
scene.world.use_nodes = True
world = scene.world.node_tree.nodes.get("Background")
world.inputs[0].default_value = (.49, .59, .62, 1)
world.inputs[1].default_value = .46

def collection(label):
    obj = bpy.data.collections.new(label)
    scene.collection.children.link(obj)
    return obj

specimen = collection("01   /   Platycerium veitchii")
details = collection("02   /   Stellate hairs & fibres")
support = collection("03   /   Mount")
studio = collection("04   /   Photography")
rng = np.random.default_rng(42)

def read(name):
    with (source / (name+".frn")).open("rb") as f:
        sig, n, t = np.fromfile(f, "<u4", 3)
        assert sig == 0x314e5246
        v = np.fromfile(f, "<9f", n)
        faces = np.fromfile(f, "<3i", t)
    # Y up to Z up, proper rotation
    points = v[:, [0, 2, 1]].copy()
    points[:, 1] *= -1
    return points, faces, v

def mesh(name, points, faces, parent, colors=None):
    m = bpy.data.meshes.new(name)
    m.vertices.add(len(points))
    m.vertices.foreach_set("co", np.asarray(points, np.float32).ravel())
    m.loops.add(faces.size)
    m.loops.foreach_set("vertex_index", np.asarray(faces, np.int32).ravel())
    m.polygons.add(len(faces))
    m.polygons.foreach_set("loop_start", np.arange(0, faces.size, 3, dtype=np.int32))
    m.polygons.foreach_set("use_smooth", np.ones(len(faces), dtype=bool))
    m.update()
    if colors is not None:
        attr = m.color_attributes.new("Pigment", "FLOAT_COLOR", "POINT")
        attr.data.foreach_set("color", np.ascontiguousarray(colors, dtype=np.float32).ravel())
    obj = bpy.data.objects.new(name, m)
    parent.objects.link(obj)
    return obj

def material(name, base=None, rough=.76):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    tree = mat.node_tree
    add, link = tree.nodes.new, tree.links.new
    bs = tree.nodes.get("Principled BSDF")
    bs.inputs["Roughness"].default_value = rough
    if base:
        bs.inputs["Base Color"].default_value = (*base, 1)
        mat.diffuse_color = (*base, 1)
        return mat
    pigment = add("ShaderNodeVertexColor")
    pigment.layer_name = "Pigment"
    coord = add("ShaderNodeTexCoord")
    size = add("ShaderNodeVectorMath")
    size.operation = "MULTIPLY"
    size.inputs[1].default_value = (5., 1., .27) if name == "walnut" else (1., 1., 1.)
    link(coord.outputs["Object"], size.inputs[0])
    def noise(scale, detail=4., rough=.62):
        tex = add("ShaderNodeTexNoise")
        tex.inputs["Scale"].default_value = scale
        tex.inputs["Roughness"].default_value = rough
        tex.inputs["Detail"].default_value = detail
        link(size.outputs[0], tex.inputs["Vector"])
        return tex.outputs["Fac"]
    def ramp(socket, lo, hi, dark, light):
        grad = add("ShaderNodeValToRGB")
        grad.color_ramp.interpolation = "EASE"
        for knot, pos, rgb in zip(grad.color_ramp.elements, (lo, hi), (dark, light)):
            knot.position = pos
            knot.color = (*rgb, 1.)
        link(socket, grad.inputs[0])
        return grad.outputs[0]
    def modulate(colour, multiplier, weight):
        node = add("ShaderNodeMixRGB")
        node.blend_type = "MULTIPLY"
        node.inputs[0].default_value = weight
        link(colour, node.inputs[1])
        link(multiplier, node.inputs[2])
        return node.outputs[0]
    coat = name == "shield_new" or name.startswith("antler")
    fleck = noise(183 if coat else 105, 5., .61)
    fine = noise(2950 if coat else 968, 2.)
    fine_spots = ramp(fine, .36, .65, (.58, .63, .57), (1.06, 1.07, 1.07))
    cloud = ramp(fleck, .34, .67, (.69,.736,.69) if coat else (.313,.31,.296), (1.,1.,1.))
    color = modulate(pigment.outputs["Color"], cloud, .68 if coat else .91)
    color = modulate(color, fine_spots, .58 if coat else .35)
    if name == "shield_new":
        # Open pores under the silvery mat. Large and small islands have
        # different contrast, so zooming in reveals another scale of detail.
        flake = ramp(noise(1093, 2.), .29, .54, (.64,.735,.63), (1.05,1.04,1.04))
        color = modulate(color, flake, .37)
    elif name.startswith("antler"):
        flake = ramp(noise(401, 2.), .38, .50, (.079,.09,.075), (1.,1.,1.))
        color = modulate(color, flake, .54)
    if name.startswith("antler"):
        geometry = add("ShaderNodeNewGeometry")
        mask = add("ShaderNodeMath")
        mask.operation = "MULTIPLY"
        link(geometry.outputs["Backfacing"], mask.inputs[0])
        link(pigment.outputs["Alpha"], mask.inputs[1])
        patch = add("ShaderNodeMixRGB")
        link(mask.outputs[0], patch.inputs[0])
        link(color, patch.inputs[1])
        patch.inputs[2].default_value = (.227, .073, .015, 1.)
        color = patch.outputs[0]
    link(color, bs.inputs["Base Color"])
    bump = add("ShaderNodeBump")
    bump.inputs["Distance"].default_value = .000126 if coat else .00041
    bump.inputs["Strength"].default_value = .49 if coat else .54
    link(fine, bump.inputs["Height"])
    relief = add("ShaderNodeBump")
    relief.inputs["Distance"].default_value = .00045 if coat else .00096
    relief.inputs["Strength"].default_value = .32
    link(fleck, relief.inputs["Height"])
    link(bump.outputs[0], relief.inputs["Normal"])
    link(relief.outputs[0], bs.inputs["Normal"])
    if coat or name == "shield_old":
        bs.inputs["Sheen Weight"].default_value = .45 if coat else .07
        bs.inputs["Sheen Roughness"].default_value = .62
        bs.inputs["Specular IOR Level"].default_value = .2
        bs.inputs["Sheen Tint"].default_value = (.813, .87, .84, 1)
        out = tree.nodes.get("Material Output")
        transmit = add("ShaderNodeBsdfTranslucent")
        link(color, transmit.inputs["Color"])
        mix = add("ShaderNodeMixShader")
        mix.inputs[0].default_value = .22
        link(bs.outputs[0], mix.inputs[1])
        link(transmit.outputs[0], mix.inputs[2])
        link(mix.outputs[0], out.inputs[0])
    # Lay out generated node trees by depth for inspection
    levels = {}
    def level(n, depth):
        if levels.get(n, -1) >= depth:
            return
        levels[n] = depth
        for pin in n.inputs:
            for arc in pin.links:
                level(arc.from_node, depth+1)
    level(tree.nodes.get("Material Output"), 0)
    for d in set(levels.values()):
        for j, node in enumerate(n for n in levels if levels[n] == d):
            node.location = (580-310*d, -560*j)
    return mat

def unit(a):
    return a / np.maximum(1e-12, np.linalg.norm(a, axis=1, keepdims=True))

def hairs(name, p, f):
    # Sparse explicit stars for silhouettes. Shading models the unresolved coat.
    a, b, c = p[f.T]
    cross = np.cross(b-a, c-a)
    area = np.linalg.norm(cross, axis=1)*.5
    moss = name == "sphagnum"
    if moss:
        # Fibres adhere to the mound, never the empty corners of its XY patch.
        area[(a[:,1] > -.0009) | (a[:,2] > .057)] = 0
    n = 5900 if moss else int(area.sum()*320000)
    pick = rng.choice(len(a), n, p=area/area.sum())
    normal = unit(cross[pick])
    d = rng.dirichlet([1., 1., 1.], n)
    root = a[pick]*d[:, :1]+b[pick]*d[:, 1:2]+c[pick]*d[:, 2:]
    e = unit(np.cross(normal, rng.normal(size=(n, 3))))
    v = np.cross(normal, e)
    count = 3 if moss else 8
    al = np.arange(count)[None, :]*2*math.pi/count + rng.uniform(-.19, .19, (n, count))
    tangent = (np.cos(al)[:, :, None]*e[:, None]+np.sin(al)[:, :, None]*v[:, None]).reshape(-1, 3)
    ax = normal.repeat(count, axis=0)
    o = root.repeat(count, axis=0)
    side = np.cross(ax, tangent)
    if moss:
        w = rng.uniform(.00009, .00032, (n*count, 1))
        length = rng.uniform(.001, .005, (n*count, 1))
    else:
        w = rng.uniform(.0000125, .000020, (n*count, 1))
        length = rng.uniform(.00038, .000565, (n*count, 1))
    tip = o + length*(tangent*.87 + ax*rng.uniform(.18, .54, (n*count, 1)))
    mid = o + .49*(tip-o) + ax*length*.21
    points = np.stack((o-w*side, o+w*side, mid-w*side, mid+w*side, tip), axis=1)
    faces = (np.array([[0,1,2],[2,1,3],[2,3,4]])[None]+5*np.arange(n*count)[:, None, None]).reshape(-1, 3)
    obj = mesh(name+" · micro", points.reshape(-1, 3), faces, details)
    obj.data.materials.append(material(name+" · fibre", (.28,.196,.063) if moss else (.68,.734,.601)))
    return obj

for item in record["meshes"]:
    name = item["id"]
    mount = name in ["walnut", "sphagnum"]
    p, f, v = read(name)
    ob = mesh(name, p, f, support if mount else specimen, v[:, 3:7])
    ob.data.materials.append(material(name))
    ob["one_sided_area_cm2"] = item["area"]*10000
    ob["organ_id"] = name
    ob["provenance"] = "procedural / veitchii-m0.2"
    if not quick and name not in ["walnut", "shield_old"]:
        hairs(name, p, f)
    if not mount:
        uv = ob.data.uv_layers.new(name="Lamina")
        uv.data.foreach_set("uv", np.ascontiguousarray(v[f.ravel(), 7:9]).ravel())
        rim = ob.modifiers.new("Paper edge 0.21 mm", "SOLIDIFY")
        rim.thickness = .00021
        rim.use_rim_only = True
        rim.offset = -1

def aim(obj, pos, center):
    obj.location = pos
    obj.rotation_euler = (Vector(center)-Vector(pos)).to_track_quat("-Z","Y").to_euler()

def light(name, pos, watts, size, rgb):
    data = bpy.data.lights.new(name, "AREA")
    data.energy, data.shape, data.size, data.color = watts, "DISK", size, rgb
    o = bpy.data.objects.new(name, data)
    studio.objects.link(o)
    aim(o, pos, (0,-.05,.1))
    return o

light("Window", (-.47,-.57,.72), 10.4, .53, (1.,.956,.82))
light("Sky", (.56,-.37,.14), 4.3, .53, (.72,.846,1.))
light("Edge", (.24,.18,.52), 10.2, .34, (1.,.944,.806))
light("Leaf return", (-.09,-.46,-.22), 2.35, .44, (1.,.99,.85))
camera = bpy.data.cameras.new("Plate 01")
camera.type = "ORTHO"
camera.clip_start = .001
cam = bpy.data.objects.new("Lens", camera)
studio.objects.link(cam)
scene.camera = cam
back = mesh("Slate",np.array([[-3,0,-3],[3,0,-3],[3,0,3],[-3,0,3]]),
            np.array([[0,1,2],[0,2,3]]),studio)
back.data.materials.append(material("Graphite",(.012,.026,.023)))
scene["experiment"] = json.dumps(record, ensure_ascii=False)
for view in views:
    specimen.hide_render = False
    support.hide_render = view in ("fork","reverse","crown","shield","macro","teeth","base")
    for ob in list(specimen.objects)+list(details.objects):
        ob.hide_render = ((view == "fork" and not ob.name.startswith("antler_0")) or
                          (view == "reverse" and not ob.name.startswith("antler_1")) or
                          (view in ("crown","shield","macro","teeth","base") and not ob.name.startswith("shield_new")))
    pose = {
        "register": ((0,-.074,.0948), (0,-1.,0), .432, 1380, 2160),
        "portrait": ((.086,-.13,.098), (.135,-1.,.036), .562, 1950, 2070),
        "side": ((.075,-.150,.098), (.88,-.62,.24), .605, 1690, 1800),
        "fork": ((.166,-.213,.070), (.21,-1.,.62), .36, 1550, 1190),
        "reverse": ((.073,-.111,.166), (.18,-1.,.04), .372, 1210, 1670),
        "shield": ((-.027,-.051,.087), (-.12,-1.,.105), .421, 1510, 2110),
        "crown": ((-.028,-.054,.183), (.04,-1.,.065), .226, 1900, 1810),
        "macro": ((-.0146,-.086,.245), (-.40,-1.,.30), .019, 1790, 1310),
        "teeth": ((.019,-.067,.218), (-.07,-1.,.148), .112, 1770, 1490),
        "base": ((-.012,-.052,-.003), (.112,-1.,.069), .17, 1460, 1340),
        "front": ((.079,-.096,.099), (0.,-1.,.0), .565, 1440, 1620)
    }[view]
    center, offset, camera.ortho_scale, w, h = pose
    aim(cam, Vector(center)+Vector(offset), center)
    back.location = Vector(center)-.33*Vector(offset).normalized()
    back.rotation_euler = Vector(offset).to_track_quat("-Y", "Z").to_euler()
    scene.render.resolution_x = w//2 if quick else w
    scene.render.resolution_y = h//2 if quick else h
    scene.render.filepath = str(target/(view+".png"))
    if view == "portrait" and not quick:
        for screen in bpy.data.screens:
            for area in screen.areas:
                if area.type == "VIEW_3D":
                    space = area.spaces.active
                    space.region_3d.view_distance = .68
                    space.region_3d.view_location = center
                    space.region_3d.view_perspective = "CAMERA"
                    space.overlay.show_overlays = False
                    space.shading.color_type = "VERTEX"
        bpy.ops.wm.save_as_mainfile(filepath=str(target/"Veitchii.blend"), compress=True)
    bpy.ops.render.render(write_still=True)
