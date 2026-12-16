"""Windows x64 candidate. Python 3.12 + zstandard, CMake and Ninja."""
import concurrent.futures
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile
import urllib.request
import zstandard

here = Path(__file__).resolve().parent
root = here.parents[1]
lock = json.loads((here / 'lock.json').read_text())
out = Path(sys.argv[1]).resolve()
cache = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else out / 'cache'
prefix = out / 'mingw64'
build = out / 'b'
package = out / 'NRT'
dist = out / 'candidate'
deps = out / 'sources'


def sha(p):
    with p.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def require(ok, msg):
    if not ok:
        raise RuntimeError(str(msg))


def fetch(name):
    p = cache / name
    folder = 'sources' if '.src.' in name else 'mingw64'
    if not p.exists():
        url = f'https://repo.msys2.org/mingw/{folder}/{name}'
        tmp = p.with_suffix('.part')
        with urllib.request.urlopen(url, timeout=300) as r, tmp.open('wb') as f:
            shutil.copyfileobj(r, f)
        require(sha(tmp) == lock['files'][name], name)
        tmp.replace(p)
    require(sha(p) == lock['files'][name], name)


def unpack(name):
    with (cache / name).open('rb') as f, zstandard.ZstdDecompressor().stream_reader(f) as z, \
            tarfile.open(fileobj=z, mode='r|') as tar:
        links = []
        for a in tar:
            if not a.name.startswith('mingw64/'):
                continue
            if a.isfile():
                tar.extract(a, out, filter='data')
            elif a.islnk():
                links.append(a)
        for a in links:
            dst, src = [(out / s).resolve() for s in (a.name, a.linkname)]
            require(dst.is_relative_to(prefix) and src.is_relative_to(prefix), a.name)
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(src, dst)


def run(*args, **kw):
    print(*args, flush=True)
    subprocess.run(args, check=True, timeout=900, **kw)


def compile_nrt():
    out.mkdir(parents=True)
    cache.mkdir(exist_ok=True)
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        list(pool.map(fetch, lock['files']))
    for name in lock['files']:
        if '.pkg.' in name:
            unpack(name)
    run('cmake', '-S', '.', '-B', build, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release',
        '-DCMAKE_CXX_FLAGS="-ffile-prefix-map=' + root.as_posix() + '=." "-ffile-prefix-map=' + out.as_posix() + '=build"',
        '-DCMAKE_EXE_LINKER_FLAGS=-s',
        '-DCMAKE_PREFIX_PATH=' + prefix.as_posix(),
        '-DCMAKE_CXX_COMPILER=' + (prefix / 'bin/g++.exe').as_posix(),
        '-DCMAKE_RC_COMPILER=' + (prefix / 'bin/windres.exe').as_posix())
    run('cmake', '--build', build, '--parallel', '2')
    run('ctest', '--test-dir', build, '--output-on-failure', '--no-tests=error', '--timeout', '600')


os.chdir(root)
os.environ['PATH'] = str(prefix / 'bin') + os.pathsep + os.environ['PATH']
os.environ['QT_QPA_PLATFORM'] = 'offscreen'
if __name__ == '__main__':
    compile_nrt()
