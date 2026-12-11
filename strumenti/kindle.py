"""Stato del Kindle e backup verso il Mac, in SOLA LETTURA verso il Kindle.

Verso il Kindle si usano solo tre comandi, nessuno dei quali modifica il Kindle:
- ping -c 1 -t 3 (come strumenti/apri-pannello.sh);
- ssh root@KINDLE 'df -k /mnt/us' (spazio libero);
- ssh root@KINDLE 'tar -C /mnt/us -cf - carbonella' (copia letta in uscita, estratta sul Mac).

Sul Mac non si cancella nulla: il backup si estrae in una cartella nascosta
.in-corso-carbonella-AAAAMMGG-HHMM e, solo se riesce, viene rinominata in
carbonella-AAAAMMGG-HHMM (così il pannello non legge mai un backup a metà).
"""
import re
import subprocess
import threading
from datetime import datetime

KINDLE_IP = "192.168.15.244"
SSH_DESTINAZIONE = "root@" + KINDLE_IP
SSH_OPZIONI = ["-o", "BatchMode=yes", "-o", "ConnectTimeout=5"]
COMANDO_DF = "df -k /mnt/us"
COMANDO_TAR = "tar -C /mnt/us -cf - carbonella"
NOME_BACKUP = re.compile(r"carbonella-(\d{8})-(\d{4})")
TIMEOUT_BACKUP = 30 * 60


def kindle_collegato():
    try:
        esito = subprocess.run(["ping", "-c", "1", "-t", "3", KINDLE_IP],
                               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=10)
    except (OSError, subprocess.SubprocessError):
        return False
    return esito.returncode == 0


def spazio_libero():
    """Byte liberi su /mnt/us (df via SSH, sola lettura) o None."""
    try:
        esito = subprocess.run(["ssh", *SSH_OPZIONI, SSH_DESTINAZIONE, COMANDO_DF],
                               capture_output=True, text=True, timeout=15)
    except (OSError, subprocess.SubprocessError):
        return None
    if esito.returncode != 0:
        return None
    return interpreta_df(esito.stdout)


def interpreta_df(testo):
    """Colonna 'Available' (in KB) di df -k, anche se busybox va a capo dopo il filesystem."""
    righe = [r for r in testo.splitlines() if r.strip()]
    if len(righe) < 2:
        return None
    campi = " ".join(righe[1:]).split()
    if len(campi) < 4:
        return None
    try:
        return int(campi[-3]) * 1024
    except ValueError:
        return None


def data_backup(nome):
    m = NOME_BACKUP.fullmatch(nome)
    if not m:
        return None
    try:
        return datetime.strptime(m.group(1) + m.group(2), "%Y%m%d%H%M")
    except ValueError:
        return None


def ultimo_backup_kindle(cartella_backup):
    """Data (datetime) dell'ultimo ~/backup-kindle/carbonella-*/carbonella/ o None."""
    migliore = None
    try:
        voci = list(cartella_backup.glob("carbonella-*"))
    except OSError:
        return None
    for p in voci:
        d = data_backup(p.name)
        if d is None or not (p / "carbonella").is_dir():
            continue
        if migliore is None or d > migliore:
            migliore = d
    return migliore


class BackupOra:
    """Un solo backup alla volta, in un thread. Lo stato si legge con stato()."""

    def __init__(self):
        self._lock = threading.Lock()
        self._in_corso = False
        self._ultimo = None  # {"esito": "riuscito"|"fallito", "cartella": str, "messaggio": str, "finito_il": iso}

    def stato(self):
        with self._lock:
            return {"in_corso": self._in_corso, "ultimo": dict(self._ultimo) if self._ultimo else None}

    def avvia(self, cartella_backup, adesso=None):
        """Prepara la cartella e lancia il thread. Ritorna (True, nome) oppure (False, codice)."""
        adesso = adesso or datetime.now()
        nome = "carbonella-" + adesso.strftime("%Y%m%d-%H%M")
        with self._lock:
            if self._in_corso:
                return False, "backup_in_corso"
            finale = cartella_backup / nome
            provvisoria = cartella_backup / (".in-corso-" + nome)
            if finale.exists() or provvisoria.exists():
                return False, "cartella_esistente"
            destinazione = provvisoria / "carbonella"
            destinazione.parent.mkdir(parents=True, exist_ok=False)
            self._in_corso = True
        threading.Thread(target=self._esegui, args=(provvisoria, finale), daemon=True).start()
        return True, nome

    def _esegui(self, provvisoria, finale):
        try:
            copia_carbonella(provvisoria)
            if not (provvisoria / "carbonella").is_dir():
                raise RuntimeError("Il Kindle non ha restituito la cartella carbonella.")
            provvisoria.rename(finale)
            esito = {"esito": "riuscito", "cartella": finale.name, "messaggio": "Backup completato."}
        except Exception as exc:  # il thread non deve mai cadere in silenzio
            esito = {"esito": "fallito", "cartella": provvisoria.name, "messaggio": str(exc) or exc.__class__.__name__}
        esito["finito_il"] = datetime.now().astimezone().isoformat(timespec="seconds")
        with self._lock:
            self._in_corso = False
            self._ultimo = esito


def copia_carbonella(destinazione):
    """ssh root@KINDLE 'tar -C /mnt/us -cf - carbonella' | tar -x -C destinazione."""
    ssh = subprocess.Popen(["ssh", *SSH_OPZIONI, SSH_DESTINAZIONE, COMANDO_TAR],
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    try:
        estrai = subprocess.Popen(["tar", "-x", "-C", str(destinazione)],
                                  stdin=ssh.stdout, stderr=subprocess.PIPE)
    except OSError:
        ssh.kill()
        ssh.wait()
        raise
    ssh.stdout.close()  # così ssh riceve SIGPIPE se tar esce prima
    try:
        _, err_tar = estrai.communicate(timeout=TIMEOUT_BACKUP)
        err_ssh = ssh.stderr.read()
        ssh.wait(timeout=30)
    except subprocess.TimeoutExpired:
        estrai.kill()
        ssh.kill()
        raise RuntimeError("Backup interrotto: tempo scaduto.")
    finally:
        ssh.stderr.close()
    if ssh.returncode != 0:
        raise RuntimeError("SSH non riuscito: " + err_ssh.decode("utf-8", "replace").strip()[:200])
    if estrai.returncode != 0:
        raise RuntimeError("Estrazione non riuscita: " + err_tar.decode("utf-8", "replace").strip()[:200])
