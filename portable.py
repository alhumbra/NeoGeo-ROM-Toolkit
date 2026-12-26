"""Build-time packaging on MSYS2 MinGW-w64. No Python needed at runtime."""
import re, shutil, subprocess, sys
from pathlib import Path
root = Path(shutil.which("g++.exe")).parent.parent
dest = Path(sys.argv[2])
dest.mkdir(exist_ok=True)
queue = []
def install(path, folder=dest):
    folder.mkdir(exist_ok=True)
    queue.append(Path(shutil.copy2(path, folder)))
install(Path(sys.argv[1])/"NRT.exe")
shutil.copy2("recipes.json",dest)
for plugin in ("platforms/qwindows.dll","platforms/qoffscreen.dll","styles/qmodernwindowsstyle.dll"):
    source = root/"share/qt6/plugins"/plugin
    if source.exists():
        install(source, dest/source.parent.name)
seen=set()
while queue:
    path=queue.pop()
    s=subprocess.check_output(["objdump","-p",str(path)]).decode(errors="ignore")
    for dll in re.findall(r"DLL Name: (\S+)",s):
        dep=root/"bin"/dll
        if dep.exists() and dll.lower() not in seen:
            seen.add(dll.lower())
            install(dep)
for name in ["qt6-base","minizip","zlib","libgcc","libstdc++","libwinpthread","bzip2","pcre2","harfbuzz","freetype","libpng","double-conversion","icu","glib2","libb2","zstd","brotli","md4c","libiconv","gettext-runtime","graphite2"]:
    folder=root/"share/licenses"/name
    if folder.is_dir():
        shutil.copytree(folder,dest/"licenses"/name,dirs_exist_ok=True)
shutil.copytree("settings",dest/"settings",dirs_exist_ok=True)
for f in ["NOTICE.txt","START-JA.txt","BSD.txt","README.md","COPYING","engine/README.txt"]:
    if Path(f).exists():shutil.copy2(f,dest)
print(sorted(seen))
