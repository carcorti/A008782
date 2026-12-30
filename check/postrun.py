"""Read-only validation of Carlo Corti's two A008782 sessions. Run from case root."""
import hashlib, json, struct, itertools, sys, re, subprocess, gzip
from pathlib import Path
if not __debug__:
    raise RuntimeError("Enable assertions")
def sha(b):return hashlib.sha256(b).digest()
def score(p):
    return sum((p[i]+p[i-1]+p[i-2])**2 for i in range(len(p)))
def upper(n):
    # Simultaneous k-window majorization bounds from coverage multiplicities.
    m=n-1
    total=3*n*m//2
    sums=[0,3*m-3]
    for k in range(2,n-1):
        weights=[3]*(k-2)+[2,2,1,1]
        sums.append(sum((m-i)*c for i,c in enumerate(weights)))
    sums.extend([total-3,total])
    p=[a-b for a,b in zip(sums[1:],sums)]
    assert p==sorted(p,reverse=True)
    order=list(range(0,n,2))+list(reversed(range(1,n,2)))
    assert p==sorted((order[i]+order[i-1]+order[i-2] for i in range(n)),reverse=True)
    # Exhaust every integral unit transfer, then inspect the five slots about zero.
    candidates=[]
    for i,j in itertools.combinations(range(n),2):
        if p[i]-p[j]!=2:continue
        q=p.copy()
        q[i]-=1
        q[j]+=1
        if q==sorted(q,reverse=True):
            if q[-4:]!=[9,5,5,3]:q=[3*m-x for x in q[::-1]]
            assert q[-4:]==[9,5,5,3]
            candidates.append(q)
    assert len(candidates)==2
    # Three windows incident to zero, each of sum 3 or 5.
    blocks=[]
    for a,b,c,d in itertools.permutations(range(1,5)):
        if sorted([a+b,b+c,c+d])==[3,5,5]:
            blocks.append((a,b,c,d))
            assert min(a+b+5,c+d+5,a+5+6,d+5+6,5+6+7)>9
    assert len(blocks)==2
    return sum(t*t for t in p)
def verify(exe):
    run=Path('runs/01')
    data=run/'dat'
    assert sorted(x.name for x in data.iterdir())==[f'{n:03}.dat' for n in range(1,37)]
    # Match the historical executable digest, independently of the fresh build.
    build=bytes.fromhex("46325145f89ba3c2009912df460f2582c7517c102ab282d46e684823b1d00e7d")
    lines=(run/'run.log').read_text().splitlines()
    events=[json.loads(line) for line in lines if line.startswith('{')]
    assert len(events)==4
    summaries={}
    for i,target in enumerate((30,36)):
        start,end=events[2*i:2*i+2]
        assert start['event']=='start' and start['build']==build.hex()
        assert start['cmd']==['src/a008782','run',str(target),'runs/01/dat','3000']
        assert end['event']=='end' and end['rc']==0 and end['target']==target
        summaries[target]=end
    commits=[dict(x.split('=') for x in line.split()[1:]) for line in lines if line.startswith('COMMITTED ')]
    assert [int(r['n']) for r in commits]==list(range(1,37))
    old=Path('outputs/result/b16.txt').read_bytes()
    assert sha(old).hex()=='6117333fb98da8773e8aa9f16ff69fc0d3acaa31015edecb597fdcb4d05121d6'
    parent=bytes(32)
    rows=''
    for n,r in enumerate(commits,1):
        f=data/f'{n:03}.dat'
        assert not f.is_symlink() and f.stat().st_nlink==1
        raw=f.read_bytes()
        assert len(raw)==21664 and raw[:64]==build+parent
        parent=sha(raw[:-32])
        assert raw[-32:]==parent
        nodes,used,initial=struct.unpack_from('<3Q',raw,64)
        schema,size,cap,depth,root,seeds,passes,first,mode,answer=struct.unpack_from('<10i',raw,88)
        assert (schema,size,depth,used)==(1,n,0,0)
        assert (mode,cap,nodes,root)==tuple(int(r[k]) for k in ('mode','cap','nodes','root'))
        low,wit,prior,bits=[int.from_bytes(raw[i:i+5120],'little') for i in range(1152,21632,5120)]
        assert bits.bit_count()==answer and bits&1
        rows+=f'{n} {answer}\n'
        if n==16:assert rows.encode()+b'\n'==old
        if n in summaries:
            assert summaries[n]['stdout']==rows
            assert summaries[n]['records']==dict(end=n,chain=parent.hex(),state=None)
        if n<16:
            assert mode==1 and not (low or wit or prior or cap or nodes or seeds or passes)
            continue
        assert mode==2 and root==n**3 and passes==seeds==1
        assert (cap,first) in [(6*n,0),(7*n,6*n)] and (0<initial<nodes)==bool(first)
        assert not prior and not bits&2 and low|wit==bits
        H=upper(n)
        assert H==9*sum(i*i for i in range(n))-24*n+56
        base=9*n*(n-1)**2
        scores={H-2*i for i in range(bits.bit_length()) if bits>>i&1}
        minimum=min(scores)
        E=4*minimum-base
        assert 0<E<=cap and (not first or E>first)
        assert scores==set(range(minimum,H+1,2))-{H-2}
        assert low==sum(1<<((H-s)//2) for s in scores if 4*s-base<=cap)
        seed=struct.unpack_from(f'<{n}i',raw,272)
        assert sorted(seed)==list(range(n)) and score(seed) in scores and 4*score(seed)-base<=cap
        if n==17:assert subprocess.check_output(['src/a008782','ref','17'])==''.join(f'{s}\n' for s in sorted(scores,reverse=True)).encode()
        proc=subprocess.run([exe],input=' '.join(map(str,[n,E,*seed])),capture_output=True,text=True,timeout=120,check=True)
        assert re.fullmatch(f'n={n} excluded_through={E-8} prefixes=[1-9][0-9]*\n',proc.stderr)
        orders={}
        for line in proc.stdout.splitlines():
            s,*p=map(int,line.split())
            assert s not in orders and sorted(p)==list(range(n)) and score(p)==s
            orders[s]=bytes(p)
        assert set(orders)==scores
        print(proc.stderr.strip(), 'minimum',minimum,'H',H,'count',answer,flush=True)
        yield b''.join(orders[s] for s in sorted(scores))
    assert len(rows.splitlines())==36
    print(rows,end='')
if __name__=='__main__':
    with gzip.GzipFile(filename=sys.argv[2],mode='xb',mtime=0) as stream:
        for block in verify(sys.argv[1]):stream.write(block)
    print('POSTRUN PASS')
