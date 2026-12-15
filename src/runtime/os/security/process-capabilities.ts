/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Kapabilitas proses dengan cakupan jalur yang dibatasi.
 * Ini adalah model kebijakan runtime; penegakan kernel native/syscall tetap diperlukan.
 */
export type ProcessCapability =
  | 'filesystem.read'
  | 'filesystem.write'
  | 'filesystem.traverse'
  | 'filesystem.create'
  | 'filesystem.delete'
  | 'filesystem.copy'
  | 'filesystem.move'
  | 'system.inspect'
  | 'process.inspect'
  | 'memory.inspect'
  | 'network.inspect'
  | 'system.power';

interface CapabilityGrant {
  readonly capability: ProcessCapability;
  readonly scope: string;
}

const VALID_CAPABILITIES: ReadonlySet<string> = new Set([
  'filesystem.read', 'filesystem.write', 'filesystem.traverse', 'filesystem.create',
  'filesystem.delete', 'filesystem.copy', 'filesystem.move', 'system.inspect',
  'process.inspect', 'memory.inspect', 'network.inspect', 'system.power',
]);

function isValidPid(pid: number): boolean {
  return Number.isSafeInteger(pid) && pid >= 0;
}

function isValidCapability(capability: ProcessCapability): boolean {
  return typeof capability === 'string' && VALID_CAPABILITIES.has(capability);
}

function normalizeScope(path: string): string | null {
  if (typeof path !== 'string' || !path.startsWith('/') || path.includes('\\') || path.includes('\0')) return null;
  const parts: string[] = [];
  for (const part of path.split('/')) {
    if (!part || part === '.') continue;
    if (part === '..') {
      if (parts.length === 0) return null;
      parts.pop();
    } else {
      parts.push(part);
    }
  }
  return '/' + parts.join('/');
}

function isWithinScope(path: string, scope: string): boolean {
  return scope === '/' || path === scope || path.startsWith(scope + '/');
}

export class ProcessCapabilityRegistry {
  private readonly grants = new Map<number, CapabilityGrant[]>();

  grant(pid: number, capability: ProcessCapability, scope = '/'): boolean {
    if (!isValidPid(pid) || !isValidCapability(capability)) return false;
    const normalized = normalizeScope(scope);
    if (normalized === null) return false;
    const current = this.grants.get(pid) ?? [];
    if (current.some((grant) => grant.capability === capability && grant.scope === normalized)) return false;
    this.grants.set(pid, [...current, { capability, scope: normalized }]);
    return true;
  }

  revoke(pid: number, capability: ProcessCapability, scope = '/'): boolean {
    if (!isValidPid(pid) || !isValidCapability(capability)) return false;
    const normalized = normalizeScope(scope);
    if (normalized === null) return false;
    const current = this.grants.get(pid);
    if (!current) return false;
    const next = current.filter((grant) => grant.capability !== capability || grant.scope !== normalized);
    if (next.length === current.length) return false;
    if (next.length) this.grants.set(pid, next);
    else this.grants.delete(pid);
    return true;
  }

  has(pid: number, capability: ProcessCapability, resourcePath = '/'): boolean {
    if (!isValidPid(pid) || !isValidCapability(capability)) return false;
    const normalized = normalizeScope(resourcePath);
    if (normalized === null) return false;
    return (this.grants.get(pid) ?? []).some(
      (grant) => grant.capability === capability && isWithinScope(normalized, grant.scope),
    );
  }

  revokeAll(pid: number): void {
    if (!isValidPid(pid)) return;
    this.grants.delete(pid);
  }
}
