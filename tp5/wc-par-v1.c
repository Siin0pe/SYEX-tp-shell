// tags : @open @read @close @lseek @fork @wait @exit %decoupage-n %fork-n-fils #position-partagee
// mots-clés : wc -l parallèle, compter les lignes, 4 fils, tranches, plage, TP5 ex3
// usage    : wc-par-v1 f
// fonction : exercice 3 Q1. wc -l parallèle avec 4 fils. Le père calcule
//            la taille sz de f, crée 4 fils et les attend. Le fils i
//            compte les '\n' de la plage [i*sz/4, (i+1)*sz/4[ et affiche
//            son résultat. C'est à l'utilisateur de faire la somme.
//   statut : 0, 1 usage, 2 fichier illisible, 3 fork impossible
//
// compilation : gcc -Wall -Wextra -o wc-par-v1 wc-par-v1.c
// test        : wc -l /etc/services ; ./wc-par-v1 /etc/services

#include <stdio.h>      // printf, fprintf, perror
#include <stdlib.h>     // exit
#include <unistd.h>     // fork, read, lseek, close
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

    // Taille du fichier : on se place à la fin, lseek renvoie la position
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

    for (int i = 0; i < NFILS; i += 1) {
        pid_t pid = fork();
        if (pid == -1) { perror("[fork]"); exit(3); }
        if (pid == 0) {
            // Plage du fils i. Les bornes se recollent exactement :
            // la fin de la plage i est le début de la plage i+1.
            off_t begin = i * sz / NFILS;
            off_t end   = (i + 1) * sz / NFILS;
            long nl = count_newlines(argv[1], begin, end);
            if (nl == -1) exit(2);
            printf("fils %d [%lld, %lld[ : %ld\n", i, (long long)begin, (long long)end, nl);
            exit(0);
        }
    }

    // Le père attend ses 4 fils
    for (int i = 0; i < NFILS; i += 1)
        wait(NULL);

    return 0;
}
