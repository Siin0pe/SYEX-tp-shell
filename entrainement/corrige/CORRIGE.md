# Corrigé de l'entraînement

Tous les programmes de ce dossier compilent sans avertissement avec `gcc -Wall -Wextra` (et `-pthread` pour `grep_par_threads.c`). Ils ont été testés sous Ubuntu 22.04 : les sorties et les mesures citées ci-dessous viennent de ces tests.

Renvois vers le dépôt `SYEX-tp-shell` : chercher les tags indiqués avec `Ctrl+Shift+F`.

---

## Exercice 1 - Flux libc : remplacer les tabulations

> Tags : @fopen @fread @fwrite #libc %lire-caractere #troncature #tampon-libc · proches : `tp3/numbering.c`, `tp3/check_parentheses2.c`, `partiels/2026/sed_x.c`

### 1. et 2. Code (`expand_tabs.c`)

```c
#define TAB 8

int main(int argc, char *argv[]) {
    if (argc > 2) {
        fprintf(stderr, "usage: %s [file]\n", argv[0]);
        exit(1);
    }
    FILE *in = stdin;                                       // Q2
    if (argc == 2 && strcmp(argv[1], "-") != 0) {
        in = fopen(argv[1], "r");
        if (in == NULL) {
            fprintf(stderr, "%s: cannot open '%s': %s\n", argv[0], argv[1], strerror(errno));
            exit(2);
        }
    }
    char c;
    int col = 0;                     // colonne courante
    while (fread(&c, 1, 1, in) == 1) {
        if (c == '\t') {
            do {                     // au moins un espace...
                fwrite(" ", 1, 1, stdout);
                col++;
            } while (col % TAB != 0);    // ...jusqu'au multiple de 8 suivant
        } else {
            fwrite(&c, 1, 1, stdout);
            col = (c == '\n') ? 0 : col + 1;
        }
    }
    if (ferror(in)) { fprintf(stderr, "%s: read error: %s\n", argv[0], strerror(errno)); exit(3); }
    if (in != stdin) fclose(in);
    return 0;
}
```

Points notés :
- le `do ... while` garantit **au moins** un espace : une tabulation en colonne 8 donne 8 espaces, pas 0 ;
- la colonne revient à 0 sur `'\n'` ;
- pour la question 1, il suffit de supprimer le bloc Q2 (`in` vaut `stdin`) ;
- pour la question 2, on ne fait pas `fclose(stdin)`. Le message utilise `strerror(errno)` juste après l'échec de `fopen`.

Vérifié : sur un fichier de test avec des tabulations en colonnes 0, 1, 7, 8 et deux tabulations de suite, la sortie est identique octet pour octet à celle de `expand`.

### 3. `./expand_tabs prog.c > prog.c`

`prog.c` est **vide**. Le shell traite la redirection `> prog.c` **avant** de lancer le programme : il ouvre `prog.c` avec `O_WRONLY|O_CREAT|O_TRUNC`, ce qui vide le fichier, puis fait `dup2` sur le descripteur 1 et lance `expand_tabs`. Le programme ouvre alors un fichier vide, lit tout de suite la fin de fichier et n'écrit rien. Le contenu est perdu avant même le début du programme (même raisonnement que `sed ... f > f`, partiel 2026).

### 4. Flux noyau, un caractère à la fois

Chaque `read(fd, &c, 1)` et chaque `write(1, &c, 1)` est un **appel système**, donc un passage dans le noyau, coûteux. Pour 1 Mo, cela fait environ 2 millions d'appels. Avec les flux libc, `fread` et `fwrite` travaillent dans un **tampon** en mémoire (4096 octets ou plus), et le vrai `read`/`write` n'a lieu qu'une fois par tampon, soit environ 1000 fois moins.
Correction : lire par blocs (`char buf[4096]; n = read(fd, buf, sizeof(buf))`) puis traiter les `n` caractères dans une boucle, et écrire aussi par blocs (construire la sortie dans un tableau, puis un seul `write` par bloc).

---

## Exercice 2 - fork, sorties possibles, pipe et signal

