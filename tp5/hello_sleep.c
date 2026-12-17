// tags : @write @pthread_create @pthread_join @sleep @exit #thread #course
// mots-clés : threads synchronisés par sleep, hello, ordre pas garanti, TP5 ex7
// usage    : hello_sleep
// fonction : exercice 7 Q1. Écrit "hello\n" avec deux threads, synchronisés
//            par des sleep : le thread 1 écrit 'h' puis, 2 s plus tard,
//            'o' ; le thread 2 écrit "ell" au bout d'1 s ; main écrit le
//            '\n' final après la fin des deux threads.
//   statut : 0, ou 1 si pthread_create échoue
//
// compilation : gcc -Wall -Wextra -pthread -o hello_sleep hello_sleep.c
// test        : time ./hello_sleep        # hello   (real ~2 s)

#include <stdio.h>      // fprintf
#include <stdlib.h>     // exit
#include <unistd.h>     // write, sleep
#include <pthread.h>    // pthread_create, pthread_join
#include <string.h>     // strerror

// Thread 1 : 'h' tout de suite, 'o' à t = 2 s
void* th_ho(void* p)
{
    (void)p;
    write(1, "h", 1);
    sleep(2);
    write(1, "o", 1);
    return NULL;
}

// Thread 2 : "ell" à t = 1 s, entre 'h' (t = 0) et 'o' (t = 2)
void* th_ell(void* p)
{
    (void)p;
    sleep(1);
    write(1, "ell", 3);
    return NULL;
}

int main(void)
{
    pthread_t t1, t2;
    int e;
    if ((e = pthread_create(&t1, NULL, th_ho, NULL)) != 0 ||
        (e = pthread_create(&t2, NULL, th_ell, NULL)) != 0) {
        fprintf(stderr, "pthread_create: %s\n", strerror(e));
        exit(1);
    }

    // pthread_join = attendre la fin d'un thread. Le '\n' n'est écrit
    // qu'après le 'o'. Comme avec hello_sleep.c du cours (diapo 12) :
    // l'ordre est seulement « presque » garanti (une machine très chargée
    // pourrait retarder un thread d'une seconde), et on perd 2 s à attendre.
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    write(1, "\n", 1);
    return 0;
}
