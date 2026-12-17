// usage    : abcdef-signal
// fonction : exercice 2, question 3. Comme abcdef.c, mais "B " est
//            toujours écrit après "E " : fils1 attend SIGUSR1, que fils2 lui
//            envoie juste après "E ". fils2 connaît le PID de fils1 car il
//            a été créé après lui (copie de la variable f1 du père).
//            Ajouts repérés par Q3.
//
// compilation : gcc -Wall -Wextra -o abcdef-signal abcdef-signal.c

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>

volatile sig_atomic_t recu = 0;                         // Q3
void on_usr1(int sig) { (void)sig; recu = 1; }          // Q3

int main(void) {
    // Q3 : gestionnaire installé par le père AVANT les fork (hérité).
    // Sinon SIGUSR1 pourrait arriver avant que fils1 l'installe : il serait tué.
    if (signal(SIGUSR1, on_usr1) == SIG_ERR) { perror("signal"); exit(1); }

    pid_t f1 = fork();
    if (f1 == -1) { perror("fork"); exit(1); }
    if (f1 == 0) {                                      // fils1
        pid_t pf = fork();
        if (pf == -1) { perror("fork"); exit(1); }
        if (pf == 0) {
            write(1, "D ", 2);
            exit(0);
        }
        while (!recu)                                   // Q3 : attend SIGUSR1
            pause();
        write(1, "B ", 2);
        waitpid(pf, NULL, 0);
        write(1, "C ", 2);
        exit(0);
    }
    write(1, "A ", 2);
    pid_t f2 = fork();
    if (f2 == -1) { perror("fork"); exit(1); }
    if (f2 == 0) {                                      // fils2
        write(1, "E ", 2);
        kill(f1, SIGUSR1);                              // Q3 : réveille fils1
        exit(0);
    }
    waitpid(f1, NULL, 0);
    write(1, "F ", 2);
    waitpid(f2, NULL, 0);
    write(1, "\n", 1);
    return 0;
}
