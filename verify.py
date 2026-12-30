"""Bounded public verification of A008782. Run from a pristine package root."""
from pathlib import Path
from tempfile import TemporaryDirectory
from itertools import permutations
import hashlib
import os
import re
import shutil
import struct
import subprocess
import sys

if not __debug__:
    raise SystemExit("Enable Python assertions")


def inventory():
    manifest = Path("checks.sha256")
    expected = {}
    for line in manifest.read_text().splitlines():
        digest, name = line.split("  ")
        assert name not in expected and re.fullmatch("[0-9a-f]{64}", digest)
        expected[name] = digest
    paths = set(expected) | {manifest.name}
    dirs = {str(d) for name in paths for d in Path(name).parents if d != Path(".")}
    files = set()
    for entry in Path(".").rglob("*"):
        if entry.parts[0] == ".git" and Path(".git").is_dir() and not Path(".git").is_symlink():
            continue
        assert not entry.is_symlink(), entry
        if entry.is_dir():
            assert str(entry) in dirs, entry
        else:
            assert entry.is_file(), entry
            files.add(str(entry))
    assert files == paths, ("inventory", files ^ paths)
    for name, digest in expected.items():
        assert hashlib.sha256(Path(name).read_bytes()).hexdigest() == digest, ("checksum", name)
    return expected


def score(p):
    return sum((p[i]+p[i-1]+p[(i-2) % len(p)])**2 for i in range(len(p)))


def tables():
    tex = Path("paper/A008782_v3.tex").read_text()
    counts = Path("data/b008782.txt").read_text().strip().splitlines()
    inputs = []
    for n in range(16, 37):
        row = re.search(fr"^{n} & (\d+) & (\d+) & (\d+) & (\d+) ", tex, re.M)
        low, high, count, energy = map(int, row.groups())
        assert counts[n-1] == f"{n} {count}" and high-low == 2*count
        assert high == 9*sum(i*i for i in range(n))-24*n+56
        assert energy == 4*low-9*n*(n-1)**2
        orders = re.search(fr"^{n} ([0-9A-Z]+) +([0-9A-Z]+)$", tex, re.M)
        x, seed = [tuple(int(c, 36) for c in order) for order in orders.groups()]
        assert sorted(x) == sorted(seed) == list(range(n)) and score(x) == low
        raw = Path(f"runs/01/dat/{n:03}.dat").read_bytes()
        assert seed == struct.unpack_from(f"<{n}i", raw, 272)
        inputs.append(" ".join(map(str, (n, energy, *seed))))
    assert Path("data/a008782.txt").read_bytes() == ("\n".join(inputs)+"\n\n").encode()
    return counts


def output(*args):
    return subprocess.check_output(args, timeout=300)


def verify():
    counts = tables()
    Path("outputs/result/validation.log").write_bytes(Path("outputs/result/check.log").read_bytes())
    python = sys.executable
    print(output(python, "-B", "check/readback.py").decode(), end="")
    subprocess.run(["make", "-C", "src", "check"], check=True, timeout=300)
    for n in range(1, 16):
        support = list(map(int, output("src/a008782", "ref", str(n)).split()))
        assert counts[n-1] == f"{n} {len(set(support))}"
        if n <= 10:
            assert set(support) == {score((0,)+tail) for tail in permutations(range(1, n))}
    Path("outputs/dev").mkdir()
    subprocess.run([python, "-B", "check/branches.py"], check=True, timeout=120)
    source = Path("src/a008782.c").read_text()
    point = "            int gap=missing();"
    assert source.count(point) == 1
    Path("cut.c").write_text(source.replace(point, "            if(n==18)a.witness.w[0]&=~bit(2);\n"+point))
    output("gcc-13", "-std=c17", "-O3", "cut.c", "-lcrypto", "-o", "cut")
    test = subprocess.run(["./cut", "probe", "18"], capture_output=True, timeout=60)
    assert test.returncode == 2 and not test.stdout and b"ERROR uncovered spectrum" in test.stderr
    output("g++-13", "-std=c++17", "-O3", "-Wall", "-Wextra", "-Werror",
           "check/spectrum.cpp", "-o", "spectrum")
    log = output(python, "-B", "check/postrun.py", "./spectrum", "fresh.gz")
    assert log == Path("outputs/result/check.log").read_bytes()
    print("PASS A008782 1..36, a(36)=17054, 154373 witnesses, lower exclusions 16..36")


if __name__ == "__main__":
    files = inventory()
    home = Path.cwd()
    with TemporaryDirectory() as tmp:
        for name in files:
            dest = Path(tmp)/name
            dest.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(name, dest)
        os.chdir(tmp)
        try:
            verify()
        finally:
            os.chdir(home)
