// tags : @open @read @close @lseek @pthread_create @pthread_join @exit %decoupage-n #thread #fork-ou-thread
// mots-clés : wc -l parallèle, threads, valeur de retour de pthread_join, malloc, TP5 ex6
// usage    : wc-par-v4 f
// fonction : exercice 6 Q1. wc -l parallèle avec 4 THREADS (processus
//            légers) au lieu de 4 fils. Chaque thread compte les '\n' de
//            sa plage et RENVOIE son résultat (un long alloué par malloc).
//            Le père récupère les 4 valeurs avec pthread_join, les libère
//            et affiche la somme.
//   statut : 0, 1 usage, 2 fichier illisible, 3 thread impossible
//
// compilation : gcc -Wall -Wextra -pthread -o wc-par-v4 wc-par-v4.c
// test        : wc -l /etc/services ; ./wc-par-v4 /etc/services

#include <stdio.h>      // printf, fprintf
#include <stdlib.h>     // exit, malloc, free
#include <unistd.h>     // read, lseek, close
#include <fcntl.h>      // open
#include <pthread.h>    // pthread_create, pthread_join
#include <string.h>     // strerror
#include <errno.h>      // errno

#define NTH 4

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

// Arguments d'un thread : pthread_create ne transmet qu'UN pointeur, on
// regroupe donc tout dans une structure (comme dans le sujet).
struct arg {
    char* file;
    off_t begin;
    off_t end;
};

// Routine d'un thread : prototype imposé void* f(void*).
void* start_routine(void* p)
{
    struct arg* a = p;              // void* -> struct arg* : conversion implicite en C
    // Le résultat doit survivre à la fin du thread : pas de variable
    // locale (elle disparaît avec la pile du thread), mais malloc.
    long* res = malloc(sizeof(long));
    if (res != NULL)
        *res = count_newlines(a->file, a->begin, a->end);
    return res;                     // récupéré par pthread_join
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
    struct arg args[NTH];   // un jeu d'arguments PAR thread (pas une seule
                            // variable réutilisée : elle serait modifiée
                            // avant que le thread ait eu le temps de la lire)

    for (int i = 0; i < NTH; i += 1) {
        args[i].file  = argv[1];
        args[i].begin = i * sz / NTH;
        args[i].end   = (i + 1) * sz / NTH;
        // pthread_create renvoie 0 ou un code d'erreur (pas -1/errno)
        int e = pthread_create(&thids[i], NULL, start_routine, &args[i]);
        if (e != 0) {
            fprintf(stderr, "%s: pthread_create: %s\n", argv[0], strerror(e));
            exit(3);
        }
    }

    long total = 0;
    int erreur = 0;
    for (int i = 0; i < NTH; i += 1) {
        void* r;
        // pthread_join attend la fin du thread i (l'équivalent de wait)
        // et range dans r le pointeur renvoyé par start_routine.
        pthread_join(thids[i], &r);
        long* res = r;
        if (res == NULL || *res == -1) erreur = 1;
        else                           total += *res;
        free(res);          // le père libère ce que le thread a alloué
    }

    if (erreur) {
        fprintf(stderr, "%s: résultat incomplet\n", argv[0]);
        exit(2);
    }
    printf("%ld %s\n", total, argv[1]);
    return 0;
}
