// tags : @write @pthread_create @pthread_join @pthread_mutex @exit #mutex #thread #course
// mots-clés : ordre garanti entre threads, variable partagée, à qui le tour, sans sleep, TP5 ex7
// usage    : hello_mutex
// fonction : exercice 7 Q2. Comme hello_sleep.c, mais l'ordre 'h', "ell",
//            'o', '\n' est GARANTI par un mutex et sans aucune attente
//            arbitraire. Une variable partagée `etape` dit à qui c'est le
//            tour d'écrire ; le mutex protège ses lectures/écritures.
//   statut : 0, ou 1 si pthread_create échoue
//
// compilation : gcc -Wall -Wextra -pthread -o hello_mutex hello_mutex.c
// test        : for i in $(seq 1000) ; do ./hello_mutex ; done | sort | uniq -c
//               # 1000 hello

#include <stdio.h>      // fprintf
#include <stdlib.h>     // exit
#include <unistd.h>     // write
#include <pthread.h>    // pthread_*
#include <sched.h>      // sched_yield
#include <string.h>     // strerror

// État partagé par tous les threads (même mémoire) :
//   0 : au tour de 'h'    1 : au tour de "ell"
//   2 : au tour de 'o'    3 : fini
int etape = 0;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

// Attend que etape vaille e. On ne lit etape qu'avec le mutex verrouillé.
// Entre deux essais, on rend le mutex (sinon l'autre thread ne pourrait
// jamais avancer) et on cède le processeur avec sched_yield.
void attendre(int e)
{
    while (1) {
        pthread_mutex_lock(&mutex);
        int ok = (etape == e);
        pthread_mutex_unlock(&mutex);
        if (ok) return;
        sched_yield();
    }
}

// Passe la main : etape = e, sous le mutex
void passer(int e)
{
    pthread_mutex_lock(&mutex);
    etape = e;
    pthread_mutex_unlock(&mutex);
}

void* th_ho(void* p)
{
    (void)p;
    attendre(0); write(1, "h", 1);   passer(1);
    attendre(2); write(1, "o", 1);   passer(3);
    return NULL;
}

void* th_ell(void* p)
{
    (void)p;
    attendre(1); write(1, "ell", 3); passer(2);
    return NULL;
}

int main(void)
{
    pthread_t t1, t2;
    int e;
    // On crée volontairement le thread "ell" en PREMIER : même s'il démarre
    // avant l'autre, il attend son tour. L'ordre ne dépend plus de
    // l'ordonnancement.
    if ((e = pthread_create(&t2, NULL, th_ell, NULL)) != 0 ||
        (e = pthread_create(&t1, NULL, th_ho, NULL)) != 0) {
        fprintf(stderr, "pthread_create: %s\n", strerror(e));
        exit(1);
    }
    pthread_join(t1, NULL);     // fin du thread 1 => 'o' déjà écrit
    pthread_join(t2, NULL);
    write(1, "\n", 1);
    return 0;
}

// Pourquoi pas la version « un mutex verrouillé par main et déverrouillé
// par un autre thread » ? Elle marche souvent sous Linux, mais POSIX dit
// que déverrouiller un mutex qu'on n'a pas verrouillé soi-même est un
// comportement indéfini. Un mutex sert à protéger une donnée partagée (ici
// etape), pas à envoyer un signal d'un thread à l'autre. Pour éviter
// l'attente active de attendre(), l'outil prévu est pthread_cond_t (une
// condition), ou sem_t (un vrai sémaphore).
