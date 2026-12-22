/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * NUSANTARA OS - System Call Dispatcher & Validator
 * Target Milestone: Phase 48 (v0.48.0)
 */

import { SyscallNumber, SYSCALL_NAMES } from './syscall-numbers';
import { SyscallTable } from './syscall-table';
import { SyscallContext, SyscallError, SyscallTraceEvent } from './types';
import { KernelABI } from '../abi/kernel-abi';
import { UserlandABI } from '../abi/userland-abi';
import { RegisterContext } from '../abi/types';
import { UserPointerSecurity } from '../security/user-pointer';

export class SyscallDispatcher {
  private readonly table: SyscallTable;
  private readonly traces: SyscallTraceEvent[] = [];
  private tracingEnabled: boolean = true;
  private memoryReader?: (addressSpace: NonNullable<SyscallContext['addressSpace']>, addr: bigint, len: number) => Uint8Array | null;
  private memoryWriter?: (addressSpace: NonNullable<SyscallContext['addressSpace']>, addr: bigint, data: Uint8Array) => boolean;

  constructor(table?: SyscallTable) {
    this.table = table ?? SyscallTable.getInstance();
  }

  public setMemoryAccessors(
    reader: (addressSpace: NonNullable<SyscallContext['addressSpace']>, addr: bigint, len: number) => Uint8Array | null,
    writer: (addressSpace: NonNullable<SyscallContext['addressSpace']>, addr: bigint, data: Uint8Array) => boolean
  ): void {
    this.memoryReader = reader;
    this.memoryWriter = writer;
  }

  public setTracingEnabled(enabled: boolean): void {
    this.tracingEnabled = enabled;
  }

  public getTraces(): ReadonlyArray<SyscallTraceEvent> {
    return this.traces;
  }

  public clearTraces(): void {
    this.traces.length = 0;
  }

  /**
   * Eksekusi system call dari RegisterContext CPU (x86_64 SysV ABI).
   * RAX = Nomor Syscall
   * RDI = Arg 1, RSI = Arg 2, RDX = Arg 3, R10 = Arg 4, R8 = Arg 5, R9 = Arg 6
   * Hasil dikembalikan pada RAX (jika galat, nilai negatif -E).
   */
  public async dispatchFromRegisters(regs: RegisterContext, ctx: SyscallContext): Promise<bigint> {
    let result: bigint;
    try {
      // Jangan mengonversi RAX ke Number sebelum rentangnya divalidasi:
      // nilai bigint di luar integer aman dapat membulat ke nomor syscall lain.
      const frame = UserlandABI.decodeSyscallFrame(regs);
      result = await this.dispatch(frame.number, [...frame.args], ctx);
      // ABI menjanjikan hasil signed 64-bit. Tolak hasil handler yang melampaui
      // rentang register agar nilai arbitrer tidak bocor ke ruang pengguna.
      UserlandABI.writeSyscallResult(regs, result);
    } catch {
      // Frame tidak sah atau hasil handler di luar signed 64-bit ditolak.
      result = BigInt(SyscallError.K_EINVAL);
      UserlandABI.writeSyscallResult(regs, result);
    }
    return result;
  }

  /**
   * Eksekusi langsung system call dengan validasi argumen dan pointer
   */
  public async dispatch(
    syscallNumber: number,
    args: bigint[],
    ctx: SyscallContext
  ): Promise<bigint> {
    const start = Date.now();
    const entry = this.table.get(syscallNumber);

    let result: bigint;

    if (!entry) {
      result = BigInt(SyscallError.K_ENOSYS);
    } else if (args.length < entry.minArgs) {
      result = BigInt(SyscallError.K_EINVAL);
    } else {
      try {
        // Enforcement untuk jalur runtime tepercaya. FILE_READ/WRITE ditolak sebelum handler
        // jika generasi proses tidak memiliki grant yang sesuai.
        const requiredCapabilities: string[] =
          syscallNumber === SyscallNumber.FILE_READ ? ['filesystem.read'] :
          syscallNumber === SyscallNumber.FILE_WRITE ? ['filesystem.write'] :
          syscallNumber === SyscallNumber.FILE_OPEN
            ? (args[1] === 0n ? ['filesystem.read'] : args[1] === 1n || args[1] === 3n
              ? ['filesystem.write'] : args[1] === 2n ? ['filesystem.read', 'filesystem.write'] : [])
            : [];
        let authorized = true;
        if (requiredCapabilities.length && ctx.hasCapability) {
          try { authorized = requiredCapabilities.every((capability) => ctx.hasCapability!(capability, '/')); }
          catch { authorized = false; }
        }
        if ((syscallNumber === SyscallNumber.FILE_OPEN && requiredCapabilities.length === 0) ||
            (requiredCapabilities.length && ctx.hasCapability && !authorized)) {
          result = BigInt(SyscallError.K_EPERM);
        } else {
          const pointerError = this.validatePointersForSyscall(syscallNumber, args, ctx);
          if (pointerError !== SyscallError.K_OK) {
            result = BigInt(pointerError);
          } else {
            const handlerContext = this.createHandlerContext(ctx);
            result = await entry.handler(args, handlerContext);
          }
        }
      } catch (err: any) {
        result = BigInt(SyscallError.K_EIO);
      }
    }

    if (this.tracingEnabled) {
      this.traces.push({
        ticks: Date.now(),
        processId: ctx.callingProcessId,
        threadId: ctx.callingThreadId,
        syscallNumber,
        syscallName: SYSCALL_NAMES[syscallNumber] ?? `syscall_${syscallNumber}`,
        args: [...args],
        result,
        durationMs: Date.now() - start,
      });
      if (this.traces.length > 500) {
        this.traces.shift();
      }
    }

    return result;
  }

