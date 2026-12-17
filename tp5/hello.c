// tags : @write @fork @sleep @exit #orphelin #course #q-sorties-possibles
// mots-clés : hello world, sans attendre, prompt revient avant, orphelin, TP5 ex1
// usage    : hello
// fonction : exercice 1 Q1. Le père crée deux fils puis écrit "hello" et
//            se termine SANS les attendre. Le 1er fils écrit "\n" après
//            2 s, le 2e écrit " world" après 1 s.
//   statut : 0, ou 1 si fork échoue
//
// compilation : gcc -Wall -Wextra -o hello hello.c
// test        : ./hello      # "hello", le prompt revient, puis " world" et "\n"

#include <stdio.h>      // perror
#include <stdlib.h>     // exit
#include <unistd.h>     // fork, write, sleep

// Code d'un fils : attend nb secondes, écrit msg, se termine.
// exit(0) est indispensable : sans lui, le fils reviendrait dans main
// et exécuterait la suite du code du père (diapo 8).
void fils(unsigned int nb, const char* msg, int len)
{
    sleep(nb);
    write(1, msg, len);
    exit(0);
}

int main(void)
{
    // 1. Premier fils. fork renvoie 0 dans le fils, le PID du fils dans
    //    le père, -1 en cas d'échec (diapo 5).
    pid_t p1 = fork();
    if (p1 == -1) { perror("[fork]"); exit(1); }
    if (p1 == 0) fils(2, "\n", 1);

    // 2. Deuxième fils (seul le père arrive ici)
    pid_t p2 = fork();
    if (p2 == -1) { perror("[fork]"); exit(1); }
    if (p2 == 0) fils(1, " world", 6);

    // 3. Le père écrit tout de suite. write (flux noyau) plutôt que
    //    printf : pas de tampon libc, donc pas de risque qu'il soit
    //    dupliqué par fork ou écrit trop tard.
    write(1, "hello", 5);

    // 4. Le père se termine sans attendre ses fils. Le shell, qui
    //    n'attend QUE le père, réaffiche son prompt tout de suite :
    //    " world" et "\n" s'affichent APRÈS le prompt.
    return 0;
}
