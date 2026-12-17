// tags : @open @read @write @close @lseek @fork @wait @pipe @exit %decoupage-n %pipe-fils-vers-pere
// mots-clés : wc -l parallèle, résultat par un pipe, somme dans le père, TP5 ex3
// usage    : wc-par-v3 f
// fonction : exercice 3 Q6. Comme wc-par-v1, mais le père crée un pipe
//            AVANT les fork. Chaque fils y écrit son compte (un long, en
//            binaire). Le père lit les 4 comptes, en fait la somme et
//            l'affiche, comme wc -l.
//   statut : 0, 1 usage, 2 fichier illisible, 3 fork/pipe impossible
//
// compilation : gcc -Wall -Wextra -o wc-par-v3 wc-par-v3.c
// test        : wc -l /etc/services ; ./wc-par-v3 /etc/services

#include <stdio.h>      // printf, fprintf, perror
#include <stdlib.h>     // exit
#include <unistd.h>     // fork, pipe, read, write, lseek, close
#include <fcntl.h>      // open
#include <sys/wait.h>   // wait
#include <string.h>     // strerror
#include <errno.h>      // errno

#define NFILS 4

// Compte les '\n' de la plage [begin, end[ du fichier file.
// Renvoie -1 en cas d'erreur (message déjà affiché).
// Chaque fils fait son PROPRE open : il a donc sa propre position dans le
// fichier. Si le père ouvrait f avant les fork, les 4 fils partageraient
// la même position, et leurs lseek se marcheraient dessus.
long count_newlines(const char* file, off_t begin, off_t end)
{
    int fd = open(file, O_RDONLY);
    if (fd == -1) {
        fprintf(stderr, "open %s: %s\n", file, strerror(errno));
        return -1;
    }
    // On se place au début de la plage
    if (lseek(fd, begin, SEEK_SET) == -1) {
        fprintf(stderr, "lseek %s: %s\n", file, strerror(errno));
        close(fd);
        return -1;
    }

    // Lecture par blocs de 64 Kio : lire octet par octet ferait un appel
    // système par octet, ce qui est extrêmement lent sur 200 Mo.
    char buf[65536];
    long nl = 0;
    off_t reste = end - begin;          // octets qu'il reste à lire
    while (reste > 0) {
        size_t n = reste < (off_t)sizeof(buf) ? (size_t)reste : sizeof(buf);
        ssize_t lu = read(fd, buf, n);
        if (lu == -1) {
            fprintf(stderr, "read %s: %s\n", file, strerror(errno));
            close(fd);
            return -1;
        }
        if (lu == 0) break;             // fin de fichier (fichier raccourci entre-temps)
        for (ssize_t k = 0; k < lu; k += 1)
            if (buf[k] == '\n') nl += 1;
        reste -= lu;
    }
    close(fd);
    return nl;
}

int main(int argc, char* argv[])
{
    if (argc != 2) {
        fprintf(stderr, "usage: %s file\n", argv[0]);
        exit(1);
    }

    int fd = open(argv[1], O_RDONLY);
    if (fd == -1) {
        fprintf(stderr, "%s: %s: %s\n", argv[0], argv[1], strerror(errno));
        exit(2);
    }
    off_t sz = lseek(fd, 0, SEEK_END);
    close(fd);
    if (sz == -1) {
        fprintf(stderr, "%s: %s: %s\n", argv[0], argv[1], strerror(errno));
        exit(2);
    }

    // Q6 : le pipe est créé AVANT les fork, pour que les fils héritent
    // de ses deux descripteurs (diapo 23).
    int com[2];
    if (pipe(com) == -1) { perror("[pipe]"); exit(3); }

    for (int i = 0; i < NFILS; i += 1) {
        pid_t pid = fork();
        if (pid == -1) { perror("[fork]"); exit(3); }
        if (pid == 0) {
            close(com[0]);      // le fils ne lit pas dans le pipe
            long nl = count_newlines(argv[1], i * sz / NFILS, (i + 1) * sz / NFILS);
            // Un fils en erreur envoie quand même une valeur, -1, pour que
            // le père sache que le résultat est faux.
            // Un write de sizeof(long) = 8 octets sur un pipe est ATOMIQUE
            // (moins de PIPE_BUF = 4096 octets, man 7 pipe) : les valeurs
            // de 4 fils qui écrivent en même temps ne se mélangent pas.
            write(com[1], &nl, sizeof(nl));
            close(com[1]);
            exit(0);
        }
    }

    // INDISPENSABLE : le père ferme SON extrémité d'écriture. Sinon il
    // reste un écrivain (lui-même), et le read ci-dessous ne renverrait
    // jamais 0 : il bloquerait pour toujours (diapo 24).
    close(com[1]);

    // Le père lit jusqu'à la fin du pipe, c'est-à-dire jusqu'à ce que
    // tous les fils aient fermé com[1] (en se terminant).
    long total = 0, nl;
    int erreur = 0;
    while (read(com[0], &nl, sizeof(nl)) == sizeof(nl)) {
        if (nl == -1) erreur = 1;
        else          total += nl;
    }
    close(com[0]);

    for (int i = 0; i < NFILS; i += 1)
        wait(NULL);

    if (erreur) {
        fprintf(stderr, "%s: résultat incomplet\n", argv[0]);
        exit(2);
    }
    printf("%ld %s\n", total, argv[1]);
    return 0;
}
