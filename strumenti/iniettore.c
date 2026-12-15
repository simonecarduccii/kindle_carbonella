/* Iniettore di tasti per Kindle 4 (kernel 2.6.31, uinput legacy).
 *
 * Uso (sul Kindle):
 *   ./iniettore /tmp/kfifo &        # crea la named pipe se manca e il tastierino virtuale
 *   echo 103 > /tmp/kfifo           # preme e rilascia "su"
 * Codici ammessi: 103 su, 108 giù, 105 sinistra, 106 destra, 28 invio, 102 Home, 139 Menu, 1 indietro, 190 tastiera, 191 e 193 pagina.
 * Gli altri sono ignorati e scritti su stderr. SIGTERM: chiude il dispositivo ed esce.
 * Compilazione: make iniettore  (build/iniettore, ARM statico).
 */
#include <errno.h>
#include <fcntl.h>
#include <linux/uinput.h>
#include <signal.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>
#include "iniettore-core.h"

static volatile sig_atomic_t fermati;
static void su_term(int s) { (void)s; fermati = 1; }

static int emetti(int ufd, const struct evento *e) {
    struct input_event ie;
    memset(&ie, 0, sizeof ie);       /* timestamp 0: lo mette il kernel */
    ie.type = e->tipo; ie.code = e->codice; ie.value = e->valore;
    return write(ufd, &ie, sizeof ie) == sizeof ie ? 0 : -1;
}

int main(int argc, char **argv) {
    if (argc != 2) { fprintf(stderr, "uso: %s /tmp/kfifo\n", argv[0]); return 2; }
    if (mkfifo(argv[1], 0600) < 0 && errno != EEXIST) { perror("mkfifo"); return 1; }

    int ufd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
    if (ufd < 0) ufd = open("/dev/input/uinput", O_WRONLY | O_NONBLOCK);
    if (ufd < 0) { perror("uinput"); return 1; }
    if (ioctl(ufd, UI_SET_EVBIT, EV_KEY) < 0) { perror("UI_SET_EVBIT"); return 1; }
    for (int i = 0; i < N_AMMESSI; i++)
        if (ioctl(ufd, UI_SET_KEYBIT, TASTI_AMMESSI[i]) < 0) { perror("UI_SET_KEYBIT"); return 1; }
    struct uinput_user_dev ud;
    memset(&ud, 0, sizeof ud);
    snprintf(ud.name, UINPUT_MAX_NAME_SIZE, "iniettore-tasti");
    ud.id.bustype = BUS_VIRTUAL; ud.id.vendor = 1; ud.id.product = 1; ud.id.version = 1;
    if (write(ufd, &ud, sizeof ud) != sizeof ud) { perror("uinput_user_dev"); return 1; }
    if (ioctl(ufd, UI_DEV_CREATE) < 0) { perror("UI_DEV_CREATE"); return 1; }

    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = su_term;          /* niente SA_RESTART: la read() torna con EINTR */
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);

    /* O_RDWR: la pipe resta aperta anche quando chi scrive chiude, niente EOF a ripetizione */
    int ffd = open(argv[1], O_RDWR);
    if (ffd < 0) { perror("fifo"); ioctl(ufd, UI_DEV_DESTROY); return 1; }
    FILE *f = fdopen(ffd, "r");
    char riga[64];
    while (!fermati) {
        if (!fgets(riga, sizeof riga, f)) {
            if (errno == EINTR) { clearerr(f); continue; }
            break;
        }
        struct evento ev[4];
        if (traduci_riga(riga, ev) != 4) {
            if (riga[strspn(riga, " \t\r\n")]) fprintf(stderr, "codice non ammesso: %s", riga);
            continue;
        }
        for (int i = 0; i < 4; i++) if (emetti(ufd, &ev[i]) < 0) { perror("write uinput"); break; }
    }
    ioctl(ufd, UI_DEV_DESTROY);
    close(ufd);
    return 0;
}
