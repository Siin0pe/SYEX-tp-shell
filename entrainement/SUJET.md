# Entraînement : contrôle de programmation système en C

Sujet d'entraînement, dans le format des exercices marqués « examen » des TP et des partiels 2022 à 2026. Il couvre les flux libc et noyau, `fork`/`wait`, les sorties possibles, les pipes, `dup2`/`exec`, les signaux (`kill`, `pause`, `alarm`) et les threads.

- **Durée conseillée : 2 h 15.** Barème indicatif sur 20 : exercice 1 (5 pts, 30 min), exercice 2 (6 pts, 40 min), exercice 3 (5 pts, 35 min), exercice 4 (4 pts, 30 min).
- Les questions sont du niveau des annales : chacune a un équivalent dans un partiel de 2022 à 2026 ou dans un exercice « examen » des TP.
- Les programmes suivent les usages standards d'Unix : messages d'erreur sur la sortie d'erreur, codes de retour non nuls en cas d'erreur, retours des appels système testés.
- Le programme de l'exercice 2 et le squelette de l'exercice 3 sont dans `squelettes/`.
- **Ne pas ouvrir `corrige/` avant d'avoir fini.** Le corrigé est dans `corrige/CORRIGE.md`, avec les programmes complets et testés.

Compilation : `gcc -Wall -Wextra -o prog prog.c` (ajouter `-pthread` à l'exercice 4, question 4).

---

## Exercice 1 - Flux libc : remplacer les tabulations (5 points)

On veut écrire un programme `expand_tabs` qui recopie un flux sur la sortie standard en remplaçant chaque tabulation `'\t'` par des espaces. Une tabulation est remplacée par **au moins un** espace, et par autant d'espaces qu'il faut pour que le caractère suivant soit écrit dans une colonne **multiple de 8**. Les colonnes sont numérotées à partir de 0, et chaque `'\n'` remet la colonne à 0.

On utilisera des flux libc pour répondre aux questions.

Exemple d'exécution (les `.` représentent les espaces produits) :

```
sh$ printf 'a\tb\n1234567\tz\n12345678\ty\n' | ./expand_tabs
a.......b
1234567.z
12345678........y
```

1. Dans un premier temps, on utilise les flux standards d'entrée et de sortie. Donner le code de `expand_tabs.c`.
   *note :* il est recommandé de lire les caractères un par un grâce à `fread`.

2. Adapter le code pour que l'entrée soit lue dans un fichier dont le nom est passé en argument. Sans argument, ou avec l'argument `-`, le programme lit l'entrée standard. Le programme doit se terminer avec :
   - le statut 1 et le message `usage: expand_tabs [file]` s'il reçoit plus d'un argument ;
   - le statut 2 et un message de la forme `expand_tabs: cannot open 'f': No such file or directory` si le fichier ne peut pas être ouvert.

3. On lance `./expand_tabs prog.c > prog.c`. Que contient `prog.c` après l'exécution ? Expliquer précisément pourquoi.

4. On réécrit le programme avec des flux noyau (`read` et `write`), toujours en lisant un caractère à la fois. Le programme reste correct, mais il est beaucoup plus lent sur un gros fichier. Expliquer pourquoi, et proposer une correction.

---

## Exercice 2 - fork, sorties possibles, pipe et signal (6 points)

*(même format que le partiel 2026, exercice 3, et le partiel 2023, exercice 4)*

Considérons le programme `squelettes/abcdef.c` ci-dessous (les numéros de lignes sont en commentaire).

```c
int main(void) {
    pid_t f1 = fork();                                  /* l. 9  */
    if (f1 == 0) {                                      /* fils1 */
        pid_t pf = fork();                              /* l. 11 */
        if (pf == 0) {                                  /* petit-fils */
            write(1, "D ", 2);                          /* l. 13 */
            exit(0);
        }
        write(1, "B ", 2);                              /* l. 16 */
        waitpid(pf, NULL, 0);                           /* l. 17 */
        write(1, "C ", 2);                              /* l. 18 */
        exit(0);
    }
    write(1, "A ", 2);                                  /* l. 21 */
    pid_t f2 = fork();                                  /* l. 22 */
    if (f2 == 0) {                                      /* fils2 */
        write(1, "E ", 2);                              /* l. 24 */
        exit(0);
    }
    waitpid(f1, NULL, 0);                               /* l. 27 */
    write(1, "F ", 2);                                  /* l. 28 */
    waitpid(f2, NULL, 0);                               /* l. 29 */
    write(1, "\n", 1);                                  /* l. 30 */
    return 0;
}
```

1. a. Dessiner l'arbre des processus créés.
   b. Quelles lettres sont **toujours** écrites dans le même ordre l'une par rapport à l'autre ? Justifier chaque contrainte par une ligne du programme.
   c. Combien y a-t-il de sorties possibles ? En donner au moins cinq, dont une qui commence par `D`.
   d. Le père n'attend jamais le petit-fils. Pourquoi `F` est-il pourtant toujours écrit après `D` ? Et pourquoi `\n` est-il toujours écrit en dernier ?

2. On veut que `E` soit **toujours** écrit avant `D`, en utilisant **un pipe** et uniquement des flux noyau.
   a. Où le pipe doit-il être créé ? Justifier.
   b. Indiquer les lignes à ajouter dans chaque processus (père, fils1, petit-fils, fils2), `close` compris.
   c. Que se passerait-il si le père oubliait de fermer le bout d'écriture du pipe et que fils2 mourait avant d'écrire ?
   d. Donner toutes les sorties possibles du programme modifié.

3. On repart du programme d'origine. On veut maintenant que `B` soit **toujours** écrit après `E`, cette fois avec **un signal** : fils1 attend le signal `SIGUSR1`, que fils2 lui envoie après avoir écrit `E`.
   a. Comment fils2 connaît-il le PID de fils1 ?
   b. Écrire le gestionnaire de signal et indiquer **où** il doit être installé. Que se passerait-il s'il était installé par fils1, juste avant d'attendre ?
   c. Écrire les lignes à ajouter dans fils1 et dans fils2.
   d. Donner toutes les sorties possibles du programme modifié.

---

## Exercice 3 - pipe, dup2, exec et timeout (5 points)

*(même format que le partiel 2024, exercice 4, et le partiel 2025, exercice 4)*

On veut écrire en C l'équivalent de la commande shell suivante, qui compte les lignes d'un fichier qui ne sont pas des commentaires :

```sh
grep -v '^#' file | wc -l
```

On complète pour cela le squelette `squelettes/count_code.c` :

```c
int pipefd[2];
pid_t left, right;

/* exécute  grep -v '^#' file  avec la sortie standard dans le pipe */
void left_child(const char *file) {
    /* TODO */
}

/* exécute  wc -l  avec l'entrée standard dans le pipe */
void right_child(void) {
    /* TODO */
}

/* Q4 : gestionnaire de SIGALRM */
/* TODO */

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s file\n", argv[0]);
        exit(1);
    }

    /* TODO : créer le pipe, créer les deux fils */

    /* TODO : ce que le père doit faire avant d'attendre */

    int st;
    /* TODO : attendre right et afficher "FAIL: wc exited with N" si son code de retour N est non nul */
    /* TODO : attendre left  et afficher "FAIL: grep exited with N" si son code de retour N est non nul */

    return 0;
}
```

Exemple d'exécution :

```
sh$ cat code.txt
# commentaire
int x;
#include
return 0;
sh$ ./count_code code.txt
2
```

1. Compléter `left_child` et `right_child`. Si `exec` échoue, le fils affiche un message d'erreur et se termine avec le code 127.
2. Compléter `main` (sans la question 4).
3. a. Combien de processus existent pendant que la commande s'exécute (sans compter le shell) ? Lesquels ?
   b. Le père oublie `close(pipefd[1])`. Que se passe-t-il ? Même question si c'est `right_child` qui l'oublie.
4. On veut que le programme ne reste jamais bloqué plus de 5 secondes, par exemple si `file` est un pipe nommé dans lequel personne n'écrit :
   ```
   sh$ mkfifo fifo
   sh$ ./count_code fifo          # rend la main au bout de 5 s
   FAIL: timeout
   ```
   Au bout de 5 secondes, les deux fils doivent être tués et le père doit afficher `FAIL: timeout`. Compléter le programme avec `alarm` et un gestionnaire de `SIGALRM`.

---

## Exercice 4 - Recherche parallèle : processus puis threads (4 points)

*(même format que le partiel 2022, exercice 5, le partiel 2023, exercice 5, et le TP5, exercices 3 et 6)*

On veut écrire un programme `grep_par motif f1 f2 ... fn` qui compte, pour chaque fichier, le nombre de lignes qui contiennent la chaîne `motif`. Chaque fichier est traité **en parallèle** par un fils différent.

```
sh$ ./grep_par erreur f1 f2 f3 absent
./grep_par: cannot open 'absent'
f1: 2
f2: 0
f3: 1000
total: 1002
sh$ echo $?
2
```

Contraintes :
- le père crée un **seul** pipe, avant les `fork` ;
- chaque fils traite un fichier (avec `fopen`, `fgets` et `strstr`, en supposant les lignes de moins de 4096 caractères), puis envoie son résultat au père dans le pipe sous la forme d'un `struct res { int idx; long n; }`, où `idx` est le numéro du fichier et `n` le nombre de lignes, ou -1 si le fichier ne peut pas être ouvert ;
- le père affiche les résultats **dans l'ordre des arguments**, puis le total. Il se termine avec le statut 2 si un fichier n'a pas pu être ouvert, et 0 sinon.

1. Écrire `grep_par.c`.
2. Pourquoi ne transmet-on pas le résultat de chaque fils par son code de retour (`exit(n)` puis `WEXITSTATUS`) ? Donner un exemple qui donnerait un résultat faux.
3. a. Pourquoi chaque fils envoie-t-il `idx`, et pas seulement `n` ?
   b. Le père lit les résultats avec `while (read(p[0], &r, sizeof(r)) == sizeof(r))`. Quelle ligne est indispensable pour que cette boucle se termine, et où doit-elle être placée ?
4. Écrire `grep_par_threads.c`, la même chose avec un **thread** par fichier. Chaque thread range son résultat dans une structure qui lui est propre, et ajoute aussi ce résultat à une variable globale `total`. Pourquoi faut-il un mutex pour `total` ?
5. On lance `./grep_par erreur $(find / -name '*.log' 2>/dev/null)`, ce qui fait plusieurs milliers de fichiers. Quel problème pose le programme de la question 1 ?

---

## Pour tester ses réponses

```sh
# exercice 1 : doit afficher exactement la même chose que la commande expand
printf 'a\tb\n\tx\n1234567\tz\n12345678\ty\n\t\tdeux\n' > in.txt
./expand_tabs in.txt | diff - <(expand in.txt) && echo OK

# exercice 2 : lancer 2000 fois et compter les sorties différentes
for i in $(seq 2000); do ./abcdef; done | sort | uniq -c | sort -rn

# exercice 3
printf '# commentaire\nint x;\n#include\nreturn 0;\n' > code.txt
./count_code code.txt ; grep -v '^#' code.txt | wc -l
mkfifo fifo ; time ./count_code fifo

# exercice 4
printf 'erreur 1\nok\nerreur 2\n' > f1 ; printf 'rien\n' > f2 ; seq 1 1000 | sed 's/^/erreur /' > f3
./grep_par erreur f1 f2 f3 absent ; echo "statut $?"
```
