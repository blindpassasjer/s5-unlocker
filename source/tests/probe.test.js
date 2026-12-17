// Run: node --test source/tests/
'use strict';
const test = require('node:test');
const assert = require('node:assert');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const html = fs.readFileSync(path.join(__dirname, '..', 'S5IIX-Probe.html'), 'utf8');
const core = html.match(/<script id="probe-core">([\s\S]*?)<\/script>/)[1];
const ctx = { module: { exports: {} } };
vm.runInNewContext(core, ctx);
const C = ctx.module.exports;

test('read frame matches the S5 Diagnostics 0x9B frame', () => {
  const tx = C.buildReadFrame(0x866B493A);
  assert.deepStrictEqual(Array.from(tx), [8, 0, 0xFF, 0x9B, 0x3A, 0x49, 0x6B, 0x86, 0, 0, 0, 0, 0, 0, C.frameSum(tx), 0]);
});

test('reply parsing checks header and checksum', () => {
  const rx = new Uint8Array(16);
  rx[0] = 8; rx[2] = 0xFF; rx[3] = 0x36; rx[4] = 0x01; rx[5] = 0x28; rx[14] = C.frameSum(rx);
  assert.strictEqual(C.parseReadReply(rx), 0x2801);
  rx[14] ^= 1;
  assert.throws(() => C.parseReadReply(rx), /Bad reply frame/);
  assert.throws(() => C.parseReadReply(new Uint8Array(15)), /length/);
});

test('MMIO, odd and out-of-range addresses are refused', () => {
  assert.throws(() => C.buildReadFrame(0xD0000000), /MMIO/);
  assert.throws(() => C.buildReadFrame(0xFFFFFFFE), /MMIO/);
  assert.throws(() => C.buildReadFrame(0x86000001), /even/);
  assert.throws(() => C.buildReadFrame(-2), /Bad address/);
  assert.throws(() => C.buildReadFrame(0x100000000), /Bad address/);
});

test('dump ranges are validated', () => {
  assert.deepStrictEqual({ ...C.parseRange('0x86000000', '0x10000') }, { start: 0x86000000, len: 0x10000 });
  assert.throws(() => C.parseRange('0x86000000', '0x40002'), /limit/);
  assert.throws(() => C.parseRange('0xCFFFFF00', '0x200'), /MMIO/);
  assert.throws(() => C.parseRange('0x86000001', '0x10'), /even/);
  assert.throws(() => C.parseRange('zz', '0x10'), /Start/);
  assert.throws(() => C.parseRange('0x0', '0'), /Length/);
});

test('every preset and fingerprint read is a valid range', () => {
  for (const r of [...C.PRESETS, ...C.FINGERPRINT_READS]) C.parseRange(String(r.start), String(r.len));
});

test('byte helpers', () => {
  const b = C.halvesToBytes([0x5344, 0x4D2D, 0x0035]);
  assert.deepStrictEqual(Array.from(b), [0x44, 0x53, 0x2D, 0x4D, 0x35, 0x00]);
  assert.strictEqual(JSON.stringify(C.findStrings(b, 4, 0x100)), JSON.stringify([{ addr: '0x00000100', text: 'DS-M5' }]));
  assert.strictEqual(C.looksLike(new Uint8Array(4).fill(0xFF)), 'erased (all 0xFF)');
});

test('the page has no write or execute opcode', () => {
  // The S5 unlocker writes with other opcodes; the probe must only ever build 0x9B frames.
  const frames = html.match(/tx\[3\]\s*=\s*([^;]+);/g) || [];
  assert.deepStrictEqual(frames, ['tx[3] = READ_OPCODE;']);
  assert.match(html, /const READ_OPCODE = 0x9B;/);
  assert.doesNotMatch(html, /transferOut\((?!epOut, tx\))/);
});
