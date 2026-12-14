# TP5 : Signaux, création de processus (corrigé)

Sujet : `../sujets/tp5-suj.pdf` (texte : `../sujets/tp5-suj.txt`).
Tous les programmes sont en C, commentés ligne par ligne, et compilés sans avertissement avec `gcc -Wall -Wextra`.
Ils ont été testés sous Linux avec les commandes du sujet et les fichiers de `/pub/FISE_OSSE11/syscall` (copie dans `../fichiers/syscall`).
Les numéros de diapos renvoient au cours `../cours/slides/5_processus.pdf`.

**Uniquement les fonctions du cours** : `fork`, `wait`, `exit` (diapos 5 à 9), `kill`, `signal`, `pause`, `alarm` (diapos 14 à 19), plus les flux noyau et `dup2` du TP4.
- **Imposées par le sujet :** `WEXITSTATUS` (ex 5), `execl` et `dup2` (ex 6).
- **Ajout justifié :** `waitpid` (ex 6), pour attendre **un** fils précis et récupérer son statut.

## Compilation

```sh
for p in hello hello-wait sleepsort sigsend mysleep wc-par-v1 wc-par-v2 tester tester2 ; do
    gcc -Wall -Wextra -o $p $p.c
done
gcc -Wall -Wextra -o sigcatch /pub/FISE_OSSE11/syscall/sigcatch.c
```

## Fichiers

| Exercice | Fichier(s) | Rôle |
|---|---|---|
| 1 | `hello.c` `hello-wait.c` | deux fils, sans puis avec `wait` |
| 2 | `sleepsort.c` | tri par `sleep`, un fils par entier |
| 3 | `sigsend.c` | le `TODO` complété : `kill(pid, signum)` ; `sigcatch` est fourni |
| 4 | `mysleep.c` | `sleep` refait avec `alarm` + `pause` |
| 5 | `wc-par-v1.c` `wc-par-v2.c` | `wc -l` parallèle : affichage, puis code de retour |
| 6 | `tester.c` `tester2.c` | programme `tester` (examen 2024-2025) : squelette complété, puis Q4 à Q6 |

---

## Exercice 1 : `fork`, `wait`

**Q1 : `hello.c`.**
```sh
sh$ ./hello
hellosh$  world        # 1 s plus tard
                       # 2 s plus tard : le "\n"
```
- Le père écrit `hello` et se termine tout de suite. Le shell **n'attend que le père** : il réaffiche son prompt, et ` world` puis `\n` arrivent **après** le prompt. Les fils, devenus orphelins, sont adoptés par `init` (ou `systemd`).
- Chaque fils se termine par `exit(0)`. Sans lui, il reviendrait dans `main` et exécuterait la suite du code du père : création de fils supplémentaires, `hello` écrit plusieurs fois.
- `write` plutôt que `printf` : `fork` **copie** le tampon de la libc. Un `printf("hello")` non vidé avant un `fork` serait écrit deux fois (une par processus).

**Q2 : `hello-wait.c`.** On ajoute `wait(NULL); wait(NULL);` à la fin du père : un `wait` par fils, car `wait` attend la fin d'**un** fils quelconque (diapo 6). Le prompt ne revient qu'après `hello world\n`, au bout de 2 s.

## Exercice 2 : `sleepsort`

```sh
./sleepsort 3 1 5 4 3     # 1 3 3 4 5, un par ligne, en ~5 s
```
- On vérifie **tous** les arguments avant le premier `fork`. Sinon, une erreur sur le 3e argument laisserait deux fils déjà lancés.
- Le fils `i` fait `sleep(ni)`, puis `printf`, puis `exit(0)`. Le `exit` vide le tampon de `printf` et empêche le fils de continuer la boucle du père.
- Le père attend avec `while (wait(NULL) != -1);` : `wait` renvoie -1 (`ECHILD`) quand il n'y a plus de fils.
- **Limites.** Le tri dure `max(ni)` secondes. Deux entiers proches peuvent sortir dans le désordre sur une machine chargée. C'est le même tri que le script `sleepsort` du TP3, en C.

## Exercice 3 : `kill`, `signal`

**Q1 : `sigsend.c`.** Il ne manquait qu'une ligne :
```c
int status = kill(pid, signum);   // 0 si succès, -1 sinon (errno : ESRCH, EPERM)
```
`kill` porte mal son nom : il **envoie** un signal, c'est le **destinataire** qui décide quoi en faire (diapo 15).
J'ai aussi corrigé `signal_atoi` pour accepter le préfixe `SIG` : l'usage annonce `sigsend SIGsig pid`, mais `strstr("HUP", "SIGHUP")` échoue, donc `./sigsend SIGHUP 1234` répondait `unknown signal`.

