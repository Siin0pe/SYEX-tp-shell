// tags : @write @fork @wait @sleep @exit %fork-n-fils #orphelin
// mots-clés : hello world, attendre ses fils avant le prompt, TP5 ex1
// usage    : hello-wait
// fonction : exercice 1 Q2. Comme hello.c, mais le père attend la fin de
//            ses deux fils avant de se terminer : "hello world\n" est
//            entièrement affiché avant le retour du prompt.
//   statut : 0, ou 1 si fork échoue
//
// compilation : gcc -Wall -Wextra -o hello-wait hello-wait.c
// test        : time ./hello-wait      # hello world   (real ~2 s)

#include <stdio.h>      // perror
#include <stdlib.h>     // exit
#include <unistd.h>     // fork, write, sleep
#include <sys/wait.h>   // wait

void fils(unsigned int nb, const char* msg, int len)
{
    sleep(nb);
    write(1, msg, len);
    exit(0);
}

int main(void)
{
    pid_t p1 = fork();
    if (p1 == -1) { perror("[fork]"); exit(1); }
    if (p1 == 0) fils(2, "\n", 1);

    pid_t p2 = fork();
    if (p2 == -1) { perror("[fork]"); exit(1); }
    if (p2 == 0) fils(1, " world", 6);

    write(1, "hello", 5);

    // Q2 : wait attend la fin d'UN fils quelconque (diapo 6). Deux fils,
    // donc deux wait. NULL : on ne s'intéresse pas à leur statut.
    wait(NULL);
    wait(NULL);

    return 0;
}
