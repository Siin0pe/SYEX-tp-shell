// tags : @write @fork @wait @exit %fork-arbre #q-sorties-possibles
// mots-clés : ordre garanti, petit-fils fils père, comment ca va, wait, examen 2017, TP5 ex9
// usage    : greeting
// fonction : exercice 9 (examen 2017). Écrit "comment ca va ?" avec trois
//            processus : le petit-fils écrit "comment", le fils " ca ", le
//            père "va ?". L'ordre est garanti quel que soit l'ordonnancement :
//            chacun attend (wait) que son fils ait écrit avant d'écrire.
//            Seulement des flux noyau (write).
//   statut : 0, ou 1 si fork échoue
//
// compilation : gcc -Wall -Wextra -o greeting greeting.c
// test        : for i in $(seq 200) ; do ./greeting ; done | sort | uniq -c
//               # 200 comment ca va ?

#include <stdio.h>      // perror
#include <stdlib.h>     // exit
#include <unistd.h>     // fork, write
#include <sys/wait.h>   // wait

// Code du fils : crée le petit-fils, attend qu'il ait écrit, puis écrit
void fils(void)
{
    pid_t pid = fork();
    if (pid == -1) { perror("[fork]"); exit(1); }
    if (pid == 0) {
        // Petit-fils : il n'attend personne, il écrit en premier
        write(1, "comment", 7);
        exit(0);
    }
    // wait ne rend la main qu'une fois le petit-fils TERMINÉ, donc après
    // son write : " ca " sort forcément après "comment".
    wait(NULL);
    write(1, " ca ", 4);
    exit(0);
}

int main(void)
{
    pid_t pid = fork();
    if (pid == -1) { perror("[fork]"); exit(1); }
    if (pid == 0) fils();       // ne revient jamais (exit dans fils)

    // Le père attend son fils, qui lui-même a attendu le petit-fils
    wait(NULL);
    write(1, "va ?\n", 5);
    return 0;
}

// Usages standards d'Unix respectés : chaque processus attend ses propres
// fils (pas de zombie, et wait ne peut pas attendre un petit-fils), les
// erreurs de fork sont testées et affichées sur stderr, et le statut est
// 0 en cas de succès.
