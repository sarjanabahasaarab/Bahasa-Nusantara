import React, { useState } from 'react';

export function hitungEkspresi(teks: string): number {
  const token = teks.replace(/\s+/g, '');
  let posisi = 0;
  function ekspresi(): number {
    let nilai = suku();
    while (token[posisi] === '+' || token[posisi] === '-') {
      const op = token[posisi++];
      const kanan = suku();
      nilai = op === '+' ? nilai + kanan : nilai - kanan;
    }
    return nilai;
  }
  function suku(): number {
    let nilai = faktor();
    while (token[posisi] === '*' || token[posisi] === '/' || token[posisi] === '%') {
      const op = token[posisi++];
      const kanan = faktor();
      if ((op === '/' || op === '%') && kanan === 0) throw new Error('Pembagian dengan nol tidak diperbolehkan.');
      nilai = op === '*' ? nilai * kanan : op === '/' ? nilai / kanan : nilai % kanan;
    }
    return nilai;
  }
  function faktor(): number {
    if (token[posisi] === '+' || token[posisi] === '-') {
      const op = token[posisi++];
      return (op === '-' ? -1 : 1) * faktor();
    }
    if (token[posisi] === '(') {
      posisi++;
      const nilai = ekspresi();
      if (token[posisi++] !== ')') throw new Error('Kurung tidak lengkap.');
      return nilai;
    }
    const sisa = token.slice(posisi);
    const cocok = /^(?:\d+(?:\.\d*)?|\.\d+)/.exec(sisa);
    if (!cocok) throw new Error('Ekspresi tidak valid.');
    posisi += cocok[0].length;
    return Number(cocok[0]);
  }
  if (!token) throw new Error('Masukkan perhitungan terlebih dahulu.');
  const hasil = ekspresi();
  if (posisi !== token.length || !Number.isFinite(hasil)) throw new Error('Perhitungan tidak valid.');
  return hasil;
}

export default function AplikasiKalkulator() {
  const [display, setDisplay] = useState('0');
  const [hasil, setHasil] = useState('');
  const [error, setError] = useState('');
  const tekan = (nilai: string) => {
    setError(''); setHasil('');
    setDisplay(sebelumnya => { const dasar = hasil ? (/[0-9.]/.test(nilai) ? '' : hasil) : sebelumnya; return (!dasar || dasar === '0') && /[0-9.]/.test(nilai) ? nilai : dasar + nilai; });
  };
  const tombol = ['7','8','9','÷','4','5','6','×','1','2','3','−','0','.','(',')','C','⌫','%','+','−','×','÷','='];
  const klik = (nilai: string) => {
    if (nilai === 'C') { setDisplay('0'); setHasil(''); setError(''); return; }
    if (nilai === '⌫') { setDisplay(v => v.length <= 1 ? '0' : v.slice(0,-1)); setError(''); return; }
    if (nilai === '=') {
      try {
        const ekspresi = display.replace(/×/g,'*').replace(/÷/g,'/').replace(/−/g,'-');
        const nilaiHasil = hitungEkspresi(ekspresi);
        setHasil(String(Number(nilaiHasil.toPrecision(12)))); setError('');
      } catch (e) { setError(e instanceof Error ? e.message : 'Perhitungan gagal.'); }
      return;
    }
    tekan(({ '×':'×', '÷':'÷', '−':'−' } as Record<string,string>)[nilai] ?? nilai);
  };
  return <section className="nd-calc" aria-label="Kalkulator NUSANTARA">
    <div className="nd-calc-display"><small>KALKULATOR</small><output>{hasil || display}</output><span>{error || (hasil ? display + ' =' : 'Siap menghitung')}</span></div>
    <div className="nd-calc-grid">{tombol.map((v,i)=><button key={i} className={(v==='='?'equals':/[÷×−+%]/.test(v)?'operator':'')+' '+(['C','⌫'].includes(v)?'utility':'')} onClick={()=>klik(v)}>{v}</button>)}</div>
  </section>;
}
