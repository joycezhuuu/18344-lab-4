import struct, random, subprocess, filecmp

MAX_VTX = 1048576   # must match graph.h
M = 5000000
random.seed(1)

def run(cmd):
    subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)

def write_el(name, edges):
    with open(name, 'wb') as f:
        for i in range(0, len(edges), 100000):
            f.write(b''.join(struct.pack('<QQ', s, d) for s, d in edges[i:i+100000]))

graphs = {
    'uniform': [(random.randrange(MAX_VTX), random.randrange(MAX_VTX)) for _ in range(M)],
    'skewed':  [(7 if random.random() < 0.5 else random.randrange(MAX_VTX),
                 random.randrange(MAX_VTX)) for _ in range(M)],
}

for name, edges in graphs.items():
    write_el(name + '.el', edges)
    run(['./el2csr_orig', name + '.el', name + '_orig.csr'])
    for shift in [0, 6, 10, 14, 18, 24]:
        run(['./el2csr', name + '.el', name + '_pb.csr', str(shift)])
        ok = filecmp.cmp(name + '_orig.csr', name + '_pb.csr', shallow=False)
        print(name, 'shift', shift, 'OK' if ok else 'DIFFERENT')