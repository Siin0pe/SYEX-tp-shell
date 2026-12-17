// tags : @read @write @close @dup2 @fork @wait @pipe @fflush @exit #close-oublie #q-ou-fermer %pipe-pere-vers-fils
// mots-clés : positifs négatifs, père distribue aux fils, fin de fichier, CTRL-D, TP5 ex4
// usage    : forkPN-v1
// fonction : exercice 4 Q4. Comme forkPN.c, mais tout le monde s'arrête sur
//            une FIN DE FICHIER (et plus sur l'entier 0) : le père à la fin
//            de son entrée standard (<CTRL-D>), les fils à la fin de leur
//            pipe. Le père attend toujours ses fils avant de se terminer.
//   statut : 0, 1 usage, 2 pipe/fork impossible
//
// compilation : gcc -Wall -Wextra -o forkPN-v1 forkPN-v1.c
// test        : printf '3 -2 0 7 -5\n' | ./forkPN-v1
//               (filsP affiche 3 0 7, filsN affiche -2 0 -5, puis tout s'arrête)

#include <stdio.h>      // printf, scanf, fprintf, perror
#include <stdlib.h>     // exit
#include <unistd.h>     // fork, pipe, read, write, close, dup2, getpid
#include <sys/wait.h>   // wait

int pid_pos, pid_neg;

void fils(char* nickname, int fdin) {
    int x;
    // Q4 : on lit tant que read renvoie un entier complet. read renvoie 0
    // (fin de fichier) quand le pipe est vide ET qu'il n'a plus AUCUN
    // écrivain (diapo 24). C'est pour cela que tous les processus doivent
    // fermer les extrémités d'écriture qu'ils n'utilisent pas.
    while (read(fdin, &x, sizeof(x)) == sizeof(x)) {
        printf("%s:%d: %d\n", nickname, getpid(), x);
        // fflush : si stdout n'est pas un terminal, la ligne resterait dans
        // le tampon de la libc, et serait perdue si le fils est tué.
        fflush(stdout);
    }
    exit(0);
}

void pere(char* nickname, int pos[], int neg[]) {
    int x;
    int r;
    dup2(2, 1);
    while (1) {
        printf("entrez un entier: ");
        r = scanf("%d", &x);
        // Q4 : EOF = fin de l'entrée standard (<CTRL-D> au terminal)
        if (r == EOF) break;
        if (r != 1) {
            fprintf(stderr, "%s:%d: probleme lecture stdin.\n", nickname, getpid());
            // On jette la fin de la ligne fautive. Ajout : on s'arrête aussi
            // sur EOF, sinon la boucle d'origine tournerait pour toujours.
            int c;
            while ((c = getchar()) != '\n' && c != EOF);
            continue;
        }
        // 0 est toujours envoyé aux deux fils, mais n'arrête plus rien
        if (x >= 0) write(pos[1], &x, sizeof(x));
        if (x <= 0) write(neg[1], &x, sizeof(x));
    }
    printf("\n");
    // Q4 : on ferme les extrémités d'écriture -> plus aucun écrivain sur
    // les pipes -> les read des fils renvoient 0 -> les fils se terminent.
    close(pos[1]);
    close(neg[1]);
    wait(NULL);
    wait(NULL);
    exit(0);
}

int main(int argc, char* argv[]) {
    int pos[2];
    int neg[2];

    if (argc > 1) { fprintf(stderr, "usage: %s\n", argv[0]); exit(1); }
    if (pipe(pos) == -1 || pipe(neg) == -1) { perror("[pipe]"); exit(2); }

    // Q4 : chaque processus ferme tout ce qu'il n'utilise pas. Le point
    // crucial est l'extrémité d'écriture : tant qu'un processus, même un
    // fils, garde pos[1] ouvert, filsP ne verra jamais la fin de son pipe.
    // filsN hérite aussi de pos[1] (il est créé après le pipe pos) !
    if ((pid_pos = fork()) == -1) { perror("[fork]"); exit(2); }
    if (pid_pos == 0) {
        close(pos[1]); close(neg[0]); close(neg[1]);
        fils("filsP", pos[0]);
    }
    if ((pid_neg = fork()) == -1) { perror("[fork]"); exit(2); }
    if (pid_neg == 0) {
        close(neg[1]); close(pos[0]); close(pos[1]);
        fils("filsN", neg[0]);
    }
    // Père : il ne lit pas les pipes
    close(pos[0]); close(neg[0]);
    pere("pere", pos, neg);

    fprintf(stderr, "Argh!!!\n");
    return 255;
}