> Tags : @fork @waitpid @pipe @kill @signal @pause %fork-arbre %jeton-pipe %signal-attendre #q-sorties-possibles #course · proches : `partiels/2026/1234*.c`, `partiels/2023/abc.c`, `tp5/greeting.c`

### 1. Programme d'origine

a. Arbre : **père** → **fils1** (l. 9) → **petit-fils** (l. 11) ; **père** → **fils2** (l. 22).

b. Contraintes d'ordre :

| Contrainte | Raison |
|---|---|
| `B` avant `C` | même processus (fils1), l. 16 puis l. 18 |
| `D` avant `C` | fils1 attend le petit-fils (`waitpid`, l. 17) avant d'écrire `C` |
| `A` avant `E` | fils2 est créé (l. 22) **après** que le père a écrit `A` (l. 21) |
| `A` avant `F` | même processus (père) |
| `C` avant `F` | le père attend fils1 (l. 27), qui a écrit `C` avant de finir |
| `E` et `F` avant `\n` | `F` : même processus ; `E` : le père attend fils2 (l. 29) |

Aucune contrainte entre `B` et `D`, entre `A` et `B`/`C`/`D`, ni entre `E` et `B`/`C`/`D`/`F`. En particulier, `A` n'est **pas** forcément le premier : fils1 est créé avant que le père écrive `A`.

c. **28 sorties possibles** (énumérées par programme sous ces contraintes), par exemple :
```
A B D C E F    A B D C F E    A B E D C F    A E D B C F    B D A C F E
D A B C E F    D B C A F E    B A D E C F    A D E B C F    D B A C E F
```
(toutes suivies de `\n`). Sur 3000 exécutions, on observe surtout `A B E D C F` (2045 fois), puis `A B D C E F` (339), `A B D E C F` (287), `A E B D C F` (285), `A B D C F E` (32), `A E D B C F` (10), et une fois chacune `B D A E C F` et `A D B C E F`. Le fait qu'un ordre soit rare ne le rend pas impossible.

d. `F` vient après `C` (le père attend fils1, l. 27), et `C` vient après `D` (fils1 attend le petit-fils, l. 17) : par transitivité, `F` vient après `D`. `\n` est écrit après les deux `waitpid` du père. Il vient donc après `E` (fils2 a fini) et après `F` (même processus), et donc après tout le reste.

### 2. `E` toujours avant `D`, avec un pipe (`abcdef-pipe.c`)

a. Le pipe doit être créé par le père **avant le premier `fork`** (l. 9). Le petit-fils, qui lit, descend de fils1, et fils2, qui écrit, est créé plus tard par le père : les deux n'en héritent que s'il existe avant la création de fils1.

b. Ajouts :
```c
int p[2];                                   // père, avant la l. 9
if (pipe(p) == -1) { perror("pipe"); exit(1); }

// fils1, juste après son entrée dans le if :
close(p[1]);                                // fils1 n'écrit pas
// petit-fils, avant write "D " :
char c;
if (read(p[0], &c, 1) != 1) exit(1);        // bloque jusqu'à ce que fils2 écrive
close(p[0]);
// fils1, après la création du petit-fils :
close(p[0]);

// fils2, après write "E " :
close(p[0]);
write(p[1], "x", 1);                        // libère le petit-fils
close(p[1]);

// père, APRÈS le fork de fils2 (sinon fils2 n'aurait plus p[1]) :
close(p[0]);
close(p[1]);
```

c. Si fils2 meurt avant d'écrire et que **tous** les autres ont fermé `p[1]`, le `read` du petit-fils renvoie 0 (fin de fichier) : il se termine, et tout le monde finit. Si le père garde `p[1]` ouvert, le pipe a encore un écrivain. Le `read` du petit-fils **bloque pour toujours**, fils1 bloque dans `waitpid(pf)`, et le père bloque dans `waitpid(f1)` : **interblocage**. D'où la règle « chacun ferme ce qu'il n'utilise pas ».

d. Avec la contrainte en plus « `E` avant `D` », on obtient **4 sorties** :
```
A B E D C F
A E B D C F
A E D B C F
B A E D C F
```
`D` ne peut plus commencer (il faut `A`, puis `E`, avant lui). Les 4 sorties ont été observées sur 3000 exécutions.

