extends Node3D
# A read-only viewer. The C++ process owns the time integration and the mesh.
const LEAF = preload("res://leaf.gdshader")
const INK = Color("213c32")
const PAPER = Color("f4f3e9")
const DIM = Color("65756a")
const MINT = Color("c2df9c")
const GREEN = Color("396348")
const PITCH = 0.115
var settings = {"days":76, "plant":0, "ppfd":300, "interval":3, "feed":120, "seed":42, "dry":0, "weather":0.0}
var nodes = [Node3D.new(), Node3D.new()]
var records = [{},{}]
var current = 0
var compare = false
var gray = false
var yaw = -.19
var pitch = PITCH
var zoom = 1.0
var pan = Vector2.ZERO
var cam = Camera3D.new()
var font = SystemFont.new()
var layer = CanvasLayer.new()
var status_label: Label
var diagnosis: Label
var trait_line: Label
var days_label: Label
var keylight = DirectionalLight3D.new()
var slider: HSlider
var play: Button
var playing = false
var clock = 0.0
var filming = false
var debounce = -1.0
var test_mode = false
var work: String
var controls = {}
var active_buttons = []
var ruler: Line2D
var ruler_text: Label
var comp_label: Label
var experiment_label: Label
var case_title: Label

func _ready():
    test_mode = "--test" in OS.get_cmdline_user_args()
    work = ProjectSettings.globalize_path("user://plates/") + str(OS.get_process_id()) + "/"
    font.font_names = PackedStringArray(["Hiragino Sans GB", "Microsoft YaHei", "Noto Sans CJK SC", "Arial"])
    add_child(layer)
    for n in nodes:
        add_child(n)
    add_child(cam)
    cam.projection = Camera3D.PROJECTION_ORTHOGONAL
    cam.near = .002
    cam.position.z = 1.4
    var env = Environment.new()
    env.background_mode = Environment.BG_COLOR
    env.background_color = Color("172c29")
    env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
    env.ambient_light_color = Color("e4e7df")
    env.ambient_light_energy = .53
    cam.environment = env
    _light(keylight, Vector3(-42,-38,0), Color("fff6ed"), .74)
    _light(DirectionalLight3D.new(), Vector3(-18,134,0), Color("e7f4ff"), .44)
    _layout()
    if not _rebuild(): return
    if test_mode:
        _exercise()
    if "--record" in OS.get_cmdline_user_args():
        filming=true
        get_viewport().gui_disable_input=true
        await _record()
    if "--photo" in OS.get_cmdline_user_args():
        await RenderingServer.frame_post_draw
        await RenderingServer.frame_post_draw
        var img = get_viewport().get_texture().get_image()
        var path = ProjectSettings.globalize_path("res://../build/viewer.png")
        get_tree().quit(img.save_png(path))

func _light(light, angles, tint, power):
    add_child(light)
    light.rotation_degrees = angles
    light.light_color = tint
    light.light_energy = power
    light.shadow_enabled = true
    light.directional_shadow_max_distance = 3.
    light.shadow_bias = .025

func _style(color: Color, r=9):
    var style = StyleBoxFlat.new()
    style.bg_color = color
    style.set_corner_radius_all(r)
    return style

func _element(control, x, y, w, h):
    layer.add_child(control)
    control.position = Vector2(x,y)
    control.size = Vector2(w,h)
    return control

func _panel(x,y,w,h,tint,r=10):
    var bg = _element(Panel.new(),x,y,w,h)
    bg.add_theme_stylebox_override("panel",_style(tint,r))
    bg.mouse_filter = Control.MOUSE_FILTER_IGNORE

func _text(value,x,y,w,h,pt,col=INK):
    var label = _element(Label.new(),x,y,w,h)
    label.add_theme_font_override("font",font)
    label.add_theme_font_size_override("font_size",pt)
    label.add_theme_color_override("font_color",col)
    label.text = value
    label.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
    label.mouse_filter = Control.MOUSE_FILTER_IGNORE
    return label

func _button(title,x,y,w,h,callable,night=false):
    var b = _element(Button.new(),x,y,w,h)
    b.text=title
    b.add_theme_font_override("font",font)
    b.add_theme_font_size_override("font_size",15)
    b.add_theme_color_override("font_color",PAPER if night else INK)
    b.add_theme_color_override("font_hover_color",INK)
    b.add_theme_color_override("font_pressed_color",PAPER)
    b.add_theme_stylebox_override("normal", _style(Color("304942") if night else Color("e0e7d9")))
    b.add_theme_stylebox_override("hover",_style(Color("d5eab9")))
    b.add_theme_stylebox_override("pressed",_style(GREEN))
    b.focus_mode = Control.FOCUS_NONE
    b.pressed.connect(callable)
    return b

