# OSSE11 : Shell et système d'exploitation (corrigés)

Corrigés commentés des TP de l'UE OSSE11 (ENSIIE), alignés sur les sujets 2026 de `/pub/FISE_OSSE11/Supports/TP`.

| Dossier | Sujet | Thèmes |
|---|---|---|
| `tp1/` | TP1 : Les bases du shell | `cd`, `ls`, `cp`, redirections, `man`, `fg`/`bg`, `HOME`, `PATH`, sous-shell |
| `tp2/` | TP2 : Commandes utiles du shell | `wc`, `stat`, `sort`, `uniq`, `cut`, `sed`, `find`, `tar`, `tty`/`stty` |
| `tp3/` | TP3 : Scripts shell | scripts, wrapper, `shift`/`set`, fonctions, `s3tool.sh`, sleep sort, `#!` |
| `tp4/` | TP4 : Flux | flux noyau et libc, `sed ... > même fichier` (examen 2026), `execv`, `dup2`, mot de passe, parenthésage (examen 2025) |
| `tp5/` | TP5 : Signaux, création de processus | `fork`/`wait`, `kill`/`signal`, `alarm`/`pause`, `wc -l` parallèle, `tester` (examen 2025) |
| `tp6/` | TP6 : Pipes et processus | FIFO, `pipe`, `fcntl`, programme 1234 (examen 2026), minishell |
| `tp7/` | TP7 : Threads, mutex (optionnel) | pthreads, mutex, coût de `fork` vs thread |
| `revisions/` | TP Révisions | commandes à corriger, scripts (examens 2023, 2025, rattrapage 2026) |
| `partiels/` | Annales 2022 à 2026 | corrigés, cheatsheet des commandes, entraînement shell |
| `cours/` | Diapos et code du cours | copie de `/pub/FISE_OSSE11/Supports` |

Chaque `tpN/README.md` suit le sujet exercice par exercice et question par question. Les fichiers `.c` et `.sh` sont commentés ligne par ligne.
Le code C compile sans avertissement avec `gcc -Wall -Wextra` (ajouter `-pthread` pour le TP7) et a été testé sous Linux (Ubuntu 22.04).

## Dossiers locaux (non versionnés)

- `sujets/` : les PDF des sujets 2026 et leur texte brut (`tpN-suj.txt`).
- `fichiers/` : copie de `/pub/FISE_OSSE11/{shell,syscall,exam}` pour tester hors de l'école. Sous Linux ou WSL, on peut recréer le chemin du sujet :
  ```sh
  sudo mkdir -p /pub && sudo ln -s "$PWD/fichiers" /pub/FISE_OSSE11
  ```

## Réorganisation de décembre 2026

L'ancienne version de ce dépôt suivait les sujets d'avant (5 TP). Correspondance :

| Ancien | Nouveau |
|---|---|
| `tp1` (17 exercices) | `tp1` + `tp2` |
| `tp2` (scripts) | `tp3` |
| `tp3` (flux) | `tp4` (l'ancien ex 3 `numbering` est dans `tp4/complements/`) |
| `tp4` (signaux, FIFO, pipes) | `tp5` ex 3-4 + `tp6` ex 1 et 3 |
| `tp5` (processus, threads, minishell) | `tp5` ex 1, 2, 5 + `tp6` ex 2 et 5 + `tp7` (forkPN, examens 2017 dans `tp6/complements/`) |
