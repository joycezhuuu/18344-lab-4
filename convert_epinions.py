import gzip
import struct
import sys

vertex_ids = {}
edge_count = 0

with gzip.open(sys.argv[1], "rt") as source, open(sys.argv[2], "wb") as target:
    for line in source:
        line = line.strip()
        if not line or line.startswith("#"):
            continue

        src, dst = map(int, line.split())
        src_id = vertex_ids.setdefault(src, len(vertex_ids))
        dst_id = vertex_ids.setdefault(dst, len(vertex_ids))
        target.write(struct.pack("<QQ", src_id, dst_id))
        edge_count += 1

print(f"{len(vertex_ids)} vertices, {edge_count} edges")