**Q2 : que fait `sigcatch` ?** (les numéros de lignes du sujet correspondent au fichier de `/pub` de cette année)

| Lignes | Réponse |
|---|---|
| 24 à 29 | Attache le **gestionnaire `callback`** à tous les signaux de **1** à **22**. |
| 26 à 27 | Affiche un message d'erreur pour les signaux qui ne sont pas **attrapables** (modifiables) : `SIGKILL` (9) et `SIGSTOP` (19), cf. diapo 16. |
| 33 à 36 | Boucle infinie : affichage d'une **lettre** (`a`, `b`, ..., `z`, puis on recommence) puis attente d'un **signal** (`pause`). |
| 15 à 16 | Le gestionnaire affiche le **PID du processus, le nom et le numéro du signal reçu**. |

Au lancement on voit donc :
```
call to signal failed (SIGKILL=9): Invalid argument
call to signal failed (SIGSTOP=19): Invalid argument
pid=4242
a
```

**Q3 c : état des deux processus.** Ils sont **endormis** (état `S` dans `ps -o pid,stat,cmd`) : ils sont bloqués dans `pause()` et ne consomment pas de CPU. Ils attendent un signal.

**Q4 : envoi de signaux.** `./sigsend hup <pid1>` affiche `callback:pid=...: got signal SIGHUP (1).` dans le terminal de `pid1`. La lettre suivante s'affiche ensuite : `pause()` est interrompue au retour du gestionnaire, puis la boucle refait un tour. Même chose avec `./sigsend 10 <pid2>` : `SIGUSR1 (10)`.

**Q5 : `<CTRL-C>`.**
- b. **Non**, ils ne se sont pas terminés. Ils affichent `got signal SIGINT (2)`.
- c. `<CTRL-C>` n'est pas lu par le programme : c'est le **terminal** (le pilote tty) qui l'intercepte et envoie **`SIGINT`** au(x) processus en avant-plan de ce terminal. Le comportement par défaut de `SIGINT` est la terminaison, mais `sigcatch` l'a remplacé par `callback`.

