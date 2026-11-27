# TP5 : Création de processus (corrigé)

Tous les programmes sont en C, commentés ligne par ligne, et compilés sans avertissement avec `gcc -Wall -Wextra`.
Ils ont été testés avec les commandes du sujet et les fichiers de `/pub/FISE_OSSE11/syscall`.
Les numéros de diapos renvoient au cours `cours/slides/5_processus.pdf`.

**Uniquement les fonctions du cours** : `fork`, `wait`, `exit` (diapos 5 à 9), `kill`, `signal`, `pause` (diapos 14 à 19), `pipe` (diapos 23-24), plus les flux noyau et `dup2` du TP3.
- **Imposées par le sujet :** `WEXITSTATUS` (ex 3), `pthread_create`, `pthread_join` et `pthread_mutex_t` (ex 6-7), `setpgid`, `getpgid` et `tcsetpgrp` (ex 10).
- **Ajouts justifiés :** `waitpid` (ex 10). Le minishell doit attendre **un** fils précis sans récupérer par erreur celui qui tourne en arrière-plan, ce que `wait` ne permet pas.

## Compilation

```sh
for p in hello hello-wait sleepsort wc-par-v1 wc-par-v2 wc-par-v3 wc-par \
         forkPN-v1 forkPN-v2 forkPN-v3 copie2fils greeting minishell ; do
    gcc -Wall -Wextra -o $p $p.c
done
for p in wc-par-v4 wc-par-v5 hello_sleep hello_mutex ; do
    gcc -Wall -Wextra -pthread -o $p $p.c       # -pthread pour les threads
done
gcc -Wall -Wextra -o forkPN /pub/FISE_OSSE11/syscall/forkPN.c
gcc -Wall -o runcmd-fork /pub/FISE_OSSE11/syscall/runcmd-fork.c
gcc -Wall -pthread -o runcmd-thread /pub/FISE_OSSE11/syscall/runcmd-thread.c
```

## Fichiers

| Exercice | Fichier(s) | Rôle |
|---|---|---|
| 1 | `hello.c` `hello-wait.c` | deux fils, sans puis avec `wait` |
| 2 | `sleepsort.c` | tri par `sleep`, un fils par entier |
| 3 | `wc-par-v1.c` `wc-par-v2.c` `wc-par-v3.c` `wc-par.c` | `wc -l` parallèle : affichage, code de retour, pipe, N fils |
| 4 | `forkPN-v1.c` `forkPN-v2.c` `forkPN-v3.c` | fin de fichier, fils tué (`EPIPE`), `SIGINT` → `SIGUSR1` |
| 5 | (aucun) | `runcmd-fork` / `runcmd-thread` : mesures ci-dessous |
| 6 | `wc-par-v4.c` `wc-par-v5.c` | `wc -l` avec des threads : valeur de retour, puis compteur + mutex |
| 7 | `hello_sleep.c` `hello_mutex.c` | `hello` avec deux threads |
| 8 | `copie2fils.c` | examen 2017 : le programme corrigé |
| 9 | `greeting.c` | examen 2017 : père, fils et petit-fils |
| 10 | `minishell.c` | mini shell, toutes les questions |

Le TP5 de `/pub` cette année (« Signaux, Création de processus ») et le TP6 (« Pipes et processus ») reprennent ces exercices et ceux du TP4.
Les deux exercices d'examen qu'ils ajoutent sont déjà corrigés dans `partiels/` : `tester` (examen 2024-2025) dans `partiels/2025`, et `1234` (examen 2025-2026) dans `partiels/2026`.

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
- **Limites.** Le tri dure `max(ni)` secondes. Deux entiers proches peuvent sortir dans le désordre sur une machine chargée. C'est le même tri que `sleepsort` du TP2, en C.

## Exercice 3 : `wc -l` parallèle

