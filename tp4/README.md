# TP4 : Communication inter-processus (corrigé)

Sujet : `../sujets/tp4-suj.pdf` (texte : `../sujets/tp4-suj.txt`). Tous les exercices sont à faire.
Tous les programmes sont en C, commentés ligne par ligne, et compilés sans avertissement avec `gcc -Wall -Wextra`.
Ils ont été testés sous Linux avec les commandes du sujet et les fichiers de `/pub/FISE_OSSE11/syscall` (copie dans `../fichiers/syscall`).
Les numéros de diapos renvoient au cours `../cours/slides/5_processus.pdf`.

**Uniquement les fonctions du cours** : `kill`, `signal`, `pause`, `alarm` (diapos 14 à 19), `pipe`, `mkfifo` (diapos 24 à 26), plus les flux noyau du TP3.
- **Imposées par le sujet :** `fcntl` et `unlink` (ex 3).

## Compilation

```sh
for p in sigsend mysleep pipesize-naif pipesize fifosize ; do
    gcc -Wall -Wextra -o $p $p.c
done
gcc -Wall -Wextra -o sigcatch /pub/FISE_OSSE11/syscall/sigcatch.c
gcc -Wall -Wextra -o mycat /pub/FISE_OSSE11/syscall/mycat.c
```

## Fichiers

| Exercice | Fichier(s) | Rôle |
|---|---|---|
| 1 | `sigsend.c` | le `TODO` complété : `kill(pid, signum)` ; `sigcatch` est fourni |
| 2 | (aucun) | `mycat` fourni, réponses ci-dessous |
| 3 | `pipesize-naif.c` `pipesize.c` `fifosize.c` | taille d'un pipe (blocage, puis `fcntl` + `O_NONBLOCK`, puis FIFO) |
| 4 | `mysleep.c` | `sleep` refait avec `alarm` + `pause` |

Les numéros de lignes des tableaux à trous sont ceux du sujet. Si le fichier de `/pub` a changé depuis, ils peuvent être décalés de quelques lignes : seul le contenu compte.

---

## Exercice 1 : `kill`, `signal`

> Tags : @kill @signal #table-signaux : envoyer un signal, sigsend, sigcatch, gestionnaire, SIGUSR1, SIGKILL non attrapable, signaux en attente #signaux-en-attente

**Q1 : `sigsend.c`.** Il ne manquait qu'une ligne :
```c
int status = kill(pid, signum);   // 0 si succès, -1 sinon (errno : ESRCH, EPERM)
```
`kill` porte mal son nom : il **envoie** un signal, c'est le **destinataire** qui décide quoi en faire (diapo 15).
J'ai aussi corrigé `signal_atoi` pour accepter le préfixe `SIG` : l'usage annonce `sigsend SIGsig pid`, mais `strstr("HUP", "SIGHUP")` échoue, donc `./sigsend SIGHUP 1234` répondait `unknown signal`.

**Q2 : que fait `sigcatch` ?**

