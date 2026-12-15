import * as crypto from 'node:crypto';

export interface KonfigurasiSigV4S3 {
  accessKeyId: string;
  secretAccessKey: string;
  sessionToken?: string;
  region?: string;
  timeoutMs?: number;
  fetcher?: typeof fetch;
  sekarang?: () => Date;
}

function sha256(data: Buffer): string {
  return crypto.createHash('sha256').update(data).digest('hex');
}

function hmac(key: Buffer | string, value: string): Buffer {
  return crypto.createHmac('sha256', key).update(value, 'utf8').digest();
}

function encodePath(value: string): string {
  return value.split('/').map(part => encodeURIComponent(part)).join('/');
}

/** Mengirim permintaan S3 path-style yang ditandatangani AWS Signature Version 4. */
export async function mintaS3SigV4(
  endpoint: URL,
  bucket: string,
  method: 'GET' | 'PUT' | 'HEAD' | 'DELETE',
  key: string | undefined,
  body: Buffer,
  mimeType: string | undefined,
  config: KonfigurasiSigV4S3,
  query?: string,
): Promise<Response> {
  if (!config.accessKeyId?.trim() || !config.secretAccessKey) {
    throw new Error('Kredensial S3 belum dikonfigurasi; operasi ditolak.');
  }
  const timeout = config.timeoutMs ?? 15000;
  if (!Number.isSafeInteger(timeout) || timeout < 1 || timeout > 120000) {
    throw new Error('Batas waktu S3 harus 1–120000 ms.');
  }
  const region = config.region?.trim() || 'us-east-1';
  if (!/^[a-z0-9-]{1,64}$/.test(region)) throw new Error('Region S3 tidak valid.');

  const url = new URL(endpoint.toString());
  const basePath = url.pathname.replace(/\/+$/, '');
  url.pathname = basePath + '/' + bucket + (key ? '/' + encodePath(key) : '');
  url.search = query || '';

  const now = (config.sekarang?.() ?? new Date()).toISOString().replace(/[:-]|\.\d{3}/g, '');
  const date = now.slice(0, 8);
  const payloadHash = sha256(body);
  const headers: Record<string, string> = {
    'x-amz-content-sha256': payloadHash,
    'x-amz-date': now,
  };
  if (mimeType) headers['content-type'] = mimeType;
  if (config.sessionToken) headers['x-amz-security-token'] = config.sessionToken;

  const names = Object.keys(headers).map(name => name.toLowerCase()).sort();
  const canonicalHeaders = 'host:' + url.host.toLowerCase() + '\n' +
    names.map(name => name + ':' + headers[name].trim().replace(/\s+/g, ' ') + '\n').join('');
  const signedHeaders = ['host', ...names].join(';');
  const sortedQuery = Array.from(url.searchParams.entries())
    .sort(([a, av], [b, bv]) => a.localeCompare(b) || av.localeCompare(bv))
    .map(([k, v]) => encodeURIComponent(k) + '=' + encodeURIComponent(v))
    .join('&');
  const canonicalRequest = [method, url.pathname, sortedQuery, canonicalHeaders, signedHeaders, payloadHash].join('\n');
  const scope = date + '/' + region + '/s3/aws4_request';
  const stringToSign = ['AWS4-HMAC-SHA256', now, scope, sha256(Buffer.from(canonicalRequest))].join('\n');
  const kDate = hmac('AWS4' + config.secretAccessKey, date);
  const kRegion = hmac(kDate, region);
  const kService = hmac(kRegion, 's3');
  const kSigning = hmac(kService, 'aws4_request');
  const signature = crypto.createHmac('sha256', kSigning).update(stringToSign).digest('hex');
  headers.authorization = 'AWS4-HMAC-SHA256 Credential=' + config.accessKeyId + '/' + scope +
    ', SignedHeaders=' + signedHeaders + ', Signature=' + signature;

  const fetcher = config.fetcher ?? globalThis.fetch.bind(globalThis);
  return fetcher(url, {
    method,
    headers,
    body: method === 'PUT' ? new Uint8Array(body) : undefined,
    redirect: 'error',
    signal: AbortSignal.timeout(timeout),
  });
}