**Q1 : `wc-par-v1.c`.**
- Le père calcule la taille avec `lseek(fd, 0, SEEK_END)`, qui renvoie la nouvelle position, c'est-à-dire la taille.
- Le fils `i` traite `[i*sz/4, (i+1)*sz/4[`. La fin d'une plage est exactement le début de la suivante : aucun octet n'est compté deux fois ni oublié.
- Chaque fils fait **son propre `open`**. Si le père ouvrait le fichier avant les `fork`, les 4 fils partageraient la **même position** (le même flux, TP3) et leurs `lseek` se marcheraient dessus.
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
- **Le code de retour ne garde que 8 bits** (0 à 255). `WEXITSTATUS` renvoie `nl % 256`. Sur `/etc/services`, chaque quart compte moins de 255 lignes et le total est juste. Sur 200 Mo, `wc-par-v2` affiche **380** au lieu de 817788.
- On ne peut plus distinguer une **erreur** d'un résultat. Par convention, un code non nul veut dire « échec », et ici il est utilisé comme donnée.
- Un code de retour ne transmet qu'un entier, et seulement à la fin du fils.

**Q6 : `wc-par-v3.c`.**
- Le pipe est créé **avant** les `fork`, pour que les fils en héritent.
- Chaque fils écrit son compte en binaire : `write(com[1], &nl, sizeof(nl))`. Un `write` de 8 octets sur un pipe est **atomique** (moins de `PIPE_BUF` = 4096 octets) : les valeurs de 4 fils qui écrivent en même temps ne se mélangent pas.
- **Le père ferme `com[1]` avant de lire.** Sinon il reste lui-même écrivain du pipe, et son `read` ne renvoie jamais 0 (diapo 24). Il lit jusqu'à la fin du pipe, qui arrive quand les 4 fils ont terminé.

**Q7 : `wc-par.c`.** Même code avec `N` fils (`./wc-par f N`). Mesures sur 200 Mo, avec 4 cœurs et le fichier déjà en cache :

| N | 1 | 2 | 4 | 8 | 16 | 64 |
|---|---|---|---|---|---|---|
| temps | 0,137 s | 0,088 s | **0,064 s** | 0,063 s | 0,068 s | 0,066 s |

- Le gain s'arrête vers **N = nombre de cœurs** (`nproc`). Au-delà, les fils se partagent les mêmes cœurs, et chaque `fork` a un coût.
- Si le fichier n'est pas en cache, c'est le **disque** qui limite, et paralléliser n'aide presque plus.
- `wc -l` lui-même met 0,03 s : il cherche les `'\n'` avec des instructions vectorielles (`memchr`), bien plus vite que notre boucle octet par octet.

## Exercice 4 : `forkPN`

**Q1 : que fait `forkPN` ?** Il crée deux **pipes** (`pos` et `neg`) et deux processus **fils**, appelés filsP et filsN. Il lit des entiers sur le flux standard d'entrée :
- si l'entier lu est supérieur ou égal à 0, il l'envoie à son fils **filsP** via le pipe **`pos`** ;
- si l'entier lu est inférieur ou égal à 0, il l'envoie à son fils **filsN** via le pipe **`neg`** (0 part donc aux deux fils) ;
- si l'entier lu est 0, il attend la **terminaison** de ses **fils** avant de se terminer.

Les fils lisent des entiers sur leurs **pipes** respectifs, les affichent, et se terminent quand l'entier lu est 0.
Le père affiche ses messages sur le flux standard **d'erreur** (`dup2(2, 1)` : sa sortie standard devient celle d'erreur), et les fils sur le flux standard **de sortie**.

**Q3 : lancement.** Avec `./forkPN >/dev/pts/N`, les messages des fils vont dans le 2e terminal. Les invites du père (sur stderr) restent dans le terminal initial. On ne voit donc plus les deux sorties mélangées.