| Lignes | Réponse |
|---|---|
| 27 à 32 | Attache le **gestionnaire `callback`** à tous les signaux de **1** à **22**. |
| 29 à 30 | Affiche un message d'erreur pour les signaux qui ne sont pas **attrapables** (modifiables) : `SIGKILL` (9) et `SIGSTOP` (19), cf. diapo 16. |
| 36 à 39 | Boucle infinie : affichage d'une **lettre** (`a`, `b`, ..., `z`, puis on recommence) puis attente d'un **signal** (`pause`). |
| 15 à 19 | Le gestionnaire affiche le **PID du processus, le nom et le numéro du signal reçu**. |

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
- c. Le terminal envoie **`SIGTSTP`**, dont le comportement par défaut est la **suspension** (c'est ce qui se passe quand on tape `<CTRL-Z>` sur une commande normale, TP1 exercice 7). Ici il est attrapé, donc rien n'est suspendu.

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

## Exercice 2 : flux, fichiers réguliers et FIFO

> Tags : @open @read @write @dup2 @mkfifo #fifo #table-read-write #position-partagee : mycat, fichier régulier vs FIFO, bloquant, open bloque, plusieurs lecteurs écrivains

**Q1 : que fait `mycat` ?**

| Lignes | Réponse |
|---|---|
| 24 + 13 à 19 | Attache le **gestionnaire `sigpipe`** au signal `SIGPIPE`. Le gestionnaire affiche un message, attend **5** secondes, puis termine le processus avec 0 comme code de retour. |
| 26 à 38 | Boucle infinie : |
| 28 | Lecture d'un caractère `c` du flux **standard d'entrée** (descripteur 0) ; |
| 29 à 31 | Si une **erreur** de lecture s'est produite (`read` renvoie -1), on écrit un message d'erreur et on |
| 32 à 34 | **termine** le processus (`exit(3)`) ; |
| 36 | Si la **fin** du flux d'entrée est détectée (`read` renvoie 0), on écrit un **`.`** sur le flux **standard d'erreur**, puis on **attend** 0.1 seconde (`usleep`) ; dans les autres cas, on écrit le caractère `c` sur le flux **standard de sortie**. |

Contrairement à `cat`, `mycat` **ne s'arrête pas** en fin de fichier : il réessaie toutes les 0,1 s. Il suit donc le fichier comme `tail -f`, et les points montrent qu'il est en fin de flux.

**Q2 : compilation.** Compile sans avertissement.

**Q3 : fichier régulier.**

Rappel : `> file` est fait par le shell avec `O_TRUNC` (TP3). Chaque écrivain a **sa propre position** (son propre `open`), qui commence à 0. Le terminal envoie les caractères ligne par ligne, au moment de `<ENTER>`.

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
- **b. Lancement.** Les `open` faits par le shell pour `> fifo` et `< fifo` **bloquent** tant qu'il n'y a pas au moins un processus de l'autre côté (diapo 26). `mycat` ne démarre qu'une fois les deux côtés ouverts.
- **c. Saisie.** Chaque octet écrit est lu par **un seul** lecteur (« chaque donnée lue une seule fois »). Comme `mycat` lit un octet à la fois, les caractères d'une même ligne peuvent être **répartis entre les deux lecteurs** : `aa` dans l'un, `aa\n` dans l'autre, selon l'ordonnancement. Il n'y a **pas de points**, car un lecteur sur une FIFO vide **bloque** tant qu'il reste un écrivain.
- **d. On tue les écrivains.** Il n'y a plus aucun écrivain, donc `read` renvoie 0 (fin de fichier) : les deux lecteurs affichent des **points** en continu.
- **e. Nouvel écrivain.** Son `open` réussit tout de suite (il y a des lecteurs). `gggg` est réparti entre les lecteurs, et les points s'arrêtent : la FIFO a de nouveau un écrivain, donc `read` rebloque.
- **f. On tue les lecteurs.** Il ne se passe rien de visible. Mais si on tape dans l'écrivain de l'étape e, son `write` n'a plus de lecteur : **`SIGPIPE`**, et le gestionnaire affiche son message avant de terminer au bout de 5 s.
- **g. Encore un écrivain.** Son `open` en écriture **bloque** (aucun lecteur) : `mycat` n'est même pas lancé. `hhhh` reste dans le tampon du terminal.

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

## Exercice 3 : taille d'un pipe (`pipe`, `fcntl`)

> Tags : @pipe @fcntl @mkfifo #non-bloquant #interblocage : capacité d'un pipe, 65536, O_NONBLOCK, EAGAIN, write bloque

**Q1 : `pipesize-naif.c`.** On écrit un octet par tour, en affichant le compte avant chaque écriture. Personne ne lit, donc `write` bloque quand le pipe est plein. Le dernier nombre affiché est **65536**.
- Le `fflush(stdout)` est indispensable si on redirige la sortie : sinon les derniers nombres restent dans le tampon de la libc quand le programme bloque (TP3).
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

## Exercice 4 : `pause`, `alarm`

> Tags : @pause @alarm @signal %signal-attendre #course : dormir sans sleep, SIGALRM, gestionnaire vide, mysleep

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
