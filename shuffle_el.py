import random
import struct
import sys

edge = struct.Struct("<QQ")
with open(sys.argv[1], "rb") as source:
    edges = list(edge.iter_unpack(source.read()))

random.Random(42).shuffle(edges)

with open(sys.argv[2], "wb") as target:
    for src, dst in edges:
        target.write(edge.pack(src, dst))