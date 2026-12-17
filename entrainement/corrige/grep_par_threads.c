// usage    : grep_par_threads motif f1 f2 ... fn
// fonction : exercice 4, question 4. Comme grep_par, mais avec un thread
//            par fichier. Chaque thread range son résultat dans SA case
//            args[i].n (pas de mutex : personne d'autre n'y écrit) et
//            l'ajoute au total GLOBAL, protégé par un mutex.
//   statut : comme grep_par
//
// compilation : gcc -Wall -Wextra -pthread -o grep_par_threads grep_par_threads.c

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

struct arg {
    const char *motif;
    const char *file;
    long n;                 // résultat du thread (-1 si erreur)
};

long total = 0;
pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER;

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

void *routine(void *p) {
    struct arg *a = p;
    a->n = count(a->motif, a->file);         // calcul long : HORS section critique
    if (a->n > 0) {
        pthread_mutex_lock(&verrou);
        total += a->n;                       // section critique la plus courte possible
        pthread_mutex_unlock(&verrou);
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "usage: %s motif f1 ... fn\n", argv[0]);
        exit(1);
    }
    int nb = argc - 2;
    pthread_t *th = malloc(nb * sizeof(pthread_t));
    struct arg *args = malloc(nb * sizeof(struct arg));   // UN struct par thread
    if (th == NULL || args == NULL) { perror("malloc"); exit(1); }

    for (int i = 0; i < nb; i++) {
        args[i] = (struct arg){ argv[1], argv[i + 2], 0 };
        int e = pthread_create(&th[i], NULL, routine, &args[i]);
        if (e != 0) { fprintf(stderr, "pthread_create: %s\n", strerror(e)); exit(1); }
    }
    for (int i = 0; i < nb; i++)
        pthread_join(th[i], NULL);

    int status = 0;
    for (int i = 0; i < nb; i++) {
        if (args[i].n == -1) {
            fprintf(stderr, "%s: cannot open '%s'\n", argv[0], args[i].file);
            status = 2;
        } else {
            printf("%s: %ld\n", args[i].file, args[i].n);
        }
    }
    printf("total: %ld\n", total);
    free(th);
    free(args);
    return status;
}