  /**
   * Berikan API copyin/copyout yang selalu memakai address space pemanggil dan
   * accessor memori yang dipasang oleh lapisan machine/process memory.
   * API ini tidak menganggap validasi alamat sebagai bukti bahwa byte telah disalin.
   */
  private createHandlerContext(ctx: SyscallContext): SyscallContext {
    if (ctx.isKernelCaller) return ctx;
    return {
      ...ctx,
      userMemory: {
        copyFromUser: (address, length) => {
          if (!ctx.addressSpace) return null;
          const check = UserPointerSecurity.validateUserBuffer(address, length, false, ctx.addressSpace);
          if (!check.valid || !this.memoryReader) return null;
          const kernelBuffer = new Uint8Array(length);
          const copied = UserPointerSecurity.copyFromUser(
            kernelBuffer, address, length, ctx.addressSpace,
            (addr, len) => this.memoryReader!(ctx.addressSpace!, addr, len)
          );
          return copied ? kernelBuffer : null;
        },
        copyToUser: (address, data, length = data.length) => {
          if (!ctx.addressSpace || !this.memoryWriter) return false;
          return UserPointerSecurity.copyToUser(
            address, data, length, ctx.addressSpace,
            (addr, bytes) => this.memoryWriter!(ctx.addressSpace!, addr, bytes)
          );
        },
      },
    };
  }

  /**
   * Validasi pointer pengguna untuk mencegah pointer injection ke ruang kernel (EFAULT)
   */
  private validatePointersForSyscall(
    syscallNumber: number,
    args: bigint[],
    ctx: SyscallContext
  ): SyscallError {
    if (ctx.isKernelCaller) {
      return SyscallError.K_OK; // Pemanggil dalam mode kernel bebas mengakses memori
    }

    // CONSOLE_WRITE(bufferPtr, count)
    if (syscallNumber === SyscallNumber.CONSOLE_WRITE) {
      if (!ctx.addressSpace) return SyscallError.K_EFAULT;
      const bufferPtr = args[0];
      const count = Number(args[1]);
      const res = UserPointerSecurity.validateUserBuffer(bufferPtr, count, false, ctx.addressSpace);
      if (!res.valid) {
        return SyscallError.K_EFAULT;
      }
    }

    // FILE_WRITE(fd, bufferPtr, count)
    if (syscallNumber === SyscallNumber.FILE_WRITE) {
      if (!ctx.addressSpace) return SyscallError.K_EFAULT;
      const bufferPtr = args[1];
      const count = Number(args[2]);
      const res = UserPointerSecurity.validateUserBuffer(bufferPtr, count, false, ctx.addressSpace);
      if (!res.valid) {
        return SyscallError.K_EFAULT;
      }
    }

    // FILE_READ(fd, bufferPtr, count)
    if (syscallNumber === SyscallNumber.FILE_READ) {
      if (!ctx.addressSpace) return SyscallError.K_EFAULT;
      const bufferPtr = args[1];
      const count = Number(args[2]);
      const res = UserPointerSecurity.validateUserBuffer(bufferPtr, count, true, ctx.addressSpace);
      if (!res.valid) {
        return SyscallError.K_EFAULT;
      }
    }

    // FILE_OPEN(pathPtr, flags, mode)
    if (syscallNumber === SyscallNumber.FILE_OPEN) {
      if (!ctx.addressSpace) return SyscallError.K_EFAULT;
      const pathPtr = args[0];
      const res = UserPointerSecurity.validateUserAddress(pathPtr, false, ctx.addressSpace);
      if (!res.valid) {
        return SyscallError.K_EFAULT;
      }
    }

    // MEMORY_RELEASE(ptr, size)
    if (syscallNumber === SyscallNumber.MEMORY_RELEASE) {
      if (!ctx.addressSpace) return SyscallError.K_EFAULT;
      const ptr = args[0];
      const size = Number(args[1]);
      const res = UserPointerSecurity.validateUserBuffer(ptr, size, false, ctx.addressSpace);
      if (!res.valid) {
        return SyscallError.K_EFAULT;
      }
    }

    return SyscallError.K_OK;
  }
}
