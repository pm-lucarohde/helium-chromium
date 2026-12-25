#!/usr/bin/env python3
# Copyright 2026 The Helium Authors
# You can use, redistribute, and/or modify this source code under
# the terms of the GPL-3.0 license that can be found in the LICENSE file.
"""Runs bundle_scripts.mjs with Chromium's node, see there for the arguments."""

import os
import sys

_HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.append(os.path.join(_HERE, '..', '..', '..', 'third_party', 'node'))
import node  # pylint: disable=wrong-import-position

node.RunNode([os.path.join(_HERE, 'bundle_scripts.mjs')] + sys.argv[1:])
