"""Commercial solving-service adapters — the universal fallback.

The corpus contains 20,254 repos in the paid-API families (2captcha,
anticaptcha, capmonster, rucaptcha, yescaptcha, capsolver, anticaptcha,
deathbycaptcha, solvecaptcha, nocaptchaai, ezcaptcha...). THANOS_FIX
unifies them behind one interface so every family has a last-resort path.
"""
from __future__ import annotations

import time
from typing import Dict, Optional

from ..common.logging import get_logger
from ..common.types import CaptchaError, CaptchaKind

log = get_logger("providers")

_POLL_INTERVAL = 5.0
_TIMEOUT = 180.0


class Provider:
    """Base class: submit a task, poll for the solution."""

    name = "base"
    submit_url = ""
    poll_url = ""
    balance_url = ""

    def __init__(self, api_key: str):
        self.api_key = api_key
        import requests  # type: ignore
        self.http = requests.Session()

    # -- helpers ---------------------------------------------------------
    def _post(self, url: str, payload: dict) -> dict:
        r = self.http.post(url, json=payload, timeout=30)
        r.raise_for_status()
        return r.json()

    def _get(self, url: str, params: dict) -> dict:
        r = self.http.get(url, params=params, timeout=30)
        r.raise_for_status()
        return r.json()

    # -- API -------------------------------------------------------------
    def submit(self, task: dict) -> str:
        raise NotImplementedError

    def poll(self, task_id: str) -> Optional[str]:
        raise NotImplementedError

    def solve(self, task: dict) -> str:
        task_id = self.submit(task)
        deadline = time.time() + _TIMEOUT
        while time.time() < deadline:
            answer = self.poll(task_id)
            if answer:
                return answer
            time.sleep(_POLL_INTERVAL)
        raise CaptchaError(f"{self.name}: timeout waiting for {task_id}")

    def balance(self) -> float:
        raise NotImplementedError


class TwoCaptcha(Provider):
    """2captcha.com — 816★ official client in corpus. In/out API."""

    name = "2captcha"
    submit_url = "https://api.2captcha.com/createTask"
    poll_url = "https://api.2captcha.com/getTaskResult"

    def submit(self, task: dict) -> str:
        data = self._post(self.submit_url, {
            "clientKey": self.api_key, "task": task})
        if data.get("errorId"):
            raise CaptchaError(f"2captcha: {data.get('errorDescription')}")
        return data["taskId"]

    def poll(self, task_id: str) -> Optional[str]:
        data = self._get(self.poll_url, {
            "clientKey": self.api_key, "taskId": task_id})
        if data.get("status") == "ready":
            return data["solution"].get("token") or \
                data["solution"].get("text") or \
                str(data["solution"])
        if data.get("errorId"):
            raise CaptchaError(f"2captcha: {data.get('errorDescription')}")
        return None


class AntiCaptcha(TwoCaptcha):
    name = "anticaptcha"
    submit_url = "https://api.anti-captcha.com/createTask"
    poll_url = "https://api.anti-captcha.com/getTaskResult"


class CapMonster(TwoCaptcha):
    name = "capmonster"
    submit_url = "https://api.capmonster.cloud/createTask"
    poll_url = "https://api.capmonster.cloud/getTaskResult"


class YesCaptcha(TwoCaptcha):
    name = "yescaptcha"
    submit_url = "https://api.yescaptcha.com/createTask"
    poll_url = "https://api.yescaptcha.com/getTaskResult"


# ===========================================================================
# v1.1 — providers from the gap analysis
# (capsolver: 85 repos, nopecha: 18, deathbycaptcha: 36, ezcaptcha: 13)
# ===========================================================================
class CapSolver(TwoCaptcha):
    """capsolver.com — same createTask/getTaskResult contract."""
    name = "capsolver"
    submit_url = "https://api.capsolver.com/createTask"
    poll_url = "https://api.capsolver.com/getTaskResult"


class EzCaptcha(TwoCaptcha):
    name = "ezcaptcha"
    submit_url = "https://api.ez-captcha.com/createTask"
    poll_url = "https://api.ez-captcha.com/getTaskResult"


class NopeCHA(Provider):
    """nopecha.com — key-based synchronous API (no task polling)."""

    name = "nopecha"
    submit_url = "https://api.nopecha.com/token/"
    ocr_url = "https://api.nopecha.com/ocr/"

    def submit(self, task: dict) -> str:
        payload = {"key": self.api_key, "type": task.get("nopecha_type", "textcaptcha")}
        payload.update(task.get("nopecha_params", {}))
        data = self._post(self.ocr_url, payload)
        if not data.get("data"):
            raise CaptchaError(f"nopecha: {data}")
        return data["data"]

    def poll(self, task_id: str) -> Optional[str]:
        data = self._get(self.ocr_url, {"key": self.api_key, "id": task_id})
        return data.get("data") or None


class DeathByCaptcha(Provider):
    """deathbycaptcha.com — legacy HTTP in/out API."""

    name = "deathbycaptcha"
    submit_url = "http://api.dbcapi.me/api/captcha"
    poll_url = "http://api.dbcapi.me/api/captcha"

    def submit(self, task: dict) -> str:
        import base64 as _b64
        payload = {
            "username": self.api_key.split(":")[0] if ":" in self.api_key else "",
            "password": self.api_key.split(":")[1] if ":" in self.api_key else "",
            "type": 2,                       # image
            "captchafile": _b64.b64encode(task.get("image_bytes", b"")).decode(),
        }
        data = self._post(self.submit_url, payload)
        if not data.get("captcha"):
            raise CaptchaError(f"dbc: {data}")
        return str(data["captcha"])

    def poll(self, task_id: str) -> Optional[str]:
        data = self._get(self.poll_url, {"captcha": task_id})
        if data.get("text") is not None:
            return data["text"]
        if data.get("is_correct") == 0:
            raise CaptchaError("dbc: rejected")
        return None


# task builders -----------------------------------------------------------
def task_recaptcha_v2(sitekey: str, url: str) -> dict:
    return {"type": "NoCaptchaTaskProxyless", "websiteURL": url,
            "websiteKey": sitekey}


def task_recaptcha_v3(sitekey: str, url: str, action: str = "verify",
                      min_score: float = 0.7) -> dict:
    return {"type": "RecaptchaV3TaskProxyless", "websiteURL": url,
            "websiteKey": sitekey, "pageAction": action,
            "minScore": min_score}


def task_hcaptcha(sitekey: str, url: str) -> dict:
    return {"type": "HCaptchaTaskProxyless", "websiteURL": url,
            "websiteKey": sitekey}


def task_turnstile(sitekey: str, url: str) -> dict:
    return {"type": "TurnstileTaskProxyless", "websiteURL": url,
            "websiteKey": sitekey}


def task_funcaptcha(public_key: str, url: str,
                    service_url: str = "https://client-api.arkoselabs.com") -> dict:
    return {"type": "FunCaptchaTaskProxyless", "websiteURL": url,
            "websitePublicKey": public_key, "funcaptchaApiJSSubdomain": service_url}


def task_image_text(body_b64: str, numeric: int = 0) -> dict:
    return {"type": "ImageToTextTask", "body": body_b64, "numeric": numeric}


_REGISTRY = {p.name: p for p in (TwoCaptcha, AntiCaptcha, CapMonster, YesCaptcha, CapSolver, EzCaptcha, NopeCHA, DeathByCaptcha)}


def get_provider(name: str, api_key: str) -> Provider:
    if name not in _REGISTRY:
        raise CaptchaError(f"unknown provider {name!r}; have {list(_REGISTRY)}")
    return _REGISTRY[name](api_key)
