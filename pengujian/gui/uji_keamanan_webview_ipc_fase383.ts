import assert from 'node:assert/strict';
import { izinkanKoneksiWebViewIPC } from '../../src/gui/platform/webview_ipc_security';

const token = 'token-sesi-rahasia';
const sama = (a: string, b: string) => a.length === b.length &&
  Buffer.from(a).equals(Buffer.from(b));
const valid = {
  url: '/ipc?token=token-sesi-rahasia',
  host: '127.0.0.1:43123',
  origin: 'http://127.0.0.1:43123',
};
assert.equal(izinkanKoneksiWebViewIPC(valid, token, sama, 43123), true);
assert.equal(izinkanKoneksiWebViewIPC({ ...valid, origin: undefined }, token, sama, 43123), true);
assert.equal(izinkanKoneksiWebViewIPC({ ...valid, url: '/ipc' }, token, sama, 43123), false);
assert.equal(izinkanKoneksiWebViewIPC({ ...valid, url: '/ipc?token=salah' }, token, sama, 43123), false);
assert.equal(izinkanKoneksiWebViewIPC({ ...valid, url: '/ipc?token=token-sesi-rahasia&token=token-sesi-rahasia' }, token, sama, 43123), false);
assert.equal(izinkanKoneksiWebViewIPC({ ...valid, origin: 'https://jahat.example' }, token, sama, 43123), false);
assert.equal(izinkanKoneksiWebViewIPC({ ...valid, host: '192.168.1.5:43123' }, token, sama, 43123), false);
assert.equal(izinkanKoneksiWebViewIPC({ ...valid, url: 'http://127.0.0.1:43123/other?token=token-sesi-rahasia' }, token, sama, 43123), false);
assert.equal(izinkanKoneksiWebViewIPC(valid, '', sama, 43123), false);
assert.equal(izinkanKoneksiWebViewIPC(valid, token, sama, 0), false);
console.log('Fase 383: seluruh pengujian keamanan WebView IPC lulus.');
