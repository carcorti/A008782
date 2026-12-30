"""Read-only certificate replay and comparison with the consolidated b-file."""
from pathlib import Path
import gzip, hashlib, json, struct
if not __debug__:
    raise RuntimeError("Enable assertions")
root=Path("outputs/result")
run=Path("runs/01")
rows=Path("data/b008782.txt").read_bytes()
old=(root/"b16.txt").read_bytes()
expected=(root/"validation.log").read_text().splitlines()
assert expected[-1]=="POSTRUN PASS"
assert rows==('\n'.join(expected[-37:-1])+'\n\n').encode()
assert rows.endswith(b'\n\n') and not rows.endswith(b'\n\n\n')
assert rows.splitlines(True)[:16]==old.splitlines(True)[:16]
assert len(rows.splitlines(True))==37
entries=[json.loads(line) for line in (run/"run.log").read_text().splitlines() if line.startswith('{')]
assert entries[-1]['stdout'].encode()+b'\n'==rows
assert entries[1]['stdout'].encode()==b''.join(rows.splitlines(True)[:30])
total=0
with gzip.open(root/'orders.gz','rb') as stream:
    for n,line in enumerate(rows.splitlines()[:-1],1):
        index,count=map(int,line.split())
        raw=(run/'dat'/f'{n:03}.dat').read_bytes()
        assert index==n and count==struct.unpack_from('<i',raw,124)[0]
        if n<16: continue
        H=9*sum(i*i for i in range(n))-24*n+56
        mask=0
        for j in range(count):
            order=stream.read(n)
            assert sorted(order)==list(range(n))
            chain=order+order[:2]
            s=sum(sum(chain[i:i+3])**2 for i in range(n))
            assert s==H-2*(count-j if j<count-1 else 0)
            mask |= 1<<((H-s)//2)
        assert mask.to_bytes(5120,'little')==raw[-5152:-32]
        total+=count
    assert stream.read(1)==b''
print('PASS 1..36 contiguous, old 1..16 preserved, 37 physical lines, terminal LF LF')
print('Explicit orders 16..36',total,'17..36',total-1354)
print('sha256',hashlib.sha256(rows).hexdigest())
