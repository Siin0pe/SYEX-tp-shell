// usage    : grep_par motif f1 f2 ... fn
// fonction : exercice 4, questions 1 à 3. Compte, pour chaque fichier, les
//            lignes qui contiennent motif, avec un fils par fichier, en
//            parallèle. Chaque fils envoie au père, par un pipe commun, un
//            struct res { indice du fichier, nombre de lignes } (-1 si le
//            fichier ne peut pas être ouvert). Le père affiche les résultats
//            dans l'ordre des arguments, puis le total.
//   statut 0 : succès
//          1 : mauvais usage, pipe, fork ou malloc impossible
//          2 : au moins un fichier impossible à ouvrir
//
// compilation : gcc -Wall -Wextra -o grep_par grep_par.c

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

struct res {
    int idx;      // indice du fichier dans argv
    long n;       // nombre de lignes contenant le motif, -1 si erreur
};

// lignes de f contenant motif ; -1 si f ne peut pas être ouvert
long count(const char *motif, const char *f) {
    FILE *in = fopen(f, "r");
    if (in == NULL) return -1;
    char line[4096];
    long n = 0;
    while (fgets(line, sizeof(line), in) != NULL)
        if (strstr(line, motif) != NULL)
            n++;
    fclose(in);
    return n;
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "usage: %s motif f1 ... fn\n", argv[0]);
        exit(1);
    }
    int nb = argc - 2;                       // nombre de fichiers

    int p[2];
    if (pipe(p) == -1) { perror("pipe"); exit(1); }

    for (int i = 0; i < nb; i++) {
        pid_t pid = fork();
        if (pid == -1) { perror("fork"); exit(1); }
        if (pid == 0) {
            close(p[0]);                     // le fils ne lit pas
            struct res r = { i, count(argv[1], argv[i + 2]) };
            write(p[1], &r, sizeof(r));      // < PIPE_BUF : atomique
            close(p[1]);
            exit(0);
        }
    }
    close(p[1]);                             // après TOUS les fork

    long *n = malloc(nb * sizeof(long));
    if (n == NULL) { perror("malloc"); exit(1); }
    struct res r;
    while (read(p[0], &r, sizeof(r)) == sizeof(r))   // EOF quand tous les fils ont fini
        n[r.idx] = r.n;
    close(p[0]);
    while (wait(NULL) != -1);

    long total = 0;
    int status = 0;
    for (int i = 0; i < nb; i++) {
        if (n[i] == -1) {
            fprintf(stderr, "%s: cannot open '%s'\n", argv[0], argv[i + 2]);
            status = 2;
        } else {
            printf("%s: %ld\n", argv[i + 2], n[i]);
            total += n[i];
        }
    }
    printf("total: %ld\n", total);
    free(n);
    return status;
}
