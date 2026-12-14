# TP6 : Pipes et processus (corrigé)

Sujet : `../sujets/tp6-suj.pdf` (texte : `../sujets/tp6-suj.txt`).
Tous les programmes sont en C, commentés ligne par ligne, et compilés sans avertissement avec `gcc -Wall -Wextra`.
Ils ont été testés sous Linux avec les commandes du sujet et les fichiers de `/pub/FISE_OSSE11/syscall` (copie dans `../fichiers/syscall`).
Les numéros de diapos renvoient au cours `../cours/slides/5_processus.pdf`.

**Uniquement les fonctions du cours** : `fork`, `wait`, `exit`, `kill`, `signal`, `pause`, `pipe`, `mkfifo`, plus les flux noyau et `dup2` du TP4.
- **Imposées par le sujet :** `fcntl` et `unlink` (ex 3), `setpgid`, `getpgid` et `tcsetpgrp` (ex 5).
- **Ajout justifié :** `waitpid` (ex 4 et 5). Le minishell doit attendre **un** fils précis sans récupérer par erreur celui qui tourne en arrière-plan, ce que `wait` ne permet pas.

## Compilation

```sh
for p in wc-par-v3 wc-par pipesize-naif pipesize fifosize 1234 1234-pipe 1234-signal minishell ; do
    gcc -Wall -Wextra -o $p $p.c
done
gcc -Wall -Wextra -o mycat /pub/FISE_OSSE11/syscall/mycat.c
```

## Fichiers

| Exercice | Fichier(s) | Rôle |
|---|---|---|
| 1 | (aucun) | `mycat` fourni, réponses ci-dessous |
| 2 | `wc-par-v3.c` `wc-par.c` | `wc -l` parallèle : les fils renvoient leur compte par un pipe, puis N fils |
| 3 | `pipesize-naif.c` `pipesize.c` `fifosize.c` | taille d'un pipe (blocage, puis `fcntl` + `O_NONBLOCK`, puis FIFO) |
| 4 | `1234.c` `1234-pipe.c` `1234-signal.c` | programme 1234 (examen 2025-2026) : base, + pipe, + signal |
| 5 | `minishell.c` | mini shell, toutes les questions |
| compléments | `complements/forkPN-v*.c` `complements/copie2fils.c` `complements/greeting.c` | exercices de l'ancien TP5 (pipes, signaux, examen 2017) |

---

## Exercice 1 : flux, fichiers réguliers et FIFO

**Q1 : que fait `mycat` ?** (les numéros de lignes du sujet correspondent au fichier de `/pub` de cette année)

| Lignes | Réponse |
|---|---|
| 26 + 11 à 16 | Attache le **gestionnaire `sigpipe`** au signal `SIGPIPE`. Le gestionnaire affiche un message, attend **5** secondes, puis termine le processus avec 0 comme code de retour. |
| 33 | Lecture d'un caractère `c` sur le flux **standard d'entrée** (descripteur 0) ; |
| 34 à 36 | Si une **erreur** de lecture s'est produite (`read` renvoie -1), on écrit un message d'erreur et on **termine** le processus (`exit(3)`) ; |
| 37 à 39 | Si la **fin** du flux d'entrée est détectée (`read` renvoie 0), on écrit un **`.`** sur le flux **standard d'erreur**, puis on **attend** 0.1 seconde (`usleep`) ; |
| 41 | Dans les autres cas, on écrit le caractère `c` sur le flux **standard de sortie**. |

Contrairement à `cat`, `mycat` **ne s'arrête pas** en fin de fichier : il réessaie toutes les 0,1 s. Il suit donc le fichier comme `tail -f`, et les points montrent qu'il est en fin de flux.

**Q2 : compilation.** Compile sans avertissement (le fichier de cette année teste bien `signal(...) == SIG_ERR`).

**Q3 : fichier régulier.**

Rappel : `> file` est fait par le shell avec `O_TRUNC` (TP4). Chaque écrivain a **sa propre position** (son propre `open`), qui commence à 0. Le terminal envoie les caractères ligne par ligne, au moment de `<ENTER>`.

