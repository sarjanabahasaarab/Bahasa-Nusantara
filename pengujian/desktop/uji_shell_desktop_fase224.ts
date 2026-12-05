import { strict as assert } from 'node:assert';
import { readFileSync } from 'node:fs';

const component = readFileSync('src/desktop/NusantaraDesktop.tsx', 'utf8');
const styles = readFileSync('src/desktop/NusantaraDesktop.css', 'utf8');
const entry = readFileSync('src/main.tsx', 'utf8');
for (const token of ['NUSANTARA','openApp','setStartOpen','setQuickOpen','maximized','minimized','moveWindow','renderContent']) assert.ok(component.includes(token), token);
for (const token of ['.nd-dock','.nd-start','.nd-window','.nd-files','.nd-terminal','.nd-settings','@media']) assert.ok(styles.includes(token), token);
assert.ok(entry.includes("get('mode') === 'desktop'"));
assert.ok(entry.includes('<App />'));
console.log('Phase 224 desktop shell source contract: PASS');