**Q4 : `forkPN-v1.c` (arrêt sur fin de fichier).**
- Le père s'arrête sur `scanf(...) == EOF` (`<CTRL-D>`), puis ferme `pos[1]` et `neg[1]`.
- Les fils lisent `while (read(fdin, &x, sizeof(x)) == sizeof(x))` : ils s'arrêtent quand `read` renvoie 0.
- **Le piège de l'aide.** `read` ne renvoie 0 que quand il n'y a **plus aucun écrivain** (diapo 24). Or, après les `fork`, **les trois processus** ont `pos[1]` et `neg[1]` ouverts. filsN hérite même de `pos[1]`, puisque `pos` est créé avant lui. Si on ne ferme rien, filsP attend pour toujours, car filsN (et filsP lui-même !) sont encore écrivains de `pos`.
- La règle : **chaque processus ferme tout de suite les extrémités qu'il n'utilise pas.** Chaque fils ferme l'écriture de son pipe et tout le pipe de l'autre. Le père ferme les extrémités de lecture.
- Correction annexe : la boucle `while (getchar() != '\n');` de l'original tourne pour toujours si l'entrée se termine au milieu d'une ligne invalide. On s'arrête aussi sur `EOF`.

```sh
printf '3 -2 0 7 -5\n' | ./forkPN-v1     # filsP : 3 0 7   filsN : -2 0 -5   puis fin
```

