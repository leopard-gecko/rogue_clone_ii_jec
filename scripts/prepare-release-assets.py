#!/usr/bin/env python3
"""Validate exact release archives and generate the tap Formula from their bytes."""
import argparse
import hashlib
from pathlib import Path
import re
import tarfile
import zipfile

REPO = 'leopard-gecko/rogue_clone_ii_jec'
ROOT = Path(__file__).resolve().parent.parent


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--tag', required=True)
    p.add_argument('--source-dir', required=True, type=Path)
    p.add_argument('--windows-dir', required=True, type=Path)
    p.add_argument('--output-dir', required=True, type=Path)
    a = p.parse_args()
    if not re.fullmatch(r'v[0-9]{1,3}', a.tag):
        p.error('Expected v followed by one to three digits')
    number = f'{int(a.tag[1:]):03d}'
    source_stem = 'rogue_clone-ii.jec_src'
    source = a.source_dir / f'{source_stem}.tar.gz'
    windows = a.windows_dir / 'rogue_clone-ii.jec_win.zip'
    if list(a.source_dir.glob('*.tar.gz')) != [source] or not source.is_file():
        p.error(f'Expected exactly {source.name}')
    if list(a.windows_dir.glob('*.zip')) != [windows] or not windows.is_file():
        p.error(f'Expected exactly {windows.name}')
    with tarfile.open(source, 'r:gz') as t:
        names = set(t.getnames())
        for item in ('Makefile', 'Makefile.win', 'tools/dist.sh', 'jec/version.h',
                     '.github/workflows/build.yml', '.github/workflows/build-core.yml',
                     '.github/workflows/prepare-release.yml',
                     'scripts/prepare-release-assets.py', 'homebrew/templates/rogue-c2.rb.in'):
            if f'{source_stem}/{item}' not in names:
                p.error(f'Source archive is missing {item}')
        version = t.extractfile(f'{source_stem}/jec/version.h').read().decode('utf-8')
        if '#define ROGUE_VERSION_TEXT "rogue-clone: Version II. (Tim Stoehr was here), tektronix!zeus!tims; JEC"' not in version.splitlines():
            p.error('Source archive does not declare the fixed Clone II JEC version')
    with zipfile.ZipFile(windows) as z:
        files = [i for i in z.infolist() if not i.is_dir()]
        expected = {f'Rogue Clone II/{f}' for f in ('rogueclone2.exe', 'README_ja.txt', 'README_en.txt', 'LICENSE.txt')}
        if len(files) != len(expected) or {i.filename for i in files} != expected or any(i.file_size == 0 for i in files):
            p.error('Unexpected or missing Windows distribution files')
        if z.testzip() is not None:
            p.error('Corrupt Windows distribution')
        with z.open('Rogue Clone II/rogueclone2.exe') as exe:
            if exe.read(2) != b'MZ':
                p.error('Windows distribution does not contain a PE executable')
    sha = hashlib.sha256()
    with source.open('rb') as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b''):
            sha.update(chunk)
    template = (ROOT / 'homebrew/templates/rogue-c2.rb.in').read_text(encoding='utf-8')
    values = {'@SOURCE_URL@': f'https://github.com/{REPO}/releases/download/{a.tag}/{source.name}',
              '@VERSION@': f'clone-ii.jec.{number}', '@SHA256@': sha.hexdigest()}
    for marker, value in values.items():
        if template.count(marker) != 1:
            p.error(f'Expected one {marker} in template')
        template = template.replace(marker, value)
    if re.search(r'@[A-Z_]+@', template):
        p.error('Unresolved template marker')
    a.output_dir.mkdir(parents=True, exist_ok=True)
    (a.output_dir / 'rogue-c2.rb').write_text(template, encoding='utf-8')
    print(f'Source SHA-256: {sha.hexdigest()}')


if __name__ == '__main__':
    main()
