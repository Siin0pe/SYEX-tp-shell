// tags : @open @close @dup2 @fork @waitpid @execlp @pipe @kill @signal @fflush @setpgid @tcsetpgrp @exit %exec-dans-un-fils %pipe-cmd1-cmd2 %dup2-redirection #groupe-processus #redirection
// mots-clés : mini shell, avant-plan arrière-plan &, redirection < >, tube |, CTRL-C CTRL-Z, fg, TP5 ex10
// usage    : minishell
// fonction : exercice 10. Mini shell qui lit une commande par ligne sur
//            l'entrée standard (commandes SANS arguments) et gère :
//              cmd     lance cmd en avant-plan et attend sa fin    (Q1)
//              exit    termine minishell (comme la fin de fichier)  (Q1)
//              $$      affiche le PID de minishell                  (Q2)
//              $?      affiche le code de retour de la dernière cmd (Q2)
//              >file   stdout de la PROCHAINE commande dans file    (Q3)
//              <file   stdin de la PROCHAINE commande depuis file   (Q3)
//              &cmd    lance cmd en arrière-plan                    (Q4)
//              fg      repasse en avant-plan le processus en
//                      arrière-plan ou suspendu                     (Q5, Q8)
//              |cmd1   puis cmd2 : équivalent de cmd1 | cmd2        (Q6)
//              <CTRL-C> ne tue que le processus en avant-plan       (Q7)
//              <CTRL-Z> ne suspend que le processus en avant-plan   (Q8)
//            Un seul processus en arrière-plan (ou suspendu) à la fois,
//            comme le permet la note de la Q5.
//   statut : 0
//
// compilation : gcc -Wall -Wextra -o minishell minishell.c
// test        : ./minishell
//               printf 'ls\n$?\nnexistepas\n$?\n>/tmp/l\nls\n</tmp/l\nwc\n' | ./minishell

#include <stdio.h>      // printf, fprintf, fgets, perror
#include <stdlib.h>     // exit, free
#include <string.h>     // strcmp, strlen, strdup, strerror
#include <unistd.h>     // fork, execlp, pipe, dup2, close, getpid, setpgid, tcsetpgrp, isatty
#include <fcntl.h>      // open
#include <sys/wait.h>   // waitpid, WIFEXITED, WEXITSTATUS, WIFSIGNALED, WIFSTOPPED...
#include <signal.h>     // signal, kill
#include <errno.h>      // errno

// ------------------------------------------------------------ état global

int   last_status = 0;      // Q2 : valeur de $?
char* redir_in    = NULL;   // Q3 : fichier de <file en attente (ou NULL)
char* redir_out   = NULL;   // Q3 : fichier de >file en attente (ou NULL)
char* pipe_cmd    = NULL;   // Q6 : cmd1 de |cmd1 en attente (ou NULL)

// Q4/Q5/Q8 : LE processus « job » (un seul), en arrière-plan ou suspendu.
pid_t job_pid     = 0;      // 0 = pas de job
int   job_stopped = 0;      // 1 = suspendu par <CTRL-Z>, 0 = tourne en arrière-plan
int   job_group   = 0;      // 1 = il a son propre groupe (lancé avec &)

int interactive;            // 1 si l'entrée standard est un terminal

// Q8 : minishell ATTRAPE SIGTSTP avec ce gestionnaire vide, il n'est donc
// pas suspendu. Pourquoi l'attraper plutôt que l'ignorer ? Un gestionnaire
// est remis au comportement par défaut par exec, alors qu'un signal ignoré
// reste ignoré après exec : avec SIG_IGN, il faudrait penser à le rétablir
// dans chaque fils (comme on doit le faire pour SIGINT, plus bas).
void on_tstp(int sig) { (void)sig; }


// ------------------------------------------------------------ dans le fils

