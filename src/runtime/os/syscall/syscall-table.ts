/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * NUSANTARA OS - System Call Table Registry
 * Target Milestone: Phase 48 (v0.48.0)
 */

import { SyscallNumber, SYSCALL_NAMES } from './syscall-numbers';
import { SyscallEntry, SyscallContext, SyscallError } from './types';

export class SyscallTable {
  private static instance?: SyscallTable;
  private readonly table: Map<number, SyscallEntry> = new Map();

  constructor() {
    this.registerDefaults();
  }

  public static getInstance(): SyscallTable {
    if (!this.instance) {
      this.instance = new SyscallTable();
    }
    return this.instance;
  }

  public static resetInstance(): void {
    this.instance = undefined;
  }

  public register(entry: SyscallEntry): void {
    this.table.set(entry.number, entry);
  }

  public get(num: number): SyscallEntry | undefined {
    return this.table.get(num);
  }

  public has(num: number): boolean {
    return this.table.has(num);
  }

  public getAll(): ReadonlyMap<number, SyscallEntry> {
    return this.table;
  }

  private registerDefaults(): void {
    // 1. sys_process_exit(exit_code: int)
    this.register({
      number: SyscallNumber.PROCESS_EXIT,
      name: SYSCALL_NAMES[SyscallNumber.PROCESS_EXIT],
      minArgs: 1,
      handler: (args, _ctx) => {
        const exitCode = Number(args[0]);
        return BigInt(exitCode);
      },
    });

    // 2. sys_process_id() -> pid
    this.register({
      number: SyscallNumber.PROCESS_ID,
      name: SYSCALL_NAMES[SyscallNumber.PROCESS_ID],
      minArgs: 0,
      handler: (_args, ctx) => {
        return BigInt(ctx.callingProcessId);
      },
    });

    // 3. sys_thread_yield() -> 0
    this.register({
      number: SyscallNumber.THREAD_YIELD,
      name: SYSCALL_NAMES[SyscallNumber.THREAD_YIELD],
      minArgs: 0,
      handler: (_args, _ctx) => {
        return 0n;
      },
    });

    // 4. sys_memory_allocate(size: uint64, align: uint64) -> ptr
    this.register({
      number: SyscallNumber.MEMORY_ALLOCATE,
      name: SYSCALL_NAMES[SyscallNumber.MEMORY_ALLOCATE],
      minArgs: 1,
      handler: (args, _ctx) => {
        const size = Number(args[0]);
        const align = args.length > 1 ? Number(args[1]) : 8;
        if (size <= 0) return BigInt(SyscallError.K_EINVAL);
        // Alokasi virtual 64-bit mock address untuk userspace
        const baseAddr = 0x0000_7000_0000_0000n + BigInt(Math.floor(Math.random() * 0x100000) * 0x1000);
        return baseAddr;
      },
    });

    // 5. sys_memory_release(ptr: uint64, size: uint64) -> 0
    this.register({
      number: SyscallNumber.MEMORY_RELEASE,
      name: SYSCALL_NAMES[SyscallNumber.MEMORY_RELEASE],
      minArgs: 1,
      handler: (args, _ctx) => {
        const ptr = args[0];
        if (ptr === 0n) return BigInt(SyscallError.K_EINVAL);
        return 0n;
      },
    });

    // 6. sys_console_write(ptr: uint64, len: uint64) -> written_len
    this.register({
      number: SyscallNumber.CONSOLE_WRITE,
      name: SYSCALL_NAMES[SyscallNumber.CONSOLE_WRITE],
      minArgs: 2,
      handler: (args, _ctx) => {
        const len = Number(args[1]);
        if (len < 0) return BigInt(SyscallError.K_EINVAL);
        return BigInt(len);
      },
    });

    // 7. sys_clock_get() -> ticks
    this.register({
      number: SyscallNumber.CLOCK_GET,
      name: SYSCALL_NAMES[SyscallNumber.CLOCK_GET],
      minArgs: 0,
      handler: (_args, _ctx) => {
        return BigInt(Date.now());
      },
    });

    // 8. sys_file_open(path_ptr: uint64, flags: uint64) -> fd
    this.register({
      number: SyscallNumber.FILE_OPEN,
      name: SYSCALL_NAMES[SyscallNumber.FILE_OPEN],
      minArgs: 1,
      handler: (args, ctx) => {
        const backend = ctx.fileOperations;
        if (!backend || !ctx.userMemory) return BigInt(SyscallError.K_ENOSYS);
        const flags = args.length > 1 ? args[1] : 0n;
        const modes = new Map<bigint, 'r' | 'w' | 'rw' | 'a'>([[0n, 'r'], [1n, 'w'], [2n, 'rw'], [3n, 'a']]);
        const mode = modes.get(flags);
        if (!mode) return BigInt(SyscallError.K_EINVAL);
        const pathBytes = new Uint8Array(4096);
        let pathLength = 0;
        let terminated = false;
        for (let i = 0; i < pathBytes.length; i++) {
          const byte = ctx.userMemory.copyFromUser(args[0] + BigInt(i), 1);
          if (!byte || byte.length !== 1) return BigInt(SyscallError.K_EFAULT);
          if (byte[0] === 0) { terminated = true; break; }
          pathBytes[pathLength++] = byte[0];
        }
        if (!terminated || pathLength === 0) return BigInt(SyscallError.K_EINVAL);
        let path: string;
        try { path = new TextDecoder('utf-8', { fatal: true }).decode(pathBytes.subarray(0, pathLength)); }
        catch { return BigInt(SyscallError.K_EINVAL); }
        if (!path.startsWith('/') || path.includes(String.fromCharCode(92)) || path.split('/').includes('..')) return BigInt(SyscallError.K_EINVAL);
        const fd = backend.open(path, mode);
        return Number.isSafeInteger(fd) && fd >= 0 ? BigInt(fd) : BigInt(SyscallError.K_EIO);
      },
    });

    // 9. sys_file_read(fd: int, buf_ptr: uint64, count: uint64) -> read_bytes
    this.register({
      number: SyscallNumber.FILE_READ,
      name: SYSCALL_NAMES[SyscallNumber.FILE_READ],
      minArgs: 3,
      handler: (args, ctx) => {
        const backend = ctx.fileOperations;
        if (!backend || !ctx.userMemory) return BigInt(SyscallError.K_ENOSYS);
        const fd = Number(args[0]), count = Number(args[2]);
        if (!Number.isSafeInteger(fd) || fd < 0) return BigInt(SyscallError.K_EBADF);
        if (!Number.isSafeInteger(count) || count < 0 || count > 1024 * 1024) return BigInt(SyscallError.K_EINVAL);
        const data = backend.read(fd, count);
        if (data === null) return BigInt(SyscallError.K_EBADF);
        if (data.length > count) return BigInt(SyscallError.K_EIO);
        if (data.length && !ctx.userMemory.copyToUser(args[1], data)) return BigInt(SyscallError.K_EFAULT);
        return BigInt(data.length);
      },
    });

    // 10. sys_file_write(fd: int, buf_ptr: uint64, count: uint64) -> written_bytes
    this.register({
      number: SyscallNumber.FILE_WRITE,
      name: SYSCALL_NAMES[SyscallNumber.FILE_WRITE],
      minArgs: 3,
      handler: (args, ctx) => {
        const backend = ctx.fileOperations;
        if (!backend || !ctx.userMemory) return BigInt(SyscallError.K_ENOSYS);
        const fd = Number(args[0]), count = Number(args[2]);
        if (!Number.isSafeInteger(fd) || fd < 0) return BigInt(SyscallError.K_EBADF);
        if (!Number.isSafeInteger(count) || count < 0 || count > 1024 * 1024) return BigInt(SyscallError.K_EINVAL);
        const data = ctx.userMemory.copyFromUser(args[1], count);
        if (data === null || data.length !== count) return BigInt(SyscallError.K_EFAULT);
        const written = backend.write(fd, data);
        return Number.isSafeInteger(written) && written >= 0 && written <= count
          ? BigInt(written) : BigInt(SyscallError.K_EBADF);
      },
    });

    // 11. sys_file_close(fd: int) -> 0
    this.register({
      number: SyscallNumber.FILE_CLOSE,
      name: SYSCALL_NAMES[SyscallNumber.FILE_CLOSE],
      minArgs: 1,
      handler: (args, ctx) => {
        const backend = ctx.fileOperations;
        if (!backend) return BigInt(SyscallError.K_ENOSYS);
        const fd = Number(args[0]);
        if (!Number.isSafeInteger(fd) || fd < 0) return BigInt(SyscallError.K_EBADF);
        return backend.close(fd) ? 0n : BigInt(SyscallError.K_EBADF);
      },
    });
  }
}
