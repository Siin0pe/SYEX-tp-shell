// tags : @fork @wait @sleep @exit %fork-n-fils
// mots-clés : trier en dormant, un fils par entier, ordre croissant, TP5 ex2
// usage    : sleepsort n1 n2 ... nk
// fonction : écrit les entiers positifs ni dans l'ordre croissant. Un fils
//            par entier : le fils i dort ni secondes puis écrit ni. Le
//            père attend tous ses fils.
//   statut : 0, 1 si un argument n'est pas un entier positif, 2 si fork échoue
//
// compilation : gcc -Wall -Wextra -o sleepsort sleepsort.c
// test        : ./sleepsort 3 1 5 4 3      # 1 3 3 4 5 (un par ligne, ~5 s)

#include <stdio.h>      // printf, fprintf, perror
#include <stdlib.h>     // exit, strtoul
#include <unistd.h>     // fork, sleep
#include <sys/wait.h>   // wait

// 1 si s ne contient que des chiffres (et au moins un), 0 sinon
int isNumber(const char* s)
{
    if (*s == '\0') return 0;
    for (; *s; s += 1)
        if (*s < '0' || '9' < *s) return 0;
    return 1;
}

int main(int argc, char* argv[])
{
    // On vérifie TOUS les arguments avant de créer le moindre fils
    for (int i = 1; i < argc; i += 1) {
        if (!isNumber(argv[i])) {
            fprintf(stderr, "%s: '%s' is not a positive integer\n", argv[0], argv[i]);
            exit(1);
        }
    }

    // Un fils par argument
    for (int i = 1; i < argc; i += 1) {
        pid_t pid = fork();
        if (pid == -1) {
            perror("[fork]");
            exit(2);
        }
        if (pid == 0) {
            // Fils : argv est une copie de celui du père, donc argv[i]
            // est toujours valide ici.
            unsigned int n = strtoul(argv[i], NULL, 10);
            sleep(n);
            printf("%u\n", n);
            // exit vide le tampon de printf avant de terminer. Le fils ne
            // doit surtout pas continuer la boucle : il créerait lui aussi
            // des fils.
            exit(0);
        }
        // Père : il ne fait rien de plus et passe à l'argument suivant
    }

    // Le père attend la fin de tous ses fils : wait renvoie -1 quand il
    // n'en reste plus aucun (errno = ECHILD).
    while (wait(NULL) != -1)
        ;

    return 0;
}