// Code exécuté par un fils : prépare signaux et redirections, puis exec.
//   bg  : 1 si la commande est lancée en arrière-plan
//   in  : fichier pour stdin  (ou NULL)
//   out : fichier pour stdout (ou NULL)
void child(const char* cmd, int bg, const char* in, const char* out)
{
    // Q7/Q8 : un processus en arrière-plan change de GROUPE. Le terminal
    // envoie SIGINT (<CTRL-C>) et SIGTSTP (<CTRL-Z>) au groupe en
    // avant-plan seulement : ce processus ne les recevra plus.
    if (bg) setpgid(0, 0);

    // Q7 : minishell ignore SIGINT et SIGTTOU, et ces SIG_IGN sont hérités
    // par fork ET conservés par exec. On rétablit le comportement par
    // défaut pour que <CTRL-C> tue bien la commande.
    signal(SIGINT,  SIG_DFL);
    signal(SIGTTOU, SIG_DFL);
    signal(SIGTSTP, SIG_DFL);   // (exec le ferait aussi, cf. on_tstp)

    // Q3 : redirections, exactement comme lire3a.c au TP3
    if (in != NULL) {
        int fd = open(in, O_RDONLY);
        if (fd == -1) { fprintf(stderr, "minishell: %s: %s\n", in, strerror(errno)); exit(1); }
        dup2(fd, 0);
        close(fd);
    }
    if (out != NULL) {
        int fd = open(out, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd == -1) { fprintf(stderr, "minishell: %s: %s\n", out, strerror(errno)); exit(1); }
        dup2(fd, 1);
        close(fd);
    }

    // Q1 : execlp cherche cmd dans le PATH, comme un vrai shell. On passe
    // cmd en argv[0] et aucun autre argument.
    execlp(cmd, cmd, (char*)NULL);

    // Q1 : on n'arrive ici que si exec a échoué
    if (errno == ENOENT)
        fprintf(stderr, "minishell: %s: command not found\n", cmd);
    else
        fprintf(stderr, "minishell: %s: %s\n", cmd, strerror(errno));
    exit(127);              // même code que sh pour « commande introuvable »
}


// ------------------------------------------------------------ dans le père

// Attend le processus pid lancé en avant-plan, et met à jour $?.
// WUNTRACED (Q8) : waitpid rend aussi la main quand le fils est SUSPENDU,
// et pas seulement quand il se termine.
//   group : 1 si pid a son propre groupe (job venant de &)
void wait_fg(pid_t pid, int group)
{
    int st;
    while (waitpid(pid, &st, WUNTRACED) == -1) {
        if (errno != EINTR) { perror("[waitpid]"); return; }
    }

    if (WIFSTOPPED(st)) {
        // Q8 : <CTRL-Z> a suspendu le processus en avant-plan
        if (job_pid != 0) {
            // Pas de place pour un 2e job : on refuse la suspension
            fprintf(stderr, "\nminishell: un seul job à la fois, <CTRL-Z> refusé\n");
            kill(-getpgid(pid), SIGCONT);
            wait_fg(pid, group);
            return;
        }
        job_pid = pid;  job_stopped = 1;  job_group = group;
        fprintf(stderr, "\n[suspendu] %d\n", pid);
        last_status = 128 + WSTOPSIG(st);
    } else if (WIFEXITED(st)) {
        last_status = WEXITSTATUS(st);
    } else if (WIFSIGNALED(st)) {
        // Tué par un signal : $? = 128 + numéro du signal, comme sh
        last_status = 128 + WTERMSIG(st);
        if (WTERMSIG(st) == SIGINT) fprintf(stderr, "\n");
    }
}

// Q1 : commande en avant-plan
void run_fg(const char* cmd)
{
    pid_t pid = fork();
    if (pid == -1) { perror("[fork]"); return; }
    if (pid == 0) child(cmd, 0, redir_in, redir_out);
    wait_fg(pid, 0);
}

