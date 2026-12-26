#!/usr/bin/env python3
# Copyright 2026 The Helium Authors
# You can use, redistribute, and/or modify this source code under
# the terms of the GPL-3.0 license that can be found in the LICENSE file.
"""
Applies the translations of Shields into Chromium XTB files.

They are separate from Helium's, so that syncing with it causes no conflicts.
"""

import argparse
import json
import sys
import xml.etree.ElementTree as xml
from pathlib import Path
from xml.sax.saxutils import escape

import i18n_apply
import name_substitution_utils as namesub

_GRD = Path('components/components_strings.grd')
_GRDP = Path('components/shields_strings.grdp')
_TRANSLATIONS = i18n_apply.I18N_DIR / 'shields'


def main():
    """CLI entrypoint"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('-t', '--tree', type=Path, required=True, help='Chromium source tree')
    tree = parser.parse_args().tree
    namesub.add_grit_to_path(tree)

    messages = {
        node.get('name'): node
        for node in xml.parse(tree / _GRDP).getroot().iter('message')
    }
    xtb_paths = i18n_apply.parse_xtb_paths(tree / _GRD)
    for path in sorted(_TRANSLATIONS.glob('*.json')):
        translations = json.loads(path.read_text(encoding='utf-8'))
        if unknown := translations.keys() - messages.keys():
            sys.exit(f'{path.name}: not in {_GRDP.name}: {", ".join(sorted(unknown))}')
        for name in sorted(messages.keys() - translations.keys()):
            print(f'{path.stem}: {name} is not translated', file=sys.stderr)
        entries = {
            i18n_apply.get_id(name, messages[name].get('desc'),
                              escape(messages[name].text.strip()),
                              messages[name].get('meaning')): text
            for name, text in translations.items()
        }
        i18n_apply.insert_into_xtb(xtb_paths[path.stem], entries.items())
        print(f'{path.stem}: applied {len(entries)} translations')


if __name__ == '__main__':
    main()
