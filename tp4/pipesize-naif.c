// tags : @write @pipe @fflush @exit #interblocage
// mots-clés : capacité d'un pipe, write bloquant, pipe plein, personne ne lit, TP4 ex3
// usage    : pipesize-naif
// fonction : exercice 3 Q1. Crée un pipe non nommé et y écrit un octet à
//            la fois, en affichant avant chaque écriture le nombre
//            d'octets déjà écrits. Personne ne lit le pipe : quand il
//            est plein, write() BLOQUE et le dernier nombre affiché est
//            la taille du pipe.
//   statut : ne se termine jamais tout seul (<CTRL-C> pour arrêter)
//
// compilation : gcc -Wall -Wextra -o pipesize-naif pipesize-naif.c
// test        : ./pipesize-naif              # puis <CTRL-C> : dernier = 65536
//               ./pipesize-naif > n.txt & sleep 1 ; kill $! ; tail -1 n.txt

#include <stdio.h>      // printf, perror
#include <stdlib.h>     // exit
#include <unistd.h>     // pipe, write

int main(void)
{
    int fd[2];          // fd[0] : lecture, fd[1] : écriture (diapo 23)

    // a. Création du pipe
    if (pipe(fd) == -1) {
        perror("[pipe]");
        exit(1);
    }

    // b. Boucle infinie : un caractère par tour
    for (long n = 0; ; n += 1) {
        // c. Affiche AVANT l'écriture le nombre d'octets déjà écrits.
        //    fflush : sans lui, si stdout n'est pas un terminal, les
        //    nombres resteraient dans le tampon de la libc au moment du
        //    blocage, et on ne verrait pas les derniers.
        printf("%ld\n", n);
        fflush(stdout);

        // Bloque dès que le pipe est plein, puisqu'aucun lecteur ne le
        // vide. Remarque : fd[0] reste ouvert dans CE processus, donc il
        // existe bien un lecteur pour le noyau -> pas de SIGPIPE.
        if (write(fd[1], "x", 1) == -1) {
            perror("[write]");
            exit(2);
        }
    }
}
