#!/usr/bin/env python3
"""The signed list that goes with an update of the game.

  sign.py write CONTENT.bin VERSION DATE KEYFILE OUT.txt "note" ["note" ...]     (needs pymonocypher)
  sign.py check CONTENT.bin OUT.txt [VERSION]                                    (Python alone; this is what the run on GitHub does)
  sign.py key KEYFILE                                                            (a new pair: the secret half into KEYFILE, the public half is printed)

The game has PUBLIC in native/update.c. Whoever has the secret half can send programs to every player, so it stays off GitHub.
Signature: EdDSA over Curve25519 with BLAKE2b (Monocypher's crypto_eddsa), not the SHA-512 kind."""
import hashlib, os, re, struct, sys
PUBLIC = 'dc5282d13510db0b7f65faeef789cd027e4a16d0aa3db4adc22bbb5b79cdac23'
H = lambda b, n=32: hashlib.blake2b(b, digest_size=n).digest()
def body(content, version, date, notes):
    b = open(content, 'rb').read()
    if b[:8] != b'JTOLOCK1': sys.exit('not a content file')
    n = struct.unpack_from('<I', b, 12)[0]; at = 48 + 4 * n; sizes = struct.unpack_from('<%dI' % n, b, 48)
    if at + sum(sizes) != len(b): sys.exit('the content file is not whole')
    out = ['JTOUPDATE 1', 'version ' + version, 'date ' + date, 'content %d %s' % (len(b), H(b[:at]).hex())]
    for s in sizes: out.append('block ' + H(b[at:at + s]).hex()); at += s
    return ('\n'.join(out + ['note ' + t for t in notes]) + '\n').encode()
# ---- checking, with nothing but Python
P = 2**255 - 19; L = 2**252 + 27742317777372353535851937790883648493; D = -121665 * pow(121666, P - 2, P) % P; I = pow(2, (P - 1) // 4, P)
def add(p, q):
    a = (p[1] - p[0]) * (q[1] - q[0]) % P; b = (p[1] + p[0]) * (q[1] + q[0]) % P; c = 2 * p[3] * q[3] * D % P; d = 2 * p[2] * q[2] % P
    e, f, g, h = b - a, d - c, d + c, b + a; return (e * f % P, g * h % P, f * g % P, e * h % P)
def mul(s, p):
    q = (0, 1, 1, 0)
    while s:
        if s & 1: q = add(q, p)
        p = add(p, p); s >>= 1
    return q
def point(b):
    y = int.from_bytes(b, 'little'); sign = y >> 255; y &= (1 << 255) - 1
    if y >= P: return None
    x2 = (y * y - 1) * pow(D * y * y + 1, P - 2, P) % P; x = pow(x2, (P + 3) // 8, P)
    if (x * x - x2) % P: x = x * I % P
    if (x * x - x2) % P or (not x and sign): return None
    if x & 1 != sign: x = P - x
    return (x, y, 1, x * y % P)
def genuine(sig, public, msg):
    A, R, s = point(public), point(sig[:32]), int.from_bytes(sig[32:], 'little')
    if A is None or R is None or s >= L: return False
    h = int.from_bytes(H(sig[:32] + public + msg, 64), 'little') % L; G = point((4 * pow(5, P - 2, P) % P).to_bytes(32, 'little'))
    a, b = mul(s, G), add(R, mul(h, A)); return not ((a[0] * b[2] - b[0] * a[2]) % P or (a[1] * b[2] - b[1] * a[2]) % P)
def main(a):
    if a[:1] == ['key'] and len(a) == 2:
        import monocypher
        if os.path.exists(a[1]): sys.exit('there is a key already: ' + a[1])
        seed = os.urandom(32); f = os.open(a[1], os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600); os.write(f, seed.hex().encode() + b'\n'); os.close(f); print(monocypher.compute_signing_public_key(seed).hex()); return
    if a[:1] == ['write'] and len(a) >= 6:
        import monocypher
        content, version, date, key, out = a[1:6]; notes = a[6:]; assert re.fullmatch(r'\d+\.\d+(\.\d+)?', version) and re.fullmatch(r'\d{4}-\d\d-\d\d', date), 'version or date'
        if len(notes) > 6 or any(len(t) > 44 or not t.isascii() or not t.isprintable() for t in notes): sys.exit('at most 6 notes of 44 plain letters')
        seed = bytes.fromhex(open(key).read().strip()); assert monocypher.compute_signing_public_key(seed).hex() == PUBLIC, "not the key that the games know"
        m = body(content, version, date, notes); open(out, 'wb').write(m + b'sign ' + monocypher.signature_sign(seed, m).hex().encode() + b'\n'); a = ['check', content, out, version]
    if a[:1] == ['check'] and len(a) in (3, 4):
        t = open(a[2], 'rb').read(); m = re.fullmatch(rb'(.*\n)sign ([0-9a-f]{128})\n', t, re.S)
        if not m or not genuine(bytes.fromhex(m[2].decode()), bytes.fromhex(PUBLIC), m[1]): sys.exit('the signature is not right')
        l = m[1].decode().splitlines(); version, date = l[1].split(' ', 1)[1], l[2].split(' ', 1)[1]; notes = [x[5:] for x in l if x.startswith('note ')]
        if len(a) == 4 and a[3] != version: sys.exit('the list is for version ' + version)
        if body(a[1], version, date, notes) != m[1]: sys.exit('the content file is not the one that was signed')
        print('genuine: version %s, %s, %d blocks' % (version, date, sum(x.startswith('block ') for x in l))); return
    sys.exit(__doc__)
main(sys.argv[1:])
