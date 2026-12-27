#!/usr/bin/env python3
"""Developer unlock: a signed file that lifts every profile rank lock.

    python3 tools/devunlock.py keygen <private key file>
    python3 tools/devunlock.py sign <private key file> <name> <devunlock.txt>
    python3 tools/devunlock.py check <devunlock.txt> [public key hex]

The client reads devunlock.txt from the game folder (baseq3r) at start-up and
checks its Ed25519 signature against the public key in
engine/code/client/cl_devunlock.c. Only then the read-only cvar cl_devUnlock
holds the name, and the UI treats the profile as having every rank. The code
holds the public key only: without the private key nobody can sign a file.

keygen prints the public key for cl_devunlock.c. Keep the private key out of
the repository and out of the game folder you ship.

Needs: pip install cryptography (or PyNaCl)
"""
import os
import re
import sys

MESSAGE = b'Q3Rally developer unlock v1: '
NAME = re.compile(r'^[A-Za-z0-9 _.-]{1,32}$')
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')


def _key(seed):
    try:
        from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey
        key = Ed25519PrivateKey.from_private_bytes(seed)
        from cryptography.hazmat.primitives import serialization
        public = key.public_key().public_bytes(serialization.Encoding.Raw, serialization.PublicFormat.Raw)
        return (lambda m: key.sign(m)), public
    except ImportError:
        from nacl.signing import SigningKey
        key = SigningKey(seed)
        return (lambda m: key.sign(m).signature), key.verify_key.encode()


def _verify(public, signature, message):
    try:
        from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PublicKey
        from cryptography.exceptions import InvalidSignature
        try:
            Ed25519PublicKey.from_public_bytes(public).verify(signature, message)
            return True
        except InvalidSignature:
            return False
    except ImportError:
        from nacl.signing import VerifyKey
        from nacl.exceptions import BadSignatureError
        try:
            VerifyKey(public).verify(message, signature)
            return True
        except BadSignatureError:
            return False


def read_private(path):
    seed = bytes.fromhex(open(path).read().split()[0])
    assert len(seed) == 32, 'not a private key file'
    return seed


def read_unlock(path):
    lines = [l.strip() for l in open(path, encoding='utf-8') if l.strip() and not l.startswith('//')]
    return lines[0], bytes.fromhex(lines[1])


def code_public_key():
    src = open(os.path.join(ROOT, 'engine', 'code', 'client', 'cl_devunlock.c')).read()
    m = re.search(r'devUnlockKey\[32\] = \{([^}]*)\}', src)
    return bytes(int(x, 16) for x in re.findall(r'0x([0-9a-fA-F]{2})', m.group(1)))


def main():
    if len(sys.argv) >= 3 and sys.argv[1] == 'keygen':
        if os.path.exists(sys.argv[2]):
            sys.exit('%s exists: not overwriting a key' % sys.argv[2])
        seed = os.urandom(32)
        with open(sys.argv[2], 'w') as f:
            f.write(seed.hex() + '\n')
        print(_key(seed)[1].hex())
    elif len(sys.argv) == 5 and sys.argv[1] == 'sign':
        name = sys.argv[3]
        if not NAME.match(name):
            sys.exit('name: 1 to 32 letters, digits, space, _ . -')
        sign, public = _key(read_private(sys.argv[2]))
        with open(sys.argv[4], 'w', encoding='utf-8') as f:
            f.write('// Q3Rally developer unlock. Keep this file to yourself.\n%s\n%s\n'
                    % (name, sign(MESSAGE + name.encode()).hex()))
        print('signed for %s, public key %s' % (name, public.hex()))
    elif len(sys.argv) in (3, 4) and sys.argv[1] == 'check':
        public = bytes.fromhex(sys.argv[3]) if len(sys.argv) == 4 else code_public_key()
        name, signature = read_unlock(sys.argv[2])
        ok = _verify(public, signature, MESSAGE + name.encode())
        print('valid for %s' % name if ok else 'NOT valid')
        sys.exit(0 if ok else 1)
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
