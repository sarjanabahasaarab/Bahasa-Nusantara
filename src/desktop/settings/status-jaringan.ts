/** Normalisasi status jaringan dari host native NUSANTARA. */
export interface StatusJaringan {
  wifiAktif?: boolean; bluetoothAktif?: boolean; ethernetTerhubung?: boolean;
  internetTerhubung?: boolean; namaWifi?: string; alamatIp?: string;
  gateway?: string; dns?: string[]; jumlahPerangkatBluetooth?: number;
}
const teks=(v:unknown):string|undefined=>typeof v==='string'&&v.length>0&&v.length<=180?v:undefined;
const flag=(v:unknown):boolean|undefined=>typeof v==='boolean'?v:undefined;
export function normalisasiStatusJaringan(data:unknown):StatusJaringan|undefined {
  if(!data||typeof data!=='object'||Array.isArray(data)) return undefined;
  const d=data as Record<string,unknown>;
  const dns=Array.isArray(d.dns)?d.dns.filter((x):x is string=>typeof x==='string'&&x.length>0&&x.length<=100).slice(0,8):undefined;
  const jumlah=typeof d.jumlahPerangkatBluetooth==='number'&&Number.isSafeInteger(d.jumlahPerangkatBluetooth)&&d.jumlahPerangkatBluetooth>=0&&d.jumlahPerangkatBluetooth<=10000?d.jumlahPerangkatBluetooth:undefined;
  return {wifiAktif:flag(d.wifiAktif),bluetoothAktif:flag(d.bluetoothAktif),ethernetTerhubung:flag(d.ethernetTerhubung),internetTerhubung:flag(d.internetTerhubung),namaWifi:teks(d.namaWifi),alamatIp:teks(d.alamatIp),gateway:teks(d.gateway),dns,jumlahPerangkatBluetooth:jumlah};
}
