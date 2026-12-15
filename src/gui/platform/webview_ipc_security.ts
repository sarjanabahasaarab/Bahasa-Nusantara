/** Fase 383 — autentikasi koneksi WebSocket IPC WebView lokal. */
export interface PermintaanWebViewIPC {
  origin?: string;
  url?: string;
  host?: string;
}

/**
 * Memeriksa token sesi dan asal koneksi. Token harus dibuat dengan sumber
 * acak kriptografis oleh host; fungsi ini tidak menyediakan token bawaan.
 */
export function izinkanKoneksiWebViewIPC(
  permintaan: PermintaanWebViewIPC,
  tokenSesi: string,
  bandingkanAman: (a: string, b: string) => boolean,
  port: number,
): boolean {
  if (!tokenSesi || !Number.isInteger(port) || port < 1 || port > 65535) return false;
  if (typeof permintaan.url !== 'string' || typeof permintaan.host !== 'string') return false;

  let url: URL;
  try {
    url = new URL(permintaan.url, `http://127.0.0.1:${port}`);
  } catch {
    return false;
  }
  if (url.pathname !== '/ipc') return false;
  if (url.searchParams.getAll('token').length !== 1) return false;
  const token = url.searchParams.get('token') || '';
  if (!bandingkanAman(token, tokenSesi)) return false;

  const hostDiizinkan = new Set([`127.0.0.1:${port}`, `localhost:${port}`]);
  if (!hostDiizinkan.has(permintaan.host.toLowerCase())) return false;

  // Origin browser harus tepat sama dengan origin loopback yang diizinkan.
  // Klien non-browser boleh tanpa Origin, tetapi tetap wajib memiliki token.
  if (permintaan.origin !== undefined && permintaan.origin !== '') {
    if (permintaan.origin !== `http://127.0.0.1:${port}` &&
        permintaan.origin !== `http://localhost:${port}`) return false;
  }
  return true;
}