### 3. `B` toujours après `E`, avec un signal (`abcdef-signal.c`)

a. fils2 est créé **après** fils1 par le père. Au moment du `fork` de la l. 22, la variable `f1` du père contient déjà le PID de fils1, et fils2 en reçoit une copie.

b. Gestionnaire :
```c
volatile sig_atomic_t recu = 0;
void on_usr1(int sig) { (void)sig; recu = 1; }
```
Il doit être installé par le **père, avant le premier `fork`** : `signal(SIGUSR1, on_usr1);`. Il est hérité par fils1. S'il était installé par fils1 juste avant d'attendre, fils2 pourrait envoyer `SIGUSR1` **avant** l'installation. L'action par défaut de `SIGUSR1` est de **terminer** le processus : fils1 mourrait sans écrire `B` ni `C`.

c. Ajouts :
```c
// fils1, avant write "B " :
while (!recu)
    pause();
// fils2, après write "E " :
kill(f1, SIGUSR1);
```

d. Contrainte en plus : « `E` avant `B` ». On obtient **4 sorties** :
```
A D E B C F
A E B D C F
A E D B C F
D A E B C F
```
Sur 3000 exécutions : `A E D B C F` (1535), `A D E B C F` (925), `A E B D C F` (539), `D A E B C F` (1), jamais de blocage.

(Pour aller plus loin, hors du niveau attendu : si le signal arrive exactement entre le test `!recu` et l’appel à `pause()`, fils1 dort pour toujours. On l’évite avec `sigprocmask` et `sigsuspend`, ou avec un pipe comme à la question 2.)

---

## Exercice 3 - pipe, dup2, exec et timeout (`count_code.c`)

> Tags : @pipe @fork @dup2 @execlp @waitpid @alarm @kill %pipe-cmd1-cmd2 %timeout-alarm #close-oublie #q-completer-code #q-ne-s-arrete-pas · proches : `partiels/2024/cat_while.c`, `partiels/2025/tester*.c`, `tp5/minishell.c`

### 1. Les fils

```c
void left_child(const char *file) {
    close(pipefd[0]);                 // ne lit pas le pipe
    dup2(pipefd[1], 1);               // sortie standard -> pipe
    close(pipefd[1]);
    execlp("grep", "grep", "-v", "^#", file, (char *)NULL);
    perror("execlp grep");
    exit(127);
}

void right_child(void) {
    close(pipefd[1]);                 // INDISPENSABLE
    dup2(pipefd[0], 0);               // entrée standard <- pipe
    close(pipefd[0]);
    execlp("wc", "wc", "-l", (char *)NULL);
    perror("execlp wc");
    exit(127);
}
```
En C, il n'y a pas de shell : on passe `^#` **sans** les apostrophes, qui ne servaient qu'à protéger le motif du shell.

### 2. `main`

```c
if (pipe(pipefd) == -1) { perror("pipe"); exit(1); }
left = fork();
if (left == -1) { perror("fork"); exit(1); }
if (left == 0) left_child(argv[1]);
right = fork();
if (right == -1) { perror("fork"); exit(1); }
if (right == 0) right_child();

close(pipefd[0]);                     // le père n'utilise pas le pipe
close(pipefd[1]);

int st;
waitpid(right, &st, 0);
if (WIFEXITED(st) && WEXITSTATUS(st) != 0)
    printf("FAIL: wc exited with %d\n", WEXITSTATUS(st));
waitpid(left, &st, 0);
if (WIFEXITED(st) && WEXITSTATUS(st) != 0)
    printf("FAIL: grep exited with %d\n", WEXITSTATUS(st));
```

### 3. Processus et `close`

a. **3 processus** : le père (`count_code`), `left` (devenu `grep` par `exec`, même PID) et `right` (devenu `wc`). `exec` ne crée pas de processus.

