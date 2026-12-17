# DOC-C : programmation système en C (référence pour le contrôle)

Toute la doc des fonctions vues en TP3, TP4, TP5 et aux partiels, plus les pièges et des modèles de code prêts à copier.
Chaque section commence par un **préfixe** : dans VS Code, `Ctrl+Shift+F` sur ce préfixe trouve la doc **et** tous les fichiers du dépôt qui l'utilisent.

## Mode d'emploi des préfixes

| Préfixe | Sens | Exemples |
|---|---|---|
| `@nom` | une **fonction** (section de doc + tous les fichiers qui l'appellent) | `@fork` `@dup2` `@waitpid` `@pthread_create` |
| `#nom` | un **concept**, un **piège** | `#zombie` `#close-oublie` `#tampon-libc` `#sigpipe` |
| `#q-nom` | un **type de question** d'examen, avec la méthode | `#q-sorties-possibles` `#q-ne-s-arrete-pas` |
| `%nom` | un **modèle de code** à copier-coller | `%fork-n-fils` `%pipe-fils-vers-pere` `%dup2-redirection` |

Astuces VS Code :
- `Ctrl+Shift+F` : chercher dans tout le dossier. Activer « Match Whole Word » (`Alt+W`) pour que `@dup` ne trouve pas `@dup2`.
- Champ « files to include » : `*.c` pour ne voir que le code, `DOC-C.md` pour ne voir que la doc, `partiels` pour les annales.
- `Ctrl+P` puis `@` : liste des titres du fichier ouvert. `Ctrl+Shift+O` dans un `.md` fait pareil.
- Chaque fichier `.c` du dépôt commence par une ligne `// tags : ...`, et chaque exercice C des README a une ligne `Tags : ...`.

Sommaire : [Squelette](#squelette-dun-programme) · [Flux noyau](#flux-noyau-descripteurs) · [Flux libc](#flux-libc-file) · [Processus](#processus) · [exec](#exec-remplacer-le-programme) · [Pipes](#pipes-et-fifo) · [Signaux](#signaux) · [Groupes et terminal](#groupes-de-processus-et-terminal) · [Threads](#threads-pthreads-thread) · [Pièges](#pièges-classiques) · [Questions types](#questions-types-dexamen) · [Modèles](#modèles-de-code-à-copier) · [Index](#index-des-tags-vers-les-fichiers)

---

## Squelette d'un programme

### %squelette

```c
#include <stdio.h>      // printf, fprintf, perror, fopen...
#include <stdlib.h>     // exit, malloc, free, atoi
#include <string.h>     // strerror, strcmp, strlen
#include <errno.h>      // errno
#include <unistd.h>     // read, write, close, lseek, dup, dup2, fork, pipe, exec*, pause, alarm, sleep, getpid
#include <fcntl.h>      // open, O_RDONLY..., fcntl
#include <sys/types.h>  // pid_t, off_t
#include <sys/stat.h>   // fstat, stat, mkfifo, S_IRUSR...
#include <sys/wait.h>   // wait, waitpid, WIFEXITED...
#include <signal.h>     // signal, kill, SIGxxx
// #include <pthread.h> // threads : compiler avec -pthread

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s fichier\n", argv[0]);
        exit(1);
    }
    // ...
    return 0;
}
```

Compilation : `gcc -Wall -Wextra -o prog prog.c` (ajouter `-pthread` pour les threads).

### #erreurs : perror, errno, strerror

- Un appel système qui échoue renvoie **-1** (ou `NULL` pour `fopen`, `SIG_ERR` pour `signal`) et met le code d'erreur dans `errno`.
- `perror("open")` affiche `open: No such file or directory` sur stderr.
- `strerror(errno)` donne le texte, pour un message personnalisé : `fprintf(stderr, "%s: cannot open '%s': %s\n", argv[0], f, strerror(errno));`
- `errno` n'est valable **que juste après** l'échec : le lire avant d'appeler une autre fonction.
- Exceptions : `pthread_*` ne touchent pas `errno`, elles **renvoient** le code d'erreur (`strerror(ret)`).

Codes `errno` utiles : `ENOENT` (n'existe pas), `EACCES` (droits), `EISDIR` (répertoire), `EINTR` (interrompu par un signal), `EPIPE` (pipe sans lecteur), `EAGAIN` (non bloquant, rien à faire), `ECHILD` (plus de fils à attendre), `ESRCH` (pas de tel processus), `ESPIPE` (`lseek` sur un pipe).

---

## Flux noyau (descripteurs)

Un descripteur est un `int`, indice dans la **table des descripteurs** du processus. 0 = stdin, 1 = stdout, 2 = stderr. Chaque `open` crée une **entrée de fichier ouvert** (avec sa propre **position**). `dup`, `dup2` et `fork` font partager cette entrée, donc **la même position**.

### @open

```c
int fd = open(chemin, O_RDONLY);
int fd = open(chemin, O_WRONLY | O_CREAT | O_TRUNC, 0644);   // comme "> f" du shell
int fd = open(chemin, O_WRONLY | O_CREAT | O_APPEND, 0644);  // comme ">> f"
```
- Retour : le **plus petit** descripteur libre, ou -1.
- Accès (un seul) : `O_RDONLY`, `O_WRONLY`, `O_RDWR`.
- Options (avec `|`) : `O_CREAT` (crée si absent, **3e argument obligatoire** : les droits), `O_TRUNC` (vide le fichier à l'ouverture), `O_APPEND` (chaque `write` va à la fin), `O_EXCL` (avec `O_CREAT` : échoue si le fichier existe), `O_NONBLOCK`.
- Droits : `0644` (rw-r--r--) ou `S_IRUSR | S_IWUSR` (0600).
- Sur une **FIFO**, `open` **bloque** jusqu'à ce que l'autre côté soit ouvert (sauf `O_NONBLOCK`). `#fifo`
- `#troncature` : `O_TRUNC` vide le fichier **dès l'`open`**, avant toute écriture.

### @close

`close(fd)` : libère le descripteur. Renvoie 0 ou -1. Le fichier ouvert n'est vraiment fermé que quand **plus aucun** descripteur (de n'importe quel processus) ne le désigne. C'est ce qui compte pour les pipes : `#close-oublie`.

### @read

```c
ssize_t n = read(fd, buf, taille_max);
```
- Lit **au plus** `taille_max` octets à la position courante, qui avance de `n`.
- `n > 0` : nombre d'octets lus (peut être **moins** que demandé : pipe, terminal, fin de fichier proche).
- `n == 0` : **fin de fichier**. Pour un pipe : vide **et plus aucun écrivain**. `#fin-de-fichier`
- `n == -1` : erreur (`EINTR` si un gestionnaire de signal l'a interrompu sans redémarrage).
- Terminal : rend la main à chaque `<ENTER>` (ligne entière). `<CTRL-D>` en début de ligne donne 0.

| `read` sur | bloque si | renvoie 0 si |
|---|---|---|
| fichier régulier | jamais | position à la fin |
| pipe / FIFO | vide et ≥ 1 écrivain | vide et 0 écrivain |
| terminal | pas de ligne tapée | `<CTRL-D>` en début de ligne |

Lire un octet à la fois : `char c; while (read(fd, &c, 1) == 1) { ... }`. Simple mais un appel système par octet : lent sur de gros fichiers (lire par blocs de 4096 ou 65536 octets).

### @write

```c
ssize_t n = write(fd, buf, nb);     // write(1, "hello\n", 6);
```
- Renvoie le nombre d'octets écrits (normalement `nb`), ou -1.
- Pipe **plein** et ≥ 1 lecteur : **bloque**. Pipe **sans lecteur** : signal `SIGPIPE` (tue par défaut), ou -1 avec `errno == EPIPE` si `SIGPIPE` est ignoré ou attrapé. `#sigpipe`
- Un `write` de moins de `PIPE_BUF` (4096) octets sur un pipe est **atomique** : pas de mélange avec les écritures des autres processus. `#atomique`
- `write` n'a **pas de tampon** : les données partent tout de suite (contrairement à `printf`). C'est pour ça que les sujets imposent les « flux noyau » quand il y a des `fork`. `#tampon-libc`

### @lseek

```c
off_t pos = lseek(fd, decalage, SEEK_SET);   // depuis le début
off_t taille = lseek(fd, 0, SEEK_END);       // va à la fin, renvoie la TAILLE
lseek(fd, 0, SEEK_SET);                      // revient au début
```
- Renvoie la nouvelle position, ou -1. `SEEK_SET` (début), `SEEK_CUR` (position actuelle), `SEEK_END` (fin).
- Impossible sur un pipe, une FIFO ou un terminal : -1 avec `errno == ESPIPE` (« Illegal seek »).
- `%taille-fichier`

### @fstat / @stat

```c
struct stat st;
if (fstat(fd, &st) == -1) { perror("fstat"); exit(1); }   // fd déjà ouvert
if (stat(chemin, &st) == -1) { ... }                       // sans ouvrir
off_t taille = st.st_size;
if (S_ISREG(st.st_mode)) ...    // fichier régulier ; S_ISDIR, S_ISFIFO
```
Champs utiles : `st_size` (taille), `st_mode` (type et droits), `st_uid` (propriétaire), `st_mtime` (date de modification).

### @dup

`int copie = dup(fd);` : nouveau descripteur (le plus petit libre) sur le **même** fichier ouvert (même position). Sert à **sauvegarder** un flux avant de le rediriger. `%dup-sauver-restaurer`

### @dup2 (#redirection)

```c
dup2(fd, 1);    // désormais, 1 (stdout) désigne le fichier de fd
close(fd);      // fd ne sert plus : le fichier reste ouvert via 1
```
- `dup2(ancien, nouveau)` : ferme `nouveau` s'il était ouvert, puis le fait pointer sur le même fichier que `ancien`. Renvoie `nouveau` ou -1.
- C'est exactement ce que fait le shell pour `> f` (`dup2(fd, 1)`), `< f` (`dup2(fd, 0)`), `2>&1` (`dup2(1, 2)`) et `|`.
- Ordre des arguments : **source d'abord, cible ensuite** (« dup2(ce que je veux, où je le veux) »).
- `%dup2-redirection` `#redirection`

### @fcntl (#non-bloquant)

```c
int flags = fcntl(fd, F_GETFL);              // lire les drapeaux
fcntl(fd, F_SETFL, flags | O_NONBLOCK);      // AJOUTER O_NONBLOCK
fcntl(fd, F_SETFD, FD_CLOEXEC);              // fermé automatiquement par exec
int cap = fcntl(fd, F_GETPIPE_SZ);           // Linux : capacité d'un pipe
```
En non bloquant, un `read`/`write` qui devrait bloquer renvoie -1 avec `errno == EAGAIN`. `#non-bloquant`

### @unlink

`unlink(chemin)` supprime le **nom** du fichier. Le contenu disparaît quand plus aucun descripteur n'est ouvert dessus. Sert à nettoyer une FIFO créée avec `mkfifo`.

### @ttyname (#terminal)

`char *t = ttyname(0);` : chemin du terminal sur le descripteur 0 (`/dev/pts/3`), ou `NULL` si ce n'est pas un terminal (pipe, fichier). `#terminal`

---

## Flux libc (FILE*)

Couche **au-dessus** des descripteurs, avec un **tampon** en mémoire. Moins d'appels système, mais attention aux `fork` et aux `exec`. `#tampon-libc`

### @fopen / @fclose

```c
FILE *f = fopen(chemin, "r");
if (f == NULL) { perror(chemin); exit(1); }
...
if (fclose(f) == EOF) { perror("fclose"); exit(1); }   // vide le tampon : erreurs d'écriture visibles ici
```

| Mode | Équivalent `open` | Fichier absent | Contenu existant |
|---|---|---|---|
| `"r"` | `O_RDONLY` | erreur | gardé |
| `"w"` | `O_WRONLY\|O_CREAT\|O_TRUNC` | créé | **vidé** |
| `"a"` | `O_WRONLY\|O_CREAT\|O_APPEND` | créé | gardé, écriture à la fin |
| `"r+"` | `O_RDWR` | erreur | gardé |
| `"w+"` | `O_RDWR\|O_CREAT\|O_TRUNC` | créé | **vidé** |

`stdin`, `stdout`, `stderr` sont des `FILE*` déjà ouverts : ne pas les `fclose` si on les utilise ensuite. Pour accepter `-` comme « entrée standard » : `FILE *f = strcmp(argv[1], "-") == 0 ? stdin : fopen(argv[1], "r");`

### @fread / @fwrite

```c
char c;
while (fread(&c, 1, 1, f) == 1) { ... }        // un caractère à la fois
size_t n = fread(buf, 1, sizeof(buf), f);       // jusqu'à sizeof(buf) octets
fwrite(&c, 1, 1, stdout);
```
- `fread(ptr, taille_elem, nb_elem, f)` renvoie le nombre d'**éléments** lus (pas d'octets si `taille_elem > 1`).
- Retour 0 : fin de fichier **ou** erreur. Distinguer avec `feof(f)` / `ferror(f)`.
- Autres lectures : `int c = fgetc(f);` (renvoie `EOF` à la fin, d'où le type `int`), `fgets(ligne, taille, f)` (une ligne avec son `'\n'`, `NULL` à la fin), `fscanf(f, "%d", &x)` (renvoie le nombre de valeurs lues, `EOF` à la fin).

### @fprintf / @printf

`fprintf(stderr, "erreur: %s\n", msg);` `printf("%d\n", n);` : écrivent dans le **tampon**. `stdout` est vidé à chaque `'\n'` sur un terminal, mais seulement quand le tampon est plein (4096 octets) s'il est redirigé vers un fichier ou un pipe. `stderr` n'a pas de tampon.

### @fflush

`fflush(stdout);` vide le tampon tout de suite. **Indispensable avant `fork`** si on a fait `printf` sans vider (sinon le texte sort deux fois), et avant `exec` (sinon il est perdu). `#tampon-libc`

### @fseek / @ftell

```c
fseek(f, 0, SEEK_END);       // 0 si succès
long taille = ftell(f);      // position = taille
fseek(f, 0, SEEK_SET);       // ou rewind(f)
```

### @fileno

`int fd = fileno(f);` : le descripteur sous un `FILE*` (pour faire un `dup2` dessus, par exemple).

### #libc-ou-noyau (#libc, #noyau) : comment savoir

- L'énoncé donne `FILE*`, `fopen`, `fread` → flux libc. Il donne `int fd`, `open`, `read` → flux noyau.
- « Flux noyau » imposé : uniquement `open/read/write/close/lseek/dup/dup2`, pas de `printf` (utiliser `write(1, ...)`).
- Avec des `fork`, préférer `write` : pas de tampon dupliqué.

---

## Processus

### @fork

```c
pid_t pid = fork();
if (pid == -1) { perror("fork"); exit(1); }
if (pid == 0) {
    // FILS : fork a renvoyé 0
    ...
    exit(0);        // SINON le fils continue le code du père !
}
// PÈRE : pid = PID du fils
```
- Le fils est une **copie** du père : mémoire (variables copiées, plus partagées après), **descripteurs** (mêmes fichiers ouverts, **même position**), gestionnaires de signaux, signaux ignorés, répertoire courant, environnement, **tampons libc** (`#tampon-libc`).
- Pas hérité : signaux en attente, alarme (`alarm`) en cours, verrous.
- Après `fork`, père et fils s'exécutent **en parallèle** : aucun ordre garanti. `#q-sorties-possibles`
- `fork` dans une boucle : le fils doit sortir (`exit`) sinon il crée lui aussi des fils (2ⁿ processus).
- `getpid()` : son propre PID. `getppid()` : PID du père (1 ou un « subreaper » si le père est mort).

### @exit / @_exit

- `exit(n)` : vide les tampons libc, puis termine. `n` (0 à 255) est le **code de retour**, récupéré par `wait` (`WEXITSTATUS`).
- `_exit(n)` : termine sans vider les tampons. Utile dans un fils après `fork` pour ne pas vider deux fois le tampon hérité (voir `partiels/2023/foo2.c`).
- `return n;` dans `main` = `exit(n)`.
- Code de retour vu par le shell : `$?`. Tué par le signal `s` : `$?` = 128 + `s`.

### @wait

```c
int st;
pid_t p = wait(&st);          // attend la fin de N'IMPORTE QUEL fils
wait(NULL);                    // si le statut n'intéresse pas
while (wait(NULL) != -1);      // attend TOUS les fils (-1 + ECHILD quand il n'y en a plus)
```
- Bloque jusqu'à la fin d'**un** fils. S'il est déjà fini (zombie), rend la main tout de suite.
- Un processus ne peut attendre que **ses propres fils** (pas ses petits-fils).
- `#zombie` : fils terminé mais pas encore attendu. `#orphelin` : fils dont le père est mort (adopté par `init`).

### @waitpid

```c
waitpid(pid, &st, 0);              // attend CE fils-là
waitpid(-1, &st, 0);               // = wait(&st)
waitpid(pid, &st, WNOHANG);        // ne bloque pas : renvoie 0 si pas encore fini
waitpid(pid, &st, WUNTRACED);      // rend aussi la main si le fils est SUSPENDU (CTRL-Z)
```

### #code-retour : macros du statut

| Macro | Sens |
|---|---|
| `WIFEXITED(st)` | fini normalement (`exit` ou `return`) |
| `WEXITSTATUS(st)` | son code de retour, **8 bits** (0 à 255) |
| `WIFSIGNALED(st)` | tué par un signal |
| `WTERMSIG(st)` | numéro de ce signal |
| `WIFSTOPPED(st)` | suspendu (avec `WUNTRACED`) |

Piège : le code de retour ne transmet que 8 bits (`exit(300)` donne 44). Pour renvoyer un vrai résultat au père : un pipe. `%pipe-fils-vers-pere`

### @sleep / @usleep

`sleep(n)` : dort `n` secondes (peut être interrompu par un signal, renvoie alors le temps restant). `usleep(100000)` : 0,1 s. **Ne garantit jamais un ordre** entre processus : pour synchroniser, utiliser `wait`, un pipe ou un signal. `#course`

### @system

`system("/bin/stty raw -echo");` : lance la commande via `sh -c` (`fork` + `exec` + `wait`) et renvoie son statut. Déconseillé si la commande contient des données de l'utilisateur (injection).

### @getenv / @setenv

`char *v = getenv("HOME");` (`NULL` si absente). `setenv("NOM", "valeur", 1);` (1 = écraser). L'environnement est transmis aux fils et par `exec`.

---

## exec (remplacer le programme)

### @execl / @execlp / @execv / @execvp

```c
execl("/bin/ls", "ls", "-l", (char *)NULL);     // l = liste, chemin complet
execlp("ls", "ls", "-l", (char *)NULL);         // p = cherche dans le PATH
execv("/bin/ls", argv);                         // v = tableau terminé par NULL
execvp(argv[1], argv + 1);                      // lance la commande donnée en arguments
perror("exec");      // on n'arrive ici QUE si exec a échoué
exit(127);           // convention du shell : "commande introuvable"
```
- 1er argument : le programme. Ensuite : `argv[0]` (le nom, par convention), puis les arguments, puis **`NULL`**.
- Succès : **ne revient jamais**. Le code qui suit ne s'exécute qu'en cas d'échec.
- `exec` garde : le **PID**, les **descripteurs** (d'où les redirections avec `dup2` avant `exec`), les signaux **ignorés**, les signaux en attente, l'alarme, l'environnement.
- `exec` perd : la mémoire, donc les **tampons libc** (`fflush` avant !), les gestionnaires de signaux (remis à `SIG_DFL`).
- Dans un programme avec threads, `exec` remplace **tout le processus**, tous les threads.
- `%exec-dans-un-fils` `#heritage`

---

## Pipes et FIFO

### @pipe

```c
int p[2];
if (pipe(p) == -1) { perror("pipe"); exit(1); }
// p[0] = bout LECTURE, p[1] = bout ÉCRITURE  (0 comme stdin, 1 comme stdout)
```
- Créer le pipe **avant** le `fork` pour que le fils en hérite.
- Capacité : 64 Kio sous Linux (65536 octets). Au-delà, `write` bloque tant que personne ne lit.
- Une donnée lue est **retirée** du pipe : deux lecteurs ne lisent jamais la même donnée.
- `read` ne renvoie 0 (fin) que quand **tous** les bouts d'écriture de **tous** les processus sont fermés. `#close-oublie`
- Écrire sans aucun lecteur : `SIGPIPE`. `#sigpipe`

### #regle-des-close (la règle d'or)

**Chaque processus ferme immédiatement les bouts qu'il n'utilise pas**, et ferme ses bouts utiles quand il a fini.
- Le père qui ne fait que lire : `close(p[1])` **après** les `fork` (pas avant, sinon les fils n'en héritent pas).
- Le fils qui ne fait qu'écrire : `close(p[0])` tout de suite, `close(p[1])` après sa dernière écriture (ou laisser `exit` le faire).
- Oublier un `close(p[1])` quelque part → un lecteur ne voit jamais la fin → **le programme ne s'arrête pas**. `#q-ne-s-arrete-pas`
- Oublier un `close(p[0])` → l'écrivain ne reçoit jamais `SIGPIPE`, et bloque quand le pipe est plein.

### @mkfifo (#fifo)

```c
if (mkfifo("/tmp/mafifo", 0600) == -1) { perror("mkfifo"); exit(1); }
int fd = open("/tmp/mafifo", O_RDONLY);   // BLOQUE jusqu'à ce qu'un écrivain ouvre
...
unlink("/tmp/mafifo");
```
Pipe **nommé** : un fichier spécial que des processus sans lien de parenté peuvent ouvrir. Mêmes règles que `pipe` une fois ouvert. Commande shell : `mkfifo fifo`. `#fifo`

### #table-read-write (fichier régulier vs FIFO)

| | bloquant si | renvoie 0 si | renvoie -1 si | `SIGPIPE` si |
|---|---|---|---|---|
| `read` fichier régulier | jamais | fin de fichier | erreur | jamais |
| `write` fichier régulier | jamais | jamais | disque plein / quota | jamais |
| `read` pipe / FIFO | vide et ≥ 1 écrivain | vide et 0 écrivain | erreur | jamais |
| `write` pipe / FIFO | plein et ≥ 1 lecteur | jamais | 0 lecteur et `SIGPIPE` attrapé/ignoré | 0 lecteur |

Fichier régulier : plusieurs écrivains à la même position → la **dernière** écriture gagne ; plusieurs lecteurs lisent les **mêmes** données. Pipe : chaque donnée est lue **une seule fois**.

---

## Signaux

### #table-signaux (Linux x86)

| Signal | N° | Envoyé par | Action par défaut | Attrapable |
|---|---|---|---|---|
| `SIGHUP` | 1 | fermeture du terminal | terminer | oui |
| `SIGINT` | 2 | `<CTRL-C>` | terminer | oui |
| `SIGQUIT` | 3 | `<CTRL-\>` | terminer + core | oui |
| `SIGKILL` | 9 | `kill -9` | terminer | **non** |
| `SIGUSR1` | 10 | `kill` (libre) | terminer | oui |
| `SIGSEGV` | 11 | accès mémoire invalide | terminer + core | oui |
| `SIGUSR2` | 12 | `kill` (libre) | terminer | oui |
| `SIGPIPE` | 13 | `write` sans lecteur | terminer | oui |
| `SIGALRM` | 14 | `alarm` | terminer | oui |
| `SIGTERM` | 15 | `kill` (défaut) | terminer | oui |
| `SIGCHLD` | 17 | un fils se termine / s'arrête | **ignorer** | oui |
| `SIGCONT` | 18 | `fg`, `bg`, `kill -CONT` | reprendre | oui (reprend quand même) |
| `SIGSTOP` | 19 | `kill -STOP` | suspendre | **non** |
| `SIGTSTP` | 20 | `<CTRL-Z>` | suspendre | oui |
| `SIGTTIN` / `SIGTTOU` | 21 / 22 | lecture / écriture sur le terminal depuis l'arrière-plan | suspendre | oui |

### @signal

```c
void gestionnaire(int sig) { (void)sig; /* court, et write plutôt que printf */ }
...
if (signal(SIGUSR1, gestionnaire) == SIG_ERR) { perror("signal"); exit(1); }
signal(SIGINT, SIG_IGN);    // ignorer
signal(SIGINT, SIG_DFL);    // remettre le comportement par défaut
```
- Installer le gestionnaire **avant** l'événement (avant le `fork` si c'est un fils qui recevra le signal, avant `alarm`, avant d'envoyer).
- Hérité par `fork`. Après `exec` : gestionnaire → `SIG_DFL`, mais `SIG_IGN` **reste** ignoré.
- Un gestionnaire **vide** sert à quelque chose : il remplace l'action par défaut (souvent « terminer ») et fait sortir `pause()`.
- Variables partagées avec un gestionnaire : `volatile sig_atomic_t drapeau = 0;`.
- Sous Linux, `signal()` redémarre automatiquement `read`/`wait` interrompus (pas `pause`).

### @sigaction (version complète, si demandé)

```c
struct sigaction sa;
sa.sa_handler = gestionnaire;
sigemptyset(&sa.sa_mask);
sa.sa_flags = 0;               // SA_RESTART pour redémarrer read/write interrompus
sigaction(SIGUSR1, &sa, NULL);
```

### @kill

```c
kill(pid, SIGUSR1);    // envoie SIGUSR1 au processus pid
kill(pid, 0);          // n'envoie rien : teste si pid existe (0) ou non (-1, ESRCH)
kill(-pgid, SIGCONT);  // pid négatif : tout le GROUPE de processus pgid
kill(0, SIGTERM);      // tout son propre groupe
```
Renvoie 0 ou -1. « kill » ne tue pas forcément : il **envoie** un signal, le destinataire réagit selon son gestionnaire.

### @pause

`pause();` : endort le processus jusqu'à l'arrivée d'un signal **qui exécute un gestionnaire** (ou qui le tue). Renvoie -1 (`EINTR`).
- Un signal **ignoré** (`SIG_IGN`, ou `SIGCHLD` par défaut) ne réveille **pas** `pause()`.
- **Course** : si le signal arrive **avant** l'appel à `pause()`, le gestionnaire s'exécute tout de suite et `pause()` attend pour toujours. `#course` `#interblocage`
- Parade simple : un drapeau. `while (!recu) pause();`. Parade sans aucune course : `sigprocmask` + `sigsuspend`. `%signal-attendre`

### @alarm

`alarm(n);` : `SIGALRM` dans `n` secondes. `alarm(0)` annule. Une seule alarme par processus (la nouvelle remplace l'ancienne, `alarm` renvoie les secondes qui restaient). Sans gestionnaire, `SIGALRM` **tue** le processus. `%timeout-alarm`

### @sigprocmask / @sigsuspend

```c
sigset_t masque, ancien;
sigemptyset(&masque);
sigaddset(&masque, SIGUSR1);
sigprocmask(SIG_BLOCK, &masque, &ancien);   // SIGUSR1 bloqué : il attendra
// ... fork, préparation ...
while (!recu)
    sigsuspend(&ancien);   // débloque ET dort, de façon atomique : pas de course
sigprocmask(SIG_SETMASK, &ancien, NULL);
```
Un signal **bloqué** n'est pas perdu : il reste **en attente** et sera délivré quand on le débloque.

### #signaux-en-attente

Pour chaque signal, le noyau garde **un seul bit** « en attente ». Envoyer 3 fois `SIGUSR1` à un processus suspendu (`SIGSTOP`) ou qui le bloque → **1 seule** réception. Les signaux ne se comptent pas.

---

## Groupes de processus et terminal

### @setpgid / @getpgid / @getpgrp (#groupe-processus)

- `setpgid(0, 0);` : le processus courant crée son propre groupe (PGID = son PID). `setpgid(pid, pid)` depuis le père fait la même chose pour le fils (faire les deux, on ne sait pas qui s'exécute en premier).
- `getpgid(pid)` : groupe de `pid`. `getpgrp()` : son propre groupe.
- `<CTRL-C>` / `<CTRL-Z>` envoient `SIGINT` / `SIGTSTP` à **tout le groupe au premier plan** du terminal (père **et** fils). `#groupe-processus`

### @tcsetpgrp

`tcsetpgrp(0, pgid);` : donne le terminal (le « premier plan ») au groupe `pgid`. Un processus d'arrière-plan qui l'appelle reçoit `SIGTTOU` : l'ignorer avant (`signal(SIGTTOU, SIG_IGN)`). Voir `tp5/minishell.c` (questions 7 et 8).

---

## Threads (pthreads) #thread

Les threads d'un processus **partagent** la mémoire (variables globales, tas) et les descripteurs. Chacun a sa propre pile (variables locales). Compiler avec `-pthread`.

### @pthread_create / @pthread_join

```c
#include <pthread.h>

struct arg { char *file; long debut; long fin; };

void *routine(void *p) {
    struct arg *a = p;                 // récupère SES arguments
    long *res = malloc(sizeof(long));  // résultat sur le tas (pas une variable locale !)
    *res = 42;
    return res;                        // ou pthread_exit(res);
}

int main(void) {
    pthread_t th[4];
    struct arg args[4];                // UN args par thread (pas une seule variable réutilisée)
    for (int i = 0; i < 4; i++) {
        args[i] = (struct arg){ "f", i, i + 1 };
        int e = pthread_create(&th[i], NULL, routine, &args[i]);
        if (e != 0) { fprintf(stderr, "pthread_create: %s\n", strerror(e)); exit(1); }
    }
    long total = 0;
    for (int i = 0; i < 4; i++) {
        void *r;
        pthread_join(th[i], &r);       // = wait pour un thread
        total += *(long *)r;
        free(r);
    }
    printf("%ld\n", total);
    return 0;
}
```
- Les fonctions `pthread_*` renvoient **0 ou un code d'erreur** (pas -1 + `errno`).
- `exit` dans un thread termine **tout le processus**. `pthread_exit` ne termine que le thread.

### @pthread_mutex (#mutex)

```c
pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER;   // global
long total = 0;                                       // global, partagé
...
pthread_mutex_lock(&verrou);
total += nl;                  // SECTION CRITIQUE : un seul thread à la fois
pthread_mutex_unlock(&verrou);
```
- `total += nl` n'est pas atomique (lire, ajouter, réécrire) : sans mutex, des ajouts se perdent. `#course`
- Section critique **la plus courte possible** (le calcul long se fait en dehors).
- Un mutex est déverrouillé par **le thread qui l'a verrouillé** (sinon comportement indéfini). Pour « attendre son tour » entre threads : variable partagée + mutex (`tp5/hello_mutex.c`), ou `pthread_cond_t` / `sem_t`.
- `#mutex` `#thread`

### #fork-ou-thread

| | `fork` (processus lourd) | `pthread_create` (processus léger) |
|---|---|---|
| mémoire | **copiée** (modifs invisibles de l'autre) | **partagée** |
| coût | élevé, croît avec la mémoire du père | faible |
| communication | pipe, signal, code de retour (8 bits) | variables globales + mutex |
| attendre | `wait` / `waitpid` | `pthread_join` |
| `exec` | remplace le fils seul | remplace **tout** le processus |

---

## Pièges classiques

### #tampon-libc

`printf("a"); fork();` → `a` est affiché **deux fois** : le tampon non vidé est copié dans le fils. Parades : `write`, ou `fflush(stdout)` avant `fork`, ou finir par `'\n'` (seulement sur un terminal). Même problème avec `exec` : le tampon est **perdu**.

### #close-oublie

Symptôme : le programme **ne se termine pas**, un `read` sur un pipe bloque pour toujours. Cause : un bout d'écriture `p[1]` est encore ouvert quelque part (souvent dans le **père**, ou dans le **lecteur lui-même**, ou dans un **frère** qui en a hérité). Exemples : `tp5/copie2fils.c`, `tp5/forkPN-v1.c`, `partiels/2024/cat_while.c`.

### #sigpipe

Écrire dans un pipe dont tous les lecteurs sont fermés → `SIGPIPE` → le processus meurt **en silence** (shell : `$?` = 141). Si on veut le détecter : `signal(SIGPIPE, SIG_IGN)` puis tester `write(...) == -1 && errno == EPIPE` (`tp5/forkPN-v2.c`). C'est aussi ce qui arrête `cat` dans `cat | head`.

### #zombie / #orphelin

- **Zombie** : fils terminé, que le père n'a pas encore attendu (`wait`). Il ne consomme que son entrée dans la table des processus. Le père doit faire `wait`/`waitpid` (ou `waitpid(..., WNOHANG)` régulièrement).
- **Orphelin** : son père est mort avant lui ; il est adopté par `init` (PID 1), qui l'attendra. Le shell n'attend que le père : le prompt revient, puis les sorties des fils orphelins arrivent après (`tp5/hello.c`).

### #course

Résultat qui dépend de l'ordonnancement. Exemples : deux fils qui écrivent sans synchronisation ; `kill` envoyé avant que le destinataire ait installé son gestionnaire ou atteint `pause()` ; `total += n` entre threads sans mutex ; `sleep` utilisé pour ordonner. Toujours synchroniser par `wait`, `read` sur un pipe, `sigsuspend` ou un mutex.

### #interblocage

Tout le monde attend quelqu'un : un `read` sur un pipe dont l'écrivain attend lui-même ; un `waitpid` sur un fils bloqué dans `read` ; `pause()` après que le signal est déjà passé ; un père qui fait `wait` avant de lire un pipe que le fils remplit (> 64 Kio).

### #troncature

`open(..., O_TRUNC)`, `fopen(..., "w")` et la redirection `> f` vident le fichier **dès l'ouverture**. `sed ... f > f` : le shell ouvre `> f` (vide le fichier) **avant** de lancer `sed`, qui lit alors un fichier vide (`partiels/2026/sed_x.c`).

### #position-partagee

Un descripteur ouvert **avant** `fork` est partagé : père et fils avancent la **même** position. Pour que chaque fils lise sa propre tranche : chaque fils fait **son propre `open`** puis `lseek` (`tp5/wc-par-v1.c`). Inversement, deux fils qui lisent le même descripteur se répartissent les octets (`tp5/copie2fils.c`).

### #heritage : qui garde quoi

| | après `fork` (dans le fils) | après `exec` |
|---|---|---|
| descripteurs ouverts | copiés, même position | gardés (sauf `FD_CLOEXEC`) |
| mémoire, variables | copiées | perdues |
| tampons libc | **copiés** (double affichage) | **perdus** |
| gestionnaires de signaux | gardés | remis à `SIG_DFL` |
| signaux ignorés | gardés | **gardés** |
| signaux en attente | vidés | gardés |
| alarme | annulée | gardée |
| PID | nouveau | **le même** |

---

## Questions types d'examen

### #q-sorties-possibles (« donnez toutes les sorties possibles »)

Méthode :
1. Lister chaque `write` avec le processus qui le fait.
2. Écrire les **contraintes d'ordre** :
   - dans un même processus, l'ordre du code ;
   - un `fork` : tout ce que le fils écrit vient **après** ce que le père a écrit **avant** le `fork` ;
   - un `wait`/`waitpid` : ce qu'écrit le père après le `wait` vient après **tout** ce qu'écrit le fils attendu ;
   - un `read` bloquant sur un pipe : ce qui suit le `read` vient après le `write` correspondant ;
   - `pause` + `kill` : ce qui suit `pause` vient après le `kill`.
3. Énumérer les ordres compatibles (souvent 2, 4, 6 ou 8). Sans contrainte entre 3 écritures : 3! = 6.
4. Préciser : chaque `write` est atomique (les mots ne se mélangent pas lettre à lettre) ; l'ordre « le plus fréquent » n'est pas garanti.

Exemples corrigés : `partiels/2023/README.md` (abc : 6 sorties), `partiels/2026/README.md` (1234 : 8, puis 5, puis 4 sorties).

### #q-ne-s-arrete-pas (« pourquoi ce programme ne s'arrête pas ? »)

Chercher, dans l'ordre :
1. Un `read` sur un pipe alors qu'un `p[1]` est encore ouvert (souvent dans le père qui lit). `#close-oublie`
2. Un `wait`/`waitpid` sur un fils lui-même bloqué.
3. Un `pause()` dont le signal est déjà arrivé, ou qui attend un signal ignoré. `#course`
4. Un `write` bloqué sur un pipe plein que personne ne lit.
5. Un fils sans `exit` qui retourne dans la boucle du père.

Réponse type : « le père garde `com[1]` ouvert, donc le pipe a toujours un écrivain ; une fois vide, son `read` bloque au lieu de renvoyer 0. Correction : `close(com[1])` dans le père après les `fork`. » (`tp5/copie2fils.c`)

### #q-ou-fermer (« où faut-il fermer p[0] et p[1] ? »)

Pour chaque processus et chaque bout : fermer **dès qu'il est inutile**, mais **après** le dernier `fork` qui doit en hériter. Présenter en tableau processus × bout. Exemples : `partiels/2023/README.md` (5.3), `partiels/2026/README.md` (3.3 e).

### #q-completer-code (squelette avec des `/* TODO */`)

- Respecter les noms et prototypes donnés, les flux imposés (noyau ou libc).
- Tester **chaque** retour (`-1`, `NULL`) avec `perror` + `exit(code)` ; les codes d'erreur sont souvent fixés par l'énoncé.
- Les fils finissent par `exit` ; le père attend ses fils (`waitpid`).
- Penser aux `close` (`#regle-des-close`) et à l'ordre : `pipe` → `fork` → `dup2` → `close` → `exec` → `perror` + `exit(127)`.

### #q-expliquer-programme (« que fait ce programme ? »)

Suivre l'ordre : arguments vérifiés → fichiers ouverts → pipes créés → `fork` (qui fait quoi : père / fils / petit-fils) → communications (qui écrit où, qui lit quoi) → attentes → sorties. Donner un exemple d'exécution. Puis signaler les défauts : retours non testés, `close` manquants, tampons, débordements (`scanf("%s")` sans taille).

### #q-signal-attendre (« le fils doit attendre que l'autre ait fait X »)

Signal : gestionnaire installé **dans le père avant les `fork`**, `while (!recu) pause();` côté qui attend, `kill(pid, SIGUSR1)` côté qui débloque. Pipe (plus simple, sans course) : `read` d'un octet côté qui attend, `write` d'un octet côté qui débloque (`%jeton-pipe`).

### #q-timeout

`alarm(n)` + gestionnaire de `SIGALRM` qui tue le fils (`kill(pid, SIGKILL)`) et affiche « timeout » ; `waitpid` sinon. Voir `partiels/2025/tester2.c`. `%timeout-alarm`

---

## Modèles de code à copier

### %fork-n-fils

```c
for (int i = 0; i < N; i++) {
    pid_t pid = fork();
    if (pid == -1) { perror("fork"); exit(1); }
    if (pid == 0) {
        travail(i);          // le fils fait son travail
        exit(0);             // et SORT : il ne continue pas la boucle
    }
}
while (wait(NULL) != -1);    // le père attend tous ses fils
```

### %fork-arbre (fils et petit-fils)

```c
pid_t f = fork();
if (f == -1) { perror("fork"); exit(1); }
if (f == 0) {                                   // fils
    pid_t pf = fork();
    if (pf == -1) { perror("fork"); exit(1); }
    if (pf == 0) { write(1, "petit-fils ", 11); exit(0); }
    write(1, "fils ", 5);
    waitpid(pf, NULL, 0);                       // le fils attend SON fils
    exit(0);
}
write(1, "pere ", 5);
waitpid(f, NULL, 0);
write(1, "\n", 1);
```

### %code-retour

```c
int st;
pid_t p = waitpid(pid, &st, 0);
if (WIFEXITED(st))
    printf("fils %d : exit(%d)\n", p, WEXITSTATUS(st));
else if (WIFSIGNALED(st))
    printf("fils %d : tué par le signal %d\n", p, WTERMSIG(st));
```

### %pipe-fils-vers-pere (les fils envoient un résultat)

```c
int p[2];
if (pipe(p) == -1) { perror("pipe"); exit(1); }
for (int i = 0; i < N; i++) {
    pid_t pid = fork();
    if (pid == -1) { perror("fork"); exit(1); }
    if (pid == 0) {
        close(p[0]);                         // le fils ne lit pas
        long res = calcul(i);
        write(p[1], &res, sizeof(res));      // binaire, atomique (< 4096 octets)
        close(p[1]);
        exit(0);
    }
}
close(p[1]);                                 // INDISPENSABLE : sinon read ne renvoie jamais 0
long res, total = 0;
while (read(p[0], &res, sizeof(res)) == sizeof(res))
    total += res;
close(p[0]);
while (wait(NULL) != -1);
printf("%ld\n", total);
```

### %pipe-pere-vers-fils

```c
int p[2];
pipe(p);
pid_t pid = fork();
if (pid == 0) {
    close(p[1]);                             // le fils ne fait que lire
    int x;
    while (read(p[0], &x, sizeof(x)) == sizeof(x))
        printf("fils a reçu %d\n", x);
    close(p[0]);
    exit(0);
}
close(p[0]);                                 // le père ne fait qu'écrire
for (int x = 1; x <= 3; x++)
    write(p[1], &x, sizeof(x));
close(p[1]);                                 // le fils verra la fin de fichier
waitpid(pid, NULL, 0);
```

### %pipe-cmd1-cmd2 (équivalent de `cmd1 | cmd2`)

```c
int p[2];
pipe(p);
pid_t g = fork();
if (g == 0) {                       // cmd1 : écrit dans le pipe
    dup2(p[1], 1);
    close(p[0]); close(p[1]);
    execlp("ls", "ls", (char *)NULL);
    perror("exec ls"); exit(127);
}
pid_t d = fork();
if (d == 0) {                       // cmd2 : lit dans le pipe
    dup2(p[0], 0);
    close(p[0]); close(p[1]);
    execlp("wc", "wc", "-l", (char *)NULL);
    perror("exec wc"); exit(127);
}
close(p[0]); close(p[1]);           // le père ferme TOUT
waitpid(g, NULL, 0);
waitpid(d, NULL, 0);
```

### %dup2-redirection (équivalent de `cmd < in > out`)

```c
int in = open(argv[1], O_RDONLY);
if (in == -1) { fprintf(stderr, "%s: cannot open '%s' for reading: %s\n", argv[0], argv[1], strerror(errno)); exit(1); }
int out = open(argv[2], O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);
if (out == -1) { fprintf(stderr, "%s: cannot open '%s' for writing: %s\n", argv[0], argv[2], strerror(errno)); exit(1); }
dup2(in, 0);     // 0 = argv[1]
dup2(out, 1);    // 1 = argv[2]
close(in);
close(out);
```

### %dup-sauver-restaurer

```c
int save0 = dup(0), save1 = dup(1);   // sauvegarde des flux d'origine
dup2(fin, 0); dup2(fout, 1);          // redirection
// ... travail sur les fichiers ...
dup2(save0, 0); dup2(save1, 1);       // restauration
close(save0); close(save1);
```

### %exec-dans-un-fils

```c
pid_t pid = fork();
if (pid == -1) { perror("fork"); exit(1); }
if (pid == 0) {
    // redirections éventuelles ici (dup2)
    execl(chemin, chemin, (char *)NULL);
    perror("execl");
    exit(127);                  // le père saura que l'exec a échoué
}
int st;
waitpid(pid, &st, 0);
if (WIFEXITED(st) && WEXITSTATUS(st) == 127) fprintf(stderr, "cannot run '%s'\n", chemin);
```

### %signal-attendre (attendre un signal sans course)

```c
volatile sig_atomic_t recu = 0;
void on_usr1(int sig) { (void)sig; recu = 1; }

// dans le PÈRE, AVANT les fork (le gestionnaire est hérité) :
if (signal(SIGUSR1, on_usr1) == SIG_ERR) { perror("signal"); exit(1); }

// côté qui attend :
while (!recu)
    pause();

// côté qui réveille (il doit connaître le PID, par ex. hérité du fork précédent) :
kill(pid_qui_attend, SIGUSR1);
```
Version strictement sans course : bloquer `SIGUSR1` avec `sigprocmask` avant les `fork`, puis `while (!recu) sigsuspend(&ancien);` (voir `@sigsuspend`).

### %timeout-alarm

```c
pid_t fils;
void on_alarm(int sig) {
    (void)sig;
    kill(fils, SIGKILL);                       // on tue le fils trop lent
    write(1, "FAIL: timeout\n", 14);
    _exit(1);
}
...
signal(SIGALRM, on_alarm);
fils = fork();
if (fils == 0) { execl(prog, prog, (char *)NULL); perror("execl"); exit(127); }
alarm(60);                                     // SIGALRM dans 60 s
int st;
waitpid(fils, &st, 0);                         // si le fils finit avant : on continue
alarm(0);                                      // annule l'alarme
```

### %jeton-pipe (imposer un ordre entre processus)

```c
int a[2]; pipe(a);                // de A vers B
// processus A :
write(1, "il ", 3);
write(a[1], "x", 1);              // passe le jeton
// processus B :
char c;
read(a[0], &c, 1);                // bloque tant que A n'a pas écrit
write(1, "fait ", 5);
```
Chaque processus ferme les bouts inutiles. Exemples : `partiels/2022/il_fait_beau.c`, `partiels/2026/1234-pipe.c`.

### %taille-fichier

```c
int fd = open(f, O_RDONLY);
off_t sz = lseek(fd, 0, SEEK_END);    // taille
lseek(fd, 0, SEEK_SET);               // retour au début si on veut lire
// ou : struct stat st; fstat(fd, &st); st.st_size
// libc : fseek(fp, 0, SEEK_END); long sz = ftell(fp);
```

### %decoupage-n (N tranches d'un fichier, en parallèle)

```c
// fils i : octets [i*sz/N, (i+1)*sz/N[
off_t deb = i * sz / N, fin = (i + 1) * sz / N;
int fd = open(f, O_RDONLY);           // SON propre open : sa propre position
lseek(fd, deb, SEEK_SET);
char buf[65536];
long nl = 0;
off_t reste = fin - deb;
while (reste > 0) {
    ssize_t n = read(fd, buf, reste < (off_t)sizeof(buf) ? reste : (off_t)sizeof(buf));
    if (n <= 0) break;
    for (ssize_t k = 0; k < n; k++) if (buf[k] == '\n') nl++;
    reste -= n;
}
close(fd);
```
Code complet : `tp5/wc-par-v1.c` (affichage), `tp5/wc-par-v2.c` (code de retour), `tp5/wc-par-v3.c` (pipe), `tp5/wc-par.c` (N fils), `tp5/wc-par-v4.c` et `tp5/wc-par-v5.c` (threads).

### %lire-caractere (boucle de lecture)

```c
// flux noyau
char c;
ssize_t n;
while ((n = read(fd, &c, 1)) == 1) { /* traiter c */ }
if (n == -1) { perror("read"); exit(1); }

// flux libc
char c;
while (fread(&c, 1, 1, f) == 1) { /* traiter c */ }
if (ferror(f)) { perror("fread"); exit(1); }
```
Compter lignes et colonnes : `col++` pour chaque caractère, puis `if (c == '\n') { ligne++; col = 0; }` (`tp3/check_parentheses2.c`, `tp3/numbering.c`).

### %thread-mutex-compteur

Voir `@pthread_create` et `@pthread_mutex` ci-dessus, code complet `tp5/wc-par-v5.c`.

---

## Index des tags vers les fichiers

Généré automatiquement à partir des lignes `// tags :` des fichiers `.c` (TP3, TP4, TP5, partiels).

<!-- INDEX-DEBUT -->
| Tag | Fichiers |
|---|---|
| `@_exit` | `partiels/2023/foo2.c` |
| `@alarm` | `tp4/mysleep.c`, `partiels/2025/tester.c`, `partiels/2025/tester2.c` |
| `@close` | `tp3/delLastByte-v2.c`, `tp3/delLastByte.c`, `tp3/lire3a.c`, `tp3/lire3b.c`, `tp3/lire3c.c`, `tp3/readpasswd.c`, `tp4/fifosize.c`, `tp4/pipesize.c`, `tp5/copie2fils.c`, `tp5/forkPN-v1.c`, `tp5/forkPN-v2.c`, `tp5/minishell.c`, `tp5/wc-par-v1.c`, `tp5/wc-par-v2.c`, `tp5/wc-par-v3.c`, `tp5/wc-par-v4.c`, `tp5/wc-par-v5.c`, `tp5/wc-par.c`, `partiels/2022/il_fait_beau.c`, `partiels/2023/abc-pipe.c`, `partiels/2023/foo.c`, `partiels/2023/foo2.c`, `partiels/2024/cat_while.c`, `partiels/2025/tester.c`, `partiels/2025/tester2.c`, `partiels/2026/1234-pipe.c`, `partiels/2026/1234-signal.c` |
| `@dup` | `tp3/lire3c.c` |
| `@dup2` | `tp3/lire3a.c`, `tp3/lire3b.c`, `tp3/lire3c.c`, `tp5/forkPN-v1.c`, `tp5/forkPN-v2.c`, `tp5/forkPN-v3.c`, `tp5/minishell.c`, `partiels/2023/foo.c`, `partiels/2023/foo2.c`, `partiels/2025/tester.c`, `partiels/2025/tester2.c` |
| `@execl` | `tp3/lire3a.c`, `tp3/lire3b.c`, `tp3/lire3c.c`, `tp3/lire3exec.c`, `partiels/2025/tester.c`, `partiels/2025/tester2.c` |
| `@execlp` | `tp5/minishell.c` |
| `@execv` | `tp3/iacmp.c` |
| `@exit` | `tp3/readpasswd.c`, `tp4/fifosize.c`, `tp4/mysleep.c`, `tp4/pipesize-naif.c`, `tp4/pipesize.c`, `tp4/sigsend.c`, `tp5/copie2fils.c`, `tp5/forkPN-v1.c`, `tp5/forkPN-v2.c`, `tp5/forkPN-v3.c`, `tp5/greeting.c`, `tp5/hello-wait.c`, `tp5/hello.c`, `tp5/hello_mutex.c`, `tp5/hello_sleep.c`, `tp5/minishell.c`, `tp5/sleepsort.c`, `tp5/wc-par-v1.c`, `tp5/wc-par-v2.c`, `tp5/wc-par-v3.c`, `tp5/wc-par-v4.c`, `tp5/wc-par-v5.c`, `tp5/wc-par.c`, `partiels/2022/il_fait_beau.c`, `partiels/2022/wc_parallele_n.c`, `partiels/2023/abc-pipe.c`, `partiels/2023/abc.c`, `partiels/2023/foo.c`, `partiels/2023/foo2.c`, `partiels/2024/cat_while.c`, `partiels/2025/tester.c`, `partiels/2025/tester2.c`, `partiels/2026/1234-pipe.c`, `partiels/2026/1234-signal.c`, `partiels/2026/1234.c`, `partiels/2026/sed_x.c` |
| `@fcntl` | `tp4/pipesize.c` |
| `@fflush` | `tp3/readpasswd1.c`, `tp4/pipesize-naif.c`, `tp5/forkPN-v1.c`, `tp5/forkPN-v2.c`, `tp5/forkPN-v3.c`, `tp5/minishell.c` |
| `@fopen` | `tp3/check_parentheses.c`, `tp3/check_parentheses2.c`, `tp3/delLastByte-libc.c`, `tp3/numbering-file.c`, `partiels/2026/sed_x.c` |
| `@fork` | `tp5/copie2fils.c`, `tp5/forkPN-v1.c`, `tp5/forkPN-v2.c`, `tp5/forkPN-v3.c`, `tp5/greeting.c`, `tp5/hello-wait.c`, `tp5/hello.c`, `tp5/minishell.c`, `tp5/sleepsort.c`, `tp5/wc-par-v1.c`, `tp5/wc-par-v2.c`, `tp5/wc-par-v3.c`, `tp5/wc-par.c`, `partiels/2022/il_fait_beau.c`, `partiels/2022/wc_parallele_n.c`, `partiels/2023/abc-pipe.c`, `partiels/2023/abc.c`, `partiels/2023/foo.c`, `partiels/2023/foo2.c`, `partiels/2024/cat_while.c`, `partiels/2025/tester.c`, `partiels/2025/tester2.c`, `partiels/2026/1234-pipe.c`, `partiels/2026/1234-signal.c`, `partiels/2026/1234.c` |
| `@fread` | `tp3/check_parentheses.c`, `tp3/check_parentheses2.c`, `tp3/delLastByte-libc.c`, `tp3/numbering-file.c`, `tp3/numbering.c`, `partiels/2026/sed_x.c` |
| `@fseek` | `tp3/delLastByte-libc.c` |
| `@fstat` | `tp3/delLastByte-v2.c`, `partiels/2022/wc_parallele_n.c` |
| `@fwrite` | `tp3/delLastByte-libc.c`, `partiels/2026/sed_x.c` |
| `@kill` | `tp4/sigsend.c`, `tp5/forkPN-v2.c`, `tp5/forkPN-v3.c`, `tp5/minishell.c`, `partiels/2025/tester2.c`, `partiels/2026/1234-signal.c` |
| `@lseek` | `tp3/delLastByte.c`, `tp5/wc-par-v1.c`, `tp5/wc-par-v2.c`, `tp5/wc-par-v3.c`, `tp5/wc-par-v4.c`, `tp5/wc-par-v5.c`, `tp5/wc-par.c`, `partiels/2022/wc_parallele_n.c`, `partiels/2023/foo2.c` |
| `@mkfifo` | `tp4/fifosize.c` |
| `@open` | `tp3/delLastByte-v2.c`, `tp3/delLastByte.c`, `tp3/lire3a.c`, `tp3/lire3b.c`, `tp3/lire3c.c`, `tp3/readpasswd.c`, `tp4/fifosize.c`, `tp5/copie2fils.c`, `tp5/minishell.c`, `tp5/wc-par-v1.c`, `tp5/wc-par-v2.c`, `tp5/wc-par-v3.c`, `tp5/wc-par-v4.c`, `tp5/wc-par-v5.c`, `tp5/wc-par.c`, `partiels/2022/wc_parallele_n.c`, `partiels/2023/foo.c`, `partiels/2023/foo2.c`, `partiels/2025/tester.c`, `partiels/2025/tester2.c` |
| `@pause` | `tp4/mysleep.c`, `partiels/2025/tester.c`, `partiels/2026/1234-signal.c` |
| `@pipe` | `tp4/pipesize-naif.c`, `tp4/pipesize.c`, `tp5/copie2fils.c`, `tp5/forkPN-v1.c`, `tp5/forkPN-v2.c`, `tp5/forkPN-v3.c`, `tp5/minishell.c`, `tp5/wc-par-v3.c`, `tp5/wc-par.c`, `partiels/2022/il_fait_beau.c`, `partiels/2022/wc_parallele_n.c`, `partiels/2023/abc-pipe.c`, `partiels/2023/foo.c`, `partiels/2023/foo2.c`, `partiels/2024/cat_while.c`, `partiels/2025/tester2.c`, `partiels/2026/1234-pipe.c`, `partiels/2026/1234-signal.c` |
| `@pthread_create` | `tp5/hello_mutex.c`, `tp5/hello_sleep.c`, `tp5/wc-par-v4.c`, `tp5/wc-par-v5.c` |
| `@pthread_join` | `tp5/hello_mutex.c`, `tp5/hello_sleep.c`, `tp5/wc-par-v4.c`, `tp5/wc-par-v5.c` |
| `@pthread_mutex` | `tp5/hello_mutex.c`, `tp5/wc-par-v5.c` |
| `@read` | `tp3/delLastByte-v2.c`, `tp3/delLastByte.c`, `tp3/readpasswd.c`, `tp3/readpasswd1.c`, `tp5/copie2fils.c`, `tp5/forkPN-v1.c`, `tp5/forkPN-v2.c`, `tp5/forkPN-v3.c`, `tp5/wc-par-v1.c`, `tp5/wc-par-v2.c`, `tp5/wc-par-v3.c`, `tp5/wc-par-v4.c`, `tp5/wc-par-v5.c`, `tp5/wc-par.c`, `partiels/2022/il_fait_beau.c`, `partiels/2022/wc_parallele_n.c`, `partiels/2023/abc-pipe.c`, `partiels/2023/foo.c`, `partiels/2023/foo2.c`, `partiels/2024/cat_while.c`, `partiels/2025/tester2.c`, `partiels/2026/1234-pipe.c`, `partiels/2026/1234-signal.c` |
| `@setpgid` | `tp5/minishell.c` |
| `@signal` | `tp4/mysleep.c`, `tp5/forkPN-v2.c`, `tp5/forkPN-v3.c`, `tp5/minishell.c`, `partiels/2025/tester.c`, `partiels/2025/tester2.c`, `partiels/2026/1234-signal.c` |
| `@sleep` | `tp5/hello-wait.c`, `tp5/hello.c`, `tp5/hello_sleep.c`, `tp5/sleepsort.c` |
| `@system` | `tp3/readpasswd.c` |
| `@tcsetpgrp` | `tp5/minishell.c` |
| `@ttyname` | `tp3/readpasswd.c` |
| `@unlink` | `tp4/fifosize.c` |
| `@wait` | `tp5/copie2fils.c`, `tp5/forkPN-v1.c`, `tp5/forkPN-v2.c`, `tp5/forkPN-v3.c`, `tp5/greeting.c`, `tp5/hello-wait.c`, `tp5/sleepsort.c`, `tp5/wc-par-v1.c`, `tp5/wc-par-v2.c`, `tp5/wc-par-v3.c`, `tp5/wc-par.c`, `partiels/2022/il_fait_beau.c`, `partiels/2022/wc_parallele_n.c`, `partiels/2023/foo.c`, `partiels/2023/foo2.c` |
| `@waitpid` | `tp5/minishell.c`, `partiels/2023/abc-pipe.c`, `partiels/2023/abc.c`, `partiels/2024/cat_while.c`, `partiels/2025/tester.c`, `partiels/2025/tester2.c`, `partiels/2026/1234-pipe.c`, `partiels/2026/1234-signal.c`, `partiels/2026/1234.c` |
| `@write` | `tp3/delLastByte-v2.c`, `tp3/delLastByte.c`, `tp3/readpasswd.c`, `tp4/fifosize.c`, `tp4/pipesize-naif.c`, `tp4/pipesize.c`, `tp5/copie2fils.c`, `tp5/forkPN-v1.c`, `tp5/forkPN-v2.c`, `tp5/forkPN-v3.c`, `tp5/greeting.c`, `tp5/hello-wait.c`, `tp5/hello.c`, `tp5/hello_mutex.c`, `tp5/hello_sleep.c`, `tp5/wc-par-v3.c`, `tp5/wc-par.c`, `partiels/2022/il_fait_beau.c`, `partiels/2022/wc_parallele_n.c`, `partiels/2023/abc-pipe.c`, `partiels/2023/abc.c`, `partiels/2023/foo.c`, `partiels/2023/foo2.c`, `partiels/2024/cat_while.c`, `partiels/2026/1234-pipe.c`, `partiels/2026/1234-signal.c`, `partiels/2026/1234.c` |
| `%code-retour` | `tp5/wc-par-v2.c` |
| `%decoupage-n` | `tp5/wc-par-v1.c`, `tp5/wc-par-v2.c`, `tp5/wc-par-v3.c`, `tp5/wc-par-v4.c`, `tp5/wc-par-v5.c`, `tp5/wc-par.c`, `partiels/2022/wc_parallele_n.c` |
| `%dup-sauver-restaurer` | `tp3/lire3c.c` |
| `%dup2-redirection` | `tp3/lire3a.c`, `tp3/lire3b.c`, `tp5/minishell.c`, `partiels/2025/tester2.c` |
| `%exec-dans-un-fils` | `tp3/iacmp.c`, `tp5/minishell.c`, `partiels/2025/tester.c`, `partiels/2025/tester2.c` |
| `%fork-arbre` | `tp5/greeting.c`, `partiels/2023/abc-pipe.c`, `partiels/2023/abc.c`, `partiels/2026/1234-pipe.c`, `partiels/2026/1234-signal.c`, `partiels/2026/1234.c` |
| `%fork-n-fils` | `tp5/hello-wait.c`, `tp5/sleepsort.c`, `tp5/wc-par-v1.c`, `tp5/wc-par.c`, `partiels/2022/wc_parallele_n.c` |
| `%jeton-pipe` | `partiels/2022/il_fait_beau.c`, `partiels/2026/1234-pipe.c` |
| `%lire-caractere` | `tp3/check_parentheses.c`, `tp3/check_parentheses2.c`, `tp3/numbering-file.c`, `tp3/numbering.c` |
| `%pipe-cmd1-cmd2` | `tp5/minishell.c`, `partiels/2024/cat_while.c` |
| `%pipe-fils-vers-pere` | `tp5/copie2fils.c`, `tp5/wc-par-v3.c`, `tp5/wc-par.c`, `partiels/2022/wc_parallele_n.c`, `partiels/2023/abc-pipe.c`, `partiels/2023/foo2.c`, `partiels/2025/tester2.c` |
| `%pipe-pere-vers-fils` | `tp5/forkPN-v1.c` |
| `%signal-attendre` | `tp4/mysleep.c`, `tp5/forkPN-v3.c`, `partiels/2026/1234-signal.c` |
| `%taille-fichier` | `tp3/delLastByte-libc.c`, `tp3/delLastByte-v2.c`, `tp3/delLastByte.c`, `partiels/2023/foo2.c` |
| `%thread-mutex-compteur` | `tp5/wc-par-v5.c` |
| `%timeout-alarm` | `partiels/2025/tester.c`, `partiels/2025/tester2.c` |
| `#close-oublie` | `tp5/copie2fils.c`, `tp5/forkPN-v1.c`, `tp5/forkPN-v2.c`, `partiels/2024/cat_while.c` |
| `#course` | `tp4/mysleep.c`, `tp5/hello.c`, `tp5/hello_mutex.c`, `tp5/hello_sleep.c`, `partiels/2022/il_fait_beau.c`, `partiels/2025/tester.c`, `partiels/2026/1234-signal.c` |
| `#fifo` | `tp4/fifosize.c` |
| `#fork-ou-thread` | `tp5/wc-par-v4.c` |
| `#groupe-processus` | `tp5/forkPN-v3.c`, `tp5/minishell.c` |
| `#heritage` | `tp3/iacmp.c`, `tp3/lire3a.c`, `tp3/lire3b.c`, `tp3/lire3c.c`, `tp3/lire3exec.c` |
| `#interblocage` | `tp4/pipesize-naif.c` |
| `#libc` | `tp3/check_parentheses.c`, `tp3/check_parentheses2.c`, `tp3/delLastByte-libc.c`, `tp3/numbering-file.c`, `tp3/numbering.c`, `partiels/2026/sed_x.c` |
| `#mutex` | `tp5/hello_mutex.c`, `tp5/wc-par-v5.c` |
| `#non-bloquant` | `tp4/fifosize.c`, `tp4/pipesize.c` |
| `#noyau` | `tp3/delLastByte-v2.c`, `tp3/delLastByte.c`, `tp3/lire.c`, `tp3/readpasswd.c`, `tp3/readpasswd1.c` |
| `#orphelin` | `tp5/hello-wait.c`, `tp5/hello.c` |
| `#position-partagee` | `tp3/lire3exec.c`, `tp5/copie2fils.c`, `tp5/wc-par-v1.c`, `partiels/2023/foo.c` |
| `#redirection` | `tp3/lire3a.c`, `tp3/lire3b.c`, `tp3/lire3c.c`, `tp5/minishell.c`, `partiels/2026/sed_x.c` |
| `#sigpipe` | `tp5/forkPN-v2.c`, `partiels/2024/cat_while.c` |
| `#table-signaux` | `tp4/sigsend.c` |
| `#tampon-libc` | `partiels/2023/foo.c`, `partiels/2023/foo2.c` |
| `#terminal` | `tp3/readpasswd.c`, `tp3/readpasswd1.c` |
| `#thread` | `tp5/hello_mutex.c`, `tp5/hello_sleep.c`, `tp5/wc-par-v4.c` |
| `#troncature` | `tp3/delLastByte-libc.c`, `tp3/delLastByte-v2.c`, `tp3/delLastByte.c`, `partiels/2026/sed_x.c` |
| `#q-completer-code` | `partiels/2024/cat_while.c`, `partiels/2025/tester.c` |
| `#q-expliquer-programme` | `partiels/2023/foo.c` |
| `#q-ne-s-arrete-pas` | `tp5/copie2fils.c`, `partiels/2024/cat_while.c` |
| `#q-ou-fermer` | `tp5/copie2fils.c`, `tp5/forkPN-v1.c`, `partiels/2023/foo2.c` |
| `#q-sorties-possibles` | `tp5/greeting.c`, `tp5/hello.c`, `partiels/2022/il_fait_beau.c`, `partiels/2023/abc.c`, `partiels/2026/1234-pipe.c`, `partiels/2026/1234-signal.c`, `partiels/2026/1234.c` |
<!-- INDEX-FIN -->