// Q4 : commande en arrière-plan. On n'attend pas.
void run_bg(const char* cmd)
{
    if (job_pid != 0) {
        fprintf(stderr, "minishell: un processus est déjà en arrière-plan (%d)\n", job_pid);
        last_status = 1;
        return;
    }
    pid_t pid = fork();
    if (pid == -1) { perror("[fork]"); return; }
    if (pid == 0) child(cmd, 1, redir_in, redir_out);
    // Le père fait AUSSI le setpgid : on ne sait pas qui, du père ou du
    // fils, s'exécute en premier, et le groupe doit exister avant un
    // éventuel fg. (S'il échoue parce que le fils a déjà fait exec, c'est
    // que le fils l'a déjà fait lui-même.)
    setpgid(pid, pid);
    job_pid = pid;  job_stopped = 0;  job_group = 1;
    fprintf(stderr, "[1] %d\n", pid);
    last_status = 0;
}

// Q6 : cmd1 | cmd2. La redirection < s'applique à cmd1, la redirection >
// à cmd2 (comme « <in cmd1 | cmd2 >out » en sh).
void run_pipe(const char* cmd1, const char* cmd2)
{
    int p[2];
    if (pipe(p) == -1) { perror("[pipe]"); return; }

    pid_t pid1 = fork();
    if (pid1 == -1) { perror("[fork]"); close(p[0]); close(p[1]); return; }
    if (pid1 == 0) {
        dup2(p[1], 1);              // stdout de cmd1 -> le pipe
        close(p[0]); close(p[1]);
        child(cmd1, 0, redir_in, NULL);
    }

    pid_t pid2 = fork();
    if (pid2 == -1) { perror("[fork]"); close(p[0]); close(p[1]); waitpid(pid1, NULL, 0); return; }
    if (pid2 == 0) {
        dup2(p[0], 0);              // stdin de cmd2 <- le pipe
        close(p[0]); close(p[1]);
        child(cmd2, 0, NULL, redir_out);
    }

    // Le père DOIT fermer les deux extrémités (TP4, exercice 2) :
    // - s'il gardait p[1], cmd2 ne verrait jamais la fin du pipe ;
    // - s'il gardait p[0], cmd1 n'aurait jamais SIGPIPE quand cmd2 s'arrête
    //   (« |top » puis « head » ne se terminerait pas).
    close(p[0]);
    close(p[1]);

    // $? = statut de cmd2, le dernier du pipe, comme sh.
    // Limite : <CTRL-Z> n'est pas géré pour un pipe (il faudrait suspendre
    // et reprendre les DEUX processus ensemble) : on les relance aussitôt.
    int st = 0;
    while (waitpid(pid1, &st, WUNTRACED) > 0 && WIFSTOPPED(st)) kill(pid1, SIGCONT);
    while (waitpid(pid2, &st, WUNTRACED) > 0 && WIFSTOPPED(st)) kill(pid2, SIGCONT);
    if (WIFEXITED(st))        last_status = WEXITSTATUS(st);
    else if (WIFSIGNALED(st)) last_status = 128 + WTERMSIG(st);
}

// Q5/Q8 : fg
void run_fg_job(void)
{
    if (job_pid == 0) {
        fprintf(stderr, "minishell: fg: pas de processus en arrière-plan\n");
        last_status = 1;
        return;
    }
    pid_t pid   = job_pid;
    int   group = job_group;
    job_pid = 0;                    // il n'est plus un job : il passe en avant-plan

    // Q8 : un processus lancé avec & est dans son propre groupe : <CTRL-C>
    // et <CTRL-Z> ne lui parviennent pas. On donne le terminal à SON groupe
    // avec tcsetpgrp : c'est lui qui recevra les signaux du clavier.
    if (group && interactive)
        tcsetpgrp(0, getpgid(pid));

    // Le relance s'il était suspendu (<CTRL-Z>, ou SIGTTIN s'il a voulu lire
    // le terminal en arrière-plan). Sans effet s'il tournait déjà.
    // On envoie SIGCONT à tout son GROUPE (pid négatif, man 2 kill), pas
    // seulement à lui : <CTRL-Z> a aussi suspendu ses propres fils (par
    // exemple le sleep lancé par un script). Si on ne relançait que le
    // script, il attendrait pour toujours son fils resté suspendu.
    // (Pour un job suspendu en avant-plan, le groupe est celui de
    // minishell : SIGCONT ne lui fait rien, puisqu'il tourne.)
    kill(-getpgid(pid), SIGCONT);
    wait_fg(pid, group);

    // On reprend le terminal pour minishell. Comme minishell n'est plus
    // dans le groupe en avant-plan, tcsetpgrp lui enverrait SIGTTOU
    // (qui suspend par défaut) : c'est pour cela qu'il ignore SIGTTOU.
    if (group && interactive)
        tcsetpgrp(0, getpgrp());
}

