/**
 * Browser-side compatibility boundary for Node's os module.
 * The Android WebView runtime must never expose host filesystem identity.
 * Host-only operations fail closed if accidentally invoked in the browser.
 */
export function homedir(): string {
  throw new Error('Direktori home sistem host tidak tersedia di runtime Android WebView.');
}

export function tmpdir(): string {
  throw new Error('Direktori sementara sistem host tidak tersedia di runtime Android WebView.');
}

export function platform(): string {
  return 'browser';
}

export function arch(): string {
  return 'unknown';
}
