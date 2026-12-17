// tags : @open @read @write @close @fork @wait @pipe @exit #close-oublie #q-ne-s-arrete-pas #q-ou-fermer #position-partagee %pipe-fils-vers-pere
// mots-clés : deux fils lisent le même fichier, recopier in vers out, père ne s'arrête pas, examen 2017, TP5 ex8
// usage    : copie2fils            (lit le fichier "in", écrit dans "out")
// fonction : exercice 8 (examen 2017), version CORRIGÉE du programme du
//            sujet. Deux fils lisent "in" octet par octet et envoient ce
//            qu'ils lisent dans un pipe. Le père recopie le pipe dans "out".
//            Les corrections sont repérées par Q3.
//   statut : 0 ; 1 à 5 selon l'appel qui échoue (comme dans le sujet)
//
// compilation : gcc -Wall -Wextra -o copie2fils copie2fils.c
// test        : seq 1000 > in ; : > out ; ./copie2fils ; cmp in out
//               (cmp peut signaler une différence : voir README, Q1)

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <fcntl.h>

void fils(int com[], int fin) {
    int ret;
    char c;

    // Q3 (pas indispensable, mais propre) : le fils ne lit pas le pipe
    close(com[0]);

    while ((ret = read(fin, &c, 1)) == 1) {
        if (write(com[1], &c, 1) == -1) { perror("[fils.write]"); exit(1); }
    }

    if (ret == -1) { perror("[fils.read]"); exit(2); }
    exit(0);
}

int main() {
    int ret;
    char c;
    int com[2];

    if (pipe(com) == -1) { perror("[pipe]"); exit(1); }

    // in est ouvert AVANT les fork : les deux fils partagent le MÊME flux,
    // donc la même position dans le fichier. Chaque octet est lu par un
    // seul des deux fils.
    int in  = open("in",  O_RDONLY);
    int out = open("out", O_WRONLY | O_TRUNC);     // pas de O_CREAT : out doit exister
    if (in == -1 || out == -1) { perror("[open]"); exit(2); }

    if ((ret = fork()) == -1) { perror("[fork]"); exit(3); }
    if (ret == 0) fils(com, in);

    if ((ret = fork()) == -1) { perror("[fork]"); exit(4); }
    if (ret == 0) fils(com, in);

    // Q3 : LA correction. Le père ferme son extrémité d'écriture : quand
    // les deux fils auront terminé (et donc fermé la leur), le pipe n'aura
    // plus aucun écrivain, et read renverra 0 (fin de fichier).
    // Sans ce close, le père est lui-même un écrivain du pipe : son read
    // bloque pour toujours une fois le pipe vidé.
    close(com[1]);
    close(in);          // le père ne lit pas in lui-même

    while ((ret = read(com[0], &c, 1)) == 1) {
        if (write(out, &c, 1) == -1) { perror("[write]"); exit(5); }
    }

    // Q3 (propreté) : attendre les fils et fermer les flux
    wait(NULL);
    wait(NULL);
    close(com[0]);
    close(out);
    return 0;
}
