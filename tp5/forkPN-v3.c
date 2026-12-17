// tags : @read @write @dup2 @fork @wait @pipe @kill @signal @fflush @exit %signal-attendre #groupe-processus
// mots-clés : CTRL-C, SIGINT, SIGUSR1 aux fils, terminaison, TP5 ex4
// usage    : forkPN-v3
// fonction : exercice 4 Q6. Variante de forkPN.c (l'original) : sur
//            <CTRL-C> (SIGINT), le père arrête de lire, envoie SIGUSR1 à
//            ses deux fils, attend leur fin et écrit "pere:pid: terminaison".
//            Sur SIGUSR1, chaque fils écrit "fils:pid: fin due à la
//            réception de SIGUSR1" et se termine. L'entier 0 arrête
//            toujours tout, comme dans l'original.
//   statut : 0, 1 usage, 2 pipe/fork/signal impossible
//
// compilation : gcc -Wall -Wextra -o forkPN-v3 forkPN-v3.c
// test        : ./forkPN-v3 >/dev/pts/N   puis quelques entiers, puis <CTRL-C>

#include <stdio.h>      // printf, scanf, fprintf, perror
#include <stdlib.h>     // exit
#include <unistd.h>     // fork, pipe, read, write, dup2, getpid
#include <sys/wait.h>   // wait
#include <signal.h>     // signal, kill, SIGINT, SIGUSR1

int pid_pos, pid_neg;

// Q6 : gestionnaire de SIGUSR1, exécuté par les FILS
void fin_fils(int sig) {
    (void)sig;
    fprintf(stderr, "fils:%d: fin due à la réception de SIGUSR1\n", getpid());
    exit(0);
}

// Q6 : gestionnaire de SIGINT, exécuté par le PÈRE.
// Tout le travail est fait ICI, et pas avec un drapeau testé dans la boucle
// de lecture. Avec signal() sous Linux, un read() interrompu par un signal
// attrapé est automatiquement RELANCÉ : scanf ne rendrait pas la main, et
// le drapeau ne serait testé qu'après la saisie suivante.
void fin_pere(int sig) {
    (void)sig;
    kill(pid_pos, SIGUSR1);
    kill(pid_neg, SIGUSR1);
    wait(NULL);
    wait(NULL);
    fprintf(stderr, "\npere:%d: terminaison\n", getpid());
    exit(0);
}

void fils(char* nickname, int fdin) {
    int x;
    while (1) {
        if (read(fdin, &x, sizeof(x)) != sizeof(x)) continue;
        printf("%s:%d: %d\n", nickname, getpid(), x);
        // fflush : si stdout n'est pas un terminal, la ligne resterait dans
        // le tampon de la libc. exit() le viderait, mais pas une mort
        // brutale.
        fflush(stdout);
        if (x == 0) break;
    }
    exit(0);
}

void pere(char* nickname, int pos[], int neg[]) {
    int x;
    dup2(2, 1);

    // Q6 : seulement maintenant, le père remplace "ignorer SIGINT" par son
    // gestionnaire. Les fils, déjà créés, gardent SIG_IGN.
    if (signal(SIGINT, fin_pere) == SIG_ERR) { perror("[signal]"); exit(2); }

    while (1) {
        printf("entrez un entier: ");
        if (scanf("%d", &x) != 1) {
            fprintf(stderr, "%s:%d: probleme lecture stdin.\n", nickname, getpid());
            int c;
            while ((c = getchar()) != '\n' && c != EOF);
            if (c == EOF) break;    // ajout : évite une boucle infinie sur EOF
            continue;
        }
        if (x >= 0) write(pos[1], &x, sizeof(x));
        if (x <= 0) write(neg[1], &x, sizeof(x));
        if (x == 0) break;
    }
    wait(NULL);
    wait(NULL);
    exit(0);
}

int main(int argc, char* argv[]) {
    int pos[2];
    int neg[2];

    if (argc > 1) { fprintf(stderr, "usage: %s\n", argv[0]); exit(1); }
    if (pipe(pos) == -1 || pipe(neg) == -1) { perror("[pipe]"); exit(2); }

    // Q6 : <CTRL-C> envoie SIGINT à TOUS les processus en avant-plan du
    // terminal, donc aussi aux fils (voir l'aide du sujet). Les fils
    // doivent l'ignorer, sinon ils mourraient avant de recevoir SIGUSR1.
    // On règle les deux signaux AVANT les fork : les gestionnaires sont
    // hérités par les fils, et il n'y a pas de fenêtre pendant laquelle un
    // fils aurait encore le comportement par défaut (terminaison).
    if (signal(SIGINT, SIG_IGN) == SIG_ERR || signal(SIGUSR1, fin_fils) == SIG_ERR) {
        perror("[signal]");
        exit(2);
    }

    if ((pid_pos = fork()) == 0)      fils("filsP", pos[0]);
    else if ((pid_neg = fork()) == 0) fils("filsN", neg[0]);
    else                              pere("pere", pos, neg);

    fprintf(stderr, "Argh!!!\n");
    return 255;
}
