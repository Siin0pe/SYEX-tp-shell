# TP7 : Threads, mutex (corrigé)

Sujet : `../sujets/tp7-suj.pdf` (texte : `../sujets/tp7-suj.txt`). TP **optionnel**, mais l'exercice 1 est recommandé.
Tous les programmes sont en C, commentés ligne par ligne, et compilés sans avertissement avec `gcc -Wall -Wextra -pthread`.
Cours : `../cours/slides/6_threads.pdf`.

**Fonctions utilisées :** `pthread_create`, `pthread_join`, `pthread_mutex_lock`/`unlock` (imposées par le sujet), plus les flux noyau (TP4) et `malloc`/`free`.

## Compilation

```sh
for p in wc-par-v4 wc-par-v5 hello_sleep hello_mutex ; do
    gcc -Wall -Wextra -pthread -o $p $p.c       # -pthread pour les threads
done
gcc -Wall -o runcmd-fork /pub/FISE_OSSE11/syscall/runcmd-fork.c
gcc -Wall -pthread -o runcmd-thread /pub/FISE_OSSE11/syscall/runcmd-thread.c
```

## Fichiers

| Exercice | Fichier(s) | Rôle |
|---|---|---|
| 1 | `wc-par-v4.c` `wc-par-v5.c` | `wc -l` avec 4 threads : valeur de retour, puis compteur global + mutex |
| 2 | (aucun) | `runcmd-fork` / `runcmd-thread` : mesures ci-dessous |
| 3 | `hello_sleep.c` `hello_mutex.c` | `hello` avec deux threads |

---

## Exercice 1 : pthreads

Suite de l'exercice 5 du TP5 et de l'exercice 2 du TP6, avec des threads à la place des `fork`.

**Q1 : `wc-par-v4.c`.**
- `pthread_create(&thids[i], NULL, start_routine, &args[i])` : un seul pointeur d'argument, d'où la `struct arg { char *file; int begin; int end; }`.
- **Un `args[i]` par thread.** Avec une seule variable réutilisée à chaque tour, elle serait modifiée avant que le thread ait eu le temps de la lire.
- Chaque thread fait **son propre `open`** puis `lseek(fd, begin, SEEK_SET)` : les threads partagent la table des descripteurs, donc un descripteur commun aurait une seule position pour tous.
- Le résultat est un `long` alloué par `malloc` dans le thread. Une variable locale disparaîtrait avec la pile du thread. Le père le récupère avec `pthread_join(thids[i], &r)` (l'équivalent de `wait`), additionne, puis fait `free`.
- `pthread_create` renvoie **0 ou un code d'erreur**, et non -1 avec `errno` : on affiche `strerror(e)`.

**Q2 : `wc-par-v5.c`.**
- Le compteur `total` est **global**. Les threads partagent la mémoire du processus : c'est impossible avec `fork`, où chaque fils modifierait **sa copie**.
- `total += nl` n'est pas atomique : lire `total`, ajouter, réécrire. Deux threads pourraient lire la même ancienne valeur, et un ajout serait perdu. On l'entoure donc de `pthread_mutex_lock` / `unlock` (mutex initialisé avec `PTHREAD_MUTEX_INITIALIZER`).
- La section critique ne contient **que** l'addition. Le comptage, qui est long, se fait en dehors : les threads restent vraiment parallèles.
- Le père fait `pthread_join` sur les 4 threads **avant** de lire `total`.

Sur 200 Mo, v4 et v5 mettent 0,06 s, comme `wc-par` avec 4 fils, et affichent 817788 (identique à `wc -l`).

## Exercice 2 : processus, threads, `time`

Mesures (4 cœurs, `time ... >/dev/null`, temps réel) :

| Mo alloués | 1 | 10 | 100 | 200 | 500 | 1000 |
|---|---|---|---|---|---|---|
| `runcmd-fork` | 0,63 s | 0,81 s | 0,83 s | 1,09 s | 1,70 s | 2,72 s |
| `runcmd-thread` | 0,001 s | 0,002 s | 0,001 s | ≈ 0 | ≈ 0 | 0,005 s |

**Q4 : explication de `runcmd-fork`.**
- 1000 × (`fork` + `exec` de `/bin/echo` + `wait`), soit environ 0,6 ms par commande.
- Le temps **augmente avec la mémoire allouée**. `fork` doit dupliquer l'**espace virtuel** du père : grâce à la copie sur écriture (*copy-on-write*), les pages ne sont pas recopiées, mais les **tables de pages** et les zones mémoire (un `malloc` de 1 Mo = une zone `mmap`) le sont.
- Plus le père a de mémoire, plus chaque `fork` coûte cher, même si le fils fait `exec` tout de suite et jette tout.

**Le piège de `runcmd-thread`.** Ses temps sont absurdes, et `./runcmd-thread 1 | wc -l` affiche **1** au lieu de 1000.
- Le thread appelle `execlp` (ligne 23). Or `exec` **remplace tout le processus** : tous ses threads et tout son code, pas seulement le thread appelant.
- Le premier thread lance donc `echo hello`, qui remplace `runcmd-thread`. Il n'y a ni 2e tour de boucle, ni `pthread_join`, ni `free_mem`.
- On ne mesure qu'une création de thread et un seul `exec`.
- Pour une comparaison honnête, il faudrait que le thread fasse un `write(1, "hello\n", 6)` (et le fils de `runcmd-fork` aussi). On verrait alors qu'un thread se crée bien plus vite qu'un processus : rien à dupliquer, il **partage** la mémoire, et son coût ne dépend pas de la mémoire allouée.

## Exercice 3 : pthreads, mutex (`hello`)

**Q1 : `hello_sleep.c`.** Le thread 1 écrit `h`, fait `sleep(2)` puis écrit `o`. Le thread 2 fait `sleep(1)` puis écrit `ell`. `main` fait `pthread_join` sur les deux threads puis écrit `\n`. Mêmes défauts que `hello_sleep.c` du cours (`../cours/code/`) : l'ordre n'est garanti que « presque », et le programme perd 2 s.

**Q2 : `hello_mutex.c`.**
- Une variable partagée `etape` (0 : `h`, 1 : `ell`, 2 : `o`, 3 : fini) dit à qui c'est le tour. Le mutex protège chaque lecture et chaque écriture de `etape`.
- Chaque thread fait `attendre(e)`, écrit, puis `passer(e+1)`.
- On crée exprès le thread `ell` **en premier** : il attend son tour, l'ordre ne dépend plus de l'ordonnancement.
- Vérifié : 200 exécutions donnent 200 `hello`, en quelques millisecondes chacune.
- **Pourquoi pas « main verrouille un mutex, un autre thread le déverrouille » ?** Ça marche souvent sous Linux, mais POSIX dit que déverrouiller un mutex verrouillé par un **autre** thread est un comportement indéfini. Un mutex protège une donnée, il ne sert pas à envoyer un signal entre threads. Pour éviter l'attente active de `attendre()`, l'outil prévu est la condition `pthread_cond_t` (ou `sem_t`). Voir aussi `concurrency_mutex.c` dans `../cours/code/`.
