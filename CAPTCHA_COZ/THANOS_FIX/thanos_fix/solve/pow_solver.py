"""Proof-of-Work solvers: AWS WAF challenge, generic hashcash, ALTCHA.

AWS WAF (xKiian/awswaf, 380 stars — full reverse in Python+Go):
  * sha256 PoW: find nonce so sha256(input + checksum + nonce) has
    `difficulty` leading zero bits (HashPoW in pow.go).
  * scrypt variant: ComputeScryptNonce with memory cost.
  * the challenge token is then AES-GCM encrypted with the well-known
    key and sent back as `challenge_ans`.

ALTCHA (altcha.org): hashcash over salt+algorithm+maxnumber: find
number so hash(salt + number) starts with the given prefix zeros.
"""
from __future__ import annotations

import base64
import hashlib
import hmac
import json
import math
import os
from typing import Optional, Tuple

from ..common.logging import get_logger
from ..common.types import CaptchaError

log = get_logger("pow")


def _leading_zero_bits(digest: bytes) -> int:
    count = 0
    for byte in digest:
        if byte == 0:
            count += 8
        else:
            count += 8 - byte.bit_length()
            break
    return count


def solve_sha256_pow(challenge_input: str, checksum: str,
                     difficulty: int, max_nonce: int = 20_000_000) -> str:
    """AWS WAF HashPoW — nonce whose sha256(challenge+checksum+nonce)
    has `difficulty` leading zero bits."""
    combined = (challenge_input + checksum).encode()
    for nonce in range(max_nonce):
        digest = hashlib.sha256(combined + str(nonce).encode()).digest()
        if _leading_zero_bits(digest) >= difficulty:
            return str(nonce)
    raise CaptchaError(f"sha256 PoW: no nonce under {max_nonce}")


def solve_scrypt_pow(input_str: str, salt: str, memory_cost: int = 8192) -> str:
    """AWS WAF scrypt variant — single-shot hash (Go parity: N,8,1,16)."""
    try:
        import scrypt  # type: ignore
    except ImportError:
        try:
            from cryptography.hazmat.primitives.kdfs.scrypt import Scrypt  # type: ignore
            import os as _os
            kdf = Scrypt(salt=salt.encode(), length=16, n=memory_cost, r=8, p=1,
                         backend=None) if False else Scrypt(
                         salt=salt.encode(), length=16, n=memory_cost, r=8, p=1)
            return kdf.derive(input_str.encode()).hex()
        except Exception as exc:
            raise CaptchaError(f"scrypt unavailable: {exc}") from exc
    return scrypt.hash(input_str.encode(), salt.encode(),
                       N=memory_cost, buflen=16).hex()


def solve_aws_waf(challenge_js_output: dict) -> dict:
    """Given the AWS WAF challenge object (from the token endpoint),
    produce the answer payload. Mirrors xKiian/awswaf python/awswaf/aws.py."""
    ctype = challenge_js_output.get("challenge_type", "")
    if ctype.startswith("proof"):
        # {"challenge_type":"proof_of_work_…","challenge_input":"…",
        #  "checksum":"…","difficulty":"17","version":…}
        inp = challenge_js_output.get("challenge_input", "")
        cks = challenge_js_output.get("checksum", "")
        diff = int(challenge_js_output.get("difficulty", "17"))
        if "scrypt" in ctype:
            nonce = solve_scrypt_pow(inp, cks)
        else:
            nonce = solve_sha256_pow(inp, cks, diff)
        return {"challenge_ans": json.dumps({
            "type": ctype, "nonce": nonce, "input": inp, "checksum": cks,
            "difficulty": str(diff),
        })}
    raise CaptchaError(f"unsupported aws waf challenge type: {ctype!r}")


def solve_hashcash(salt: str, challenge: str = "", algorithm: str = "SHA-256",
                   maxnumber: int = 1_000_000) -> Tuple[int, str]:
    """ALTCHA v1 (altcha-lib-py parity): find n in [0, maxnumber] so that
    hash(salt + str(n)) == challenge (exact hex match).

    Returns (number, hexdigest). When `challenge` is empty, falls back to
    the hashcash leading-zeros form (5 zero hex chars).
    """
    algo = algorithm.upper().replace("-", "").lower()
    h = hashlib.new(algo)
    for n in range(maxnumber + 1):
        h2 = h.copy()
        h2.update(f"{salt}{n}".encode())
        digest = h2.hexdigest()
        if challenge:
            if digest == challenge:
                return n, digest
        elif digest.startswith("00000"):
            return n, digest
    raise CaptchaError("hashcash: exhausted maxnumber")


def solve_altcha_challenge(challenge_b64: str) -> dict:
    """Full ALTCHA solve: decode challenge, hashcash, sign payload."""
    try:
        payload = json.loads(base64.b64decode(challenge_b64).decode())
    except Exception as exc:
        raise CaptchaError(f"bad altcha challenge: {exc}") from exc
    # payload may use camelCase (widget) or snake_case (lib)
    salt = payload.get("salt", "")
    algorithm = payload.get("algorithm", "SHA-256")
    maxnumber = int(payload.get("maxNumber", payload.get("maxnumber", 1_000_000)))
    target = payload.get("challenge", "")
    number, digest = solve_hashcash(salt, target, algorithm, maxnumber)
    return {
        "algorithm": algorithm,
        "challenge": target,
        "salt": salt,
        "signature": payload.get("signature", ""),
        "number": number,
    }
