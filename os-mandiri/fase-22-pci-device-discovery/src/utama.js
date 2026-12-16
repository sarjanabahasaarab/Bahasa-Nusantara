import {buatPciDiscovery} from './pci-discovery.js';
import {buatDriverRegistry} from '../../fase-21-kerangka-driver-perangkat/src/driver-registry.js';
const ruang=new Map();
function tulis(bus,dev,fn,offset,value){ruang.set([bus,dev,fn,offset].join(':'),value>>>0);}
const kosong=()=>0xffffffff;
function baca(bus,dev,fn,offset){return ruang.get([bus,dev,fn,offset].join(':'))??kosong();}
// Simulasi snapshot PCI: satu pengendali USB pada BDF 00:14.0.
tulis(0,20,0,0,((0x1234<<16)|0x8086)>>>0);
tulis(0,20,0,8,((0x0c<<24)|(0x03<<16)|(0x30<<8)|1)>>>0);
tulis(0,20,0,0x0c,0);
tulis(0,20,0,0x10,0xfebf0000);
tulis(0,20,0,0x2c,((0x1234<<16)|0x8086)>>>0);
const registry=buatDriverRegistry();
const discovery=buatPciDiscovery({bacaKonfigurasi32:baca,driverRegistry:registry});
const hasil=discovery.pindai({busAwal:0,busAkhir:0,daftarkanKeRegistry:true});
const valid=hasil.valid&&hasil.jumlah===1&&registry.daftarPerangkat().length===1;
console.log(JSON.stringify({produk:'NUSANTARA OS',fase:22,status:valid?'VALID':'TIDAK_VALID',hasil,perangkat:discovery.daftarPerangkat(),statistik:discovery.statistik(),perangkatDiRegistry:registry.daftarPerangkat(),catatan:'Demo menggunakan snapshot konfigurasi PCI sintetis. Belum melakukan akses konfigurasi PCI nyata melalui ECAM/MMCONFIG atau mekanisme CF8/CFC.'},null,2));
if(!valid)process.exitCode=1;