b. **Le père oublie `close(pipefd[1])`** : le pipe garde un écrivain (le père) même après la fin de `grep`. `wc` lit tout ce que `grep` a écrit, puis son `read` **bloque** au lieu de renvoyer 0 : `wc` n'affiche jamais rien et ne se termine pas. Le père bloque dans `waitpid(right)` : **interblocage**, et le programme ne s'arrête pas.
**`right_child` l'oublie** : même effet. `wc` détient lui-même un bout d'écriture du pipe qu'il lit, donc il ne verra jamais la fin de fichier.

### 4. Timeout

```c
#define TIMEOUT 5
volatile sig_atomic_t timeout = 0;

void on_alarm(int sig) {
    (void)sig;
    timeout = 1;
    kill(left, SIGKILL);
    kill(right, SIGKILL);
}

// dans main, après les fork et les close, AVANT d'attendre :
signal(SIGALRM, on_alarm);
alarm(TIMEOUT);
// ... les deux waitpid ...
alarm(0);                         // annule l'alarme si tout a fini à temps
if (timeout)
    printf("FAIL: timeout\n");
```
- Le gestionnaire doit être installé **avant** `alarm`. Sans gestionnaire, `SIGALRM` **tue** le père.
- `left` et `right` sont des **variables globales** : le gestionnaire ne reçoit que le numéro du signal.
- Pourquoi les `waitpid` rendent la main : le père est bloqué dans `waitpid(right)` quand `SIGALRM` arrive. Le gestionnaire tue les deux fils avec `SIGKILL`, qui ne peut être ni attrapé ni ignoré. Les fils se terminent, donc les `waitpid` reviennent (sous Linux, `signal()` relance automatiquement le `waitpid` interrompu). Les fils sont `WIFSIGNALED` (signal 9), donc aucun message `FAIL: ... exited`, seulement `FAIL: timeout`.
- Avec `mkfifo fifo`, `grep` bloque dans `open` (une FIFO bloque tant qu'il n'y a pas d'écrivain), et `wc` bloque dans `read`. Mesuré : le programme rend la main en **5,0 s** avec `FAIL: timeout`.

Autre solution : le gestionnaire affiche le message avec `write` et fait `_exit(1)` (comme `partiels/2025/tester.c`). Il faut alors tuer les fils **avant**, sinon ils restent orphelins et bloqués.

---

## Exercice 4 - Recherche parallèle (`grep_par.c`, `grep_par_threads.c`)

> Tags : @fork @pipe @wait @fopen @pthread_create @pthread_join @pthread_mutex %fork-n-fils %pipe-fils-vers-pere %thread-mutex-compteur #fork-ou-thread #mutex #close-oublie · proches : `tp5/wc-par*.c`, `partiels/2023/foo2.c`, `partiels/2022/wc_parallele_n.c`

### 1. `grep_par.c`

```c
struct res { int idx; long n; };

long count(const char *motif, const char *f) {
    FILE *in = fopen(f, "r");
    if (in == NULL) return -1;
    char line[4096];
    long n = 0;
    while (fgets(line, sizeof(line), in) != NULL)
        if (strstr(line, motif) != NULL) n++;
    fclose(in);
    return n;
}

int main(int argc, char *argv[]) {
    if (argc < 3) { fprintf(stderr, "usage: %s motif f1 ... fn\n", argv[0]); exit(1); }
    int nb = argc - 2;
    int p[2];
    if (pipe(p) == -1) { perror("pipe"); exit(1); }

    for (int i = 0; i < nb; i++) {
        pid_t pid = fork();
        if (pid == -1) { perror("fork"); exit(1); }
        if (pid == 0) {
            close(p[0]);
            struct res r = { i, count(argv[1], argv[i + 2]) };
            write(p[1], &r, sizeof(r));
            close(p[1]);
            exit(0);                        // le fils NE continue PAS la boucle
        }
    }
    close(p[1]);                            // après TOUS les fork

    long *n = malloc(nb * sizeof(long));
    if (n == NULL) { perror("malloc"); exit(1); }
    struct res r;
    while (read(p[0], &r, sizeof(r)) == sizeof(r))
        n[r.idx] = r.n;
    close(p[0]);
    while (wait(NULL) != -1);

    long total = 0;
    int status = 0;
    for (int i = 0; i < nb; i++) {
        if (n[i] == -1) { fprintf(stderr, "%s: cannot open '%s'\n", argv[0], argv[i + 2]); status = 2; }
        else { printf("%s: %ld\n", argv[i + 2], n[i]); total += n[i]; }
    }
    printf("total: %ld\n", total);
    free(n);
    return status;
}
```
Vérifié : `f1: 2`, `f2: 0`, `f3: 1000`, `total: 1002`, statut 2 avec `absent`, ce qui correspond à `grep -c`.

### 2. Pourquoi pas le code de retour

Le code de retour ne transmet que **8 bits** (0 à 255) : `WEXITSTATUS` vaut `n % 256`. Avec `f3` (1000 lignes), on lirait **232**. De plus, -1 (fichier illisible) deviendrait 255, que l'on ne distinguerait plus d'un vrai compte de 255. Le pipe transmet un `long` complet.

### 3. Pipe partagé

a. Les fils se terminent dans un **ordre quelconque** (un petit fichier finit avant un gros), donc les résultats arrivent dans le désordre. `idx` permet au père de ranger chaque résultat à sa place, puis d'afficher dans l'ordre des arguments.

b. `close(p[1])` dans le **père**, **après la boucle de création** (pas avant, sinon les fils suivants n'hériteraient plus du bout d'écriture). `read` ne renvoie 0 que quand **tous** les bouts d'écriture sont fermés : ceux des fils, fermés à leur fin, et celui du père. Sans cette ligne, après le dernier résultat, le `read` du père bloque pour toujours. Le `close(p[0])` dans chaque fils est une bonne pratique, mais il n'est pas nécessaire pour que la boucle se termine.

### 4. Version threads (`grep_par_threads.c`)

```c
struct arg { const char *motif; const char *file; long n; };

long total = 0;
pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER;

void *routine(void *p) {
    struct arg *a = p;
    a->n = count(a->motif, a->file);       // calcul HORS section critique
    if (a->n > 0) {
        pthread_mutex_lock(&verrou);
        total += a->n;                     // section critique courte
        pthread_mutex_unlock(&verrou);
    }
    return NULL;
}

// main :
pthread_t *th = malloc(nb * sizeof(pthread_t));
struct arg *args = malloc(nb * sizeof(struct arg));       // UN struct par thread
for (int i = 0; i < nb; i++) {
    args[i] = (struct arg){ argv[1], argv[i + 2], 0 };
    int e = pthread_create(&th[i], NULL, routine, &args[i]);
    if (e != 0) { fprintf(stderr, "pthread_create: %s\n", strerror(e)); exit(1); }
}
for (int i = 0; i < nb; i++)
    pthread_join(th[i], NULL);
// affichage : args[i].n dans l'ordre, puis total
```
Pas de pipe : les threads **partagent la mémoire**, et le père lit directement `args[i].n` après les `pthread_join`. La fonction `count` est la même : `fopen`/`fgets` peuvent être utilisées par plusieurs threads à la fois sur des `FILE*` différents.

Mutex : `total += a->n` n'est pas atomique : le thread lit `total`, ajoute, puis réécrit. Si deux threads lisent la même ancienne valeur, l'un des deux ajouts est **perdu**. Le mutex garantit qu'un seul thread à la fois exécute cette ligne. `args[i].n` n'est écrit que par **un seul** thread (le i-ème), et lu par `main` seulement **après** `pthread_join`, qui garantit que l'écriture est terminée et visible. Il n'y a donc aucun accès concurrent.

### 5. Milliers de fichiers

La boucle crée **un processus par fichier avant d'en attendre un seul**, donc plusieurs milliers de processus simultanés. On peut atteindre la limite du nombre de processus de l'utilisateur (`ulimit -u`) : `fork` échoue, le programme s'arrête en `exit(1)` en laissant des fils orphelins, et la machine sature (effet *fork bomb*). (La ligne de commande elle-même peut aussi dépasser la taille maximale des arguments, « Argument list too long ».)

Correction possible (au-delà du niveau attendu) : ne jamais avoir plus de K fils vivants en même temps, en lisant un résultat puis en faisant un `wait` avant de créer le fils suivant quand K fils tournent.
