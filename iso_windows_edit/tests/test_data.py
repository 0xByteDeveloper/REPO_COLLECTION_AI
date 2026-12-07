"""Veri tabanı bütünlüğü testleri."""
import pytest

from isowx import data


def test_selfcheck_clean():
    assert data.selfcheck() == []


def test_wsb_counts():
    assert len(data.domains("spy")) == 347
    assert len(data.domains("extra")) == 399
    assert len(data.domains("update")) == 538


def test_no_list_internal_duplicates():
    for lid in ("spy", "extra", "update"):
        lst = data.domains(lid)
        assert len(lst) == len(set(lst)), lid


def test_registry_matrix_shape():
    entries = data.registry()
    assert len(entries) >= 90
    for e in entries:
        assert e["hive"] in ("HKLM", "HKCU")
        assert e["tier"] in data.TIERS
        assert e["type"] == "DWORD"
        assert isinstance(e["value"], int)
        assert e["offline"]["hive_file"] in ("SOFTWARE", "SYSTEM", "NTUSER.DAT")


def test_protected_appx_never_removable():
    protected = set(data._load("appx")["protected"])
    names = {e["name"] for e in data.appx()}
    assert protected & names == set()


def test_profiles_monotonic():
    assert data.PROFILES["safe"] < data.PROFILES["aggressive"]
    assert data.PROFILES["aggressive"] < data.PROFILES["maximum"]


def test_fingerprints_have_markers():
    for fp in data.fingerprints():
        assert fp["markers"], fp["distro"]
        assert isinstance(fp["open_source"], bool)
