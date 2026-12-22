"""Portable glTF 2.0 export, standard Python only, no external textures or plugins."""
from pathlib import Path
from array import array
import argparse
import json
import math
import struct
import sys

def export(source, output):
    assert sys.byteorder == "little"
    source, output = Path(source), Path(output)
    rec = json.loads((source/"sample.json").read_text())
    assert rec["schema"]==1 and rec["meshes"]
    binary = bytearray()
    doc = dict(asset={"version":"2.0", "generator":"fern-simulator " + rec.get("rules", "FRN1")}, scene=0,
               scenes=[{"nodes":[]}], nodes=[], meshes=[], accessors=[], bufferViews=[], materials=[])
    def put(data, kind, width, bounds=False):
        # All offsets are four-byte aligned.
        view = dict(buffer=0, byteOffset=len(binary), byteLength=len(data)*4,
                    target=34962 if data.typecode=="f" else 34963)
        binary.extend(data.tobytes())
        acc = dict(bufferView=len(doc["bufferViews"]),componentType=5126 if data.typecode=="f" else 5125,
                   count=len(data)//width, type=kind)
        if bounds:
            acc.update(min=[min(data[j::width]) for j in range(width)],
                       max=[max(data[j::width]) for j in range(width)])
        doc["bufferViews"].append(view)
        doc["accessors"].append(acc)
        return len(doc["accessors"])-1
    for item in rec["meshes"]:
        name = item["id"]
        with (source/(name+".frn")).open("rb") as f:
            sig,n,t = struct.unpack("<4sII",f.read(12))
            assert sig==b"FRN1"
            v = array("f")
            v.fromfile(f,9*n)
            idx = array("I")
            idx.fromfile(f,3*t)
        pos, front, rear, uv = array("f"),array("f"),array("f"),array("f")
        for j in range(0,len(v),9):
            pos.extend(v[j:j+3])
            # HDR highlights remain in FRN1. glTF COLOR_0 requires [0, 1].
            c=[min(1.,max(0.,x)) for x in v[j+3:j+6]]
            front.extend(c)
            mask=v[j+6]
            rear.extend(a*.87*(1-mask)+b*mask for a,b in zip(c,(.22,.069,.018)))
            uv.extend(v[j+7:j+9])
        normal = [0.]*(3*n)
        for j in range(0,len(idx),3):
            a,b,c = [idx[j+i]*3 for i in range(3)]
            ax,ay,az = (pos[b+k]-pos[a+k] for k in range(3))
            bx,by,bz = (pos[c+k]-pos[a+k] for k in range(3))
            for i,d in enumerate((ay*bz-az*by,az*bx-ax*bz,ax*by-ay*bx)):
                for point in (a,b,c):
                    normal[point+i]+=d
        for j in range(0,len(normal),3):
            length=math.sqrt(sum(x*x for x in normal[j:j+3]))
            if length<1e-17:
                raise ValueError(f"zero normal {name} vertex {j//3}")
            for k in range(j,j+3):
                normal[k]/=length
        p=put(pos,"VEC3",3,True)
        tex=put(uv,"VEC2",2)
        back_mask = max(v[6::9])>0.
        doc["materials"].append(dict(name=name,doubleSided=not back_mask,
          pbrMetallicRoughness=dict(metallicFactor=0,roughnessFactor=.82)))
        def primitive(indices,normals,colors):
            attrs=dict(POSITION=p,NORMAL=put(array("f",normals),"VEC3",3),
                       COLOR_0=put(colors,"VEC3",3),TEXCOORD_0=tex)
            return dict(attributes=attrs,indices=put(indices,"SCALAR",1),material=len(doc["materials"])-1)
        parts=[primitive(idx,normal,front)]
        if back_mask:
            idx.reverse()
            parts.append(primitive(idx,(-x for x in normal),rear))
        doc["scenes"][0]["nodes"].append(len(doc["nodes"]))
        doc["nodes"].append(dict(name=name,mesh=len(doc["meshes"]),extras=item))
        doc["meshes"].append(dict(name=name,primitives=parts))
    doc["buffers"]=[dict(byteLength=len(binary))]
    doc["extras"]={k:v for k,v in rec.items() if k!="meshes"}
    header=json.dumps(doc,separators=(",",":"),allow_nan=False).encode()
    header+=b" "*(-len(header)%4)
    output.parent.mkdir(exist_ok=True,parents=True)
    with output.open("wb") as f:
        f.write(struct.pack("<4sIIII",b"glTF",2,28+len(header)+len(binary),len(header),0x4E4F534A))
        f.write(header)
        f.write(struct.pack("<I4s",len(binary),b"BIN\0"))
        f.write(binary)
    print(output, len(doc["meshes"]), "meshes", output.stat().st_size, "bytes")

if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("source")
    parser.add_argument("output")
    export(**vars(parser.parse_args()))
