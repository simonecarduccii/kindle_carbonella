"""Contratti HTTP per le rotte di scrittura, con archivio isolato."""

import http.client
import csv
import os
import socket
import subprocess
import sys
import tempfile
import time
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
ROUTES = [
    ("/api/stelle", {"asin": "B000000001", "stelle": 5}),
    ("/api/raccolte", {"asin": "B000000001", "raccolta": "Da leggere"}),
    ("/api/in-evidenza", {"asin": "B000000001", "in_evidenza": True}),
]


def _request(base, method, route="/", payload=None, headers=None):
    from urllib.parse import urlsplit

    parsed = urlsplit(base)
    conn = http.client.HTTPConnection(parsed.hostname, parsed.port, timeout=2)
    body = None if payload is None else __import__("json").dumps(payload)
    request_headers = dict(headers or {})
    if body is not None:
        request_headers["Content-Type"] = "application/json"
    conn.request(method, route, body=body, headers=request_headers)
    response = conn.getresponse()
    status = response.status
    response.read()
    conn.close()
    return status


class TestScrittureHTTP(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.data = Path(self.temp.name) / "dati"
        self.data.mkdir()
        (self.data / "libreria.tsv").write_text("asin\ttitolo\nB000000001\tLibro di prova\n", encoding="utf-8")
        (self.data / "posizioni.tsv").write_text("asin\tposizione\nB000000001\t1\n", encoding="utf-8")
        (self.data / "voti.tsv").write_text("asin\tstelle\nB000000001\t4\n", encoding="utf-8")
        (self.data / "storico.tsv").write_text("asin\tdata\nB000000001\t2026-01-01\n", encoding="utf-8")
        env = os.environ.copy()
        with socket.socket() as sock:
            sock.bind(("127.0.0.1", 0))
            port = sock.getsockname()[1]
        env.update({
            "CARBONELLA_PORT": str(port),
            "CARBONELLA_SCRITTURE": "1",
            "CARBONELLA_TOKEN": "test-token",
            "CARBONELLA_DATI": str(self.data),
            "CARBONELLA_BACKUP": str(self.data / "backup"),
            "CARBONELLA_LIBRI": str(self.data / "libri"),
            "CARBONELLA_STATIC": str(ROOT / "static"),
        })
        self.base, self.proc = self._start_server(env)
        self.addCleanup(self._stop_server, self.proc)

    def _start_server(self, env):
        port = int(env["CARBONELLA_PORT"])
        proc = subprocess.Popen([sys.executable, str(ROOT / "server.py")], cwd=ROOT, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        base = f"http://127.0.0.1:{port}"
        for _ in range(50):
            if proc.poll() is not None:
                self.fail("server terminato durante l'avvio")
            try:
                _request(base, "GET")
                break
            except (OSError, http.client.HTTPException):
                time.sleep(0.1)
        return base, proc

    @staticmethod
    def _stop_server(proc):
        proc.terminate()
        proc.wait(timeout=5)

    def test_post_senza_token_403(self):
        for route, payload in ROUTES:
            with self.subTest(route=route):
                self.assertEqual(_request(self.base, "POST", route, payload), 403)

    def test_get_su_rotta_scrittura_405(self):
        for route, payload in ROUTES:
            with self.subTest(route=route):
                self.assertEqual(_request(self.base, "GET", route), 405)

    def test_scrittura_token_tsv_compatibile_parser(self):
        status = _request(self.base, "POST", ROUTES[0][0], ROUTES[0][1], {"X-Carbonella-Token": "test-token"})
        self.assertIn(status, (200, 201, 204))
        with (self.data / "voti.tsv").open(encoding="utf-8", newline="") as stream:
            rows = list(csv.reader(stream, delimiter="\t"))
        self.assertTrue(rows)
        self.assertTrue(all(row for row in rows))
        self.assertTrue(all(len(row) == len(rows[0]) for row in rows))

    def test_scrittura_crea_backup_datato_prima(self):
        _request(self.base, "POST", ROUTES[0][0], ROUTES[0][1], {"X-Carbonella-Token": "test-token"})
        backups = list((self.data / "backup").glob(time.strftime("%Y%m%d") + "*"))
        self.assertTrue(backups)
        self.assertTrue(any(p.is_dir() and (p / "voti.tsv").read_text(encoding="utf-8") == "asin\tstelle\nB000000001\t4\n" for p in backups))

    def test_post_disabilitato_senza_flag(self):
        with tempfile.TemporaryDirectory() as directory:
            env = os.environ.copy()
            with socket.socket() as sock:
                sock.bind(("127.0.0.1", 0))
                port = sock.getsockname()[1]
            env["CARBONELLA_PORT"] = str(port)
            data = Path(directory) / "dati"
            data.mkdir()
            env["CARBONELLA_DATI"] = str(data)
            env["CARBONELLA_BACKUP"] = str(data / "backup")
            env.pop("CARBONELLA_SCRITTURE", None)
            base, proc = self._start_server(env)
            self.addCleanup(self._stop_server, proc)
            for route, payload in ROUTES:
                with self.subTest(route=route):
                    self.assertEqual(_request(base, "POST", route, payload, {"X-Carbonella-Token": "test-token"}), 405)


if __name__ == "__main__":
    unittest.main()
