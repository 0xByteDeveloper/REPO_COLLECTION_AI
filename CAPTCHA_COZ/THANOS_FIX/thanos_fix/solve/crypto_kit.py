"""Cryptographic helpers for challenge payloads (v1.1 gap analysis).

Corpus lineage:
  * rsa_encrypt (37 repos) — Arkose Labs encrypts its BDA blob with a
    hardcoded RSA public key (2048-bit, PKCS1 v1.5) before base64.
  * rc4 (30 repos) — several DataDome / gee-test variants XOR-stream
    their payload with RC4 keystream.
  * jwt_decode (19 repos) — challenge tokens sometimes carry state in a
    JWT; inspecting claims (exp, challenge type) guides the flow.
  * msgpack (12 repos) / protobuf_encode (21 repos) — binary payload
    encodings used by px (protobuf) and arkose (msgpack-ish) payloads.
"""
from __future__ import annotations

import base64
import binascii
import json
from typing import Any, Dict, Optional

from ..common.types import CaptchaError


# --------------------------------------------------------------------------
# RSA (arkose BDA lineage)
# --------------------------------------------------------------------------
def rsa_encrypt_pkcs1(public_key_pem: str, plaintext: bytes) -> bytes:
    """RSA PKCS1 v1.5 encrypt with a PEM public key (arkose blob flow)."""
    try:
        from cryptography.hazmat.primitives import hashes, serialization
        from cryptography.hazmat.primitives.asymmetric import padding
    except ImportError as exc:
        raise CaptchaError("pip install cryptography") from exc
    key = serialization.load_pem_public_key(public_key_pem.encode())
    return key.encrypt(plaintext, padding.PKCS1v15())


def rsa_encrypt_b64(public_key_pem: str, plaintext: bytes) -> str:
    """Encrypt then base64 (the wire form arkose expects)."""
    return base64.b64encode(rsa_encrypt_pkcs1(public_key_pem, plaintext)).decode()


# --------------------------------------------------------------------------
# RC4 (datadome/geetest variant payloads)
# --------------------------------------------------------------------------
def rc4_crypt(key: bytes, data: bytes) -> bytes:
    """Pure-python RC4 (ARC4) stream cipher."""
    S = list(range(256))
    j = 0
    for i in range(256):
        j = (j + S[i] + key[i % len(key)]) % 256
        S[i], S[j] = S[j], S[i]
    out = bytearray()
    i = j = 0
    for byte in data:
        i = (i + 1) % 256
        j = (j + S[i]) % 256
        S[i], S[j] = S[j], S[i]
        out.append(byte ^ S[(S[i] + S[j]) % 256])
    return bytes(out)


def rc4_decrypt_b64(key: str, payload_b64: str) -> bytes:
    raw = base64.b64decode(payload_b64)
    return rc4_crypt(key.encode(), raw)


# --------------------------------------------------------------------------
# JWT (challenge token inspection)
# --------------------------------------------------------------------------
def jwt_decode_unverified(token: str) -> Dict[str, Any]:
    """Decode a JWT's payload WITHOUT verifying the signature (inspection
    only — never trust these claims for auth decisions)."""
    parts = token.split(".")
    if len(parts) < 2:
        raise CaptchaError("not a JWT")
    pad = "=" * (-len(parts[1]) % 4)
    try:
        payload = base64.urlsafe_b64decode(parts[1] + pad)
        return json.loads(payload)
    except (binascii.Error, json.JSONDecodeError) as exc:
        raise CaptchaError(f"bad JWT payload: {exc}") from exc


# --------------------------------------------------------------------------
# msgpack (arkose-ish binary payloads)
# --------------------------------------------------------------------------
def msgpack_encode(obj: Any) -> bytes:
    try:
        import msgpack  # type: ignore
        return msgpack.packb(obj, use_bin_type=True)
    except ImportError as exc:
        raise CaptchaError("pip install msgpack") from exc


def msgpack_decode(data: bytes) -> Any:
    try:
        import msgpack  # type: ignore
        return msgpack.unpackb(data, raw=False)
    except ImportError as exc:
        raise CaptchaError("pip install msgpack") from exc


# --------------------------------------------------------------------------
# protobuf (px payload lineage) — minimal hand-rolled varint encoder so we
# do not need a .proto schema for the flat string/int maps px uses
# --------------------------------------------------------------------------
def _pb_varint(value: int) -> bytes:
    out = bytearray()
    while True:
        byte = value & 0x7F
        value >>= 7
        if value:
            out.append(byte | 0x80)
        else:
            out.append(byte)
            return bytes(out)


def pb_encode_fields(fields: Dict[int, Any]) -> bytes:
    """Encode {field_number: value} as protobuf wire format.

    Values: str -> length-delimited (wire 2); int -> varint (wire 0).
    Mirrors the flat key/value payloads px sends as its sensor_data.
    """
    out = bytearray()
    for num in sorted(fields):
        val = fields[num]
        if isinstance(val, str):
            payload = val.encode()
            out += _pb_varint((num << 3) | 2)
            out += _pb_varint(len(payload))
            out += payload
        elif isinstance(val, bool):
            out += _pb_varint((num << 3) | 0)
            out += _pb_varint(1 if val else 0)
        elif isinstance(val, int):
            out += _pb_varint((num << 3) | 0)
            out += _pb_varint(val)
        else:
            raise CaptchaError(f"pb field {num}: unsupported type {type(val)}")
    return bytes(out)


def pb_decode_fields(data: bytes) -> Dict[int, Any]:
    """Best-effort decode of flat protobuf wire format -> {field: value}."""
    fields: Dict[int, Any] = {}
    i = 0
    while i < len(data):
        key = 0
        shift = 0
        while True:
            b = data[i]; i += 1
            key |= (b & 0x7F) << shift
            shift += 7
            if not b & 0x80:
                break
        num, wire = key >> 3, key & 7
        if wire == 0:
            val = 0; shift = 0
            while True:
                b = data[i]; i += 1
                val |= (b & 0x7F) << shift
                shift += 7
                if not b & 0x80:
                    break
            fields[num] = val
        elif wire == 2:
            ln = 0; shift = 0
            while True:
                b = data[i]; i += 1
                ln |= (b & 0x7F) << shift
                shift += 7
                if not b & 0x80:
                    break
            fields[num] = data[i:i + ln]
            i += ln
        elif wire == 5:
            fields[num] = int.from_bytes(data[i:i + 4], "little"); i += 4
        elif wire == 1:
            fields[num] = int.from_bytes(data[i:i + 8], "little"); i += 8
        else:
            raise CaptchaError(f"pb wire type {wire} unsupported")
    return fields
