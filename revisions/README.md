# TP Révisions : shell (corrigé)

Sujet : `../sujets/tpr-suj.txt` (sujet « TP Révisions » de l'UE OSSE11, hors des 5 TP ISE). Quatre exercices d'examen sur le shell.
Le sujet conseille aussi de refaire l'exercice 9 du TP « scripts » : c'est l'exercice 9 du TP2 ici, voir `../tp2/README.md` et `../tp2/extract.sh`.

| Exercice | Origine | Fichier(s) |
|---|---|---|
| 1 | examen 2024-2025 | (commandes) |
| 2 | rattrapage 2025-2026 | (commandes) |
| 3 | examen 2022-2023 | `existants.sh` |
| 4 | rattrapage 2025-2026 | `my_service.sh` (Q1, Q2), `my_service2.sh` (Q3) |

Toutes les commandes et scripts ont été testés sous Ubuntu (WSL, `/bin/sh` = `dash`).

---

## Exercice 1 : Commandes shell (examen 2024-2025)

**1.** Taille (nombre de caractères) de `edt.txt` : `wc -l edt.txt`
- Erreur : `-l` compte les **lignes**, pas les caractères.
```sh
wc -c < edt.txt      # octets ; wc -m < edt.txt pour les caractères (différent si accents UTF-8)
```
Avec `<`, `wc` n'affiche que le nombre, sans le nom du fichier.

**2.** Remplacer Bob par Alice : `sed -e "/Bob/Alice/g" edt.txt`
- Erreur 1 : il manque la commande `s`. `/Bob/` est une **adresse** (lignes contenant Bob), suivie de `Alice...` qui n'est pas une commande sed. Vérifié : `unknown command: 'A'`.
- Erreur 2 : sans `-i`, sed écrit le résultat sur stdout et **ne modifie pas** le fichier.
```sh
sed -i -e 's/Bob/Alice/g' edt.txt
```

**3.** Entiers de 1 à 9 : `i=1 ; while [ i < 10 ] ; do echo $i ; i=$(i+1) ; od`
- Erreur 1 : `i` sans `$` est la chaîne « i », pas la valeur de la variable.
- Erreur 2 : `<` est une **redirection** (lire le fichier `10`), pas une comparaison. Vérifié : `10: No such file or directory`. Comparaison d'entiers : `-lt`.
- Erreur 3 : `$(i+1)` est une **substitution de commande** (lance la commande `i+1`). Le calcul s'écrit `$((i+1))`.
- Erreur 4 : `od` au lieu de `done`.
```sh
i=1 ; while [ $i -lt 10 ] ; do echo $i ; i=$((i+1)) ; done
```
(ou simplement `seq 1 9`)

**4.** Erreur si `readme.md` contient TODO : `if [ grep -q -e 'TODO' readme.md ] then echo 2>&1 'error: TODO found' ; fi`
- Erreur 1 : `[ ... ]` est la commande `test`, elle ne lance pas `grep`. `if` teste directement le statut d'une commande : `if grep ... ; then`.
- Erreur 2 : il manque `;` avant `then`.
- Erreur 3 : `2>&1` envoie stderr vers stdout. Le message part donc sur la sortie standard. Il faut `>&2` (stdout vers stderr).
```sh
if grep -q -w -e 'TODO' readme.md ; then echo >&2 'error: TODO found' ; fi
```
`-q` : pas d'affichage, seulement le statut. `-w` (facultatif) : TODO comme mot entier.

**5.** Colonne 2 des 10 premières lignes : `cat edt.txt > cut -d ' ' -f 2 > head -n 10`
- Erreur : `>` redirige vers un **fichier**, il faut un pipe `|`. Ici le shell crée les fichiers `cut` et `head`, et lance `cat edt.txt -d ' ' -f 2 -n 10`. Vérifié : `cat: invalid option -- 'd'`, et les fichiers `cut` et `head` apparaissent.
- Remarque : `cat` est inutile, `head` sait lire un fichier.
```sh
head -n 10 edt.txt | cut -d ' ' -f 2
```

## Exercice 2 : Commandes shell (rattrapage 2025-2026)

**1.** Commandes :

a. Créer `/pub/DFP/FISEA` et les répertoires intermédiaires :
```sh
mkdir -p /pub/DFP/FISEA
```

b. Fichiers réguliers de `/pub/DFP` (récursivement) appartenant à `marie.szafranski` :
```sh
find /pub/DFP -type f -user marie.szafranski
```

c. Changer leur propriétaire en `dimitri.watel` :
```sh
find /pub/DFP -type f -user marie.szafranski -exec chown dimitri.watel {} +
```
`{}` est remplacé par les chemins trouvés ; `+` en passe plusieurs à chaque `chown`. Changer de propriétaire demande les droits root (`sudo`).

d. Supprimer les fichiers réguliers de `/tmp` (récursivement) dont le nom finit par `.old` :
```sh
find /tmp -type f -name '*.old' -delete
```
`'*.old'` entre quotes : c'est `find` qui doit interpréter le motif, pas le shell. Équivalent : `-exec rm -f {} +`.

e. Fichiers de `/tmp` (récursivement) dont le **contenu** contient l'entier 2025 :
```sh
grep -r -l -w -e 2025 /tmp
```
`-r` : récursif ; `-l` : affiche seulement le nom des fichiers ; `-w` : 2025 comme mot entier (`12025` ne compte pas, vérifié). Autre écriture : `find /tmp -type f -exec grep -l -w -e 2025 {} +`.
Si on comprend « dont le **nom** contient 2025 » : `find /tmp -name '*2025*'`.

**2.** Commandes erronées :

a. Taille de `mails.txt` : `stat -c "%c" mails.txt`
- Erreur : `%c` n'est pas un format de `stat`. Vérifié : GNU stat affiche `?`. La taille en octets est `%s`.
```sh
stat -c '%s' mails.txt      # ou wc -c < mails.txt ; wc -m < mails.txt pour les caractères
```

b. Remplacer Bob par Alice partout : `sed -e '/Bob/Alice/' edt.txt > edt.txt`
- Erreur 1 : il manque la commande `s` (même erreur que 1.2 de l'exercice 1).
- Erreur 2 : sans `g`, seule la **première** occurrence de chaque ligne est remplacée. « Partout » demande `g`.
- Erreur 3 : `> edt.txt` vide le fichier **avant** que sed ne le lise. Le shell met en place la redirection (ouverture avec troncature) avant de lancer sed. Vérifié : le fichier fait 0 octet après la commande.
```sh
sed -i -e 's/Bob/Alice/g' edt.txt
```
(ou `sed -e 's/Bob/Alice/g' edt.txt > tmp && mv tmp edt.txt`)

c. Troisième colonne de `aurion.csv` : `cat -d ; -f 3 aurion.csv`
- Erreur 1 : `cat` au lieu de `cut`.
- Erreur 2 : `;` sans quotes est le **séparateur de commandes** du shell. La ligne devient `cat -d` puis la commande `-f 3 aurion.csv`. Vérifié : `-f: command not found`. Il faut `';'`.
```sh
cut -d ';' -f 3 aurion.csv
```

d. Nombre de lignes contenant `math` : `find -e 'math' maquette.html > wc -l maquette.html`
- Erreur 1 : `find` cherche des fichiers par leur nom ou type, pas un texte dans un fichier. Il faut `grep`.
- Erreur 2 : `>` redirige vers un fichier nommé `wc`, il faut un pipe `|`.
- Erreur 3 : `wc -l maquette.html` compterait toutes les lignes du fichier. Après un pipe, `wc -l` doit lire stdin, donc sans nom de fichier.
```sh
grep -c -w -e 'math' maquette.html      # -c : compte les lignes qui correspondent
```
(ou `grep -w -e 'math' maquette.html | wc -l`). `-w` : le mot `math` seul, pas `mathematiques`.

## Exercice 3 : Script shell (examen 2022-2023)

**1.** Script `existants.sh` :
```sh
#!/bin/sh
for f in "$@" ; do
    if [ -e "$f" ] ; then
        printf '%s\n' "$f"
    fi
done
```
- `"$@"` : chaque argument reste intact, même avec des espaces.
- `-e` : existe (fichier, répertoire...). `-f` pour les seuls fichiers réguliers.
- `printf '%s\n'` : affiche correctement un nom comme `-n`, qu'`echo` prendrait pour une option.

Test : `sh existants.sh 'a b' nope x d` affiche `a b`, `x`, `d` (avec `a b`, `x` existants et `d` un répertoire).

## Exercice 4 : Wrapper pour la commande service (rattrapage 2025-2026)

**1.** Fonction `is_a_command` :
```sh
is_a_command() {
    case "$1" in
        start|onestart|stop|restart|status) return 0 ;;
        *) return 1 ;;
    esac
}
```
En shell, « vrai » = statut 0. `case` compare l'argument aux motifs, `|` sépare les alternatives. La fonction s'utilise directement dans un `if`.

**2.** Script `my_service.sh` (fichier complet commenté) :
```sh
if [ $# -ne 2 ] ; then usage ; exit 1 ; fi
if is_a_command "$1" && is_a_command "$2" ; then
    echo "error: two commands provided" >&2 ; exit 2
fi
if ! is_a_command "$1" && ! is_a_command "$2" ; then
    echo "error: no command provided" >&2 ; exit 3
fi
if is_a_command "$1" ; then
    exec service "$2" "$1"
else
    exec service "$1" "$2"
fi
```
- `usage` écrit l'aide du sujet sur stderr.
- `exec` : le script est remplacé par `service`, son statut devient celui de `service`.
- `"$1"`, `"$2"` entre guillemets : arguments intacts.

Tests (avec un faux `service` qui affiche ses arguments) :
```
sh my_service.sh                ->  usage: ...                     (statut 1)
sh my_service.sh httpd status   ->  service httpd status            (statut 0)
sh my_service.sh status httpd   ->  service httpd status            (statut 0)
sh my_service.sh start stop     ->  error: two commands provided   (statut 2)
sh my_service.sh httpd maild    ->  error: no command provided     (statut 3)
```

**3.** Un seul argument (voir `my_service2.sh`), à placer avant le test `[ $# -ne 2 ]` :
```sh
if [ $# -eq 1 ] ; then
    if ! is_a_command "$1" ; then
        echo "error: '$1' is not a command" >&2
        exit 4
    fi
    while read -r name ; do
        if [ -z "$name" ] ; then continue ; fi
        service "$name" "$1" < /dev/null
    done
    exit 0
fi
```
- `while read -r name` lit stdin ligne par ligne jusqu'à la fin du flux (Ctrl-D au clavier). `-r` : un `\` reste un `\`.
- Pas de `exec` ici : on doit revenir dans la boucle après chaque `service`.
- `< /dev/null` : `service` ne doit pas lire la suite des noms sur notre stdin.
- Les lignes vides sont ignorées.

Test : `printf 'httpd\n\nmaild\nsshd\n' | sh my_service2.sh restart` appelle `service httpd restart`, `service maild restart`, `service sshd restart`.
