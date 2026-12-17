// tags : @signal @pause @alarm @exit %signal-attendre #course
// mots-clés : dormir sans sleep, alarm, SIGALRM, gestionnaire, réveil, TP4 ex4
// usage    : mysleep nb
// fonction : affiche son PID, s'endort nb secondes avec alarm + pause
//            (sans utiliser sleep), puis affiche "done.".
//   statut : 0, ou 1 si mauvais usage
//
// compilation : gcc -Wall -Wextra -o mysleep mysleep.c
// test        : time ./mysleep 3        # done. au bout de 3 s

#include <stdio.h>      // printf, fprintf
#include <stdlib.h>     // strtoul
#include <unistd.h>     // alarm, pause, getpid
#include <signal.h>     // signal, SIGALRM


// Gestionnaire de SIGALRM : il ne fait rien. Son seul rôle est d'exister.
// Le comportement PAR DÉFAUT de SIGALRM est de TERMINER le processus
// (man 7 signal) : sans ce gestionnaire, le programme mourrait au bout de
// nb secondes sans jamais afficher "done." (le shell affiche "Minuterie
// d'alerte" / "Alarm clock"). Avec lui, le signal interrompt pause()
// et l'exécution continue normalement.
void reveil(int sig)
{
    (void)sig;          // paramètre imposé par signal(), inutilisé ici
}


void mysleep(unsigned int nb)
{
    // alarm(0) n'arme rien (elle ANNULE une alarme en cours) : pause()
    // attendrait alors pour toujours. On traite donc ce cas à part.
    if (nb == 0)
        return;

    // 1. Attache le gestionnaire AVANT d'armer l'alarme (diapo 18)
    if (signal(SIGALRM, reveil) == SIG_ERR) {
        perror("[signal]");
        exit(2);
    }

    // 2. Demande au noyau d'envoyer SIGALRM dans nb secondes
    alarm(nb);

    // 3. Endort le processus jusqu'à l'arrivée d'un signal (n'importe
    //    lequel dont le gestionnaire est une fonction). pause() renvoie
    //    toujours -1 avec errno = EINTR : pas de test d'erreur utile.
    pause();

    // Limite : si un AUTRE signal attrapé arrive avant SIGALRM, pause()
    // se termine plus tôt. Et en théorie, si SIGALRM arrivait entre
    // alarm() et pause(), pause() attendrait indéfiniment (même problème
    // que hello_pause.c, diapo 19). La solution propre est sigsuspend,
    // comme dans hello_sigsuspend.c du cours.
}


int main(int argc, char* argv[])
{
    if (argc!=2) {
        fprintf(stderr, "usage: %s <int>\n", argv[0]);
        return 1;
    }

    printf("%s [%d]\n", argv[0], getpid());
    mysleep(strtoul(argv[1], NULL, 10));
    printf("done.\n");

    return 0;
}
