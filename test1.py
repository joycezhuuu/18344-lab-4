import struct, subprocess, filecmp

edges = [(3,5),(0,1),(3,2),(15,0),(0,7),(3,9),(8,8)]
with open('tiny.el', 'wb') as f:
    f.write(b''.join(struct.pack('<QQ', s, d) for s, d in edges))

subprocess.run(['./el2csr_orig', 'tiny.el', 'tiny_orig.csr'], check=True)

for shift in [0, 1, 2, 3, 4, 8, 12, 20]:
    subprocess.run(['./el2csr', 'tiny.el', 'tiny_pb.csr', str(shift)],
                   check=True, stdout=subprocess.DEVNULL)
    same = filecmp.cmp('tiny_orig.csr', 'tiny_pb.csr', shallow=False)
    print('shift', shift, 'OK' if same else 'DIFFERENT')