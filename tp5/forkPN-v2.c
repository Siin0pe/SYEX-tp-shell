// tags : @read @write @close @dup2 @fork @wait @pipe @kill @signal @fflush @exit #sigpipe #close-oublie
// mots-clés : fils mort, détecter, EPIPE, tuer l'autre fils, SIGPIPE ignoré, TP5 ex4
// usage    : forkPN-v2
// fonction : exercice 4 Q5. Comme forkPN-v1.c, mais si un fils s'arrête
//            avant la fin, le père le détecte, tue l'autre fils et se
//            termine en l'indiquant sur stderr. Méthode : la solution 2 du
//            sujet (tester l'erreur de write sur le pipe).
//   statut : 0 fin normale, 1 usage, 2 pipe/fork impossible,
//            3 fin à cause d'un fils arrêté
//
// compilation : gcc -Wall -Wextra -o forkPN-v2 forkPN-v2.c
// test        : ./forkPN-v2 >/dev/pts/N      (affiche les PID des fils)
//               puis, dans un autre terminal : kill -TERM <pid de filsP>
//               puis taper un entier >= 0 dans le premier terminal

#include <stdio.h>      // printf, scanf, fprintf, perror
#include <stdlib.h>     // exit
#include <unistd.h>     // fork, pipe, read, write, close, dup2, getpid
#include <sys/wait.h>   // wait
#include <signal.h>     // signal, kill, SIGPIPE, SIGTERM
#include <errno.h>      // errno, EPIPE, ESRCH

int pid_pos, pid_neg;

void fils(char* nickname, int fdin) {
    int x;
    while (read(fdin, &x, sizeof(x)) == sizeof(x)) {
        printf("%s:%d: %d\n", nickname, getpid(), x);
        fflush(stdout);     // sinon la ligne serait perdue si le fils est tué
    }
    exit(0);
}

// Q5 : appelé quand l'écriture vers le fils `mort` a échoué. Tue l'autre
// fils, attend les deux, puis termine le père.
void arret(char* nickname, int mort, int autre) {
    fprintf(stderr, "%s:%d: fin inattendue du fils %d\n", nickname, getpid(), mort);
    // kill renvoie -1 avec errno = ESRCH si l'autre fils n'existe déjà plus.
    // (Tant que le père n'a pas fait wait, un fils terminé est un zombie :
    //  son PID existe encore, et kill sur lui réussit sans effet.)
    if (kill(autre, SIGTERM) == -1 && errno == ESRCH)
        fprintf(stderr, "%s:%d: le fils %d etait deja arrete\n", nickname, getpid(), autre);
    else
        fprintf(stderr, "%s:%d: arrêt du fils %d\n", nickname, getpid(), autre);
    wait(NULL);
    wait(NULL);
    fprintf(stderr, "%s:%d: terminaison\n", nickname, getpid());
    exit(3);
}

void pere(char* nickname, int pos[], int neg[]) {
    int x;
    int r;
    dup2(2, 1);

    // Q5 : écrire dans un pipe sans lecteur envoie SIGPIPE, dont le
    // comportement par défaut est de TERMINER le processus : le père
    // mourrait sans rien dire. En l'ignorant, write renvoie -1 avec
    // errno = EPIPE, et on peut réagir (table du TP4, exercice 2).
    signal(SIGPIPE, SIG_IGN);

    while (1) {
        printf("entrez un entier: ");
        r = scanf("%d", &x);
        if (r == EOF) break;
        if (r != 1) {
            fprintf(stderr, "%s:%d: probleme lecture stdin.\n", nickname, getpid());
            int c;
            while ((c = getchar()) != '\n' && c != EOF);
            continue;
        }
        // Q5 : un write qui échoue avec EPIPE prouve que le pipe n'a plus de
        // lecteur, donc que le fils correspondant s'est arrêté. Cela marche
        // car chaque fils est le SEUL lecteur de son pipe : le père a fermé
        // pos[0] et neg[0], et chaque fils a fermé le pipe de l'autre.
        if (x >= 0 && write(pos[1], &x, sizeof(x)) == -1 && errno == EPIPE)
            arret(nickname, pid_pos, pid_neg);
        if (x <= 0 && write(neg[1], &x, sizeof(x)) == -1 && errno == EPIPE)
            arret(nickname, pid_neg, pid_pos);
    }
    printf("\n");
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
    close(pos[0]); close(neg[0]);
    fprintf(stderr, "pere:%d: filsP=%d filsN=%d\n", getpid(), pid_pos, pid_neg);
    pere("pere", pos, neg);

    fprintf(stderr, "Argh!!!\n");
    return 255;
}
