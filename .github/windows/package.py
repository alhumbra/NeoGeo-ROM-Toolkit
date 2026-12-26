"""Run after prepare.py with identical arguments in a clean checkout."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile
import zipfile
import zstandard
from prepare import (root, out, cache, build, package, dist, here, deps, lock,
                     sha, run, require)


def qt_notices(target):
    src = cache / lock['sources']['qt6-base']
    count = 0
    with src.open('rb') as f, zstandard.ZstdDecompressor().stream_reader(f) as z, \
            tarfile.open(fileobj=z, mode='r|') as outer:
        for entry in outer:
            if not entry.name.endswith('.tar.xz'):
                continue
            with tarfile.open(fileobj=outer.extractfile(entry), mode='r|xz') as qt:
                for a in qt:
                    name = Path(a.name).name.lower()
                    if a.isfile() and '/src/' in a.name and name.startswith(
                            ('license', 'licence', 'copying', 'copyright', 'notice', 'qt_attribution')):
                        qt.extract(a, target, filter='data')
                        count += 1
    require(count, 'Qt notices missing')
    print('Qt source notices:', count)


def git(*args):
    return subprocess.check_output(['git', *args], text=True).strip()


def generate():
    require(not git('diff', '--name-only'), 'unstaged changes')
    tree = git('write-tree')
    if 'GITHUB_SHA' in os.environ:
        require(tree == git('rev-parse', 'HEAD^{tree}'), 'unexpected index')
        require(git('rev-parse', 'HEAD') == os.environ['GITHUB_SHA'], 'unexpected HEAD')
    exe = (build / 'NRT.exe').read_bytes().lower()
    for marker in ('users/', 'users\\', root.as_posix(), out.as_posix(), str(root), str(out)):
        for encoding in ('utf-8', 'utf-16-le'):
            require(marker.lower().encode(encoding) not in exe, 'local path in NRT.exe')
    dist.mkdir()
    deps.mkdir()
    run(sys.executable, 'portable.py', build, package)
    files = {p.relative_to(package).as_posix() for p in package.rglob('*.dll')}
    require(files == set(lock['dlls']), files.symmetric_difference(lock['dlls']))
    lic = package / 'licenses'
    for name, (pkg, version, digest) in lock['dlls'].items():
        require(sha(package / name) == digest, name)
        src = lock['sources'][pkg]
        require(src.endswith('-' + version + '.src.tar.zst'), src)
        if pkg != 'icu':
            require(any(p.is_file() for p in (lic / pkg).rglob('*')), pkg)
    for name in sorted(set(lock['sources'].values())):
        require(sha(cache / name) == lock['files'][name], name)
        shutil.copyfile(cache / name, deps / name)
    icu = here / 'ICU-79.1-LICENSE.txt'
    require(sha(icu) == 'e09827667e0bb3c808b2a463548ba814a5e6249b67353234d70c8dfc2bcc417d', icu)
    (lic / 'icu').mkdir(exist_ok=True)
    shutil.copyfile(icu, lic / 'icu/LICENSE')
    qt_notices(lic / 'qt-notices')
    for name in ('COPYING', 'BSD.txt', 'NOTICE.txt', 'README.txt', 'README.md',
                 'licenses/gettext-runtime/intl/COPYING.LIB', 'licenses/glib2/COPYING',
                 'licenses/libiconv/COPYING.LIB', 'licenses/graphite2/COPYING',
                 'licenses/qt6-base/GPL-2.0-only.txt', 'licenses/libgcc/COPYING.RUNTIME',
                 'licenses/libstdc++/COPYING.RUNTIME'):
        require((package / name).stat().st_size > 0, name)
    for folder in (package, deps):
        shutil.copyfile(here / 'lock.json', folder / 'lock.json')
        shutil.copyfile(here / 'NOTICES.txt', folder / 'NOTICES.txt')
        (folder / 'BUILD.txt').write_text('Git tree ' + tree + '\nCommit ' +
            os.environ.get('GITHUB_SHA', 'local index') + '\n')
    run('git', 'archive', '--format=zip', '-o', dist / 'NRT-source.zip', tree)
    shutil.make_archive(str(dist / 'dependency-sources'), 'zip', deps)
    archive = shutil.make_archive(str(dist / 'NRT-win64-alpha'), 'zip', package)
    for p in dist.glob('*.zip'):
        with zipfile.ZipFile(p) as z:
            require(z.testzip() is None, p)
    check = out / 'smoke'
    shutil.unpack_archive(archive, check)
    env = {k: v for k, v in os.environ.items() if not k.startswith(('QT_', 'QML'))}
    env['PATH'] = os.environ['SystemRoot'] + r'\System32'
    for platform in ('offscreen', 'windows'):
        env['QT_QPA_PLATFORM'] = platform
        print('Extracted ZIP, Qt platform:', platform, flush=True)
        run(check / 'NRT.exe', '--smoke', cwd=check, env=env)
    (dist / 'SHA256SUMS.txt').write_text(''.join(
        f'{sha(p)}  {p.name}\n' for p in sorted(dist.glob('*.zip'))))
    print('Validated', tree, len(files), 'DLLs', len(set(lock['sources'].values())), 'source packages')


if __name__ == '__main__':
    generate()
