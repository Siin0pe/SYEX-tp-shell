// tags : @kill @exit #table-signaux
// mots-clés : envoyer un signal, mini kill, nom ou numéro du signal, SIGUSR1, strsignal, TP4 ex1
// usage    : sigsend signum pid | sigsend sig pid | sigsend SIGsig pid
// fonction : envoie le signal donné (numéro ou nom, ex. 10, usr1, SIGUSR1)
//            au processus pid. C'est un mini "kill".
//   statut : 0 si le signal est parti, 1 usage, 2 signal invalide,
//            3 pid invalide, 4 échec de kill (errno donne la raison)
//
// compilation : gcc -Wall -Wextra -o sigsend sigsend.c
// test        : ./sigsend hup <pid> ; ./sigsend 10 <pid> ; ./sigsend STOP <pid>
//
// Fichier fourni (/pub/FISE_OSSE11/syscall/sigsend.c). Seuls changements :
//   - le TODO : l'appel kill(pid, signum) (diapo 17 de 5_processus.pdf) ;
//   - signal_atoi accepte aussi le préfixe "SIG" (voir le commentaire).

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>
#include <signal.h>
#include <string.h>
#include <errno.h>


const char* signal_itoa(int signum);
int         signal_atoi(const char* define);
void        signal_print();
int         isnumber(const char* p);

int main(int argc, char* argv[]) {
    int signum = -1;
    int pid    = 0;

    if (argc != 3) {
        fprintf(stderr, "usage: %s signum pid\n", argv[0]);
        fprintf(stderr, "usage: %s sig    pid\n", argv[0]);
        fprintf(stderr, "usage: %s SIGsig pid\n", argv[0]);
        exit(1);
    }
    
    if (isnumber(argv[1])) signum = strtol(argv[1], NULL, 10);
    else                   signum = signal_atoi(argv[1]);
    if (signum<0 || 22<signum) {
        fprintf(stderr, "%d is not a valid signal number\n", signum);
        exit(2);
    }

    if (isnumber(argv[2])) pid = strtol(argv[2], NULL, 10);
    if (pid < 2) {
        fprintf(stderr, "%s is not a valid pid\n", argv[2]);
        exit(3);
    }

    /* sends the signal signum to the process pid */
    // kill(pid, sig) : envoie sig au processus pid (man 2 kill).
    // Malgré son nom, kill ne tue pas forcément : il ENVOIE un signal,
    // et c'est le gestionnaire du destinataire qui décide quoi faire.
    // Renvoie 0 si succès, -1 si échec (pid inexistant -> ESRCH,
    // processus d'un autre utilisateur -> EPERM).
    int status = kill(pid, signum);
    if (status == -1) {
        fprintf(stderr, "cannot send %s (%d) to process %d: %s\n",
                signal_itoa(signum), signum, pid, strerror(errno));
        exit(4);
    }

    return 0;
}

const char* signal_itoa(int signum) {
    switch (signum) {
        case SIGHUP : return "SIGHUP ";
        case SIGINT : return "SIGINT ";
        case SIGQUIT: return "SIGQUIT";
        case SIGILL : return "SIGILL ";
        case SIGABRT: return "SIGABRT";
        case SIGFPE : return "SIGFPE ";
        case SIGKILL: return "SIGKILL";
        case SIGSEGV: return "SIGSEGV";
        case SIGPIPE: return "SIGPIPE";
        case SIGALRM: return "SIGALRM";
        case SIGTERM: return "SIGTERM";
        case SIGUSR1: return "SIGUSR1";
        case SIGUSR2: return "SIGUSR2";
        case SIGCHLD: return "SIGCHLD";
        case SIGCONT: return "SIGCONT";
        case SIGSTOP: return "SIGSTOP";
        case SIGTSTP: return "SIGTSTP";
        case SIGTTIN: return "SIGTTIN";
        case SIGTTOU: return "SIGTTOU";
        default     : return "???????";
    }
}

int signal_atoi(const char* define) {
    char sigstr[100], *p;
    strncpy(sigstr, define, sizeof(sigstr)-1); sigstr[99] = '\0';
    for (p=sigstr ; *p ; p++) 
        if ('a'<=*p && *p<='z') *p += 'A' - 'a';

    // Ajout : on saute un éventuel préfixe "SIG". strstr("HUP", sigstr)
    // cherche sigstr DANS "HUP" : "SIGHUP" n'y est pas, donc la forme
    // "SIGsig" annoncée par l'usage ne marchait pas sans ce saut.
    p = sigstr;
    if (strncmp(p, "SIG", 3) == 0) p += 3;
    memmove(sigstr, p, strlen(p) + 1);

    if (strstr("HUP", sigstr) != 0) return SIGHUP ;
    if (strstr("INT", sigstr) != 0) return SIGINT ;
    if (strstr("QUIT",sigstr) != 0) return SIGQUIT;
    if (strstr("ILL", sigstr) != 0) return SIGILL ;
    if (strstr("ABRT",sigstr) != 0) return SIGABRT;
    if (strstr("FPE", sigstr) != 0) return SIGFPE ;
    if (strstr("KILL",sigstr) != 0) return SIGKILL;
    if (strstr("SEGV",sigstr) != 0) return SIGSEGV;
    if (strstr("PIPE",sigstr) != 0) return SIGPIPE;
    if (strstr("ALRM",sigstr) != 0) return SIGALRM;
    if (strstr("TERM",sigstr) != 0) return SIGTERM;
    if (strstr("USR1",sigstr) != 0) return SIGUSR1;
    if (strstr("USR2",sigstr) != 0) return SIGUSR2;
    if (strstr("CHLD",sigstr) != 0) return SIGCHLD;
    if (strstr("CONT",sigstr) != 0) return SIGCONT;
    if (strstr("STOP",sigstr) != 0) return SIGSTOP;
    if (strstr("TSTP",sigstr) != 0) return SIGTSTP;
    if (strstr("TTIN",sigstr) != 0) return SIGTTIN;
    if (strstr("TTOU",sigstr) != 0) return SIGTTOU;
    fprintf(stderr, "unknown signal '%s'\n", define);
    return -1;
}

void signal_print() {
    printf("signal SIGHUP = %d\n",SIGHUP  );
    printf("signal SIGINT = %d\n",SIGINT  );
    printf("signal SIGQUIT= %d\n",SIGQUIT );
    printf("signal SIGILL = %d\n",SIGILL  );
    printf("signal SIGABRT= %d\n",SIGABRT );
    printf("signal SIGFPE = %d\n",SIGFPE  );
    printf("signal SIGKILL= %d\n",SIGKILL );
    printf("signal SIGSEGV= %d\n",SIGSEGV );
    printf("signal SIGPIPE= %d\n",SIGPIPE );
    printf("signal SIGALRM= %d\n",SIGALRM );
    printf("signal SIGTERM= %d\n",SIGTERM );
    printf("signal SIGUSR1= %d\n",SIGUSR1 );
    printf("signal SIGUSR2= %d\n",SIGUSR2 );
    printf("signal SIGCHLD= %d\n",SIGCHLD );
    printf("signal SIGCONT= %d\n",SIGCONT );
    printf("signal SIGSTOP= %d\n",SIGSTOP );
    printf("signal SIGTSTP= %d\n",SIGTSTP );
    printf("signal SIGTTIN= %d\n",SIGTTIN );
    printf("signal SIGTTOU= %d\n",SIGTTOU );
}

int isnumber(const char* p) {
    for ( ; *p ; p+=1 )
        if (*p<'0' || '9'<*p)
            return 0;
    return 1;
}
