#!/usr/bin/env node
// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

// Generates chromium/third_party/shields_resources/resources.json, the
// scriptlets and redirect resources that filter lists refer to by name.
//
// usage: update_shields_resources.mjs <uBlock checkout> <adblock-resources checkout>

import fs from 'node:fs';
import path from 'node:path';
import {fileURLToPath, pathToFileURL} from 'node:url';

// Has more permissions than a redirect needs, brave-core leaves it out as well.
const EXCLUDED = new Set(['google-ima-dai.js']);
// Lists with this bit in their permission_mask may use trusted scriptlets.
const PERMISSION_TRUSTED = 1;

const MIME_TYPES = {
  '.css': 'text/css',
  '.gif': 'image/gif',
  '.html': 'text/html',
  '.js': 'application/javascript',
  '.json': 'application/json',
  '.mp3': 'audio/mp3',
  '.mp4': 'video/mp4',
  '.png': 'image/png',
  '.txt': 'text/plain',
  '.xml': 'text/xml',
};

const [ublock, braveResources] = process.argv.slice(2);
if (!ublock || !braveResources) {
  console.error('usage: update_shields_resources.mjs <uBlock> <adblock-resources>');
  process.exit(1);
}

const load = file => import(pathToFileURL(path.resolve(ublock, 'src/js', file)));
const asList = value => value === undefined ? [] : [value].flat();
const encode = data => Buffer.from(data).toString('base64');

const {default: redirects} = await load('redirect-resources.js');
const {builtinScriptlets} = await load('resources/scriptlets.js');

const resources = [];
for (const [name, props] of redirects) {
  // The engine can't pass parameters to redirects
  if (EXCLUDED.has(name) || props.params) {
    continue;
  }
  const mime = MIME_TYPES[path.extname(name)] ?? 'application/octet-stream';
  let content = fs.readFileSync(path.join(ublock, 'src/web_accessible_resources', name));
  if (mime === 'application/javascript' || mime.startsWith('text/')) {
    content = content.toString('utf8').replaceAll('\r', '');
  }
  resources.push({name, aliases: asList(props.alias), kind: {mime}, content: encode(content)});
}

const read = file => JSON.parse(fs.readFileSync(path.join(braveResources, file), 'utf8'));
resources.push(...read('dist/resources.json'));

const known = new Set(builtinScriptlets.map(scriptlet => scriptlet.name));
for (const {name, aliases, dependencies, fn, requiresTrust} of builtinScriptlets) {
  const missing = asList(dependencies).filter(dependency => !known.has(dependency));
  if (missing.length) {
    throw new Error(`${name} depends on missing ${missing}`);
  }
  resources.push({
    name,
    aliases: asList(aliases),
    kind: {mime: 'application/javascript'},
    content: encode(fn.toString()),
    dependencies: asList(dependencies),
    ...(requiresTrust && {permission: PERMISSION_TRUSTED}),
  });
}

const seen = new Set();
for (const {name} of resources) {
  if (seen.has(name)) {
    throw new Error(`duplicate resource ${name}`);
  }
  seen.add(name);
}

const root = path.dirname(path.dirname(fileURLToPath(import.meta.url)));
const output = path.join(root, 'chromium/third_party/shields_resources/resources.json');
// One resource per line keeps diffs readable
fs.writeFileSync(output, '[\n' + resources.map(r => JSON.stringify(r)).join(',\n') + '\n]\n');
console.log(`${resources.length} resources, ${builtinScriptlets.length} scriptlets, ` +
            `${builtinScriptlets.filter(s => s.requiresTrust).length} of them trusted`);
