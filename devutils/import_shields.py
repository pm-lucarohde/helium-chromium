#!/usr/bin/env python3
# Copyright 2026 The Helium Authors
# You can use, redistribute, and/or modify this source code under
# the terms of the GPL-3.0 license that can be found in the LICENSE file.
"""
Vendors Brave Shields from brave-core into chromium/brave.

The paths come from shields_sources.list. Files that were deleted locally stay
deleted. Updating to a new revision does a three-way merge per file, conflicts
are left in the files as merge markers. Files that import_brave.py manages are
never touched.
"""

# This is an extension of import_brave.py, kept apart so that syncing with Helium
# causes no conflicts.
# pylint: disable=protected-access

import argparse
import re
import sys
from pathlib import Path

import import_brave as common

_README = Path('chromium/third_party/brave_shields/README.chromium')
_LIST = Path('devutils/shields_sources.list')
_UPSTREAM_README = Path('chromium/third_party/brave/README.chromium')
_SKIPPED = re.compile(r'(^|/)(tests?|android|ios|testdata|fuzzers)/'
                      r'|_(unit|browser)?tests?\.|_test_(utils|api|support|util|helper)'
                      r'|(^|/)(fake|mock)_|(^|/)(PRESUBMIT\.py|OWNERS)$|\.(md|java|swift|mm)$')


def _read_list(path):
    """Returns (paths to vendor, paths to leave out)"""
    include, exclude = [], []
    for line in path.read_text(encoding='utf-8').splitlines():
        line = line.split('#', 1)[0].strip()
        if line.startswith('!'):
            exclude.append(line[1:])
        elif line:
            include.append(line)
    return include, exclude


def _under(path, parents):
    return any(path == parent or path.startswith(parent.rstrip('/') + '/') for parent in parents)


def _wanted(brave_core, rev, include, exclude):
    """Returns the files to vendor at rev"""
    files = set()
    for path in common._files_at(brave_core, rev, include):
        # Everything in a vendored crate is needed to build it
        crate = path.startswith('third_party/rust/chromium_crates_io/vendor/')
        # Files that are listed by name are never skipped
        if path not in include and not crate and _SKIPPED.search(path):
            continue
        if path in include or not _under(path, exclude):
            files.add(path)
    return files


def _adapt(contents):
    """Uses an existing tracing category, Brave's own needs a patch to a core Chromium header"""
    return {
        path: data and data.replace(b'"brave.adblock"', b'"loading"')
        for path, data in contents.items()
    }


def main(): # pylint: disable=too-many-locals
    """Adds, updates or diffs the vendored files"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--brave-core', required=True, help='path to a brave-core checkout')
    parser.add_argument('--rev', help='brave-core commit (default: the one in README.chromium)')
    parser.add_argument('--diff', action='store_true', help='print the local changes and exit')
    parser.add_argument('--restore', nargs='*', default=[], help='bring back files deleted locally')
    parser.add_argument('-t', '--tree', type=Path, default=Path(__file__).resolve().parent.parent)
    args = parser.parse_args()

    root = args.tree / 'chromium' / 'brave'
    readme = args.tree / _README
    match = common._REV_LINE.search(readme.read_text(encoding='utf-8'))
    old = common._commit(args.brave_core, match[1])
    new = common._commit(args.brave_core, args.rev or old)
    include, exclude = _read_list(args.tree / _LIST)

    before = _wanted(args.brave_core, old, include, exclude)
    after = _wanted(args.brave_core, new, include, exclude)

    # Leave Helium's own vendored files alone
    upstream_readme = (args.tree / _UPSTREAM_README).read_text(encoding='utf-8')
    stamp = args.tree / _LIST.with_name('shields_upstream.list')
    upstream = set(stamp.read_text(encoding='utf-8').split()) if stamp.exists() else set()
    if not common._REV_LINE.search(upstream_readme):
        sys.exit(f'no Revision in {_UPSTREAM_README}')
    before -= upstream
    after -= upstream

    local = {path for path in before | after if (root / path).is_file()}
    if args.diff:
        common._print_diff(root, _adapt(common._blobs(args.brave_core, old, local & before)), set())
        for path in sorted(before - local):
            print(f'Deleted locally: {path}', file=sys.stderr)
        return

    common._check_resolved(root, local)
    known = set(filter(None, (args.tree / _LIST.with_name('shields_vendored.list'))
                       .read_text(encoding='utf-8').splitlines())) \
        if (args.tree / _LIST.with_name('shields_vendored.list')).exists() else set()
    added = {path for path in after - local if path not in known or path in args.restore}
    contents = _adapt(common._blobs(args.brave_core, new, after))
    base = _adapt(common._blobs(args.brave_core, old, local & before))
    for path in sorted(added):
        (root / path).parent.mkdir(parents=True, exist_ok=True)
        (root / path).write_bytes(contents[path])

    conflicts = [
        path for path in sorted(local & before)
        if common._update(path, root / path, base[path], contents.get(path))
    ]
    (args.tree / _LIST.with_name('shields_vendored.list')).write_text('\n'.join(sorted(after)) +
                                                                      '\n',
                                                                      encoding='utf-8')
    readme.write_text(common._REV_LINE.sub(f'Revision: {new}', readme.read_text(encoding='utf-8')),
                      encoding='utf-8')
    print(f'{len(added)} added, {len(local & after)} kept or merged, '
          f'{len(after - local - added)} deleted locally, brave-core {new}')
    if conflicts:
        sys.exit('resolve the conflicts in:\n  ' + '\n  '.join(conflicts))


if __name__ == '__main__':
    main()
