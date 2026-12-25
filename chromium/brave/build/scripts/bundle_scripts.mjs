// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

// Bundles TypeScript files into one classic script per entry point, using only
// the packages in third_party/node.
// Usage: bundle_scripts.mjs <out dir> <minify: true|false> <name=entry.ts>...

import {existsSync, mkdirSync, readFileSync, writeFileSync} from 'node:fs';
import {createRequire} from 'node:module';
import {dirname, join, resolve} from 'node:path';
import {fileURLToPath} from 'node:url';

const modules = resolve(
    dirname(process.argv[1]), '../../../third_party/node/node_modules');
const require = createRequire(join(modules, 'index.js'));
const {rollup} = require(join(modules, '@rollup/wasm-node/dist/rollup.js'));
const ts = require(join(modules, 'typescript/lib/typescript.js'));
const terser = require(join(modules, 'terser'));

const plugin = {
  name: 'typescript',
  resolveId(source, importer) {
    if (!importer) {
      return resolve(source);
    }
    const file = resolve(dirname(importer), source + '.ts');
    if (!existsSync(file)) {
      throw new Error(`${importer} imports ${source}, which does not exist`);
    }
    return file;
  },
  load: id => readFileSync(id, 'utf8'),
  transform: (code, id) => {
    const result = ts.transpileModule(code, {
      fileName: id,
      reportDiagnostics: true,
      compilerOptions: {
        target: ts.ScriptTarget.ESNext,
        module: ts.ModuleKind.ESNext,
        verbatimModuleSyntax: false,
      },
    });
    if (result.diagnostics.length) {
      throw new Error(
          ts.formatDiagnostics(result.diagnostics, {
            getCanonicalFileName: name => name,
            getCurrentDirectory: () => process.cwd(),
            getNewLine: () => '\n',
          }));
    }
    return {code: result.outputText, map: null};
  },
};

const [outDir, minify, ...entries] = process.argv.slice(2);
mkdirSync(outDir, {recursive: true});
for (const entry of entries) {
  const [name, input] = entry.split('=');
  const bundle = await rollup({
    input,
    plugins: [plugin],
    onwarn: warning => {
      throw new Error(warning.message);
    },
  });
  let {code} =
      (await bundle.generate({format: 'iife', strict: false})).output[0];
  if (minify === 'true') {
    code = (await terser.minify(code)).code;
  }
  writeFileSync(join(outDir, `${name}.bundle.js`), code);
}