func _group(titles, y, sel, fn, left=937, w=343, night=false):
    var buttons = []
    var step = (w+6.)/titles.size()
    for i in titles.size():
        var b = _button(titles[i], left+i*step,y,step-6,35,func():
            _select(buttons,i,night)
            fn.call(i)
        ,night)
        buttons.append(b)
    _select(buttons,sel,night)
    active_buttons.append(buttons)
    return buttons

func _select(buttons,index,night):
    for i in buttons.size():
        var sel = i==index
        var base = Color("304942") if night else Color("e0e7d9")
        buttons[i].add_theme_stylebox_override("normal",_style((MINT if night else GREEN) if sel else base))
        buttons[i].add_theme_color_override("font_color", (INK if night else PAPER) if sel else (PAPER if night else INK))

func _option(key, title, values, captions, y):
    _text(title,937,y,331,25,15,DIM)
    controls[key] = _group(captions, y+32, values.find(settings[key]),func(i):
        settings[key]=values[i]
        debounce=.06
    )

func _layout():
    _panel(897,0,423,840,PAPER,0)
    _text("P L A T Y C E R I U M     /     01",38,24,480,25,14,MINT)
    _text("澳银    铁王座",36,53,437,56,35,PAPER)
    _text("Platycerium veitchii    ·    Iron Throne",39,110,512,29,17,Color("b5c7b9"))
    _group(["整株","盾叶","新角叶","孢子区"],36,0,_focus,495,361,true)
    _button("复位",495,81,78,34,_reset,true)
    _button("灰模",578,81,78,34,func(): gray=not gray;_visibility(),true)
    _button("逆光",661,81,78,34,func():
        keylight.rotation_degrees.y = -38. if keylight.rotation_degrees.y>0. else 151.
    ,true)
    _button("并排对照",744,81,112,34,_compare,true)
    ruler=Line2D.new()
    layer.add_child(ruler)
    ruler.width=1.6
    ruler.default_color=PAPER
    ruler_text=_text("10 cm",40,622,114,25,14,PAPER)
    _text("拖动旋转   /   右键平移   /   滚轮缩放",543,655,346,28,15,Color("adbfaf"))
    comp_label=_text("",64,615,335,27,15,MINT)
    experiment_label=_text("",500,615,335,27,15,MINT)
    for label in [comp_label,experiment_label]:
        label.horizontal_alignment=HORIZONTAL_ALIGNMENT_CENTER
    case_title=_text("",41,663,471,25,14,MINT)
    _panel(34,708,826,98,Color("243e36"),15)
    play=_button("播放",58,736,80,43,_toggle,true)
    days_label=_text("",157,733,135,46,22,PAPER)
    slider=_element(HSlider.new(),282,739,545,36)
    slider.max_value=120
    slider.value=settings.days
    slider.step=1
    slider.value_changed.connect(func(i):
        settings.days=int(i)
        days_label.text="第 %d 天" % i
        debounce=.12
    )
    _text("生长实验",936,31,328,44,29)
    _text("模型假设  ·  无实株日龄校准",938,81,351,23,15,DIM)
    _panel(937,127,343,1,Color("ced8ce"),0)
    _option("plant","虚拟亲本与同胞",[0,1,2,3],["A  高冠","B  宽叶","F₁  01","F₁  02"],146)
    _option("ppfd","灯面 PPFD   /   μmol m⁻² s⁻¹",[75,180,300,1200],["75","180","300","1200"],228)
    _option("interval","给水间隔  ·  每次 65 mL",[2,3,7,14],["2 天","3 天","7 天","14 天"],310)
    _option("feed","初始缓释投入   /   mg N 当量",[0,24,120],["0","24","120"],392)
    _option("dry","开头停水",[0,14,28],["正常","14 天","28 天"],474)
    _button("换个体微差",937,565,170,36,func(): settings.seed+=1;debounce=.01)
    _button("还原微差",1113,565,167,36,func():settings.seed=42;debounce=.01)
    _panel(937,624,343,1,Color("ced8ce"),0)
    status_label=_text("",937,638,370,34,19)
    diagnosis=_text("",937,680,370,47,15,DIM)
    trait_line=_text("",937,739,363,66,14,DIM)
    days_label.text="第 %d 天" % settings.days

func _focus(i):
    current=i
    _reset()

func _reset():
    yaw=PI if current==3 else -.19
    pitch=PITCH
    zoom=1.
    pan=Vector2.ZERO
    _visibility()

