/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Phase 228 — Penghubung renderer widget dengan backend framebuffer desktop.
 */
import { JendelaGUI } from '../core/window';
import { PersegiLayar } from '../core/desktop-compositor';
import { PerenderDesktop, OpsiRenderDesktop } from './renderer';
import { BackendPresentasiDesktop, HasilPresentasiFramebufferDesktop } from './desktop-framebuffer-backend';

export class RendererKompositorFramebufferDesktop {
  constructor(
    private readonly backend: BackendPresentasiDesktop,
    private readonly renderer: PerenderDesktop = new PerenderDesktop(),
    private readonly opsi: OpsiRenderDesktop = {}
  ) {}

  public async presentarJendela(
    jendela: JendelaGUI,
    damage: readonly PersegiLayar[]
  ): Promise<HasilPresentasiFramebufferDesktop> {
    if (this.backend.status === 'tidak_tersedia') {
      return this.backend.tampilkan(
        this.renderer.renderKeFramebuffer(jendela, this.opsi),
        jendela.posisiX ?? 0,
        jendela.posisiY ?? 0,
        []
      );
    }
    const raster = this.renderer.renderKeFramebuffer(jendela, this.opsi);
    return this.backend.tampilkan(raster, jendela.posisiX ?? 0, jendela.posisiY ?? 0, damage);
  }

  /** Callback bertipe void agar dapat dipasang langsung ke PenghubungDesktopKompositor. */
  public async gambarJendela(jendela: JendelaGUI, damage: readonly PersegiLayar[]): Promise<void> {
    await this.presentarJendela(jendela, damage);
  }
}
