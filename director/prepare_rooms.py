"""Pack the joined, visible BSP triangles relative to the arrival lift."""
import json
import lzma
from pathlib import Path
import struct
import sys
import numpy as np


def carve_berth(faces):
    """Leave the film lock clear from the collar to the raised vehicle.

    Split crossing triangles at the six planes so adjacent rooms keep
    their floors and walls. Coordinates are metres from the lift.
    """
    low=np.array([-21.,-6.6,-4.2])
    high=np.array([3.2,5.5,4.2])
    near=((faces.max(1)>low)&(faces.min(1)<high)).all(1)
    output=list(faces[~near])
    for face in faces[near]:
        inner=list(face)
        for axis in range(3):
            for sign,limit in ((1,low[axis]),(-1,high[axis])):
                outside=[]
                keep=[]
                for i,b in enumerate(inner):
                    a=inner[i-1]
                    da=sign*(a[axis]-limit)
                    db=sign*(b[axis]-limit)
                    if da*db<0:
                        point=a+(b-a)*(da/(da-db))
                        outside.append(point)
                        keep.append(point)
                    if db<=0:
                        outside.append(b)
                    if db>=0:
                        keep.append(b)
                for i in range(2,len(outside)):
                    output.append([outside[0],outside[i-1],outside[i]])
                inner=keep
    return np.asarray(output)


def prepare(path):
    raw=path.read_bytes()
    n=struct.unpack_from("<I",raw,12)[0]
    doc=json.loads(raw[20:20+n])
    def read(index):
        a=doc["accessors"][index]
        v=doc["bufferViews"][a["bufferView"]]
        coords=a["type"]=="VEC3"
        return np.frombuffer(raw,"<f4" if coords else "<u4",a["count"]*(3 if coords else 1),28+n+v["byteOffset"])
    scene=doc["scenes"][0]
    lift=np.array(scene["extras"]["route"][-2])
    packet=bytearray(b"SSR1")
    for district in ("1-Welcome","1-Medical"):
        root,=[doc["nodes"][i] for i in scene["nodes"] if doc["nodes"][i]["name"]==district]
        m=np.array(root["matrix"]).reshape(4,4)
        node,=[doc["nodes"][i] for i in root["children"] if doc["nodes"][i]["name"]=="BSP architecture"]
        batches=[]
        for p in doc["meshes"][node["mesh"]]["primitives"]:
            pos=read(p["attributes"]["POSITION"]).reshape(-1,3)
            xyz=pos@m[:3,:3]+m[3,:3]-lift
            faces=xyz[read(p["indices"])].reshape(-1,3,3)
            batches.append(faces)
        faces=np.concatenate(batches)
        if district=="1-Welcome":
            faces=carve_berth(faces)
        faces=faces.astype("<f4")
        print(district,len(faces),faces.min((0,1)),faces.max((0,1)))
        packet.extend(struct.pack("<I",len(faces)))
        packet.extend(faces.tobytes())
    return lzma.compress(packet)


if __name__=="__main__":
    Path(sys.argv[2]).write_bytes(prepare(Path(sys.argv[1])))
