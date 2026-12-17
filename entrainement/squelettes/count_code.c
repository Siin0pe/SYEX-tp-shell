// Squelette de l'exercice 3 (donné par le sujet).
// Équivalent C de :   grep -v '^#' file | wc -l
// compilation : gcc -Wall -Wextra -o count_code count_code.c

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>

int pipefd[2];
pid_t left, right;

/* exécute  grep -v '^#' file  avec la sortie standard dans le pipe */
void left_child(const char *file) {
    /* TODO */
}

/* exécute  wc -l  avec l'entrée standard dans le pipe */
void right_child(void) {
    /* TODO */
}

/* Q4 : gestionnaire de SIGALRM */
/* TODO */

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s file\n", argv[0]);
        exit(1);
    }

    /* TODO : créer le pipe, créer les deux fils */

    /* TODO : ce que le père doit faire avant d'attendre */

    int st;
    /* TODO : attendre right et afficher "FAIL: wc exited with N" si son code de retour N est non nul */
    /* TODO : attendre left  et afficher "FAIL: grep exited with N" si son code de retour N est non nul */

    return 0;
}
