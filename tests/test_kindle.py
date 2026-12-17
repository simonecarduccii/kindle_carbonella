"""Stato del Kindle e Backup ora, con ping e SSH FINTI: nessun comando raggiunge il Kindle."""
import http.client
import io
import json
import os
import subprocess
import sys
import tempfile
import threading
import time
import unittest
from datetime import datetime
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import server  # noqa: E402
from strumenti import kindle  # noqa: E402

POPEN_VERO = subprocess.Popen  # i mock sostituiscono subprocess.run e subprocess.Popen
RUN_VERO = subprocess.run

DF_KINDLE = (
    "Filesystem           1K-blocks      Used Available Use% Mounted on\n"
    "/dev/loop/0            3022848   1210000   1812848  40% /mnt/us\n"
)
DF_A_CAPO = (
    "Filesystem           1K-blocks      Used Available Use% Mounted on\n"
    "/dev/un-nome-molto-lungo-del-filesystem\n"
    "                       3022848   1210000   1000  40% /mnt/us\n"
)


def esito(codice=0, stdout=""):
    return subprocess.CompletedProcess(args=[], returncode=codice, stdout=stdout, stderr="")


class FintoRun:
    """Sostituisce subprocess.run: registra i comandi e risponde a ping e df."""

    def __init__(self, ping_ok=True, df=DF_KINDLE):
        self.ping_ok, self.df, self.comandi = ping_ok, df, []

    def __call__(self, cmd, **kw):
        self.comandi.append(list(cmd))
        if cmd[0] == "ping":
            return esito(0 if self.ping_ok else 2)
        if cmd[0] == "ssh":
            return esito(0, self.df)
        raise AssertionError(f"comando inatteso: {cmd}")


class Interpreti(unittest.TestCase):
    def test_df(self):
        self.assertEqual(kindle.interpreta_df(DF_KINDLE), 1812848 * 1024)
        self.assertEqual(kindle.interpreta_df(DF_A_CAPO), 1000 * 1024)
        self.assertIsNone(kindle.interpreta_df("rotto"))

    def test_ping_come_apri_pannello(self):
        finto = FintoRun()
        with mock.patch.object(kindle.subprocess, "run", finto):
            self.assertTrue(kindle.kindle_collegato())
        self.assertEqual(finto.comandi, [["ping", "-c", "1", "-t", "3", "192.168.15.244"]])

    def test_ping_fallito(self):
        with mock.patch.object(kindle.subprocess, "run", FintoRun(ping_ok=False)):
            self.assertFalse(kindle.kindle_collegato())

    def test_ultimo_backup_dalle_cartelle(self):
        with tempfile.TemporaryDirectory() as d:
            b = Path(d)
            (b / "carbonella-20261101-0900" / "carbonella").mkdir(parents=True)
            (b / "carbonella-20261205-1830" / "carbonella").mkdir(parents=True)
            (b / "carbonella-20261209-1000").mkdir()  # senza carbonella/: non conta
            (b / ".in-corso-carbonella-20261210-1000" / "carbonella").mkdir(parents=True)
            (b / "sistema-20261210-1100" / "carbonella").mkdir(parents=True)
            self.assertEqual(kindle.ultimo_backup_kindle(b), datetime(2026, 12, 5, 18, 30))
            self.assertIsNone(kindle.ultimo_backup_kindle(b / "manca"))


