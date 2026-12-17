// tags : @open @read @close @lseek @fork @wait @exit %decoupage-n %code-retour
// mots-clés : wc -l parallèle, résultat par code de retour, WEXITSTATUS, limite 255, TP5 ex3
// usage    : wc-par-v2 f
// fonction : exercice 3 Q4. Comme wc-par-v1, mais chaque fils se termine
//            avec comme code de retour son nombre de '\n'. Le père
//            récupère ces codes avec wait + WEXITSTATUS et affiche la somme.
//            ATTENTION : faux dès qu'un fils compte plus de 255 lignes
//            (voir README, Q5).
//   statut : 0, 1 usage, 2 fichier illisible, 3 fork impossible
//
// compilation : gcc -Wall -Wextra -o wc-par-v2 wc-par-v2.c
// test        : seq 100 > t ; wc -l t ; ./wc-par-v2 t        # 100 (juste)
//               seq 10000 > t ; wc -l t ; ./wc-par-v2 t      # faux

#include <stdio.h>      // printf, fprintf, perror
#include <stdlib.h>     // exit
#include <unistd.h>     // fork, read, lseek, close
#include <fcntl.h>      // open
#include <sys/wait.h>   // wait, WIFEXITED, WEXITSTATUS
#include <string.h>     // strerror
#include <errno.h>      // errno

#define NFILS 4

// Compte les '\n' de la plage [begin, end[ du fichier file.
// Renvoie -1 en cas d'erreur (message déjà affiché).
// Chaque fils fait son PROPRE open : il a donc sa propre position dans le
// fichier. Si le père ouvrait f avant les fork, les 4 fils partageraient
// la même position, et leurs lseek se marcheraient dessus.
long count_newlines(const char* file, off_t begin, off_t end)
{
    int fd = open(file, O_RDONLY);
    if (fd == -1) {
        fprintf(stderr, "open %s: %s\n", file, strerror(errno));
        return -1;
    }
    // On se place au début de la plage
    if (lseek(fd, begin, SEEK_SET) == -1) {
        fprintf(stderr, "lseek %s: %s\n", file, strerror(errno));
        close(fd);
        return -1;
    }

    // Lecture par blocs de 64 Kio : lire octet par octet ferait un appel
    // système par octet, ce qui est extrêmement lent sur 200 Mo.
    char buf[65536];
    long nl = 0;
    off_t reste = end - begin;          // octets qu'il reste à lire
    while (reste > 0) {
        size_t n = reste < (off_t)sizeof(buf) ? (size_t)reste : sizeof(buf);
        ssize_t lu = read(fd, buf, n);
        if (lu == -1) {
            fprintf(stderr, "read %s: %s\n", file, strerror(errno));
            close(fd);
            return -1;
        }
        if (lu == 0) break;             // fin de fichier (fichier raccourci entre-temps)
        for (ssize_t k = 0; k < lu; k += 1)
            if (buf[k] == '\n') nl += 1;
        reste -= lu;
    }
    close(fd);
    return nl;
}

int main(int argc, char* argv[])
{
    if (argc != 2) {
        fprintf(stderr, "usage: %s file\n", argv[0]);
        exit(1);
    }

    int fd = open(argv[1], O_RDONLY);
    if (fd == -1) {
        fprintf(stderr, "%s: %s: %s\n", argv[0], argv[1], strerror(errno));
        exit(2);
    }
    off_t sz = lseek(fd, 0, SEEK_END);
    close(fd);
    if (sz == -1) {
        fprintf(stderr, "%s: %s: %s\n", argv[0], argv[1], strerror(errno));
        exit(2);
    }

    for (int i = 0; i < NFILS; i += 1) {
        pid_t pid = fork();
        if (pid == -1) { perror("[fork]"); exit(3); }
        if (pid == 0) {
            long nl = count_newlines(argv[1], i * sz / NFILS, (i + 1) * sz / NFILS);
            // Q4 : le résultat est le code de retour. Défaut de l'approche :
            // une erreur (-1) ne peut pas être distinguée d'un compte. On
            // affiche le message et on renvoie 0 pour ne pas fausser la somme.
            if (nl == -1) exit(0);
            exit(nl);       // seuls les 8 bits de poids faible sont transmis !
        }
    }

    // Le père récupère les 4 codes de retour
    long total = 0;
    for (int i = 0; i < NFILS; i += 1) {
        int status;
        wait(&status);
        // WIFEXITED : le fils s'est terminé par exit (et pas tué par un
        // signal). WEXITSTATUS extrait alors le code passé à exit, réduit
        // modulo 256 (man 2 wait).
        if (WIFEXITED(status))
            total += WEXITSTATUS(status);
        else
            fprintf(stderr, "%s: un fils s'est terminé anormalement\n", argv[0]);
    }

    printf("%ld %s\n", total, argv[1]);
    return 0;
}
