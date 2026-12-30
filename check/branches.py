"""Inject missing constructive witnesses only in temporary test builds."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
src=Path('src/a008782.c').read_text()
needle='            int gap=missing();'
assert src.count(needle)==1
for energy,mode,cap in [(104,2,104),(120,3,96)]:
    # n=16, E=4H-9nm² is divisible by eight. Discard one positive bit.
    change=f"""
            if(!a.first_cap){{
                int h=(int)((emax-{energy})/8);
                need(emax-8*h=={energy} && has(&a.witness,h),"fixture bit");
                a.witness.w[h/64]&=~bit(h%64);
            }}
"""
    with TemporaryDirectory(dir="outputs/dev") as path:
        root=Path(path)
        c=root/"branch.c"
        c.write_text(src.replace(needle,change+needle))
        exe=root/"test"
        run(["gcc-13","-std=c17","-O3",c,"-lcrypto","-o",exe],check=True)
        a=run([exe,"probe","16"],capture_output=True,check=True)
        print(a.stderr.decode(),end="")
        assert f"mode={mode} cap={cap} " in a.stderr.decode()
        assert a.stdout==run(["src/a008782","probe","16"],capture_output=True,check=True).stdout
print("injected branch equality PASS")