**Q5 : `forkPN-v2.c` (le père réagit à la mort d'un fils).** On applique la solution 2 du sujet.
- Le père **ignore `SIGPIPE`**. Sinon, la première écriture vers un fils mort le tuerait sans rien dire : c'est le comportement par défaut, voir le tableau du TP4.
- Un `write` qui renvoie -1 avec `errno == EPIPE` prouve que le pipe n'a plus de lecteur. Le fils correspondant est donc mort. Le père tue l'autre avec `SIGTERM`, attend les deux et termine :
```
pere:4242: fin inattendue du fils 4243
pere:4242: arrêt du fils 4244
pere:4242: terminaison
```
- Cela ne marche que si **chaque fils est le seul lecteur de son pipe**. C'est le cas grâce aux `close` de la Q4 : le père a fermé `pos[0]` et `neg[0]`.
- Limite : le père ne s'en aperçoit qu'à sa **prochaine écriture** vers ce fils, pas au moment de sa mort. Pour réagir tout de suite, il faudrait attraper `SIGCHLD`, envoyé au père à la mort d'un fils (diapo 16).
- **Solution 1** (gestionnaire de `SIGPIPE`) : le gestionnaire ne sait pas **quel** pipe a provoqué le signal. Il tue les deux fils, et `kill` renvoie -1 (`ESRCH`) pour celui qui n'existe plus. Attention, un fils mort mais pas encore attendu est un **zombie** : son PID existe encore, et `kill` sur lui **réussit**. Le test ne marche donc qu'après `wait`.

**Q6 : `forkPN-v3.c` (`<CTRL-C>`).**
- `<CTRL-C>` envoie `SIGINT` à **tous** les processus en avant-plan du terminal, donc aux fils aussi. Ceux-ci doivent l'**ignorer**, sinon ils meurent avant d'avoir reçu `SIGUSR1`.
- On règle donc les signaux **avant** les `fork` : `SIGINT` → `SIG_IGN` et `SIGUSR1` → `fin_fils`. Les fils en héritent, sans fenêtre pendant laquelle ils auraient encore le comportement par défaut. Le père installe ensuite **son** gestionnaire de `SIGINT`, après les `fork`.
- Le gestionnaire du père fait tout le travail : `kill(fils, SIGUSR1)` ×2, `wait` ×2, message, `exit`.
- **Pourquoi pas un simple drapeau ?** Sous Linux, `signal()` installe le gestionnaire avec redémarrage automatique : le `read` caché dans `scanf` reprend après le gestionnaire au lieu d'échouer. Un drapeau testé dans la boucle ne serait vu qu'**après la saisie suivante**.
```
fils:4243: fin due à la réception de SIGUSR1
fils:4244: fin due à la réception de SIGUSR1
pere:4242: terminaison
```

## Exercice 5 : processus lourds et légers (`time`)

Mesures (4 cœurs, `time ... >/dev/null`, temps réel) :

| Mo alloués | 1 | 10 | 100 | 200 | 500 | 1000 |
|---|---|---|---|---|---|---|
| `runcmd-fork` | 0,63 s | 0,81 s | 0,83 s | 1,09 s | 1,70 s | 2,72 s |
| `runcmd-thread` | 0,001 s | 0,002 s | 0,001 s | ≈ 0 | ≈ 0 | 0,005 s |

**Explication de `runcmd-fork`.**
- 1000 × (`fork` + `exec` de `/bin/echo` + `wait`), soit environ 0,6 ms par commande.
- Le temps **augmente avec la mémoire allouée**. `fork` doit dupliquer l'**espace virtuel** du père : grâce à la copie sur écriture (*copy-on-write*), les pages ne sont pas recopiées, mais les **tables de pages** et les zones mémoire (un `malloc` de 1 Mo = une zone `mmap`) le sont.
- Plus le père a de mémoire, plus chaque `fork` coûte cher, même si le fils fait `exec` tout de suite et jette tout.

**Le piège de `runcmd-thread`.** Ses temps sont absurdes, et `./runcmd-thread 1 | wc -l` affiche **1** au lieu de 1000.
- Le thread appelle `execlp`. Or `exec` **remplace tout le processus** : tous ses threads et tout son code, pas seulement le thread appelant.
- Le premier thread lance donc `echo hello`, qui remplace `runcmd-thread`. Il n'y a ni 2e tour de boucle, ni `pthread_join`, ni `free_mem`.
- On ne mesure qu'une création de thread et un seul `exec`.
- Pour une comparaison honnête, il faudrait que le thread fasse un `write(1, "hello\n", 6)` (et le fils de `runcmd-fork` aussi). On verrait alors qu'un thread se crée bien plus vite qu'un processus : rien à dupliquer, il **partage** la mémoire, et son coût ne dépend pas de la mémoire allouée.

## Exercice 6 : pthreads

**Q1 : `wc-par-v4.c`.**
- `pthread_create(&thids[i], NULL, start_routine, &args[i])` : un seul pointeur d'argument, d'où la `struct arg`.
- **Un `args[i]` par thread.** Avec une seule variable réutilisée à chaque tour, elle serait modifiée avant que le thread ait eu le temps de la lire.
- Le résultat est un `long` alloué par `malloc` dans le thread. Une variable locale disparaîtrait avec la pile du thread. Le père le récupère avec `pthread_join(thids[i], &r)` (l'équivalent de `wait`), puis fait `free`.
- `pthread_create` renvoie **0 ou un code d'erreur**, et non -1 avec `errno` : on affiche `strerror(e)`.

**Q2 : `wc-par-v5.c`.**
- Le compteur `total` est **global**. Les threads partagent la mémoire du processus : c'est impossible avec `fork`, où chaque fils modifierait **sa copie**.
- `total += nl` n'est pas atomique : lire `total`, ajouter, réécrire. Deux threads pourraient lire la même ancienne valeur, et un ajout serait perdu. On l'entoure donc de `pthread_mutex_lock` / `unlock`.
- La section critique ne contient **que** l'addition. Le comptage, qui est long, se fait en dehors : les threads restent vraiment parallèles.
- Le père fait `pthread_join` sur les 4 threads **avant** de lire `total`.

Sur 200 Mo, v4 et v5 mettent 0,06 s, comme `wc-par` avec 4 fils, et affichent 817788.

## Exercice 7 : `hello` avec deux threads

**Q1 : `hello_sleep.c`.** Le thread 1 écrit `h`, fait `sleep(2)` puis écrit `o`. Le thread 2 fait `sleep(1)` puis écrit `ell`. `main` fait `pthread_join` sur les deux threads puis écrit `\n`. Mêmes défauts que `hello_sleep.c` du cours (diapo 12) : l'ordre n'est garanti que « presque », et le programme perd 2 s.

**Q2 : `hello_mutex.c`.**
- Une variable partagée `etape` (0 : `h`, 1 : `ell`, 2 : `o`, 3 : fini) dit à qui c'est le tour. Le mutex protège chaque lecture et chaque écriture de `etape`.
- Chaque thread fait `attendre(e)`, écrit, puis `passer(e+1)`.
- On crée exprès le thread `ell` **en premier** : il attend son tour, l'ordre ne dépend plus de l'ordonnancement.
- Vérifié : 1000 exécutions donnent 1000 `hello`, en quelques millisecondes chacune.
- **Pourquoi pas « main verrouille un mutex, un autre thread le déverrouille » ?** Ça marche souvent sous Linux, mais POSIX dit que déverrouiller un mutex verrouillé par un **autre** thread est un comportement indéfini. Un mutex protège une donnée, il ne sert pas à envoyer un signal entre threads. Pour éviter l'attente active de `attendre()`, l'outil prévu est la condition `pthread_cond_t` (ou `sem_t`).

## Exercice 8 : `fork`, pipe et flux noyau (examen 2017)

**Q1 : contenu de `out`.**
- `in` est ouvert **avant** les `fork` : les deux fils partagent **le même flux, donc la même position**. Chaque octet de `in` est lu par **un seul** des deux fils, et envoyé une seule fois dans le pipe.
- `out` contient donc **exactement les octets de `in`, chacun une fois** (même taille), mais **pas forcément dans le même ordre**. Un fils peut lire l'octet k, puis être interrompu pendant que l'autre lit l'octet k+1 et l'écrit dans le pipe en premier.
- Vérifié avec `seq 2000 > in` : même taille et mêmes octets, mais `cmp in out` trouve des différences dès la 14e ligne.
- `out` doit exister avant le lancement : `open` est fait sans `O_CREAT`.

**Q2 : pourquoi il ne s'arrête pas.** Les fils se terminent à la fin de `in`, et ferment ainsi leur `com[1]`. Mais le **père** a toujours `com[1]` ouvert : le pipe a encore un écrivain (lui-même). Une fois le pipe vidé, son `read(com[0], ...)` **bloque** au lieu de renvoyer 0 (diapo 24).

**Q3 : correction (`copie2fils.c`).** Ajouter **`close(com[1]);` dans le père, après les deux `fork` et avant la boucle de lecture.** C'est la seule ligne indispensable. Pour la propreté, on ajoute aussi `close(com[0])` dans les fils, `close(in)` dans le père, deux `wait(NULL)` et les `close` finaux.

## Exercice 9 : père, fils et petit-fils (examen 2017)

`greeting.c` : chaque processus **attend la fin de son fils avant d'écrire**.
```
père : fork ─────────────────────────────── wait ── "va ?\n"
fils :        fork ─────────── wait ── " ca " ── exit
petit-fils :         "comment" ── exit
```
- `wait` ne rend la main que quand le fils est **terminé**, donc après son `write`. L'ordre est garanti quel que soit l'ordonnancement (vérifié : 200 exécutions, 200 `comment ca va ?`).
- C'est le **fils** qui attend le petit-fils : un processus ne peut attendre que ses propres fils, et `wait` dans le père ne verrait pas le petit-fils.
- Usages Unix : écritures avec `write`, erreurs de `fork` testées et affichées sur stderr, chaque processus attend ses fils (pas de zombie), statut 0.

## Exercice 10 : mini shell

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
- minishell **mémorise** le nom du fichier. C'est dans le **fils** de la commande suivante que se font l'`open` et le `dup2`, comme `lire3a.c` au TP3.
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
