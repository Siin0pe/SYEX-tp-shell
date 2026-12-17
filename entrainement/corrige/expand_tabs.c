// usage    : expand_tabs [file]      (sans argument, ou avec "-" : entrée standard)
// fonction : exercice 1. Recopie l'entrée sur la sortie standard en remplaçant
//            chaque tabulation par des espaces, jusqu'à la colonne multiple
//            de 8 suivante (comme la commande expand). Flux libc uniquement.
//   statut 0 : succès
//          1 : mauvais usage
//          2 : fichier impossible à ouvrir
//          3 : erreur de lecture
//
// compilation : gcc -Wall -Wextra -o expand_tabs expand_tabs.c

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#define TAB 8

int main(int argc, char *argv[]) {
    if (argc > 2) {
        fprintf(stderr, "usage: %s [file]\n", argv[0]);
        exit(1);
    }

    // Q2 : fichier en argument ("-" ou rien : entrée standard)
    FILE *in = stdin;
    if (argc == 2 && strcmp(argv[1], "-") != 0) {
        in = fopen(argv[1], "r");
        if (in == NULL) {
            fprintf(stderr, "%s: cannot open '%s': %s\n", argv[0], argv[1], strerror(errno));
            exit(2);
        }
    }

    char c;
    int col = 0;                      // colonne courante, 0 en début de ligne
    while (fread(&c, 1, 1, in) == 1) {
        if (c == '\t') {
            // au moins un espace, puis jusqu'au prochain multiple de TAB
            do {
                fwrite(" ", 1, 1, stdout);
                col++;
            } while (col % TAB != 0);
        } else {
            fwrite(&c, 1, 1, stdout);
            col = (c == '\n') ? 0 : col + 1;
        }
    }
    if (ferror(in)) {
        fprintf(stderr, "%s: read error: %s\n", argv[0], strerror(errno));
        exit(3);
    }
    if (in != stdin)
        fclose(in);
    return 0;
}