class Base(unittest.TestCase):
    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self._tmp.cleanup)
        t = Path(self._tmp.name)
        self.cfg = server.Config(dati=t / "dati", backup=t / "backup", libri=t / "libri", static=t / "static")
        self.srv = server.crea_server(self.cfg, 0)
        self.porta = self.srv.server_address[1]
        threading.Thread(target=self.srv.serve_forever, daemon=True).start()
        self.addCleanup(self.srv.server_close)
        self.addCleanup(self.srv.shutdown)
        self.finto = FintoRun()
        p = mock.patch.object(kindle.subprocess, "run", self.finto)
        p.start()
        self.addCleanup(p.stop)
        e = mock.patch.dict(os.environ, {"CARBONELLA_SCRITTURE": "1", "CARBONELLA_TOKEN": "token-finto"})
        e.start()
        self.addCleanup(e.stop)

    def req(self, path, metodo="GET", token=None):
        c = http.client.HTTPConnection("127.0.0.1", self.porta, timeout=5)
        h = {"Host": f"127.0.0.1:{self.porta}", "Content-Type": "application/json"}
        if token:
            h["X-Carbonella-Token"] = token
        c.request(metodo, path, body="{}" if metodo == "POST" else None, headers=h)
        r = c.getresponse()
        corpo = json.loads(r.read() or b"null")
        c.close()
        return r.status, corpo


class StatoKindle(Base):
    def test_collegato_con_spazio_e_ultimo_backup(self):
        (self.cfg.backup / "carbonella-20261205-1830" / "carbonella").mkdir(parents=True)
        stato, corpo = self.req("/api/kindle")
        self.assertEqual(stato, 200)
        self.assertTrue(corpo["collegato"])
        self.assertEqual(corpo["spazio_libero_byte"], 1812848 * 1024)
        self.assertTrue(corpo["ultimo_backup"].startswith("2026-12-05T18:30:00"))
        self.assertTrue(corpo["scritture_attive"])
        self.assertEqual(corpo["backup"], {"in_corso": False, "ultimo": None})
        ssh = [c for c in self.finto.comandi if c[0] == "ssh"]
        self.assertEqual(ssh, [["ssh", "-o", "BatchMode=yes", "-o", "ConnectTimeout=5",
                                "root@192.168.15.244", "df -k /mnt/us"]])

    def test_non_collegato_niente_ssh(self):
        self.finto.ping_ok = False
        stato, corpo = self.req("/api/kindle")
        self.assertEqual(stato, 200)
        self.assertFalse(corpo["collegato"])
        self.assertIsNone(corpo["spazio_libero_byte"])
        self.assertIsNone(corpo["ultimo_backup"])
        self.assertEqual([c[0] for c in self.finto.comandi], ["ping"])

    def test_stato_usa_solo_ping(self):
        stato, corpo = self.req("/api/stato")
        self.assertEqual(stato, 200)
        self.assertTrue(corpo["kindle"]["raggiungibile"])
        self.assertEqual([c[0] for c in self.finto.comandi], ["ping"])


class FintoPopen:
    """ssh finto: il suo stdout è un tar vero con carbonella/dati/voti.tsv finto."""
    comandi = []

    def __init__(self, cmd, stdin=None, stdout=None, stderr=None):
        FintoPopen.comandi.append(list(cmd))
        self.returncode = None
        if cmd[0] == "ssh":
            self._reale = None
            self.stdout = open(FintoPopen.archivio, "rb")
            self.stderr = io.BytesIO()
        else:
            self._reale = POPEN_VERO(cmd, stdin=stdin, stderr=stderr)
            self.stdout, self.stderr = None, None

    def communicate(self, timeout=None):
        out, err = self._reale.communicate(timeout=timeout)
        self.returncode = self._reale.returncode
        return out, err

    def wait(self, timeout=None):
        self.returncode = 0 if self._reale is None else self._reale.wait(timeout)
        return self.returncode

    def kill(self):
        pass