func _compare():
    compare=not compare
    _rebuild()

func _toggle():
    playing=not playing
    if playing and settings.days>=120: slider.value=0
    play.text="暂停" if playing else "播放"

func _process(delta):
    if filming: return
    if debounce>=0:
        debounce-=delta
        if debounce<0: _rebuild()
    if playing:
        clock+=delta
        if clock>.25:
            clock=0
            if slider.value>=120:
                _toggle()
            else:
                slider.value+=2
                debounce=.001

func _unhandled_input(event):
    if filming: return
    if event is InputEventKey and event.pressed and not event.echo:
        if event.keycode==KEY_SPACE: _toggle()
        if event.keycode==KEY_R: _reset()
    if event is InputEventMouse and event.position.x<896:
        if event is InputEventMouseMotion:
            if event.button_mask & MOUSE_BUTTON_MASK_LEFT:
                yaw+=event.relative.x*.009
                pitch=clamp(pitch+event.relative.y*.009,-1.5,1.5)
            if event.button_mask & MOUSE_BUTTON_MASK_RIGHT: pan+=event.relative
        if event is InputEventMouseButton and event.pressed:
            if event.button_index==MOUSE_BUTTON_WHEEL_UP: zoom=min(5.,zoom*1.1)
            if event.button_index==MOUSE_BUTTON_WHEEL_DOWN: zoom=max(.46,zoom/1.1)
        _pose()

func _pose():
    cam.size=[.85,.66,.63,.61][current]*(1.24 if compare else 1.)/zoom
    var unit=cam.size/840.
    var center=[Vector3(.064,.138,.104),Vector3(-.041,.096,.043),Vector3(.071,.159,.155),Vector3(.068,.185,.105)][current]
    for k in nodes.size():
        var roll=Basis(Vector3.RIGHT,pitch)*Basis(Vector3.UP,yaw)
        var shift=0 if not compare else (216 if k==0 else -216)
        nodes[k].basis=roll
        nodes[k].position=Vector3((-213+pan.x+shift)*unit,(24-pan.y)*unit,0)-roll*center
    var width=.1/unit
    if width>208: width*=.2
    ruler_text.text="2 cm" if .1/unit>208 else "10 cm"
    ruler.points=PackedVector2Array([Vector2(41,643),Vector2(41,650),Vector2(41+width,650),Vector2(41+width,643)])

func _visibility():
    nodes[1].visible=compare
    comp_label.text=""
    experiment_label.text=""
    if compare and records[1].has("meshes"):
        var ref=records[1]
        var exp=records[0]
        comp_label.text="基准 A   ·   盾叶 %.0f cm²" % (ref.meshes[0].area*10000)
        experiment_label.text="当前实验   ·   盾叶 %.0f cm²" % (exp.meshes[0].area*10000)
    for n in nodes:
        for o in n.get_children():
            o.visible=current==0 or o.name==["","shield_new","antler_0","antler_1"][current]
            o.material_override.set_shader_parameter("grayscale",gray)
    _pose()

func _mesh(path,id):
    var f=FileAccess.open(path,FileAccess.READ)
    if not f or f.get_32()!=0x314e5246: return null
    var count=f.get_32()
    var faces=f.get_32()
    var data=f.get_buffer(36*count).to_float32_array()
    var index=f.get_buffer(12*faces).to_int32_array()
    var pos=PackedVector3Array()
    var color=PackedColorArray()
    var uv=PackedVector2Array()
    pos.resize(count)
    uv.resize(count)
    color.resize(count)
    for j in count:
        var i=j*9
        pos[j]=Vector3(data[i],data[i+1],data[i+2])
        color[j]=Color(data[i+3],data[i+4],data[i+5],data[i+6])
        uv[j]=Vector2(data[i+7],data[i+8])
    # Godot uses clockwise front faces. Keep the authoring normals.
    index.reverse()
    var norm=PackedVector3Array()
    norm.resize(count)
    for i in range(0,index.size(),3):
        var a=index[i]
        var b=index[i+1]
        var c=index[i+2]
        var normal=(pos[c]-pos[a]).cross(pos[b]-pos[a])
        norm[a]+=normal
        norm[b]+=normal
        norm[c]+=normal
    for i in count: norm[i]=norm[i].normalized()
    var buffers=[]
    buffers.resize(Mesh.ARRAY_MAX)
    buffers[Mesh.ARRAY_VERTEX]=pos
    buffers[Mesh.ARRAY_NORMAL]=norm
    buffers[Mesh.ARRAY_COLOR]=color
    buffers[Mesh.ARRAY_TEX_UV]=uv
    buffers[Mesh.ARRAY_INDEX]=index
    var obj=MeshInstance3D.new()
    obj.name=id
    obj.mesh=ArrayMesh.new()
    obj.mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES,buffers)
    var mat=ShaderMaterial.new()
    mat.shader=LEAF
    mat.set_shader_parameter("botanical",id.begins_with("antler") or id.begins_with("shield"))
    obj.material_override=mat
    return obj

