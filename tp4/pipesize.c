// tags : @write @close @pipe @fcntl @exit #non-bloquant
// mots-clés : capacité d'un pipe, O_NONBLOCK, EAGAIN, F_GETPIPE_SZ, 65536, TP4 ex3
// usage    : pipesize
// fonction : exercice 3 Q2. Taille d'un pipe non nommé, sans blocage :
//            on passe l'extrémité d'écriture en mode NON BLOQUANT avec
//            fcntl, puis on écrit jusqu'à ce que write() échoue avec
//            errno == EAGAIN (« le pipe est plein, réessayez plus tard »).
//   statut : 0, ou 1/2/3 si un appel système échoue
//
// compilation : gcc -Wall -Wextra -o pipesize pipesize.c
// test        : ./pipesize        # pipe size: 65536 bytes (64 Kio sous Linux)

#define _GNU_SOURCE     // pour F_GETPIPE_SZ (spécifique Linux), en bonus
#include <stdio.h>      // printf, fprintf, perror
#include <stdlib.h>     // exit
#include <unistd.h>     // pipe, write, close
#include <fcntl.h>      // fcntl, F_GETFL, F_SETFL, O_NONBLOCK
#include <errno.h>      // errno, EAGAIN
#include <string.h>     // strerror

int main(int argc, char* argv[])
{
    (void)argc;
    int fd[2];

    if (pipe(fd) == -1) {
        perror("[pipe]");
        exit(1);
    }

    // fcntl(fd, F_GETFL) lit les drapeaux d'état du flux (ceux de open :
    // O_WRONLY, O_APPEND...). On AJOUTE O_NONBLOCK avec un OU binaire,
    // pour ne pas effacer les autres, puis on les réécrit avec F_SETFL.
    int flags = fcntl(fd[1], F_GETFL);
    if (flags == -1 || fcntl(fd[1], F_SETFL, flags | O_NONBLOCK) == -1) {
        perror("[fcntl]");
        exit(2);
    }

    // En mode non bloquant, un write sur un pipe plein ne bloque plus :
    // il renvoie -1 avec errno = EAGAIN (man 2 write, man 7 pipe).
    long n = 0;
    while (write(fd[1], "x", 1) == 1)
        n += 1;

    if (errno != EAGAIN) {
        // Toute autre erreur est une vraie erreur
        fprintf(stderr, "%s: write: %s\n", argv[0], strerror(errno));
        exit(3);
    }

    printf("pipe size: %ld bytes\n", n);

    // Bonus Linux : le noyau donne directement la capacité du pipe
    printf("F_GETPIPE_SZ: %d bytes\n", fcntl(fd[1], F_GETPIPE_SZ));

    close(fd[0]);
    close(fd[1]);
    return 0;
}
