r"""makepkg.py - assembles release\DRV-I2C-i2c-sensors-<version>\ and the zip from this project (run on the PC: python -I makepkg.py)."""
import os, shutil, zipfile

VERSION = "0.1.1"
HERE = os.path.dirname(os.path.abspath(__file__))
PROJ = os.path.dirname(HERE)
OUT = os.path.join(PROJ, "release")
NAME = "DRV-I2C-i2c-sensors-" + VERSION
ROOT = os.path.join(OUT, NAME)

def put(src, dst, crlf=None):
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    if crlf is None:
        shutil.copy2(src, dst); return
    data = open(src, "rb").read().replace(b"\r\n", b"\n")
    if crlf: data = data.replace(b"\n", b"\r\n")
    open(dst, "wb").write(data)

if os.path.isdir(ROOT): shutil.rmtree(ROOT)
os.makedirs(ROOT)
put(os.path.join(PROJ, "README.md"), os.path.join(ROOT, "README.md"), crlf=False)
for f in ("PROVENANCE.md", "CHANGES.md", "COPYING"):
    put(os.path.join(HERE, f), os.path.join(ROOT, f), crlf=False)
for f in ("INSTALL.CMD", "UNINSTALL.CMD"):
    put(os.path.join(HERE, f), os.path.join(ROOT, f), crlf=True)
for src, dst in (("I2CSEN.SYS", "I2CSEN.SYS"), ("miixacc.dll", "MIIXACC.DLL"), ("acceltest.exe", "ACCELTEST.EXE"), ("dlltest.exe", "DLLTEST.EXE")):
    put(os.path.join(PROJ, "bin", src), os.path.join(ROOT, "bin", dst))
S = os.path.join(ROOT, "src")
for d in ("driver", "lib"):
    for f in sorted(os.listdir(os.path.join(PROJ, d))):
        p = os.path.join(PROJ, d, f)
        if os.path.isfile(p) and not f.lower().endswith((".sys", ".obj", ".map", ".log", ".exe", ".dll")):
            put(p, os.path.join(S, d, f), crlf=f.lower().endswith(".cmd"))
bat = open(os.path.join(PROJ, "BUILD-ALL.CMD"), "rb").read().decode().replace("\r\n", "\n")
# in the package the script sits in src\, so the results go to the bin directory next to it
bat = bat.replace("..\\bin\\", "..\\..\\bin\\").replace("if not exist bin mkdir bin", "if not exist ..\\bin mkdir ..\\bin").replace("dir bin", "dir ..\\bin")
open(os.path.join(S, "BUILD-ALL.CMD"), "wb").write(bat.replace("\n", "\r\n").encode())
put(os.path.join(HERE, "BUILD.md"), os.path.join(S, "BUILD.md"), crlf=False)
zpath = os.path.join(OUT, NAME + ".zip")
if os.path.exists(zpath): os.remove(zpath)
with zipfile.ZipFile(zpath, "w", zipfile.ZIP_DEFLATED) as z:
    for base, dirs, files in os.walk(ROOT):
        dirs.sort()
        for f in sorted(files):
            full = os.path.join(base, f)
            z.write(full, os.path.join(NAME, os.path.relpath(full, ROOT)).replace("\\", "/"))
print(zpath, os.path.getsize(zpath), "bytes,", sum(len(f) for _, _, f in os.walk(ROOT)), "files")
