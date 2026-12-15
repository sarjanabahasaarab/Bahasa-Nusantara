import assert from 'node:assert/strict';
import {normalisasiStatusJaringan} from '../../src/desktop/settings/status-jaringan';
const valid=normalisasiStatusJaringan({wifiAktif:true,bluetoothAktif:false,ethernetTerhubung:true,internetTerhubung:true,namaWifi:'Rumah',alamatIp:'192.0.2.2',dns:['1.1.1.1','8.8.8.8'],jumlahPerangkatBluetooth:2});
assert.equal(valid?.wifiAktif,true);assert.equal(valid?.namaWifi,'Rumah');assert.deepEqual(valid?.dns,['1.1.1.1','8.8.8.8']);
const tidakValid=normalisasiStatusJaringan({wifiAktif:'ya',bluetoothAktif:1,jumlahPerangkatBluetooth:-1,dns:['valid',3,'x'.repeat(101)]});
assert.equal(tidakValid?.wifiAktif,undefined);assert.equal(tidakValid?.bluetoothAktif,undefined);assert.equal(tidakValid?.jumlahPerangkatBluetooth,undefined);assert.deepEqual(tidakValid?.dns,['valid']);
assert.equal(normalisasiStatusJaringan(null),undefined);assert.equal(normalisasiStatusJaringan([]),undefined);
console.log('LULUS: normalisasi status jaringan Fase 506');
