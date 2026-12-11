import os
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

class ApriPannello(unittest.TestCase):
    def test_ping_usa_timeout_macOS_in_secondi(self):
        script = (ROOT / 'strumenti/apri-pannello.sh').read_text()
        self.assertIn('ping -c 1 -t 3', script)
        self.assertNotIn('-W', script)

    def test_ripetizione_apre_una_volta_per_connessione(self):
        script = ROOT / 'strumenti/apri-pannello.sh'
        self.assertTrue(script.exists(), 'script missing')
        with tempfile.TemporaryDirectory() as d:
            fake = Path(d) / 'bin'; fake.mkdir()
            log = Path(d) / 'log'
            (fake / 'ping').write_text('#!/bin/sh\necho ping >> "$LOG"\nexit 0\n')
            (fake / 'curl').write_text('#!/bin/sh\necho curl >> "$LOG"\nexit 0\n')
            (fake / 'open').write_text('#!/bin/sh\necho open >> "$LOG"\n')
            for p in fake.iterdir(): p.chmod(0o755)
            env = dict(os.environ, PATH=f'{fake}:/usr/bin:/bin', LOG=str(log), INTERVALLO='0', MAX_CICLI='3')
            subprocess.run([str(script)], env=env, timeout=5, check=True)
            lines = log.read_text().splitlines()
            self.assertEqual(lines.count('open'), 1)

    def test_plist_valido(self):
        self.assertTrue((ROOT / 'strumenti/it.carbonella.pannello.plist').exists())