// Q4 : signale la fin d'un job en arrière-plan (sans bloquer : WNOHANG)
void check_job(void)
{
    int st;
    if (job_pid != 0 && !job_stopped && waitpid(job_pid, &st, WNOHANG) == job_pid) {
        fprintf(stderr, "[1] terminé %d (statut %d)\n", job_pid,
                WIFEXITED(st) ? WEXITSTATUS(st) : 128 + WTERMSIG(st));
        job_pid = 0;
    }
}

// Q3 : les redirections ne valent que pour UNE commande
void clear_redirs(void)
{
    free(redir_in);  redir_in  = NULL;
    free(redir_out); redir_out = NULL;
}


// ------------------------------------------------------------ boucle

int main(void)
{
    char line[1024];

    interactive = isatty(0);

    // Q7 : minishell ignore SIGINT ; Q8 : il attrape SIGTSTP et ignore
    // SIGTTOU (voir run_fg_job).
    signal(SIGINT,  SIG_IGN);
    signal(SIGTSTP, on_tstp);
    signal(SIGTTOU, SIG_IGN);

    while (1) {
        check_job();
        if (interactive) fprintf(stderr, "minishell$ ");

        // Q1 : arrêt sur fin de fichier (<CTRL-D>)
        if (fgets(line, sizeof(line), stdin) == NULL) {
            if (interactive) fprintf(stderr, "\n");
            break;
        }

        // Enlève le '\n' final et les blancs autour de la commande
        size_t n = strlen(line);
        while (n > 0 && (line[n-1] == '\n' || line[n-1] == ' ' || line[n-1] == '\t'))
            line[--n] = '\0';
        char* cmd = line;
        while (*cmd == ' ' || *cmd == '\t') cmd += 1;
        if (*cmd == '\0') continue;             // ligne vide

        if (strcmp(cmd, "exit") == 0) {         // Q1
            break;
        } else if (strcmp(cmd, "$$") == 0) {    // Q2
            printf("%d\n", getpid());
            fflush(stdout);
        } else if (strcmp(cmd, "$?") == 0) {    // Q2
            printf("%d\n", last_status);
            fflush(stdout);
        } else if (strcmp(cmd, "fg") == 0) {    // Q5
            run_fg_job();
        } else if (cmd[0] == '>' || cmd[0] == '<') {   // Q3
            if (cmd[1] == '\0') {
                fprintf(stderr, "minishell: %c: nom de fichier manquant\n", cmd[0]);
                continue;
            }
            char** r = (cmd[0] == '>') ? &redir_out : &redir_in;
            free(*r);                   // une 2e redirection remplace la 1re
            *r = strdup(cmd + 1);
        } else if (cmd[0] == '|') {             // Q6 : on garde cmd1 pour la ligne suivante
            free(pipe_cmd);
            pipe_cmd = strdup(cmd + 1);
        } else if (cmd[0] == '&') {             // Q4
            run_bg(cmd + 1);
            clear_redirs();
        } else if (pipe_cmd != NULL) {          // Q6 : 2e moitié du pipe
            run_pipe(pipe_cmd, cmd);
            free(pipe_cmd);
            pipe_cmd = NULL;
            clear_redirs();
        } else {                                // Q1
            // fflush avant fork : ce qui est dans le tampon de stdout serait
            // sinon copié dans le fils, et écrit deux fois.
            fflush(stdout);
            run_fg(cmd);
            clear_redirs();
        }
    }

    clear_redirs();
    free(pipe_cmd);
    return 0;
}
