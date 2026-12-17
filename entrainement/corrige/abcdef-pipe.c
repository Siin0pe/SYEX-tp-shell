// usage    : abcdef-pipe
// fonction : exercice 2, question 2. Comme abcdef.c, mais "E " est toujours
//            écrit avant "D " : le petit-fils attend de lire un octet dans
//            le pipe p, que fils2 écrit juste après "E ".
//            Ajouts repérés par Q2.
//
// compilation : gcc -Wall -Wextra -o abcdef-pipe abcdef-pipe.c

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main(void) {
    int p[2];                                           // Q2 : AVANT le 1er fork,
    if (pipe(p) == -1) { perror("pipe"); exit(1); }     // pour que le petit-fils en hérite

    pid_t f1 = fork();
    if (f1 == -1) { perror("fork"); exit(1); }
    if (f1 == 0) {                                      // fils1
        close(p[1]);                                    // Q2 : fils1 n'écrit jamais
        pid_t pf = fork();
        if (pf == -1) { perror("fork"); exit(1); }
        if (pf == 0) {                                  // petit-fils
            char c;
            if (read(p[0], &c, 1) != 1) exit(1);        // Q2 : attend fils2 (EOF si fils2 meurt)
            close(p[0]);
            write(1, "D ", 2);
            exit(0);
        }
        close(p[0]);                                    // Q2 : fils1 ne lit pas non plus
        write(1, "B ", 2);
        waitpid(pf, NULL, 0);
        write(1, "C ", 2);
        exit(0);
    }
    write(1, "A ", 2);
    pid_t f2 = fork();
    if (f2 == -1) { perror("fork"); exit(1); }
    if (f2 == 0) {                                      // fils2
        close(p[0]);
        write(1, "E ", 2);
        write(p[1], "x", 1);                            // Q2 : libère le petit-fils
        close(p[1]);
        exit(0);
    }
    close(p[0]);                                        // Q2 : le père ferme tout,
    close(p[1]);                                        // APRÈS le fork de fils2
    waitpid(f1, NULL, 0);
    write(1, "F ", 2);
    waitpid(f2, NULL, 0);
    write(1, "\n", 1);
    return 0;
}
