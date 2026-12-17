// tags : @open @read @write @close @lseek @fork @wait @pipe @exit %decoupage-n %pipe-fils-vers-pere %fork-n-fils
// mots-clés : wc -l parallèle, N fils, généraliser le nombre de fils, TP5 ex3 partiel 2022
// usage    : wc-par f [N]
// fonction : exercice 3 Q7. Comme wc-par-v3, mais avec N fils (4 par
//            défaut). Le fils i traite la plage [i*sz/N, (i+1)*sz/N[.
//   statut : 0, 1 usage, 2 fichier illisible, 3 fork/pipe impossible
//
// compilation : gcc -Wall -Wextra -O2 -o wc-par wc-par.c
// test        : for n in 1 2 4 8 16 ; do echo N=$n ; time ./wc-par /tmp/bigfile.txt $n ; done

#include <stdio.h>      // printf, fprintf, perror
#include <stdlib.h>     // exit, strtol
#include <unistd.h>     // fork, pipe, read, write, lseek, close
#include <fcntl.h>      // open
#include <sys/wait.h>   // wait
#include <string.h>     // strerror
#include <errno.h>      // errno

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
    if (argc != 2 && argc != 3) {
        fprintf(stderr, "usage: %s file [N]\n", argv[0]);
        exit(1);
    }

    // Q7 : nombre de fils, 4 par défaut
    long nfils = 4;
    if (argc == 3) {
        char* fin;
        nfils = strtol(argv[2], &fin, 10);
        // *fin != '\0' : il reste des caractères qui ne sont pas des chiffres
        if (*fin != '\0' || nfils < 1 || nfils > 1000) {
            fprintf(stderr, "%s: N must be an integer between 1 and 1000\n", argv[0]);
            exit(1);
        }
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

    int com[2];
    if (pipe(com) == -1) { perror("[pipe]"); exit(3); }

    for (long i = 0; i < nfils; i += 1) {
        pid_t pid = fork();
        if (pid == -1) { perror("[fork]"); exit(3); }
        if (pid == 0) {
            close(com[0]);
            long nl = count_newlines(argv[1], i * sz / nfils, (i + 1) * sz / nfils);
            write(com[1], &nl, sizeof(nl));     // atomique (< PIPE_BUF)
            close(com[1]);
            exit(0);
        }
    }
    close(com[1]);      // sinon le read ne verrait jamais la fin du pipe

    long total = 0, nl;
    int erreur = 0;
    while (read(com[0], &nl, sizeof(nl)) == sizeof(nl)) {
        if (nl == -1) erreur = 1;
        else          total += nl;
    }
    close(com[0]);

    while (wait(NULL) != -1)    // attend tous les fils
        ;

    if (erreur) {
        fprintf(stderr, "%s: résultat incomplet\n", argv[0]);
        exit(2);
    }
    printf("%ld %s\n", total, argv[1]);
    return 0;
}
