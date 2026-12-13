/**
 * Fase 372 — dialog persetujuan melalui fasilitas dialog OS.
 * Tidak memakai shell command string; executable dipanggil dengan argumen terpisah.
 * Jika tool dialog tidak tersedia/headless, hasil selalu batal (fail-closed).
 */
import { execFile } from 'node:child_process';
import {
  buatKonfirmasiPemulihanArsipAuditNative,
  type PermintaanDialogKonfirmasiNativeNAS,
} from './audit-paket-nas-native-confirmation';

export type PlatformDialogNAS = 'win32' | 'linux' | 'darwin';
export interface HasilJalankanDialogNAS { stdout: string; }
export type JalankanDialogNAS = (
  executable: string, args: string[], timeoutMs: number,
) => Promise<HasilJalankanDialogNAS>;

const jalankanDialogOS: JalankanDialogNAS = (executable, args, timeoutMs) =>
  new Promise((resolve, reject) => {
    execFile(executable, args, { timeout: timeoutMs, windowsHide: true, maxBuffer: 16 * 1024 }, (error, stdout) => {
      if (error) { reject(error); return; }
      resolve({ stdout: String(stdout ?? '') });
    });
  });

function kutipPowerShell(value: string): string {
  return "'" + value.replace(/'/g, "''") + "'";
}
function teksDialog(permintaan: PermintaanDialogKonfirmasiNativeNAS): string {
  return [
    permintaan.pesan,
    '',
    ...permintaan.rincian.map(item => item.label + ': ' + item.nilai),
  ].join('\n');
}
function perintahWindows(permintaan: PermintaanDialogKonfirmasiNativeNAS): string[] {
  const judul = kutipPowerShell(permintaan.judul);
  const pesan = kutipPowerShell(teksDialog(permintaan));
  const setuju = kutipPowerShell(permintaan.labelSetuju);
  const batal = kutipPowerShell(permintaan.labelBatal);
  const script = [
    'Add-Type -AssemblyName System.Windows.Forms',
    '$f = New-Object System.Windows.Forms.Form',
    '$f.Text = ' + judul,
    '$f.Width = 680; $f.Height = 390; $f.StartPosition = "CenterScreen"',
    '$f.TopMost = $true; $f.FormBorderStyle = "FixedDialog"; $f.MaximizeBox = $false',
    '$l = New-Object System.Windows.Forms.Label',
    '$l.Left = 18; $l.Top = 18; $l.Width = 625; $l.Height = 250',
    '$l.Text = ' + pesan,
    '$l.Font = New-Object System.Drawing.Font("Segoe UI", 10)',
    '$f.Controls.Add($l)',
    '$y = New-Object System.Windows.Forms.Button',
    '$y.Text = ' + setuju + '; $y.Left = 390; $y.Top = 290; $y.Width = 125',
    '$y.DialogResult = [System.Windows.Forms.DialogResult]::Yes; $f.Controls.Add($y)',
    '$n = New-Object System.Windows.Forms.Button',
    '$n.Text = ' + batal + '; $n.Left = 525; $n.Top = 290; $n.Width = 110',
    '$n.DialogResult = [System.Windows.Forms.DialogResult]::No; $f.Controls.Add($n)',
    '$f.AcceptButton = $n; $f.CancelButton = $n',
    '$r = $f.ShowDialog(); if ($r -eq [System.Windows.Forms.DialogResult]::Yes) { "SETUJU" } else { "BATAL" }',
  ].join('; ');
  return ['-NoProfile','-NonInteractive','-STA','-EncodedCommand',Buffer.from(script,'utf16le').toString('base64')];
}
function perintahMacOS(permintaan: PermintaanDialogKonfirmasiNativeNAS): string[] {
  const escape = (value: string) => value.replace(/\\/g,'\\\\').replace(/"/g,'\\"');
  const pesan = escape(teksDialog(permintaan));
  const judul = escape(permintaan.judul);
  const setuju = escape(permintaan.labelSetuju);
  const batal = escape(permintaan.labelBatal);
  const script = 'display dialog "' + pesan + '" with title "' + judul +
    '" buttons {"' + batal + '", "' + setuju + '"} default button "' + batal +
    '" cancel button "' + batal + '" with icon caution';
  return ['-e',script];
}

/** Membuat callback siap dipasang pada DependensiHostPaketNAS. */
export function buatKonfirmasiPemulihanArsipAuditOS(
  opsi: {
    platform?: PlatformDialogNAS;
    jalankan?: JalankanDialogNAS;
    timeoutMs?: number;
  } = {},
): (detail: { nama: string; sha256: string; ukuranByte: number; terenkripsi: boolean }) => Promise<boolean> {
  const platform = opsi.platform ?? process.platform as PlatformDialogNAS;
  const jalankan = opsi.jalankan ?? jalankanDialogOS;
  const timeout = opsi.timeoutMs ?? 120_000;
  const tampilkan = async (permintaan: PermintaanDialogKonfirmasiNativeNAS): Promise<boolean> => {
    try {
      if (platform === 'win32') {
        const hasil = await jalankan('powershell.exe',perintahWindows(permintaan),timeout);
        return hasil.stdout.trim() === 'SETUJU';
      }
      if (platform === 'linux') {
        const hasil = await jalankan('zenity',[
          '--question','--title='+permintaan.judul,'--text='+teksDialog(permintaan),
          '--ok-label='+permintaan.labelSetuju,'--cancel-label='+permintaan.labelBatal,
          '--width=620',
        ],timeout);
        return hasil.stdout.trim() === '';
      }
      if (platform === 'darwin') {
        const hasil = await jalankan('osascript',perintahMacOS(permintaan),timeout);
        return hasil.stdout.trim() === 'button returned:'+permintaan.labelSetuju;
      }
      return false;
    } catch {
      return false;
    }
  };
  return buatKonfirmasiPemulihanArsipAuditNative(tampilkan);
}
