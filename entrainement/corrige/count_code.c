// usage    : count_code file
// fonction : exercice 3. Équivalent C de   grep -v '^#' file | wc -l
//            (nombre de lignes qui ne commencent pas par '#').
//            Q4 : au bout de TIMEOUT secondes, les deux fils sont tués et
//            "FAIL: timeout" est affiché.
//   statut 0 : succès (même si un fils a échoué : le message le dit)
//          1 : mauvais usage, pipe ou fork impossible
//
// compilation : gcc -Wall -Wextra -o count_code count_code.c

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>

#define TIMEOUT 5

int pipefd[2];
pid_t left, right;
volatile sig_atomic_t timeout = 0;

void left_child(const char *file) {
    close(pipefd[0]);                 // ne lit pas le pipe
    dup2(pipefd[1], 1);               // sortie standard -> pipe
    close(pipefd[1]);                 // plus utile : 1 désigne le pipe
    execlp("grep", "grep", "-v", "^#", file, (char *)NULL);
    perror("execlp grep");
    exit(127);
}

void right_child(void) {
    close(pipefd[1]);                 // INDISPENSABLE : sinon wc ne voit jamais EOF
    dup2(pipefd[0], 0);               // entrée standard <- pipe
    close(pipefd[0]);
    execlp("wc", "wc", "-l", (char *)NULL);
    perror("execlp wc");
    exit(127);
}

// Q4 : tue les deux fils ; les waitpid du père reviennent alors.
void on_alarm(int sig) {
    (void)sig;
    timeout = 1;
    kill(left, SIGKILL);
    kill(right, SIGKILL);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s file\n", argv[0]);
        exit(1);
    }

    if (pipe(pipefd) == -1) { perror("pipe"); exit(1); }
    left = fork();
    if (left == -1) { perror("fork"); exit(1); }
    if (left == 0) left_child(argv[1]);
    right = fork();
    if (right == -1) { perror("fork"); exit(1); }
    if (right == 0) right_child();

    // Le père n'utilise pas le pipe : il ferme ses deux bouts.
    close(pipefd[0]);
    close(pipefd[1]);

    // Q4 : gestionnaire installé APRÈS les fork (les fils font exec de toute
    // façon), et AVANT alarm.
    signal(SIGALRM, on_alarm);
    alarm(TIMEOUT);

    int st;
    waitpid(right, &st, 0);
    if (WIFEXITED(st) && WEXITSTATUS(st) != 0)
        printf("FAIL: wc exited with %d\n", WEXITSTATUS(st));
    waitpid(left, &st, 0);
    if (WIFEXITED(st) && WEXITSTATUS(st) != 0)
        printf("FAIL: grep exited with %d\n", WEXITSTATUS(st));
    alarm(0);
    if (timeout)
        printf("FAIL: timeout\n");

    return 0;
}
