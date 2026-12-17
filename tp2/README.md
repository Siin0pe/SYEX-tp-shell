# TP2 : Scripts Shell (corrigé)

Sujet : `../sujets/tp2-suj.pdf` (texte : `../sujets/tp2-suj.txt`). Exercices 1 à 7 obligatoires, 8 et 9 = sujets d'examen, 10 et 11 = compléments.

Tous les scripts sont en `sh` POSIX (sur les machines de l'école, `/bin/sh` est `dash`), commentés ligne par ligne.
Testés sous Ubuntu (WSL, `dash`) avec une copie de `/pub/FISE_OSSE11/shell` (`../fichiers/shell`).
Les chemins `/pub/FISE_OSSE11/...` sont gardés comme dans le sujet.

Installation :
```sh
mkdir -pv ~/OSSE11/bin                   # -p : crée aussi les parents, pas d'erreur s'il existe
cp -v tp2/* ~/OSSE11/bin/                # copie les scripts
chmod -v u+x ~/OSSE11/bin/*              # droit d'exécution pour le propriétaire
export PATH="$HOME/OSSE11/bin:$PATH"     # PAS d'espace autour du =
```

Les scripts qui en appellent d'autres (`punition3.sh`, `punition.sh`) ou qui sourcent une bibliothèque (`s3*`, `factdiv`) cherchent ces fichiers dans leur propre répertoire avec `$(dirname "$0")`. Ils marchent donc depuis n'importe quel répertoire courant.

| Exercice | Fichier(s) |
|---|---|
| 1 | `punition1.sh` `punition2.sh` `punition3.sh` `punition.sh` |
| 2 | `iacmp` |
| 3 | `sortarg1` `sortarg2` `sortarg3` `sortarg4` |
| 4 | `s3tool.sh` (à sourcer) |
| 5 | `s3s` `s3e` `s3f` `s3d` `s3f1m` |
| 6 | `sleepsort` |
| 7 | `pidfiles` |
| 8 | `util.sh` `factdiv` |
| 9 | `extract.sh` `extract2.sh` |
| 10 | `cce` `hello.c` |
| 11 | `shzip` |

Rappels utilisés partout :
- `"$1"`, `"$@"` entre guillemets : un argument avec espaces (`'chat roux'`) reste **un seul** argument.
- Message d'erreur sur la sortie d'erreur : `echo "..." 1>&2` (ou `>&2`). Puis `exit n` avec `n ≠ 0`.
- `$#` = nombre d'arguments, `$?` = statut de la dernière commande, `$$` = PID du shell.

---

## Exercice 1 : Premiers scripts

**1.** Créer le répertoire et copier le script :
```sh
mkdir -pv ~/OSSE11/bin
cp /pub/FISE_OSSE11/shell/punition1.sh ~/OSSE11/bin
```

**2.** Tester :
```sh
sh ~/OSSE11/bin/punition1.sh 3 'It works!'     # 3 lignes "It works!"
```
`'It works!'` entre quotes simples : un seul argument, et le `!` n'est pas interprété par bash.

**3.** `punition2.sh n m word` : deux boucles `while` imbriquées. La boucle interne écrit `m` fois le mot avec `echo -n` (pas de saut de ligne), un espace entre deux mots. La boucle externe termine chaque ligne par `echo`.

**4.** `punition3.sh n m word` : une seule boucle construit la chaîne `"word word ... word"`, puis `sh punition1.sh "$n" "$str"` l'écrit `n` fois.
`"$str"` entre guillemets : la ligne contient des espaces, elle doit rester un seul argument pour `punition1.sh`.
Différence avec l'aide du sujet : l'aide écrit `str="$str $w"` dès le premier tour, donc la ligne commence par un espace. Le corrigé évite cet espace.

**5.** `punition.sh` : aucune boucle. Un `if / elif` sur `$#` choisit `n`, `m` et `w`, puis appelle `punition3.sh`. Plus de 3 arguments : message d'usage sur stderr et `exit 1`.

**6.** Tests :
```sh
sh ~/OSSE11/bin/punition.sh            # 10 lignes de 3 fois la phrase
sh ~/OSSE11/bin/punition.sh 3 5 '*'    # 3 lignes "* * * * *"
```
- `'*'` doit être entre quotes. Sinon le shell remplace `*` par les noms des fichiers du répertoire courant avant de lancer le script.
- Le sujet affiche `*****`, mais l'énoncé de la question 3 demande des mots séparés par un espace. Le corrigé écrit donc `* * * * *`.

## Exercice 2 : Mise en place d'un wrapper

**1.** Affectations en préfixe de la commande. Elles ne valent que pour cette commande, l'environnement du terminal ne change pas :
```sh
LD_LIBRARY_PATH=/pub/FISE_OSSE11/shell/iacmp/lib \
IacmpDir=/pub/FISE_OSSE11/shell/iacmp \
/pub/FISE_OSSE11/shell/iacmp/iacmp 'chat roux' 'chat blanc' 'chat noir'
```
Le `\` en fin de ligne échappe le saut de ligne : la commande continue sur la ligne suivante.

**2.** `export VAR=valeur` : la variable est transmise à toutes les commandes lancées ensuite depuis ce shell. Elle disparaît à la fermeture du terminal.

**3.** Script `iacmp` :
- deux `export` configurent l'environnement ;
- `exec /pub/FISE_OSSE11/shell/iacmp/iacmp "$@"` remplace le shell par le vrai programme. Pas de processus en plus, et le statut du programme devient celui du script ;
- `"$@"` transmet les arguments intacts.

**4.** Appeler simplement `iacmp` :
- `export PATH="$HOME/OSSE11/bin:$PATH"` : le shell cherche aussi les commandes dans `~/OSSE11/bin`, en premier.
- `Permission denied` : le fichier n'a pas le droit `x`. On le donne avec `chmod u+x ~/OSSE11/bin/iacmp`.
- Le système lit alors la première ligne `#!/bin/sh` et lance `/bin/sh ~/OSSE11/bin/iacmp args...`.
- Pour rendre le `PATH` permanent, il faudrait mettre l'`export` dans `~/.bashrc` (le sujet demande de ne pas le faire).

Remarque de test : le binaire fourni a le chemin `/pub/FISE_OSSE11/shell/iacmp` compilé en dur. Il plante (`Segmentation fault`) si ce répertoire n'existe pas. Hors de l'école, il faut le recompiler avec `src/comp.sh`.

## Exercice 3 : Boucles, shift, set

**1.** `sortarg1` :
- a. `for s in "$@" ; do echo "$s" ; done > /tmp/1` : un argument par ligne. La redirection après `done` vaut pour toute la boucle.
- b. `sort /tmp/1 > /tmp/2`.
- c. `while read ligne ; do echo -n ... ; done < /tmp/2` : relit les lignes et les écrit sur une seule ligne, séparées par un espace. Un `echo` final termine la ligne.
```sh
sh ~/OSSE11/bin/sortarg1 'chat roux' 'chat blanc' 'chat noir'   # chat blanc chat noir chat roux
```

**2.** `sortarg2` : même chose avec des pipes : `for ... done | sort | { while read ... done ; echo ; }`.
Le groupe `{ }` après le dernier `|` tourne dans un sous-processus. Ce n'est pas gênant : la variable `first` n'est utilisée qu'à l'intérieur du groupe.

**3.** `sortarg3` : tant que `$# > 0`, on cherche le minimum (comparaison `[ "$s" \< "$min" ]`), on construit `args` avec tous les autres, on écrit le minimum, puis `set -- $args`.

**Pourquoi les si doivent-ils être sans espace ?** Les arguments restants sont collés dans **une seule chaîne** `args`, séparés par des espaces. `set -- $args` (sans guillemets) redécoupe cette chaîne **sur les espaces**. On ne distingue plus l'espace entre deux arguments de l'espace dans un argument.
Exemple vérifié : `sh sortarg3 'z a' 'y b'` affiche `y b a z`. Le premier minimum `y b` sort correctement, puis `'z a'` est coupé en `z` et `a`.

**4.** `sortarg4` (variante récursive) : le script écrit le minimum, puis `exec sh "$0" $args`. Il se relance lui-même sur les arguments restants. Il s'arrête quand `$# = 0` (il écrit alors le saut de ligne final). `exec` évite d'empiler un processus par appel.

## Exercice 4 : Fonctions, if, . (source)

**1.** `s36str` est recopiée dans `s3tool.sh`. Seul changement : `echo "$2"` au lieu de `echo $2`. Sans guillemets, un `*` serait remplacé par des noms de fichiers et les espaces multiples seraient perdus.

**2.** Rendre la fonction disponible dans le shell courant :
```sh
s36str cc 33 bb 22 aa 11      # command not found : la fonction n'existe pas encore
. ~/OSSE11/bin/s3tool.sh      # ou "source" en bash ; "." marche aussi en sh
s36str cc 33 bb 22 aa 11      # 11 22 33
s36str cc bb aa               # aa bb cc
```
Pourquoi sourcer et pas exécuter ? `sh s3tool.sh` lance un **autre** shell. Les fonctions y sont définies puis perdues à sa fin. Sourcer fait lire le fichier par le shell **courant**.

**3.** `s36int` : même structure, mais avec `-le` (comparaison d'entiers) au lieu de `\>` (comparaison de chaînes). Après chaque modification de `s3tool.sh`, il faut le sourcer à nouveau.
```sh
s36int 01 03 2                # 01 2 03 (en chaînes, on aurait 01 03 2)
```

**4.** `isInt` ajoutée telle quelle.
```sh
isInt -01 ; echo $?                                     # 0
isInt a01b ; echo $?                                    # 1
if isInt -1 ; then echo 'oui' ; else echo 'non' ; fi   # oui
```
Une fonction renvoie le statut de sa dernière commande, ici `test -z "$m"`. Elle s'utilise donc directement dans un `if`.

**5.** Fonctionnement : `sed -r -e '1s/[+-]?[0-9]+//'` supprime, sur la ligne 1, la **première** suite « signe facultatif + au moins un chiffre ». S'il ne reste rien (`test -z`), la chaîne n'était qu'un entier. Sinon (`a01b` donne `ab`), ce n'en est pas un.
**Défaut principal : la chaîne vide est acceptée.** `isInt "" ; echo $?` affiche `0` (vérifié) : rien à supprimer, il ne reste rien.
Autres défauts : `local` n'est pas du POSIX strict (mais `dash` et `bash` l'acceptent) ; un nombre de plus de 19 chiffres est accepté mais dépasse les entiers 64 bits du shell.

## Exercice 5 : Utilisation de s3tool.sh

Méthode commune aux 5 scripts :
1. `. "$(dirname "$0")/s3tool.sh"` : source la bibliothèque rangée à côté du script (`.` car `source` n'existe pas en `sh`).
2. Vérifier les arguments. En cas d'erreur : message sur stderr (`1>&2`) puis `exit n`.
3. Calculer une **clé** par argument, puis appeler `s36int k1 v1 k2 v2 k3 v3` (clés entières) ou `s36str` (clés chaînes).

Codes de retour (conformes aux exemples du sujet) :

| Script | 1 | 2 | 3 |
|---|---|---|---|
| `s3s` | mauvais nombre d'arguments | | |
| `s3e` | mauvais nombre d'arguments | argument non entier | |
| `s3f` | mauvais nombre d'arguments | fichier inexistant | pas un fichier régulier |
| `s3d` | mauvais nombre d'arguments | pas un répertoire | |
| `s3f1m` | mauvais nombre d'arguments | fichier inexistant | fichier illisible |

**1.** `s3s` : vérifie `$# -eq 3`, puis `s36str "$1" "$2" "$3"`.

**2.** `s3e` : boucle `for a in "$@"` avec `if ! isInt "$a"` (le `!` inverse le statut), puis `s36int "$1" "$2" "$3"`.

**3.** `s3f` : `[ -e ]` (existe), puis `[ -f ]` (fichier régulier). Clé = taille, `stat -c '%s' "$f"`.
```sh
sh s3f /lib /dev /tmp ; echo $?          # error: '/lib' is not a regular file / 3
cd /pub/FISE_OSSE11/shell/s3/petit
sh ~/OSSE11/bin/s3f grand moyen corrige  # error: 'corrige' does not exist / 2
sh ~/OSSE11/bin/s3f grand moyen petit    # petit grand moyen
```

**4.** `s3d` : `[ -d ]` (existe et est un répertoire). Clé = `find "$d" | wc -l`, une ligne par fichier de l'arborescence. `find` compte aussi le répertoire de départ : +1 pour tous, l'ordre ne change pas. `2> /dev/null` cache les erreurs de droits (`/dev`, `/lib`).
```sh
( cd /pub/FISE_OSSE11/shell/s3 ; sh ~/OSSE11/bin/s3d grand moyen petit )   # petit moyen grand
```

**5.** `s3f1m` : `[ -e ]` puis `[ -r ]` (lisible). Clé = 2e mot de la 1re ligne, avec `read w1 k r < "$f"` : `read` met le 1er mot dans `w1`, le 2e dans `k`, le reste dans `r`.
Piège : `cat "$f" | read w1 k r` ne marche pas. Avec le pipe, `read` tourne dans un sous-processus et `k` est perdue.
```sh
sh s3f1m /etc/group /etc/group /etc/shadow ; echo $?   # error: '/etc/shadow' is not readable / 3
```

## Exercice 6 : sleep sort

**1.** Script `sleepsort` : pour chaque `n`, `{ sleep "$n" ; echo "$n" ; } &`, puis `wait` autant de fois qu'il y a d'arguments.
```sh
time sh sleepsort 3 1 2      # 1 2 3, real ≈ 3 s (vérifié : 3,1 s)
```

**2.** Sans `{ }` ni `;` final, la ligne devient `sleep n ; echo n &`. Le `&` ne porte plus que sur `echo`. Chaque `sleep` s'exécute en avant-plan, l'un après l'autre. Les nombres sortent dans l'ordre des arguments (non triés), après un temps égal à la **somme** des ni.

**3.** Temps d'exécution : environ **max(ni)** secondes, car tous les `sleep` tournent en parallèle. Deux nombres très proches peuvent sortir dans le désordre : l'algorithme n'est pas fiable.

**4.** `wait` attend la fin des processus lancés en arrière-plan. Sans lui, le script se termine tout de suite : le prompt revient, et les nombres s'affichent plus tard par-dessus. Dans un pipe (`sleepsort 3 1 2 | ...`), la commande suivante verrait la fin du flux trop tôt.
Remarque : un seul `wait` sans argument attend déjà **tous** les fils. Les k appels demandés par le sujet ne gênent pas.

## Exercice 7 : Script, find, stat, sort

**1.** Script `pidfiles dir` :
- vérifications : exactement un argument, et `[ -d "$dir" ]` ;
- a. `find "$dir" -type f -exec stat -c '%U %s' {} +` écrit une ligne « propriétaire taille » par fichier régulier, dans un fichier temporaire `/tmp/pidfiles.$$` (`$$` = PID, nom unique) ;
- b. `cut -d ' ' -f 1 "$tmp" | sort -u` : liste des utilisateurs sans doublon ;
- c. pour chaque utilisateur, `while read user sz ; do ... done < "$tmp"` compte ses fichiers.
```sh
sh ~/OSSE11/bin/pidfiles /var/tmp     # john.doe 2 ...
```
`find` descend dans toute l'arborescence. Pour ne regarder que `dir` lui-même, ajouter `-maxdepth 1` avant `-type f`.
Version courte, sans boucle, pour vérifier :
```sh
find /var/tmp -type f -exec stat -c '%U' {} + | sort | uniq -c
```

**2.** Option `-s` : si `$1` vaut `-s`, on la retient (`size=1`) puis `shift` (`$2` devient `$1`). Dans la boucle, on additionne aussi les tailles : `tot=$((tot+sz))`.
```sh
sh ~/OSSE11/bin/pidfiles -s /var/tmp  # john.doe 2 1234
```

## Exercice 8 : Scripts shell (examen 2017)

**1.** `t str` renvoie le statut 0 si `str` est un entier (avec `+` ou `-` facultatif), 1 sinon. C'est `isInt` écrit en regex de base (`\?` et `\+` au lieu de `?` et `+` avec `-r`). Même défaut : la chaîne vide est acceptée.

**2.** `f x` écrit `x!` (factorielle) sur stdout, par récursion : 1 si `x <= 1`, sinon `x * f(x-1)`. L'appel récursif est dans `$( )`, donc dans un sous-processus : les variables **globales** `x` et `n` du niveau courant ne sont pas écrasées.

**3.** Script `factdiv n m` (n!/m!) :
```sh
. "$(dirname "$0")/util.sh"          # source util.sh
# vérifie 2 arguments, puis t "$a" et t "$b"
echo $(( $(f "$a") / $(f "$b") ))
```
```sh
sh factdiv 5 3      # 20
sh factdiv 10 0     # 3628800
```
- Piège : `t` modifie les variables **globales** `n` et `m`. Si le script rangeait ses arguments dans `n` et `m`, l'appel `t "$m"` écraserait `n`. On utilise donc `a` et `b`.
- Limite : entiers du shell sur 64 bits, donc `f` déborde au-delà de 20!.

## Exercice 9 : Script shell (rattrapage 2024-2025)

**1.** Script `extract.sh` :
1. `[ -e "$d/correction" ]` : s'il existe, erreur et `exit 1`. Sinon `mkdir`.
2. et 3. `while read u ; do ... done < "$d/etudiants.txt"` : pour chaque étudiant, `mkdir "$d/correction/$u"`, puis `mv` du rendu s'il existe (`[ -f "$d/$u.tar.gz" ]`), sinon message d'erreur avec le nom.
4. `for f in "$d"/*.tar.gz` : chaque rendu encore présent est signalé.

Piège : si aucun fichier ne correspond, `"$d"/*.tar.gz` reste la chaîne `/tmp/*.tar.gz` telle quelle. On teste donc `[ -e "$f" ]` avant d'écrire le message.

**2.** Modifications pour passer le répertoire en argument (voir `extract2.sh`) :
1. vérifier le nombre d'arguments (0 ou 1) ;
2. remplacer `d=/tmp` par `d="${1:-/tmp}"` : l'argument s'il est donné, `/tmp` sinon ;
3. vérifier que `$d` est un répertoire et que `$d/etudiants.txt` est lisible ;
4. écrire **tous** les chemins à partir de `"$d"`, entre guillemets (le chemin peut contenir des espaces).

Comme `extract.sh` utilise déjà une variable `d`, seules les étapes 1 à 3 changent réellement.
Test vérifié : avec `alice.a`, `bob.b`, `carl.c` et un `intrus.tar.gz`, le script range 2 rendus, signale `bob.b` sans rendu et `intrus.tar.gz` en trop. Un second lancement refuse car `correction` existe.

## Exercice 10 : Code source auto-exécutable, #!

Préparation (le `hello.c` fourni ici a déjà la ligne `#!cce`) :
```sh
cp /pub/FISE_OSSE11/shell/hello.c .
# ajouter "#!cce" en 1re ligne, 1re colonne
chmod u+x hello.c
```
Avec `#!cce` en tête, `./hello.c 2` fait lancer par le système `cce ./hello.c 2`.

**1.** Script `cce` :
1. `sed -e 1d "$src"` retire la ligne `#!cce`, que gcc ne comprendrait pas ;
2. `| gcc -x c -o "$exe" -` compile le C lu sur stdin ;
3. `exe=/tmp/$$.a.out` : `$$` = PID de `cce`, donc un nom unique ;
4. on lance `"$exe"`, puis `rm -f "$exe"`.

**2.** Tests :
```sh
sh ~/OSSE11/bin/cce hello.c
./hello.c
```
**Attention :** le chemin écrit après `#!` est utilisé tel quel, **sans le `PATH`**. `#!cce` est un chemin relatif au répertoire courant. Vérifié : depuis un répertoire sans `cce`, même avec `cce` dans le `PATH`, on obtient `cce: bad interpreter: No such file or directory`. Pour que ça marche partout : `#!/home/<login>/OSSE11/bin/cce` (vérifié).

**3.** Paramètres et code de retour :
- `shift` après avoir lu le nom du source : `"$@"` ne contient plus que les arguments du programme, transmis avec `"$exe" "$@"` ;
- statut de gcc ≠ 0 : `exit 2` ;
- sinon `st=$?` après l'exécution, puis `exit 0` si `st = 0`, `exit 1` sinon.
```sh
./hello.c 2 good ; echo "status = $?"      # good good, status = 0
./hello.c 2 good x ; echo "status = $?"    # /tmp/N.a.out: too many args., status = 1
```

**4.**
- a. `SILENCE` non vide (`[ -n "$SILENCE" ]`) : `2> /dev/null` sur gcc. Le `#warning` disparaît (vérifié).
- b. `DEBUG` non vide : compilation avec `-g`, puis `gdb --args "$exe" "$@"` (`--args` transmet les arguments au programme).
```sh
SILENCE=1 ./hello.c 2 good
DEBUG=1 ./hello.c 2 good
```

## Exercice 11 : Archive auto-décompressable

**1.** base64 :
```sh
echo 'aaa' > file1
base64 file1                    # YWFhCg==
base64 file1 > /tmp/file1.64
base64 -d /tmp/file1.64         # aaa
cat /tmp/file1.64 | base64 -d   # aaa : sans fichier, base64 lit stdin
```

**2.** Début de `shzip` : option `-z` facultative (`shift` si présente), puis exactement 2 arguments, `dir-src` doit être un répertoire, l'archive ne doit pas être un répertoire. Statuts 1, 2, 3, messages sur stderr.

**3.** `encodefile` écrit sur stdout le code qui recrée le fichier :
```sh
base64 -d > /tmp/file1 << EOF
YWFhCg==
EOF
chmod u=rw,go=r /tmp/file1
```
C'est un **here document** : les lignes entre `<< EOF` et `EOF` sont l'entrée de `base64 -d`. Une ligne base64 fait un multiple de 4 caractères, elle ne peut donc pas valoir `EOF`.
Le corrigé écrit `'EOF'` entre quotes : rien n'est expansé dans le contenu à la restauration. Il remet les droits d'origine avec `chmod $(stat -c '%a' fichier)`.

**4.** Remplacer `/tmp` par le répertoire passé à l'archive. Dans `shzip`, on écrit `\"\$1/$rel\"` :
- `\$1` : le `\` empêche l'expansion à la création, l'archive contient littéralement `$1` ;
- `$rel` est expansé à la création (nom du fichier) ;
- `\"` : l'archive contient `"$1/nom"` entre guillemets, ce qui gère les espaces (`file 3`, `new testdir`).

**5.** `encodedir dir` parcourt `"$dir"/*` : `encodefile` pour un fichier régulier (`-f`), avertissement sur **stderr** pour le reste. Le bas du script appelle `encodedir` dans un groupe `{ ... } > "$archive"`. Seul stdout va dans l'archive, les avertissements restent sur le terminal.

**6.** Répertoires : pour un sous-répertoire, l'archive reçoit `mkdir -p "$1/rel"`, puis `encodedir` s'appelle elle-même dessus.
- On parcourt aussi `"$dir"/.*`, car `*` ne donne pas les fichiers cachés.
- `.*` donne aussi `.` et `..` : on les **saute**, sinon récursion infinie.
- Variables `local` : sans cela, l'appel récursif écraserait `dir` et `rel` de l'appelant.
- Les liens symboliques sont testés avec `-h` **avant** `-f` et `-d` (qui suivent les liens), et ignorés.

**7.** `echo '#!/bin/sh'` en première ligne de l'archive, puis `chmod u+x "$archive"`. L'archive vérifie aussi son argument (`[ -d "$1" ]`).

**8.** Option `-z` : à la création `gzip -c fichier | base64` ; dans l'archive `base64 -d << 'EOF' | gunzip > "$1/nom"`.

Tests vérifiés (séquence du sujet + fichier caché + lien + droits 600) :
```sh
sh shzip /tmp/archive.shz 123          # warning: '123/lien' is a link, ignored
mkdir '/tmp/new testdir'
/tmp/archive.shz '/tmp/new testdir'
diff -r 123 '/tmp/new testdir'         # seule différence : le lien ignoré
sh shzip -z /tmp/az.shz 123            # idem en compressé, diff identique
```
Limite : un nom de fichier contenant `"`, `$` ou `` ` `` casserait le code généré (ces caractères restent actifs entre guillemets doubles).