class BackupOra(Base):
    def setUp(self):
        super().setUp()
        sorgente = Path(self._tmp.name) / "kindle-finto"
        (sorgente / "carbonella" / "dati").mkdir(parents=True)
        (sorgente / "carbonella" / "dati" / "voti.tsv").write_text("libro finto\tautore finto\t8\n", encoding="utf-8")
        FintoPopen.archivio = str(Path(self._tmp.name) / "finto.tar")
        RUN_VERO(["tar", "-C", str(sorgente), "-cf", FintoPopen.archivio, "carbonella"], check=True)
        FintoPopen.comandi = []
        p = mock.patch.object(kindle.subprocess, "Popen", FintoPopen)
        p.start()
        self.addCleanup(p.stop)

    def attendi_fine(self):
        for _ in range(100):
            _, corpo = self.req("/api/kindle")
            if not corpo["backup"]["in_corso"]:
                return corpo
            time.sleep(0.05)
        self.fail("backup ancora in corso")

    def test_backup_202_e_copia(self):
        stato, corpo = self.req("/api/backup-ora", "POST", token="token-finto")
        self.assertEqual(stato, 202)
        self.assertEqual(corpo["stato"], "in_corso")
        self.assertRegex(corpo["cartella"], r"^carbonella-\d{8}-\d{4}$")
        finale = self.attendi_fine()
        self.assertEqual(finale["backup"]["ultimo"]["esito"], "riuscito", finale)
        copia = self.cfg.backup / corpo["cartella"] / "carbonella" / "dati" / "voti.tsv"
        self.assertEqual(copia.read_text(encoding="utf-8"), "libro finto\tautore finto\t8\n")
        self.assertFalse(any(p.name.startswith(".in-corso") for p in self.cfg.backup.iterdir()))
        self.assertIsNotNone(finale["ultimo_backup"])
        ssh = [c for c in FintoPopen.comandi if c[0] == "ssh"]
        self.assertEqual(ssh, [["ssh", "-o", "BatchMode=yes", "-o", "ConnectTimeout=5",
                                "root@192.168.15.244", "tar -C /mnt/us -cf - carbonella"]])
        tar = [c for c in FintoPopen.comandi if c[0] == "tar"]
        self.assertEqual(tar[0][:3], ["tar", "-x", "-C"])
        self.assertTrue(tar[0][3].endswith("/.in-corso-" + corpo["cartella"]))

    def test_secondo_backup_nello_stesso_minuto_409(self):
        self.assertEqual(self.req("/api/backup-ora", "POST", token="token-finto")[0], 202)
        self.attendi_fine()
        stato, corpo = self.req("/api/backup-ora", "POST", token="token-finto")
        self.assertEqual(stato, 409)
        self.assertEqual(corpo["errore"], "cartella_esistente")

    def test_kindle_non_collegato_409(self):
        self.finto.ping_ok = False
        stato, corpo = self.req("/api/backup-ora", "POST", token="token-finto")
        self.assertEqual(stato, 409)
        self.assertEqual(corpo["errore"], "kindle_non_collegato")
        self.assertEqual(FintoPopen.comandi, [])
        self.assertFalse(self.cfg.backup.exists())

    def test_senza_token_403(self):
        self.assertEqual(self.req("/api/backup-ora", "POST")[0], 403)
        self.assertEqual(self.req("/api/backup-ora", "POST", token="sbagliato")[0], 403)
        self.assertEqual(FintoPopen.comandi, [])

    def test_senza_flag_405(self):
        with mock.patch.dict(os.environ, {"CARBONELLA_SCRITTURE": "0"}):
            self.assertEqual(self.req("/api/backup-ora", "POST", token="token-finto")[0], 405)
            _, corpo = self.req("/api/kindle")
            self.assertFalse(corpo["scritture_attive"])
        self.assertEqual(FintoPopen.comandi, [])

    def test_get_405(self):
        self.assertEqual(self.req("/api/backup-ora")[0], 405)

    def test_ssh_fallito_lascia_la_cartella_e_segnala(self):
        class SshRotto(FintoPopen):
            def wait(self, timeout=None):
                self.returncode = 255 if self._reale is None else self._reale.wait(timeout)
                return self.returncode
        with mock.patch.object(kindle.subprocess, "Popen", SshRotto):
            self.assertEqual(self.req("/api/backup-ora", "POST", token="token-finto")[0], 202)
            finale = self.attendi_fine()
        self.assertEqual(finale["backup"]["ultimo"]["esito"], "fallito")
        self.assertFalse(any(p.name.startswith("carbonella-") for p in self.cfg.backup.iterdir()))
        self.assertIsNone(finale["ultimo_backup"])


if __name__ == "__main__":
    unittest.main()