| Étape | Écrivain | Position | Contenu de `file` | Lecteurs (affichage) |
|---|---|---|---|---|
| `aaaa` `bbbb` | 1 | 0 → 10 | `aaaa bbbb` | `aaaa bbbb` |
| `cccc` `dddd` `eeee` | 2 | 0 → 15 | `cccc dddd eeee` | `eeee` (seulement) |
| `ffff` `gggg` | 1 | 10 → 20 | `cccc dddd ffff gggg` | `gggg` (seulement) |

- `cccc` et `dddd` **écrasent** `aaaa` et `bbbb` : l'écrivain 2 écrit à partir de la position 0. Les lecteurs ne les voient pas : leur position est déjà à 10, derrière ces octets.
- `ffff` écrase `eeee` à la position 10, que les lecteurs ont déjà dépassée. Seul `gggg`, écrit **après** la fin courante, est vu.
- Les deux lecteurs affichent la même chose : lire un fichier ne consomme rien.
- Entre deux lignes, les lecteurs affichent des points en continu (fin de fichier).

Résultat vérifié : `file` contient `cccc dddd ffff gggg`, et chaque lecteur a affiché `aaaa bbbb eeee gggg`.

**c. `<CTRL-S>` / `<CTRL-Q>`.** `<CTRL-S>` gèle l'**affichage** du terminal : `mycat` reste bloqué dans `write` vers le terminal, ses lectures s'arrêtent. Au `<CTRL-Q>`, il reprend et rattrape son retard. Rien n'est perdu, puisque le fichier garde tout.

**d. Règles pour un fichier régulier :**
- Si P1 et P2 écrivent dans f à la même position, la donnée de f à cette position sera celle de la **dernière** écriture.
- Si P1 et P2 lisent dans f à la même position, les données lues seront les mêmes s'il n'y a pas eu d'**écriture** dans f à cette position entre les **deux lectures**.
- P1 (lecture) reçoit la donnée écrite par P2 à la position ℓ si :
  1. la lecture de P1 est faite **après** l'écriture de P2,
  2. il n'y a pas eu d'autre **écriture** à ℓ entre l'écriture de P2 et la lecture de P1.

**Q4 : FIFO (`mkfifo fifo`).**
- **b. Lancement.** Les `open` faits par le shell pour `> fifo` et `< fifo` **bloquent** tant qu'il n'y a pas au moins un processus de l'autre côté (diapo 26). Le message `started` n'apparaît qu'une fois les deux côtés ouverts.
- **c. Saisie.** Chaque octet écrit est lu par **un seul** lecteur (« chaque donnée lue une seule fois »). Comme `mycat` lit un octet à la fois, les caractères d'une même ligne peuvent être **répartis entre les deux lecteurs** : `aa` dans l'un, `aa\n` dans l'autre, selon l'ordonnancement. Il n'y a **pas de points**, car un lecteur sur une FIFO vide **bloque** tant qu'il reste un écrivain.
- **d. On tue les écrivains.** Il n'y a plus aucun écrivain, donc `read` renvoie 0 (fin de fichier) : les deux lecteurs affichent des **points** en continu.
- **e. Nouvel écrivain.** Son `open` réussit tout de suite (il y a des lecteurs). `gggg` est réparti entre les lecteurs, et les points s'arrêtent : la FIFO a de nouveau un écrivain, donc `read` rebloque.
- **f. On tue les lecteurs.** Il ne se passe rien de visible. Mais si on tape dans l'écrivain de l'étape e, son `write` n'a plus de lecteur : **`SIGPIPE`**, et le gestionnaire affiche `SIGPIPE received... aborting in 5 seconds` avant de terminer.
- **g. Encore un écrivain.** Son `open` en écriture **bloque** (aucun lecteur) : `mycat` n'est même pas lancé, `started` ne s'affiche pas. `hhhh` reste dans le tampon du terminal.

