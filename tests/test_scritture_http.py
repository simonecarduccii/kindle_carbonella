"""Contratti HTTP per le rotte di scrittura, con archivio isolato."""

import importlib
import os
import shutil
import socket
import subprocess
import sys
import time
from pathlib import Path

import pytest
import requests

ROOT = Path(__file__).resolve().parents[1]


@pytest.fixture
def server(tmp_path):
    """Avvia il server contro dati finti, senza contattare dispositivi esterni."""
    fake_data = tmp_path / "dati"
    shutil.copytree(ROOT / "dati", fake_data)
    env = os.environ.copy()
    env.update({"CARBONELLA_SCRITTURE": "1", "CARBONELLA_DATA_DIR": str(fake_data)})
    with socket.socket() as sock:
        sock.bind(("127.0.0.1", 0))
        port = sock.getsockname()[1]
    proc = subprocess.Popen(
        [sys.executable, str(ROOT / "server.py"), "--host", "127.0.0.1", "--port", str(port)],
        cwd=ROOT, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
    )
    base = f"http://127.0.0.1:{port}"
    try:
        for _ in range(50):
            if proc.poll() is not None:
                pytest.fail("server terminato durante l'avvio")
            try:
                requests.get(base, timeout=0.2)
                break
            except requests.RequestException:
                time.sleep(0.1)
        yield base, fake_data
    finally:
        proc.terminate()
        proc.wait(timeout=5)


# Nomi e payload rappresentano le tre operazioni pubbliche attese.
ROUTES = [
    ("/api/stelle", {"asin": "B000000001", "stelle": 5}),
    ("/api/raccolte", {"asin": "B000000001", "raccolta": "Da leggere"}),
    ("/api/in-evidenza", {"asin": "B000000001", "in_evidenza": True}),
]


@pytest.mark.parametrize("route,payload", ROUTES)
def test_post_senza_token_403(server, route, payload):
    base, _ = server
    assert requests.post(base + route, json=payload).status_code == 403


@pytest.mark.parametrize("route,payload", ROUTES)
def test_get_su_rotta_scrittura_405(server, route, payload):
    base, _ = server
    assert requests.get(base + route).status_code == 405


def test_scrittura_token_tsv_compatibile_parser(server):
    base, data = server
    response = requests.post(base + ROUTES[0][0], json=ROUTES[0][1], headers={"X-Carbonella-Token": "test-token"})
    assert response.status_code in (200, 201, 204)
    tsv = next(data.rglob("*.tsv"))
    parser = importlib.import_module("src.library")
    assert parser.parse_tsv(tsv.read_text(encoding="utf-8"))


def test_scrittura_crea_backup_datato_prima(server):
    base, data = server
    requests.post(base + ROUTES[0][0], json=ROUTES[0][1], headers={"X-Carbonella-Token": "test-token"})
    backups = [p for p in data.rglob("*") if p.is_file() and "backup" in p.name.lower()]
    assert backups and any(time.strftime("%Y%m%d") in p.name for p in backups)


@pytest.mark.parametrize("route,payload", ROUTES)
def test_post_disabilitato_senza_flag(tmp_path, route, payload):
    env = os.environ.copy()
    env.pop("CARBONELLA_SCRITTURE", None)
    env["CARBONELLA_DATA_DIR"] = str(tmp_path)
    with socket.socket() as sock:
        sock.bind(("127.0.0.1", 0))
        port = sock.getsockname()[1]
    proc = subprocess.Popen([sys.executable, str(ROOT / "server.py"), "--host", "127.0.0.1", "--port", str(port)], cwd=ROOT, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        base = f"http://127.0.0.1:{port}"
        for _ in range(50):
            try:
                requests.get(base, timeout=0.2)
                break
            except requests.RequestException:
                time.sleep(0.1)
        assert requests.post(base + route, json=payload, headers={"X-Carbonella-Token": "test-token"}).status_code == 405
    finally:
        proc.terminate()
        proc.wait(timeout=5)
