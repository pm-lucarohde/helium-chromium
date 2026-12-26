#!/usr/bin/env python3
# Copyright 2026 The Helium Authors
# You can use, redistribute, and/or modify this source code under
# the terms of the GPL-3.0 license that can be found in the LICENSE file.
"""
Merges Helium's latest commits and moves Shields to the newest brave-core
release that uses the same Chromium build.

Leaves conflicts in the working tree and exits with 1. Writes a summary in
Markdown to --report. Whether the patches still apply is checked later.
"""

# pylint: disable=protected-access

import argparse
import json
import re
import subprocess
import sys
import urllib.request
from pathlib import Path

import import_brave as common
import import_shields

_ROOT = Path(__file__).resolve().parent.parent
_README = _ROOT / 'chromium/third_party/brave_shields/README.chromium'
_PATCHES = _ROOT / 'patches/helium/shields'
_UPSTREAM = 'https://github.com/imputnet/helium.git'
_BRAVE = 'https://github.com/brave/brave-core.git'
_PACKAGE = 'https://raw.githubusercontent.com/brave/brave-core/{}/package.json'


def _run(*args, check=True, cwd=_ROOT):
    return subprocess.run(args, check=check, cwd=cwd, stdout=subprocess.PIPE, text=True)


def _git(*args, **kwargs):
    return _run('git', *args, **kwargs).stdout.strip()


def _build(version):
    """Returns the parts of a Chromium version that patches depend on"""
    return tuple(int(part) for part in version.split('.')[:3])


def _brave_release(chromium):
    """
    Returns the newest tag of brave-core for this Chromium build, or None

    Several release branches can use the same build. The oldest of them is the
    closest to a stable release.
    """
    newest = {}
    for line in _git('ls-remote', '--tags', _BRAVE, 'v1.*').splitlines():
        if match := re.search(r'refs/tags/v1\.(\d+)\.(\d+)$', line):
            minor, patch = int(match[1]), int(match[2])
            newest[minor] = max(patch, newest.get(minor, 0))
    found = None
    for minor, patch in sorted(newest.items(), reverse=True):
        tag = f'v1.{minor}.{patch}'
        with urllib.request.urlopen(_PACKAGE.format(tag), timeout=30) as response:
            version = json.load(response)['config']['projects']['chrome']['tag']
        if _build(version) == _build(chromium):
            found = tag
        elif _build(version) < _build(chromium):
            break
    return found


def _fetch_brave(checkout, *revs):
    """Fetches single commits, their files follow on demand"""
    if not (checkout / '.git').exists():
        _git('init', '-q', str(checkout))
        _git('remote', 'add', 'origin', _BRAVE, cwd=checkout)
        _git('config', 'remote.origin.promisor', 'true', cwd=checkout)
        _git('config', 'remote.origin.partialclonefilter', 'blob:none', cwd=checkout)
    for rev in revs:
        _git('fetch', '-q', '--depth=1', '--filter=blob:none', 'origin', rev, cwd=checkout)


def _prefetch(checkout, *revs):
    """Fetches the files to vendor at once, git would do it one by one"""
    paths = import_shields._read_list(_ROOT / import_shields._LIST)[0]
    blobs = set()
    for rev in revs:
        for line in _git('ls-tree', '-r', rev, '--', *paths, cwd=checkout).splitlines():
            blobs.add(line.split()[2])
    subprocess.run([
        'git', '-c', 'fetch.negotiationAlgorithm=noop', 'fetch', '-q', '--no-tags',
        '--no-write-fetch-head', '--filter=blob:none', '--stdin', 'origin'
    ],
                   check=True,
                   cwd=checkout,
                   input='\n'.join(sorted(blobs)) + '\n',
                   text=True)


def _changed_patches(checkout, old, new):
    """Returns the files that we and Brave patch, where Brave's patch changed"""
    ours = set()
    for patch in _PATCHES.rglob('*.patch'):
        ours.update(re.findall(r'^\+\+\+ b/(\S+)', patch.read_text(encoding='utf-8'), re.M))
    names = _git('diff', '--name-only', old, new, '--', 'patches', cwd=checkout).splitlines()
    changed = {Path(name).name.removesuffix('.patch') for name in names}
    return sorted(path for path in ours if path.replace('/', '-') in changed)


def _merge_upstream(report):
    """Returns the files with conflicts"""
    _git('fetch', '-q', _UPSTREAM, 'main')
    commits = _git('log', '--format=- %h %s', 'HEAD..FETCH_HEAD')
    if not commits:
        return []
    # "#123" would link to an unrelated issue of this repository
    report.append('## Helium\n\n' + re.sub(r'#(\d+)', r'imputnet/helium/\1', commits))
    version = _git('show', 'FETCH_HEAD:chromium_version.txt')
    if _run('git',
            'merge',
            '-q',
            '-m',
            f'Merge Helium for Chromium {version}',
            'FETCH_HEAD',
            check=False).returncode:
        conflicts = _git('diff', '--name-only', '--diff-filter=U').splitlines()
        if not conflicts:
            sys.exit('git merge failed')
        return conflicts
    return []


def _update_brave(checkout, report):
    """Returns whether it worked"""
    chromium = (_ROOT / 'chromium_version.txt').read_text(encoding='utf-8').strip()
    old = common._REV_LINE.search(_README.read_text(encoding='utf-8'))[1]
    tag = _brave_release(chromium)
    if not tag:
        # Brave often follows a new major version some days later
        report.append(f'## Brave\n\nNo release for Chromium {chromium} yet.')
        return True
    _fetch_brave(checkout, old, tag)
    new = _git('rev-parse', 'FETCH_HEAD^{commit}', cwd=checkout)
    if new == old:
        return True
    _prefetch(checkout, old, new)
    result = _run(sys.executable,
                  'devutils/import_shields.py',
                  '--brave-core',
                  str(checkout),
                  '--rev',
                  new,
                  check=False)
    if not _git('status', '--porcelain'):
        sys.exit('import_shields.py failed')
    report.append(f'## Brave {tag}\n\n```\n{result.stdout.strip().splitlines()[-1]}\n```')
    if patches := _changed_patches(checkout, old, new):
        report.append('Brave changed its patches for these files, compare them with ours:\n\n' +
                      '\n'.join(f'- {path}' for path in patches))
    if result.returncode:
        files = _git('grep',
                     '-lE',
                     '^(<<<<<<< helium|>>>>>>> brave-core)',
                     '--',
                     'chromium/brave',
                     check=False)
        report.append('Conflicts in:\n\n' + '\n'.join(f'- {path}' for path in files.splitlines()))
        return False
    _git('add', '-A')
    _git('commit', '-q', '-m', f'shields: update to brave-core {tag[1:]}')
    return True


def main():
    """CLI entrypoint"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--brave-core',
                        type=Path,
                        required=True,
                        help='path to a brave-core checkout, is created if missing')
    parser.add_argument('--report', type=Path, help='where to write the summary')
    args = parser.parse_args()
    if _git('status', '--porcelain'):
        sys.exit('commit or stash your changes first')

    report = []
    conflicts = _merge_upstream(report)
    if conflicts:
        report.append('Conflicts in:\n\n' + '\n'.join(f'- {path}' for path in conflicts))
    success = not conflicts and _update_brave(args.brave_core.resolve(), report)
    text = '\n\n'.join(report) or 'Already up to date.'
    if args.report:
        args.report.write_text(text + '\n', encoding='utf-8')
    print(text)
    sys.exit(not success)


if __name__ == '__main__':
    main()
