# Phase 684 — VirtIO Block to GPT partition chain

This phase exercises the complete software storage path from the existing DMA-backed VirtIO Block adapter through the generic block-device API, GPT dual-copy PARTUUID discovery, and a bounded partition-relative block-device slice.

The fake controller models device DMA for reads and writes against a persistent in-memory disk image. GPT discovery reads the protective MBR, primary and backup headers, and both entry arrays through the adapter's normal READ path. The returned PARTUUID is then used to create a bounded slice. Writes and reads through that slice must map to the correct parent-disk LBA, and flush must reach the VirtIO adapter's negotiated FLUSH request.

The test also checks partition-relative range rejection and confirms that the path uses the same DMA request/completion machinery as ordinary block I/O.

Run:
```sh
bash pengujian/os/uji_virtio_gpt_partition_chain_fase684.sh
```

Scope: this is a host-side fake-controller integration contract. It does not yet prove physical PCI discovery, real DMA mapping/coherency, device reset recovery, NUSFS mount, or boot-time root-device selection.