**h. Règles pour une FIFO :**
- Une lecture sur f est bloquante si f est **vide** et qu'il existe encore un **écrivain**.
- Une écriture sur f est bloquante si f est pleine et qu'il existe encore un **lecteur**.
- En l'absence de lecteur, une écriture sur f génère l'émission du signal **`SIGPIPE`**. Si ce signal n'est ni attrapé ni ignoré, cela entraîne la **terminaison** du processus. S'il est attrapé ou ignoré, l'écriture renvoie une **erreur** (-1) et la variable **`errno`** reçoit la valeur `EPIPE`.
- Si P1 et P2 écrivent dans f, les données seront écrites soit l'une derrière l'autre, soit enchevêtrées.
- Si P1 et P2 lisent dans f, ils ne peuvent pas lire la **même** donnée.
- P1 (lecture) reçoit la donnée écrite par P2 si :
  1. la FIFO f est **vide** (avant l'écriture de P2),
  2. il n'y a pas d'autre **écrivain** entre la lecture de P1 et l'écriture de P2,
  3. il n'y a pas d'autre **lecteur** entre la lecture de P1 et l'écriture de P2.

  Si ces conditions sont réalisées, l'ordre chronologique de la lecture de P1 et de l'écriture de P2 **n'a pas d'importance** : si P1 lit en premier, il bloque jusqu'à l'écriture de P2.

Résumé (la table du sujet) :

| | bloquant si | renvoie 0 si | renvoie -1 si | `SIGPIPE` si |
|---|---|---|---|---|
| `read` fichier régulier | jamais | fin de fichier | erreur | jamais |
| `write` fichier régulier | jamais | jamais | disque plein / quota | jamais |
| `read` FIFO | vide et ≥ 1 écrivain | vide et 0 écrivain | erreur | jamais |
| `write` FIFO | pleine et ≥ 1 lecteur | jamais | 0 lecteur et `SIGPIPE` attrapé/ignoré | 0 lecteur |

## Exercice 2 : `fork`, `wait`, `pipe`

Suite de l'exercice 5 du TP5 (`wc-par-v1`, `wc-par-v2`), dont le défaut était le code de retour limité à 8 bits.

**Q1 : `wc-par-v3.c`.**
- Le pipe est créé **avant** les `fork`, pour que les fils en héritent.
- Chaque fils écrit son compte en binaire : `write(com[1], &nl, sizeof(nl))`. Un `write` de 8 octets sur un pipe est **atomique** (moins de `PIPE_BUF` = 4096 octets) : les valeurs de 4 fils qui écrivent en même temps ne se mélangent pas.
- **Le père ferme `com[1]` avant de lire.** Sinon il reste lui-même écrivain du pipe, et son `read` ne renvoie jamais 0 (diapo 24). Il lit jusqu'à la fin du pipe, qui arrive quand les 4 fils ont terminé, puis fait les `wait`.
- Le compte n'est plus limité à 255 : sur 200 Mo, `817788 /tmp/bigfile.txt`, comme `wc -l`.

**Q2 : `wc-par.c`.** Même code avec `N` fils (`./wc-par f N`). Mesures sur 200 Mo, avec 4 cœurs et le fichier déjà en cache :

| N | 1 | 2 | 4 | 8 | 16 | 64 |
|---|---|---|---|---|---|---|
| temps | 0,137 s | 0,088 s | **0,064 s** | 0,063 s | 0,068 s | 0,066 s |

- Le gain s'arrête vers **N = nombre de cœurs** (`nproc`). Au-delà, les fils se partagent les mêmes cœurs, et chaque `fork` a un coût.
- Si le fichier n'est pas en cache, c'est le **disque** qui limite, et paralléliser n'aide presque plus.
- `wc -l` lui-même met 0,03 s : il cherche les `'\n'` avec des instructions vectorielles (`memchr`), bien plus vite que notre boucle octet par octet.

## Exercice 3 : taille d'un pipe (`pipe`, `fcntl`)

**Q1 : `pipesize-naif.c`.** On écrit un octet par tour, en affichant le compte avant chaque écriture. Personne ne lit, donc `write` bloque quand le pipe est plein. Le dernier nombre affiché est **65536**.
- Le `fflush(stdout)` est indispensable si on redirige la sortie : sinon les derniers nombres restent dans le tampon de la libc quand le programme bloque (TP4).
- Pas de `SIGPIPE` : le processus garde `fd[0]` ouvert, il y a donc toujours un lecteur pour le noyau.
- Défaut : le programme ne s'arrête jamais, il faut le tuer et lire le dernier nombre.

**Q2 : `pipesize.c`.** `man 2 fcntl` : le drapeau `O_NONBLOCK` rend les opérations non bloquantes. Un `write` sur un pipe plein renvoie alors -1 avec `errno == EAGAIN`, au lieu de bloquer.
```c
int flags = fcntl(fd[1], F_GETFL);           // drapeaux actuels
fcntl(fd[1], F_SETFL, flags | O_NONBLOCK);   // on AJOUTE O_NONBLOCK
long n = 0;
while (write(fd[1], "x", 1) == 1) n += 1;    // s'arrête quand le pipe est plein
if (errno != EAGAIN) ...                     // toute autre erreur est une vraie erreur
```
```
pipe size: 65536 bytes
F_GETPIPE_SZ: 65536 bytes
```
Même résultat qu'en Q1 : **64 Kio** (16 pages de 4 Kio sous Linux), mais le programme se termine tout seul et n'affiche qu'une ligne. Bonus spécifique à Linux : `fcntl(fd, F_GETPIPE_SZ)` donne directement la capacité.

**Q3 : `fifosize.c`.** `mkfifo("/tmp/fifosize-<pid>", 0600)`, puis deux `open` sur ce nom.
- **Piège :** `open` sur une FIFO bloque tant que l'autre côté n'est pas ouvert (diapo 26). Seul dans son processus, on resterait bloqué pour toujours.
- **Solution :** ouvrir d'abord en lecture avec `O_RDONLY | O_NONBLOCK`, qui réussit tout de suite, puis en écriture avec `O_WRONLY | O_NONBLOCK`, qui réussit puisqu'il y a maintenant un lecteur.
- `unlink` supprime le **nom**. Le pipe existe tant que des descripteurs sont ouverts dessus, donc on peut l'appeler juste après les `open` : `/tmp` reste propre même si la suite échoue.

Résultat : `fifo size: 65536 bytes`. Un pipe nommé a la même capacité qu'un pipe non nommé : c'est le même objet du noyau, avec en plus un nom dans le système de fichiers.

## Exercice 4 : programme 1234 (examen 2025-2026)

Même corrigé que `partiels/2026`, exercice 3.

**Q1 : code.** Voir `1234.c`. L'essentiel :
```c
pid_t f1 = fork();
if (f1 == 0) {                         // fils1
    write(1, "1 ", 2);
    pid_t pf = fork();
    if (pf == 0) { write(1, "4444 ", 5); exit(0); }   // petit-fils
    write(1, "333 ", 4);
    waitpid(pf, NULL, 0);
    exit(0);
}
pid_t f2 = fork();
if (f2 == 0) { write(1, "22 ", 3); exit(0); }          // fils2
waitpid(f1, NULL, 0);                  // père
waitpid(f2, NULL, 0);
write(1, "\n", 1);
```
(On teste aussi `fork() == -1` à chaque fois, voir le fichier.) « Flux noyau » = `write(1, ...)`, pas `printf`.

**Q2 : sorties possibles.** Contraintes d'ordre : `1` avant `333` et avant `4444`, car fils1 écrit `1` avant de créer petit-fils. `\n` vient en dernier, car le père attend ses deux fils et fils1 attend petit-fils. `22` peut sortir n'importe où avant `\n`, et `333`/`4444` dans n'importe quel ordre.
Soit 2 ordres pour (333, 4444) × 4 places pour 22 = **8 sorties** :
```
1 333 4444 22      1 4444 333 22
1 333 22 4444      1 4444 22 333
1 22 333 4444      1 22 4444 333
22 1 333 4444      22 1 4444 333
```
(chacune suivie du `\n`). Observé sur 200 exécutions : `1 22 333 4444` (156), `1 333 22 4444` (31), `1 333 4444 22` (11), `22 1 333 4444` (2). Les autres ordres sont possibles mais rares.

**Q3 : le pipe (`1234-pipe.c`).**

**(a)** Dans le **père, avant le premier `fork`**. fils2 hérite du pipe directement. petit-fils en hérite via fils1, qui le reçoit du père puis le transmet à son propre fork.

**(b)**
```c
int p[2];
if (pipe(p) == -1) { perror("pipe"); exit(1); }
```

**(c)** Côté fils2 :
```c
close(p[0]);              // fils2 ne lit pas
write(1, "22 ", 3);
write(p[1], "x", 1);      // débloque petit-fils
close(p[1]);
```

**(d)** Côté petit-fils :
```c
char c;
read(p[0], &c, 1);        // bloque tant que fils2 n'a rien écrit
close(p[0]);
write(1, "4444 ", 5);
```

**(e)** Fermer chaque bout dès qu'il est inutile :
- **père** : `p[0]` et `p[1]` juste après le **second fork** (création de fils2). Plus tôt, les fils n'en hériteraient pas.
- **fils1** : `p[1]` dès le début, car ni lui ni petit-fils n'écrivent. `p[0]` juste **après le fork de petit-fils**, qui en a hérité.
- **fils2** : `p[0]` dès le début, `p[1]` après l'écriture de `x`.
- **petit-fils** : `p[0]` après le `read` (`p[1]` est déjà fermé, puisque fils1 l'a fermé avant le fork).

Si fils2 mourait sans écrire, le `read` de petit-fils renverrait 0 (fin de fichier) : il faut que **tous** les bouts d'écriture soient fermés, d'où l'importance de ces `close`.

**Q4 : sorties avec le pipe.** Nouvelle contrainte : `22` avant `4444`. Il reste `1 < 333`, `1 < 4444` et `22 < 4444`, soit **5 sorties** :
```
1 22 333 4444      1 22 4444 333      1 333 22 4444
22 1 333 4444      22 1 4444 333
```
Observé : `1 22 333 4444`, `1 333 22 4444` et `22 1 333 4444`. `4444` n'apparaît plus jamais avant `22`.

**Q5 : le signal (`1234-signal.c`).**

**(a)** Le père reçoit le PID de fils1 comme valeur de retour de son `fork()`. Comme fils1 est créé **avant** fils2, la variable `f1` contient déjà ce PID au moment du second `fork`, et fils2 en hérite dans sa copie de la mémoire.

**(b)** Côté fils1, juste après la création de petit-fils :
```c
pause();                  // attend SIGUSR1
write(1, "333 ", 4);
```

**(c)** Côté fils2, juste après l'écriture :
```c
write(1, "22 ", 3);
kill(f1, SIGUSR1);
```

**(d)** Il faut **installer un gestionnaire pour SIGUSR1**. L'action par défaut de SIGUSR1 est de **terminer** le processus : sans gestionnaire, fils1 serait tué au lieu d'être réveillé, et n'écrirait jamais `333`.
```c
void handler(int sig) { (void)sig; }
...
signal(SIGUSR1, handler);  // dans le père, AVANT les fork
```
On l'installe dans le père avant les `fork` (le gestionnaire est hérité). Si fils1 l'installait lui-même, fils2 pourrait envoyer le signal avant, et fils1 serait tué.

Piège restant : si SIGUSR1 arrive **avant** que fils1 n'atteigne `pause()`, par exemple quand fils2 est très rapide, le gestionnaire s'exécute tout de suite. `pause()` attend ensuite un signal qui ne viendra plus : **interblocage**. Le programme affiche `22 1 4444 ` puis reste bloqué, car le père attend fils1 indéfiniment. Parade : un drapeau mis à 1 par le gestionnaire (`while (!recu) pause();`, c'est ce que fait `1234-signal.c`). La version sans aucune course utilise `sigprocmask` + `sigsuspend`.

**Q6 : sorties avec pipe + signal.** Désormais `333` et `4444` sortent tous deux après `22`, et `1` reste avant `333` et `4444`. (1, 22) dans un ordre quelconque, puis (333, 4444) dans un ordre quelconque, soit **4 sorties** :
```
1 22 333 4444      1 22 4444 333
22 1 333 4444      22 1 4444 333
```
Observé sur 200 exécutions : `1 22 333 4444` (132), `1 22 4444 333` (68). Avec un simple `pause()` sans drapeau, le cas `22 1 ...` peut provoquer l'interblocage décrit en Q5.

## Exercice 5 : mini shell

`minishell.c` traite toutes les questions. Chaque ajout est repéré par son numéro de question dans le code.
```sh
./minishell
minishell$ ls
minishell$ $?            # 0
minishell$ nexistepas    # minishell: nexistepas: command not found
minishell$ $?            # 127
minishell$ >/tmp/l       # la prochaine commande écrira dans /tmp/l
minishell$ ls
minishell$ </tmp/l
minishell$ wc
minishell$ |top
minishell$ head          # équivalent de top | head
minishell$ &xclock       # arrière-plan : [1] 4242
minishell$ fg
```

**Q1 : boucle de base.**
- On lit une ligne avec `fgets`, puis `fork`. Le fils fait `execlp(cmd, cmd, NULL)`, qui cherche `cmd` dans le `PATH`. Le père attend.
- Si `exec` échoue, le fils affiche `command not found` (`errno == ENOENT`) ou la raison précise, puis `exit(127)`, comme `sh`.
- Arrêt sur `exit` ou sur `fgets == NULL` (fin de fichier).

**Q2 : `$$` et `$?`.** Ce sont des commandes **internes** (*builtins*), traitées par minishell sans `fork` : `getpid()` et la variable `last_status`.
- `last_status` vaut `WEXITSTATUS` si la commande s'est terminée par `exit`.
- Elle vaut `128 + numéro du signal` si la commande a été tuée par un signal : 130 après `<CTRL-C>`, comme `sh`.

**Q3 : `>file` et `<file`.**
- minishell **mémorise** le nom du fichier. C'est dans le **fils** de la commande suivante que se font l'`open` et le `dup2`, comme `lire3a.c` au TP4.
- Le père n'est jamais redirigé, et les noms sont effacés après la commande : la redirection ne vaut que pour **une** commande.

**Q4 : `&cmd`.** Le père n'attend pas. Avant chaque invite, `waitpid(job, &st, WNOHANG)` vérifie **sans bloquer** si le job est terminé (`[1] terminé 4242 (statut 0)`), pour qu'il ne reste pas zombie.
- Il faut `waitpid` et pas `wait` : en attendant une commande en avant-plan, un `wait` pourrait récupérer le job en arrière-plan à sa place.

**Q5 : `fg`.** C'est un `waitpid` sur le job. Un seul job est géré à la fois : un 2e `&` est refusé avec un message, comme le propose la note.

**Q6 : `|cmd1` puis `cmd2`.** Un `pipe`, puis deux `fork`.
- cmd1 fait `dup2(p[1], 1)` et cmd2 fait `dup2(p[0], 0)`. Chacun ferme ensuite les deux extrémités.
- Le **père ferme aussi les deux**. S'il gardait `p[1]`, cmd2 ne verrait jamais la fin du pipe. S'il gardait `p[0]`, `top` ne recevrait jamais `SIGPIPE` quand `head` s'arrête, et ne se terminerait pas.
- `$?` est le statut de cmd2.

**Q7 : `<CTRL-C>`.**
- minishell fait `signal(SIGINT, SIG_IGN)`.
- Dans chaque fils, on rétablit `signal(SIGINT, SIG_DFL)` avant `exec`. Un signal **ignoré reste ignoré après `exec`** (contrairement à un gestionnaire, qui est remis par défaut). Sans cette ligne, `<CTRL-C>` ne tuerait plus aucune commande.
- Un job lancé avec `&` fait `setpgid(0, 0)` : il a **son propre groupe**. Le terminal n'envoie `SIGINT` qu'au groupe en avant-plan, celui de minishell et de sa commande courante.
- Le père fait aussi `setpgid(pid, pid)`, car on ne sait pas qui du père ou du fils s'exécute en premier.

**Q8 : `<CTRL-Z>`.**
- minishell **attrape** `SIGTSTP` avec un gestionnaire vide. Il n'est pas suspendu, et le fils retrouve le comportement par défaut grâce à `exec`.
- Le père attend avec `waitpid(pid, &st, WUNTRACED)`, qui rend aussi la main quand le fils est **suspendu** (`WIFSTOPPED`). Le processus devient alors le job (`[suspendu] 4242`).
- `fg` sur un job lancé avec `&` (qui est dans son propre groupe) :
  1. `tcsetpgrp(0, getpgid(job))` donne le terminal à **son** groupe : `<CTRL-C>` et `<CTRL-Z>` lui parviennent de nouveau ;
  2. `kill(-pgid, SIGCONT)` relance **tout le groupe**. Un pid négatif vise un groupe (`man 2 kill`). C'est indispensable si le job est un script : `<CTRL-Z>` a aussi suspendu le `sleep` qu'il attendait. Ne relancer que le script le laisserait bloqué pour toujours ;
  3. `waitpid(..., WUNTRACED)` ;
  4. `tcsetpgrp(0, getpgrp())` : minishell reprend le terminal. Comme il n'est plus en avant-plan, cet appel lui enverrait `SIGTTOU`, qui suspend par défaut : minishell **ignore `SIGTTOU`**.
- **Limite :** `<CTRL-Z>` n'est pas géré pour un pipe (il faudrait suspendre et reprendre les deux processus ensemble). Les deux processus sont relancés aussitôt.

Tout a été vérifié dans un vrai terminal (minishell lancé depuis `bash -i`) : `<CTRL-C>` sur une commande, `<CTRL-Z>` puis `fg`, `&` puis `<CTRL-C>` (le job survit), `fg` du job, puis `<CTRL-Z>`, `fg` et `<CTRL-C>`.
**Attention si on teste depuis un script :** si minishell est leader de session (lancé directement sous un pty, par exemple), son groupe est **orphelin**, et le noyau **ignore `SIGTSTP`** pour un groupe orphelin. `<CTRL-Z>` semble alors ne rien faire, alors que le code est bon.

---

## Compléments (ancien sujet)

Ces exercices étaient dans l'ancien TP5. Ils ne sont plus dans le sujet 2026, mais ils couvrent exactement les mêmes notions (pipes, `close` oubliés, signaux) et deux sont des sujets d'examen.

```sh
cd complements
for p in forkPN-v1 forkPN-v2 forkPN-v3 copie2fils greeting ; do gcc -Wall -Wextra -o $p $p.c ; done
gcc -Wall -Wextra -o forkPN /pub/FISE_OSSE11/syscall/forkPN.c
```

### `forkPN` : deux pipes, deux fils

**Q1 : que fait `forkPN` ?** Il crée deux **pipes** (`pos` et `neg`) et deux processus **fils**, appelés filsP et filsN. Il lit des entiers sur le flux standard d'entrée :
- si l'entier lu est supérieur ou égal à 0, il l'envoie à son fils **filsP** via le pipe **`pos`** ;
- si l'entier lu est inférieur ou égal à 0, il l'envoie à son fils **filsN** via le pipe **`neg`** (0 part donc aux deux fils) ;
- si l'entier lu est 0, il attend la **terminaison** de ses **fils** avant de se terminer.

Les fils lisent des entiers sur leurs **pipes** respectifs, les affichent, et se terminent quand l'entier lu est 0.
Le père affiche ses messages sur le flux standard **d'erreur** (`dup2(2, 1)` : sa sortie standard devient celle d'erreur), et les fils sur le flux standard **de sortie**. Avec `./forkPN >/dev/pts/N`, les messages des fils vont dans un 2e terminal.

**`forkPN-v1.c` (arrêt sur fin de fichier).**
- Le père s'arrête sur `scanf(...) == EOF` (`<CTRL-D>`), puis ferme `pos[1]` et `neg[1]`.
- Les fils lisent `while (read(fdin, &x, sizeof(x)) == sizeof(x))` : ils s'arrêtent quand `read` renvoie 0.
- **Le piège.** `read` ne renvoie 0 que quand il n'y a **plus aucun écrivain**. Or, après les `fork`, **les trois processus** ont `pos[1]` et `neg[1]` ouverts. filsN hérite même de `pos[1]`, puisque `pos` est créé avant lui. Si on ne ferme rien, filsP attend pour toujours, car filsN (et filsP lui-même !) sont encore écrivains de `pos`.
- La règle : **chaque processus ferme tout de suite les extrémités qu'il n'utilise pas.**

```sh
printf '3 -2 0 7 -5\n' | ./forkPN-v1     # filsP : 3 0 7   filsN : -2 0 -5   puis fin
```

**`forkPN-v2.c` (le père réagit à la mort d'un fils).**
- Le père **ignore `SIGPIPE`**. Sinon, la première écriture vers un fils mort le tuerait sans rien dire (table de l'exercice 1).
- Un `write` qui renvoie -1 avec `errno == EPIPE` prouve que le pipe n'a plus de lecteur. Le fils correspondant est donc mort. Le père tue l'autre avec `SIGTERM`, attend les deux et termine.
- Cela ne marche que si **chaque fils est le seul lecteur de son pipe** : le père a fermé `pos[0]` et `neg[0]`.
- Limite : le père ne s'en aperçoit qu'à sa **prochaine écriture** vers ce fils. Pour réagir tout de suite, il faudrait attraper `SIGCHLD`.

**`forkPN-v3.c` (`<CTRL-C>` → `SIGUSR1` aux fils).**
- `<CTRL-C>` envoie `SIGINT` à **tous** les processus en avant-plan du terminal, donc aux fils aussi. Ceux-ci doivent l'**ignorer**, sinon ils meurent avant d'avoir reçu `SIGUSR1`.
- On règle donc les signaux **avant** les `fork` : `SIGINT` → `SIG_IGN` et `SIGUSR1` → `fin_fils`. Le père installe ensuite **son** gestionnaire de `SIGINT`, après les `fork`.
- Le gestionnaire du père fait tout le travail : `kill(fils, SIGUSR1)` ×2, `wait` ×2, message, `exit`. Un simple drapeau ne suffirait pas : sous Linux, `signal()` redémarre automatiquement le `read` caché dans `scanf`, et le drapeau ne serait vu qu'après la saisie suivante.

### `copie2fils.c` : fork, pipe et flux noyau (examen 2017)

- **Contenu de `out`.** `in` est ouvert **avant** les `fork` : les deux fils partagent **le même flux, donc la même position**. `out` contient **exactement les octets de `in`, chacun une fois**, mais **pas forcément dans le même ordre**.
- **Pourquoi le programme d'origine ne s'arrête pas.** Le **père** a toujours `com[1]` ouvert : le pipe a encore un écrivain (lui-même). Une fois le pipe vidé, son `read` **bloque** au lieu de renvoyer 0.
- **Correction :** ajouter **`close(com[1]);` dans le père, après les deux `fork` et avant la boucle de lecture.** C'est la seule ligne indispensable.

### `greeting.c` : père, fils et petit-fils (examen 2017)

Chaque processus **attend la fin de son fils avant d'écrire** :
```
père : fork ─────────────────────────────── wait ── "va ?\n"
fils :        fork ─────────── wait ── " ca " ── exit
petit-fils :         "comment" ── exit
```
C'est le **fils** qui attend le petit-fils : un processus ne peut attendre que ses propres fils. L'ordre `comment ca va ?` est garanti quel que soit l'ordonnancement.
