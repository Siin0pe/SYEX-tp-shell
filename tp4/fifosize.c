// tags : @open @write @close @mkfifo @unlink @exit #fifo #non-bloquant
// mots-clés : pipe nommé, capacité, taille du tube, mkfifo, unlink, TP4 ex3
// usage    : fifosize
// fonction : exercice 3 Q3. Taille d'un pipe NOMMÉ (FIFO) : même méthode
//            que pipesize.c, mais le pipe est créé avec mkfifo dans /tmp,
//            ouvert avec open, puis supprimé avec unlink.
//   statut : 0, ou 1 à 4 si un appel système échoue
//
// compilation : gcc -Wall -Wextra -o fifosize fifosize.c
// test        : ./fifosize        # fifo size: 65536 bytes (comme un pipe)

#include <stdio.h>      // printf, fprintf, snprintf
#include <stdlib.h>     // exit
#include <unistd.h>     // write, close, unlink, getpid
#include <fcntl.h>      // open, O_RDONLY, O_WRONLY, O_NONBLOCK
#include <sys/stat.h>   // mkfifo
#include <errno.h>      // errno, EAGAIN
#include <string.h>     // strerror

int main(int argc, char* argv[])
{
    (void)argc;

    // Nom unique grâce au PID, pour ne pas gêner un autre utilisateur
    char name[64];
    snprintf(name, sizeof(name), "/tmp/fifosize-%d", getpid());

    // mkfifo crée un fichier de type p (diapo 26). 0600 = rw pour moi.
    if (mkfifo(name, 0600) == -1) {
        fprintf(stderr, "%s: mkfifo %s: %s\n", argv[0], name, strerror(errno));
        exit(1);
    }

    // Piège : l'ouverture d'une FIFO est BLOQUANTE (diapo 26) : open en
    // lecture attend un écrivain, open en écriture attend un lecteur. Seul
    // dans notre processus, on serait bloqué pour toujours.
    // Solution : ouvrir d'abord en lecture avec O_NONBLOCK (cet open-là
    // réussit tout de suite), puis en écriture : il y a maintenant un
    // lecteur, donc l'open en écriture réussit aussi. O_NONBLOCK sur fdw
    // rend en plus les write non bloquants, comme dans pipesize.c.
    int fdr = open(name, O_RDONLY | O_NONBLOCK);
    int fdw = (fdr == -1) ? -1 : open(name, O_WRONLY | O_NONBLOCK);
    if (fdr == -1 || fdw == -1) {
        fprintf(stderr, "%s: open %s: %s\n", argv[0], name, strerror(errno));
        unlink(name);
        exit(2);
    }

    // unlink retire le NOM du répertoire. Le pipe lui-même existe tant
    // qu'il reste des descripteurs ouverts dessus : on peut donc le faire
    // tout de suite, et /tmp sera propre même si la suite échoue.
    unlink(name);

    long n = 0;
    while (write(fdw, "x", 1) == 1)
        n += 1;

    if (errno != EAGAIN) {
        fprintf(stderr, "%s: write: %s\n", argv[0], strerror(errno));
        exit(3);
    }

    printf("fifo size: %ld bytes\n", n);

    close(fdr);
    close(fdw);
    return 0;
}