**Q6 : `<CTRL-Z>`.**
- b. **Non**, ils ne sont pas en pause : `got signal SIGTSTP (20)`.
- c. Le terminal envoie **`SIGTSTP`**, dont le comportement par défaut est la **suspension** (c'est ce que fait le shell quand on tape `<CTRL-Z>` sur une commande normale, TP1). Ici il est attrapé, donc rien n'est suspendu.

**Q7 : `SIGSTOP`.**
- b. **Non** : aucun message `callback` ne s'affiche. `SIGSTOP` ne peut être ni attrapé ni ignoré : le noyau **suspend** le processus directement (état `T` dans `ps`).
- c. `SIGUSR1` : **pas de message**. Un processus suspendu n'exécute rien, donc pas son gestionnaire non plus. Le signal est noté **en attente** (pendant) par le noyau.
- d. `<CTRL-C>` : même chose, `SIGINT` reste en attente.
- e. `SIGCONT` : le processus **reprend** (c'est le noyau qui le relance, quel que soit le gestionnaire) et affiche `got signal SIGCONT (18)`, puisque `SIGCONT`, lui, peut être attrapé.
- f. `SIGUSR1` et `SIGINT` **ne sont pas perdus** : ils sont délivrés juste à la reprise, et leurs messages apparaissent avec celui de `SIGCONT` (dans un ordre qui n'est pas garanti).

**Q8 : plusieurs `SIGUSR1` pendant la suspension.** Un seul est traité. Pour chaque signal, le noyau ne garde qu'**un bit** « en attente » : 3 envois pendant la suspension = 1 bit à 1 = **1 réception**. Les signaux ne sont pas comptés, et ne servent donc pas à transmettre un nombre d'événements.

Expérience reproduite sans `xterm` (l'ordre des messages dépend de l'ordonnancement) :
```sh
./sigcatch & P=$!
kill -STOP $P ; kill -USR1 $P ; kill -USR1 $P ; kill -USR1 $P ; kill -INT $P
kill -CONT $P      # -> SIGCONT, SIGUSR1 (une seule fois), SIGINT
```

**Q9 : terminer avec `kill`.** `kill <pid>` envoie `SIGTERM`, mais `sigcatch` l'attrape aussi : `got signal SIGTERM (15)`, et rien d'autre ne se passe. Il faut le seul signal de terminaison qu'on ne peut pas attraper :
```sh
kill -KILL <pid1> <pid2>     # ou kill -9 ...
```
Le shell affiche alors `Processus arrêté` (`Killed`), et `$?` vaut 137 = 128 + 9.

## Exercice 4 : `pause`, `alarm`

`mysleep.c` :
```c
void reveil(int sig) { (void)sig; }      // ne fait rien, mais existe

void mysleep(unsigned int nb) {
    if (nb == 0) return;                 // alarm(0) n'arme rien : pause() attendrait toujours
    signal(SIGALRM, reveil);             // 1. gestionnaire AVANT l'alarme
    alarm(nb);                           // 2. SIGALRM dans nb secondes
    pause();                             // 3. dort jusqu'au signal
}
```
```sh
time ./mysleep 3      # ./mysleep [4242]   done.   real 0m3,00s
```
- **Le piège annoncé par la note.** Sans gestionnaire, `SIGALRM` garde son comportement **par défaut : terminer le processus**. Le programme meurt au bout de `nb` secondes, sans afficher `done.` (le shell affiche `Minuterie d'alerte`). Le gestionnaire vide sert uniquement à remplacer ce comportement par défaut.
- **`SIG_IGN` ne marche pas non plus.** Un signal ignoré ne réveille pas `pause()`, qui ne se termine que si un **gestionnaire** a été exécuté.
- **Limites.** Un autre signal attrapé réveille `pause()` plus tôt. Et si `SIGALRM` arrivait entre `alarm` et `pause`, on attendrait pour toujours : c'est le défaut de `hello_pause.c` signalé diapo 19. La solution est `sigsuspend` (voir `hello_sigsuspend.c` dans `../cours/code/`).

## Exercice 5 : `wc -l` parallèle (`fork`, `wait`)

**Q1 : `wc-par-v1.c`.**
- Le père calcule la taille avec `lseek(fd, 0, SEEK_END)`, qui renvoie la nouvelle position, c'est-à-dire la taille.
- Le fils `i` traite `[i*sz/4, (i+1)*sz/4[`. La fin d'une plage est exactement le début de la suivante : aucun octet n'est compté deux fois ni oublié.
- Chaque fils fait **son propre `open`**. Si le père ouvrait le fichier avant les `fork`, les 4 fils partageraient la **même position** (le même flux, TP4) et leurs `lseek` se marcheraient dessus.
- La lecture se fait par blocs de 64 Kio. Avec `read` octet par octet, il y aurait 200 millions d'appels système pour 200 Mo.

**Q2-Q3.** Sur un fichier aléatoire de 200 Mo :
```
817788 /tmp/bigfile.txt                     # wc -l
fils 1 [52428800, 104857600[ : 205391       # wc-par-v1 : dans le désordre,
fils 3 [157286400, 209715200[ : 204362      # selon l'ordonnancement
fils 2 [104857600, 157286400[ : 204159
fils 0 [0, 52428800[ : 203876               # somme = 817788
```
Les comptes sont justes, mais il faut faire la somme à la main, et les lignes sortent dans n'importe quel ordre.

**Q4 : `wc-par-v2.c`.** Le fils fait `exit(nl)`. Le père fait `wait(&status)`, puis `total += WEXITSTATUS(status)` après avoir vérifié `WIFEXITED(status)`.

**Q5 : défauts de cette approche.**
- **Le code de retour ne garde que 8 bits** (0 à 255). `WEXITSTATUS` renvoie `nl % 256`. Sur un petit fichier (chaque quart < 256 lignes), le total est juste. Sur 200 Mo, `wc-par-v2` affiche **380** au lieu de 817788.
- On ne peut plus distinguer une **erreur** d'un résultat. Par convention, un code non nul veut dire « échec », et ici il est utilisé comme donnée.
- Un code de retour ne transmet qu'un entier, et seulement à la fin du fils.

La bonne solution est un **pipe** : c'est le TP6, exercice 2 (`wc-par-v3.c`).

## Exercice 6 : programme `tester` (examen 2024-2025)

Même corrigé que `partiels/2025`, exercice 4. `tester.c` = Q1 à Q3, `tester2.c` = Q4 à Q6 réunies.

**Q1 : `main`.**
```c
pid_t pid = fork();
if (pid == -1) { perror("[fork]"); exit(3); }
if (pid == 0)
    child(argv[1], argv[2]);        // ne revient jamais

alarm(60);
pause();

/* clean up */
alarm(0);                           // annule l'alarme en cours
waitpid(pid, NULL, 0);              // récupère le fils (évite le zombie)
```

**Q2 : `child`.**
```c
int fd = open(inputfile, O_RDONLY);
if (fd == -1) { perror("[open]"); exit(1); }
if (dup2(fd, 0) == -1) { perror("[dup2]"); exit(1); }   // stdin = inputfile
close(fd);                                              // 0 suffit désormais
execl(execfile, execfile, (char*)NULL);                 // argv[0], puis NULL
perror("[execl]");                                      // seulement si échec
exit(1);
```

**Q3 : SIGCHLD ne réveille pas `pause()`.** L'action par défaut de SIGCHLD est d'**ignorer** le signal. Un signal ignoré n'interrompt pas `pause()`, qui ne rend la main que si un **gestionnaire** s'exécute (ou si le processus meurt). Il faut donc attacher un gestionnaire, même vide, à SIGCHLD, **avant le `fork`** : un fils très rapide pourrait sinon se terminer avant l'installation.
```c
void chld_handler(int signum) { (void)signum; }
...
if (signal(SIGCHLD, chld_handler) == SIG_ERR) { perror("[signal]"); exit(2); }
```

**Q4 : pertinence de `pause()`.** `pause()` est **fragile** :
- **course** : si le fils se termine entre le `fork` et l'appel à `pause()` (exécutable très rapide, `execl` qui échoue), SIGCHLD est traité **avant** `pause()`. Le père attend alors jusqu'au SIGALRM et affiche un faux `FAIL: timeout` 60 s plus tard ;
- n'importe quel autre signal muni d'un gestionnaire réveille aussi `pause()`. Le commentaire « at this point, we know that the child process has terminated » devient alors faux ;
- `pause()` ne donne pas le statut du fils.

Mieux : **`waitpid(pid, &status, 0)`** à la place de `pause()`. Il bloque jusqu'à la fin du fils, même si elle a déjà eu lieu (le fils est alors zombie), donc sans course. Il récupère le statut, et le gestionnaire SIGCHLD devient inutile. Le SIGALRM interrompt toujours l'attente au bout de 60 s, puisque `alarm_handler` fait `exit`. (Variante sans course qui garde l'esprit de `pause` : `sigprocmask` + `sigsuspend`.)
Autre défaut : en cas de timeout, `alarm_handler` quitte **sans tuer le fils**, qui continue de tourner. Il faut garder le PID dans une variable globale et faire `kill(pid, SIGKILL)` dans le gestionnaire.

**Q5 : récupérer la sortie dans le père : un pipe.**
- **Nouvelle variable** : `int p[2];`, locale à `main` (ou globale), créée par **`pipe(p)` avant le `fork`** pour que le fils en hérite.
- **Dans le fils** (`child`, avant `execl`) : `close(p[0])`, puis `dup2(p[1], 1)` pour que la sortie standard devienne le pipe, puis `close(p[1])`. L'exécutable écrit alors dans le pipe sans le savoir.
- **Dans le père** (après le `fork`) : `close(p[1])`. C'est indispensable : sinon `read` ne verra jamais la fin de fichier. Ensuite, boucle `read(p[0], ...)` jusqu'au retour 0, qui signifie que le fils a terminé ou fermé sa sortie. On stocke dans un tampon `char buf[...]`, puis `close(p[0])`, `waitpid`, et on compare le tampon à `"42\n"`.
- Il faut lire **avant** `waitpid`. Si le fils écrit plus que la capacité du pipe (64 Kio), il bloque, et un père qui attendrait sa fin sans lire serait en interblocage.

**Q6 : signaler au père l'échec de `execl`.** Par le **statut de sortie** du fils : après l'échec de `execl`, le fils fait `exit(127)` (convention du shell pour « commande introuvable »). Le père récupère le statut avec `waitpid(pid, &status, 0)` puis teste `WIFEXITED(status) && WEXITSTATUS(status) == 127`.
Limite : l'exécutable testé pourrait lui-même renvoyer 127. Variante robuste : un second pipe dont le bout d'écriture est marqué *close-on-exec* (`fcntl(fd, F_SETFD, FD_CLOEXEC)`). Si `execl` réussit, il est fermé automatiquement et le père lit 0 octet. S'il échoue, le fils y écrit `errno` avant de quitter.

Tests de `tester2` : `/bin/cat input.txt` (input = `42`) donne `PASS`, `/bin/true` donne `FAIL: wrong answer`, `/nope` donne `FAIL: cannot run '/nope'`, et un script qui dort 100 s donne `FAIL: timeout` au bout de 60 s.
