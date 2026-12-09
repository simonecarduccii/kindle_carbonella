"""Smoke integration for the Carbonella backend using an isolated fake backup."""
import http.client
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import threading
import time
import unittest


ROOT = Path(__file__).resolve().parents[1]


class TestIntegrazione(unittest.TestCase):
    def test_api_con_backup_finto(self):
        with tempfile.TemporaryDirectory() as tmp:
            base = Path(tmp)
            backup = base / "backup"
            dati_backup = backup / "carbonella-20261209-1200" / "carbonella" / "dati"
            dati_backup.mkdir(parents=True)
            (dati_backup / "libreria.tsv").write_text(
                "/mnt/us/documents/Finta/libro.epub\t1\t1\tTitolo Finto\tAutore Finto\t0\tEditore Finto\t120\n", encoding="utf-8")
            (dati_backup / "posizioni.tsv").write_text(
                "/mnt/us/documents/Finta/libro.epub\t1\t1\t42\t1796760600\t120\n", encoding="utf-8")
            (dati_backup / "storico.tsv").write_text(
                "Libro Letto Finto\tAutore Finto\tEditore Finto\t2026-01-02\t100\t\t\n", encoding="utf-8")
            (dati_backup / "voti.tsv").write_text("", encoding="utf-8")
            (dati_backup / "letture.tsv").write_text("", encoding="utf-8")
            libri = base / "libri"
            libri.mkdir()
            (libri / "Nuovo Finto.epub").write_bytes(b"finto")

            port = 18770 + os.getpid() % 10000
            env = os.environ.copy()
            env.update(CARBONELLA_PORT=str(port), CARBONELLA_DATI=str(base / "dati"),
                       CARBONELLA_BACKUP=str(backup), CARBONELLA_LIBRI=str(libri),
                       CARBONELLA_STATIC=str(ROOT / "static"))
            proc = subprocess.Popen([sys.executable, str(ROOT / "server.py")], cwd=ROOT, env=env,
                                    stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            try:
                for _ in range(100):
                    if proc.poll() is not None:
                        self.fail("server.py è terminato prima di avviare il server")
                    try:
                        conn = http.client.HTTPConnection("127.0.0.1", port, timeout=1)
                        conn.request("GET", "/api/stato")
                        response = conn.getresponse()
                        response.read()
                        conn.close()
                        break
                    except OSError:
                        time.sleep(0.05)
                else:
                    self.fail("server.py non ha avviato il server")

                for endpoint in ("stato", "libreria", "letti", "nuovi"):
                    with self.subTest(endpoint=endpoint):
                        conn = http.client.HTTPConnection("127.0.0.1", port, timeout=2)
                        conn.request("GET", "/api/" + endpoint)
                        response = conn.getresponse()
                        payload = json.loads(response.read())
                        conn.close()
                        self.assertEqual(response.status, 200)
                        if endpoint == "stato":
                            self.assertEqual(payload["dati"]["fonte"], "backup")
                            self.assertFalse(payload["kindle"]["raggiungibile"])
                        elif endpoint == "libreria":
                            self.assertEqual(payload["libri"][0]["titolo"], "Titolo Finto")
                        elif endpoint == "letti":
                            self.assertEqual(payload["libri"][0]["titolo"], "Libro Letto Finto")
                        else:
                            self.assertEqual(payload["file"][0]["nome"], "Nuovo Finto.epub")
            finally:
                proc.terminate()
                proc.wait(timeout=5)


if __name__ == "__main__":
    unittest.main()
