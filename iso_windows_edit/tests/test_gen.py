"""Üretim katmanı testleri: hosts / firewall / powershell / .reg."""
import pytest

from isowx.gen import hosts as gen_hosts
from isowx.gen import firewall as gen_firewall
from isowx.gen import powershell as gen_powershell
from isowx.apply import harden


FORBIDDEN = ("TODO", "XXX", "undefined", "NaN", "待补充", "____")


def _assert_clean(text):
    for token in FORBIDDEN:
        assert token not in text


def test_hosts_spy():
    text = gen_hosts.generate("spy")
    assert "0.0.0.0 " in text
    assert text.count("0.0.0.0 ") == 347
    _assert_clean(text)


def test_hosts_scopes_and_caution():
    plain = gen_hosts.generate("thirdparty")
    with_c = gen_hosts.generate("thirdparty", include_caution=True)
    assert with_c.count("0.0.0.0 ") > plain.count("0.0.0.0 ")
    # caution olmayan üretimde güvenli uçlardan biri var, riskli yok
    assert "telemetry.gfe.nvidia.com" in plain
    assert "update.googleapis.com" not in plain
    assert "update.googleapis.com" in with_c


def test_firewall_rules():
    text = gen_firewall.generate()
    assert "CompatTelRunner.exe" in text
    assert "New-NetFirewallRule" in text
    # edge varsayılan olarak YASAKLANMAMALI
    assert '-Program "%ProgramFiles(x86)%\\Microsoft\\Edge' not in text
    assert "IWX-Block-Domains" in text
    _assert_clean(text)


def test_apply_ps1_assembly():
    text = gen_powershell.generate("aggressive")
    assert "IWX-KillService" in text
    assert "Unregister-ScheduledTask" in text
    assert "hosts.iwx-backup" in text          # yedek alınıyor
    assert "#Requires -RunAsAdministrator" in text
    assert "AllowTelemetry" in text
    # maximum profili update kilidini içermeli
    assert "Windows Update tam kilidi" not in text  # aggressive'te olmamalı
    text_max = gen_powershell.generate("maximum")
    assert "Windows Update tam kilidi" in text_max
    _assert_clean(text)


def test_permanent_flag_changes_output():
    normal = gen_powershell.generate("aggressive", permanent=False)
    perm = gen_powershell.generate("aggressive", permanent=True)
    assert 'IWX-KillService "DiagTrack" $false' in normal
    assert 'IWX-KillService "DiagTrack" $true' in perm


def test_reg_file_format():
    text = harden.reg_file("safe")
    assert text.startswith("Windows Registry Editor Version 5.00")
    assert '"AllowTelemetry"=dword:00000000' in text
    # extreme tier safe profilinde OLMAMALI
    assert "EnableVirtualizationBasedSecurity" not in text
    text_max = harden.reg_file("maximum")
    assert "EnableVirtualizationBasedSecurity" in text_max
    _assert_clean(text)
