#!/usr/bin/env node
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';

const app = readFileSync('src/App.tsx', 'utf8');
const html = readFileSync('index.html', 'utf8');
const icon = readFileSync('public/nusantara-os-mark.svg', 'utf8');

assert.match(app, /nusantara-os-mark\.svg/);
assert.match(app, /alt="Lambang resmi NUSANTARA OS"/);
assert.doesNotMatch(app, />\s*ID\s*</);
assert.match(app, /NUSANTARA OS/);
assert.match(html, /href="\/nusantara-os-mark\.svg"/);
assert.match(html, /name="theme-color" content="#10182D"/);
assert.match(icon, /<svg[\s>]/);
assert.match(icon, /Lambang NUSANTARA OS/);
console.log('LULUS: identitas resmi NUSANTARA OS tampil pada header dan metadata browser.');
