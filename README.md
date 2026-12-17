# ISE : Shell et système d'exploitation (corrigés)

Corrigés commentés des 5 TP de l'UE ISE (ENSIIE, FISA INFO11), alignés sur les sujets 2026 publiés sur Pydio : `ws-pub/FISA_INFO11/ISE-2026/TP` (`tp1-suj.pdf` à `tp5-suj.pdf`).
Les sujets utilisent les fichiers de `/pub/FISE_OSSE11` (même cours que l'UE OSSE11 de la FISE) : les chemins sont gardés tels quels.

| Dossier | Sujet | Thèmes |
|---|---|---|
| `tp1/` | TP1 : Les bases du Shell (17 exercices) | `cd`, `cp`, redirections, `HOME`, `PATH`, calcul, `fg`/`bg`, `cut`, `sed`, `wc`, `stat`, `sort`, `uniq`, `find`, `tar`, examens 2017 et 2023, `tty`/`stty` |
| `tp2/` | TP2 : Scripts Shell (11 exercices) | scripts, wrapper, `shift`/`set`, fonctions, `s3tool.sh`, sleep sort, `pidfiles`, examens 2017 et 2025, `#!`, archive auto-décompressable |
| `tp3/` | TP3 : Flux (7 exercices) | flux noyau et libc, `numbering` (examen 2024), `execv`, `dup2`, mot de passe, parenthésage (examen 2025) |
| `tp4/` | TP4 : Communication inter-processus (4 exercices) | `kill`/`signal`, fichiers réguliers et FIFO, taille d'un pipe (`fcntl`), `alarm`/`pause` |
| `tp5/` | TP5 : Création de processus (10 exercices) | `fork`/`wait`, `wc -l` parallèle, `forkPN`, processus vs threads, pthreads, mutex, examens 2017, minishell |
| `partiels/` | Annales 2022 à 2026 | corrigés, cheatsheet des commandes, entraînement shell |
| `revisions/` | TP Révisions (sujet OSSE11, hors des 5 TP) | commandes à corriger, scripts (examens 2023, 2025, rattrapage 2026) |
| `fiches/` | Fiches de révision (`index.html`) | tout le cours, avec renvois vers les TP |
| `DOC-C.md` | Référence C pour le contrôle | doc des appels système, pièges, questions types, modèles de code, index des tags |
| `entrainement/` | Sujet d’entraînement au contrôle de C (4 exercices, format des annales) | `SUJET.md`, squelettes, corrigé testé dans `corrige/` |
| `cours/` | Diapos et code du cours | copie de `/pub/FISE_OSSE11/Supports` |

Chaque `tpN/README.md` suit le sujet exercice par exercice et question par question. Les fichiers `.c` et `.sh` sont commentés ligne par ligne.
Le code C compile sans avertissement avec `gcc -Wall -Wextra` (ajouter `-pthread` pour les exercices 6 et 7 du TP5) et a été testé sous Linux (Ubuntu 22.04).

**Recherche rapide (contrôle de C).** Chaque fichier `.c` commence par `// tags :` et `// mots-clés :`, et chaque exercice C des README a une ligne `> Tags :`. Dans VS Code, `Ctrl+Shift+F` sur `@fonction` (ex. `@dup2`), `#piège` (ex. `#close-oublie`), `#q-question` (ex. `#q-sorties-possibles`) ou `%modèle` (ex. `%pipe-fils-vers-pere`) donne la doc de `DOC-C.md` et tous les corrigés concernés. La légende est en tête de `DOC-C.md`.

## Dossiers locaux (non versionnés)

- `sujets/` : les PDF des 5 sujets ISE 2026 et leur texte brut (`tpN-suj.pdf`, `tpN-suj.txt`).
- `fichiers/` : copie de `/pub/FISE_OSSE11/{shell,syscall,exam}` pour tester hors de l'école. Sous Linux ou WSL, on peut recréer le chemin du sujet :
  ```sh
  sudo mkdir -p /pub && sudo ln -s "$PWD/fichiers" /pub/FISE_OSSE11
  ```

## Historique

En décembre 2026, le dépôt avait été découpé en 7 TP pour suivre les sujets OSSE11 de la FISE (`/pub/FISE_OSSE11/Supports/TP`). Il suit de nouveau les 5 sujets ISE. Les exercices des sujets OSSE11 absents des sujets ISE ont été retirés des TP :
- `man`, `uname`, `convert` (ancien TP1 OSSE, exercice 4) : voir l'historique git ;
- `sed_x` (examen 2026), `tester` (examen 2025) et `1234` (examen 2026) : leur corrigé reste dans `partiels/2026/` et `partiels/2025/`.
