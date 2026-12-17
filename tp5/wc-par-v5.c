// tags : @open @read @close @lseek @pthread_create @pthread_join @pthread_mutex @exit %decoupage-n %thread-mutex-compteur #mutex
// mots-clés : wc -l parallèle, threads, compteur global, section critique, TP5 ex6
// usage    : wc-par-v5 f
// fonction : exercice 6 Q2. Comme wc-par-v4, mais les threads ne renvoient
//            rien : chacun AJOUTE son compte à un compteur GLOBAL, protégé
//            par un mutex pour qu'un seul thread le modifie à la fois.
//   statut : 0, 1 usage, 2 fichier illisible, 3 thread impossible
//
// compilation : gcc -Wall -Wextra -pthread -o wc-par-v5 wc-par-v5.c
// test        : wc -l /etc/services ; ./wc-par-v5 /etc/services

#include <stdio.h>      // printf, fprintf
#include <stdlib.h>     // exit
#include <unistd.h>     // read, lseek, close
#include <fcntl.h>      // open
#include <pthread.h>    // pthread_create, pthread_join, pthread_mutex_*
#include <string.h>     // strerror
#include <errno.h>      // errno

#define NTH 4

// Variables globales : partagées par tous les threads du processus (même
// espace mémoire). Avec fork, chaque fils aurait eu sa PROPRE copie et le
// père n'aurait jamais vu les modifications.
long total  = 0;
int  erreur = 0;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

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

struct arg {
    char* file;
    off_t begin;
    off_t end;
};

void* start_routine(void* p)
{
    struct arg* a = p;
    // Le comptage, long, se fait SANS le mutex : les 4 threads travaillent
    // vraiment en parallèle.
    long nl = count_newlines(a->file, a->begin, a->end);

    // Section critique, la plus courte possible. "total += nl" n'est pas
    // atomique (lire total, ajouter, réécrire) : sans mutex, deux threads
    // pourraient lire la même ancienne valeur, et un ajout serait perdu.
    pthread_mutex_lock(&mutex);
    if (nl == -1) erreur = 1;
    else          total += nl;
    pthread_mutex_unlock(&mutex);

    return NULL;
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

    pthread_t thids[NTH];
    struct arg args[NTH];
    for (int i = 0; i < NTH; i += 1) {
        args[i].file  = argv[1];
        args[i].begin = i * sz / NTH;
        args[i].end   = (i + 1) * sz / NTH;
        int e = pthread_create(&thids[i], NULL, start_routine, &args[i]);
        if (e != 0) {
            fprintf(stderr, "%s: pthread_create: %s\n", argv[0], strerror(e));
            exit(3);
        }
    }

    // On attend la fin de TOUS les threads avant de lire total
    for (int i = 0; i < NTH; i += 1)
        pthread_join(thids[i], NULL);

    if (erreur) {
        fprintf(stderr, "%s: résultat incomplet\n", argv[0]);
        exit(2);
    }
    printf("%ld %s\n", total, argv[1]);
    return 0;
}
