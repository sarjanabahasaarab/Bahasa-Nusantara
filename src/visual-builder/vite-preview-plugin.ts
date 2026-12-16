/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Endpoint pengembangan lokal untuk membuka pratinjau GUI native dari Studio.
 */
import type { Plugin, ViteDevServer } from 'vite';
import { buatHostPratinjauVisual, type HostPratinjauVisual } from './webview-host';
import { validasiProyekVisual } from './model';

const JALUR = '/__nusantara/visual-preview';
const BATAS_MUATAN = 1024 * 1024;
const HOST_LOKAL = new Set(['localhost', '127.0.0.1', '::1']);

function kirim(res: any, status: number, isi: Record<string, unknown>): void {
  res.statusCode = status;
  res.setHeader('Content-Type', 'application/json; charset=utf-8');
  res.setHeader('Cache-Control', 'no-store');
  res.end(JSON.stringify(isi));
}

async function bacaJSON(req: any): Promise<unknown> {
  let isi = '';
  for await (const bagian of req) {
    isi += Buffer.isBuffer(bagian) ? bagian.toString('utf8') : String(bagian);
    if (Buffer.byteLength(isi, 'utf8') > BATAS_MUATAN) {
      throw new Error('Ukuran proyek melebihi batas 1 MiB.');
    }
  }
  return JSON.parse(isi);
}

function permintaanLokal(req: any): boolean {
  const asal = req.headers.origin;
  if (typeof asal !== 'string') return false;
  try {
    return HOST_LOKAL.has(new URL(asal).hostname);
  } catch {
    return false;
  }
}

/**
 * Plugin ini hanya aktif pada Vite dev server. Host GUI tetap mendengarkan
 * loopback dan tidak membuat endpoint pratinjau pada build produksi.
 */
export function pluginPratinjauVisual(): Plugin {
  let hostAktif: HostPratinjauVisual | null = null;

  const tutupHost = async () => {
    const host = hostAktif;
    hostAktif = null;
    if (host) await host.hentikan();
  };

  return {
    name: 'nusantara-visual-builder-preview',
    apply: 'serve',
    configureServer(server: ViteDevServer) {
      server.middlewares.use((req, res, next) => {
        const jalur = (req.url || '').split('?')[0];
        if (jalur !== JALUR) return next();
        if (req.method !== 'POST') {
          kirim(res, 405, { berhasil: false, pesan: 'Gunakan metode POST.' });
          return;
        }
        if (!permintaanLokal(req)) {
          kirim(res, 403, { berhasil: false, pesan: 'Pratinjau hanya menerima permintaan dari browser lokal.' });
          return;
        }

        void (async () => {
          try {
            const proyek: unknown = await bacaJSON(req);
            if (!validasiProyekVisual(proyek)) {
              kirim(res, 400, { berhasil: false, pesan: 'Struktur proyek visual tidak valid.' });
              return;
            }
            await tutupHost();
            hostAktif = buatHostPratinjauVisual(proyek, 0);
            const url = await hostAktif.mulai();
            kirim(res, 200, { berhasil: true, url, port: hostAktif.adaptor.getPortAktif() });
          } catch (galat) {
            await tutupHost();
            kirim(res, 400, {
              berhasil: false,
              pesan: galat instanceof Error ? galat.message : 'Gagal membuka pratinjau GUI.',
            });
          }
        })();
      });

      server.httpServer?.once('close', () => {
        void tutupHost();
      });
    },
  };
}