func _rebuild():
    var root=ProjectSettings.globalize_path("res://")
    var binfile=root.path_join("../build/fern").simplify_path()
    if OS.get_name()=="Windows": binfile+=".exe"
    for k in (2 if compare else 1):
        var folder=work+str(k)+"/"
        var opts=settings if k==0 else {"days":settings.days,"seed":settings.seed}
        var argv=["--out",folder,"--detail","1"]
        for key in opts:
            argv.append("--"+key)
            argv.append(str(opts[key]))
        var msg=[]
        if OS.execute(binfile,argv,msg,true)!=0:
            status_label.text="找不到模拟器，请先运行 make"
            push_error(str(msg))
            if test_mode: get_tree().quit(1)
            return false
        records[k]=JSON.parse_string(FileAccess.get_file_as_string(folder+"sample.json"))
        for o in nodes[k].get_children():
            nodes[k].remove_child(o)
            o.queue_free()
        for part in records[k].meshes:
            var obj=_mesh(folder+part.id+".frn",part.id)
            if not obj:
                push_error("Invalid mesh "+part.id)
                get_tree().quit(1)
                return false
            nodes[k].add_child(obj)
    var r=records[0]
    status_label.text="盾叶 %.0f  ·  新角叶 %.0f cm²" % [10000*r.meshes[0].area,10000*r.meshes[2].area]
    diagnosis.text="叶面日光量  %.2f mol/m²\n组织水库最大缺口  %.1f%%" % [r.dli,r.peak_loss*100]
    trait_line.text="遗传片段    %s   /   %s\n个体微差    %d    ·    模拟值仅供比较" % [r.genome[0],r.genome[1],settings.seed]
    case_title.text="样株  %s    /    12 h 光周期    28 °C  日    23 °C  夜" % r.plant
    _visibility()
    return true

func _exercise():
    var first=records[0]
    _focus(3)
    if not nodes[0].get_node("antler_1").visible or nodes[0].get_node("walnut").visible:
        get_tree().quit(2);return
    settings.days=28
    settings.ppfd=75
    compare=true
    if not _rebuild(): return
    var low=records[0]
    var baseline=records[1]
    if low.shield>=baseline.shield or baseline.shield>=first.shield or low.genome!=first.genome:
        get_tree().quit(3);return
    print("Viewer OK: 7 surfaces, abaxial view, day 28 paired exposure")
    get_tree().quit(0)

func _record():
    # Re-render the same viewer at exact study days. No time interpolation in screen space.
    var out = ProjectSettings.globalize_path("res://../build/frames/")
    DirAccess.make_dir_recursive_absolute(out)
    for j in 204:
        if j==0:
            compare = true
            controls["ppfd"][0].emit_signal("pressed")
            _focus(1)
            _select(active_buttons[0],1,true)
        if j<81:
            slider.value=j
            if not _rebuild(): return
        if j==81:
            controls["ppfd"][2].emit_signal("pressed")
            _focus(0)
            _select(active_buttons[0],0,true)
            controls["plant"][1].emit_signal("pressed")
            _rebuild()
        if j==100 or j==116:
            controls["plant"][2 if j==100 else 3].emit_signal("pressed")
            _rebuild()
        if j==132:
            compare=false
            controls["plant"][0].emit_signal("pressed")
            _focus(0)
            _select(active_buttons[0],0,true)
            _rebuild()
        if j>=132:
            yaw=-.19+(j-132)*TAU/72.
            zoom=.92
        _pose()
        await RenderingServer.frame_post_draw
        var path=out.path_join("%03d.png" % j)
        if get_viewport().get_texture().get_image().save_png(path)!=OK:
            get_tree().quit(5)
            return
    get_tree().quit(0)

func _exit_tree():
    # One private temporary packet directory per process.
    if work.is_empty(): return
    for k in 2:
        var folder=work+str(k)+"/"
        if not DirAccess.dir_exists_absolute(folder): continue
        for file in DirAccess.get_files_at(folder):
            if file in ["sample.json","growth.csv","hourly.csv","state.frn1"] or file.ends_with(".frn"):
                DirAccess.remove_absolute(folder+file)
        DirAccess.remove_absolute(folder)
    DirAccess.remove_absolute(work)
