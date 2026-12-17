# TP1 : Les bases du Shell (corrigé)

Sujet : `../sujets/tp1-suj.pdf` (texte : `../sujets/tp1-suj.txt`). 17 exercices : faire au moins les exercices 1 à 13. Les exercices 14 et 15 sont des sujets d'examen, le 16 est plus difficile, le 17 est un complément.
Aucun script ici : ce sont des commandes à taper dans un terminal.

Comment s'en servir :
- Chaque section reprend un exercice du sujet, dans l'ordre, avec les mêmes numéros de questions.
- Essayez d'abord seul, puis comparez. Lisez surtout les explications : à l'examen, il faut savoir refaire, pas recopier.
- `sh$` est le prompt : il ne faut pas le taper. `<CTRL-X>` = Ctrl et X en même temps. `# ...` est un commentaire.
- Les fichiers de `/pub/FISE_OSSE11/shell` sont copiés dans `../fichiers/shell` (dossier local, non versionné). Hors salle de TP, remplacez le chemin `/pub/FISE_OSSE11/shell` par celui de ce dossier.
- Les sorties indiquées ont été obtenues sous Ubuntu (bash), sauf mention contraire.

Rappels utiles pendant tout le TP :

| Action | Comment |
|---|---|
| Compléter un nom | `Tab` (1 fois). En cas de conflit, `Tab Tab` affiche les possibilités |
| Rappeler une commande | `↑` / `↓` (historique) |
| Modifier la commande | `←` / `→` |
| Arrêter le programme en avant-plan | `<CTRL-C>` |
| Mettre en pause le programme en avant-plan | `<CTRL-Z>` |
| Fin de saisie (fin du flux stdin) | `<CTRL-D>` (sur un prompt vide, ferme le shell) |

Chemins :
- `/a/b` est **absolu** : on part de la racine `/`.
- `a/b` est **relatif** : on part du répertoire courant.
- `.` = le répertoire courant, `..` = le parent, `~` = le HOME.

Le fichier `select.dat`, utilisé aux exercices 8 et 16 (colonnes séparées par **une tabulation** : nom, date, destination) :
```
Joe	10/12/1990	Strasbourg
Alice	05/03/1998	Nantes
Bob	01/08/2001	Amsterdam
Charles	24/03/1999	Berlin
Paul	11/09/2010	Paris
Alice	03/01/2013	Nice
```

---

## Exercice 1 : cd, pwd, HOME, xterm, exit

**1. Créer et aller dans `~/sys/tp1`.**
```sh
mkdir -pv ~/sys/tp1
cd ~/sys/tp1
```
- `mkdir -p` crée aussi les répertoires parents manquants (`~/sys`), et ne fait pas d'erreur si le répertoire existe déjà.
- `-v` (verbose) affiche chaque répertoire créé.
- `cd` change le répertoire courant (CWD, *Current Working Directory*).

**2. Afficher le répertoire courant.**
```sh
pwd            # Print Working Directory, affiche par ex. /home/eleve/sys/tp1
```

**3. Aller dans le HOME.** Trois formes équivalentes :
```sh
cd             # sans argument : va dans le HOME
cd ~           # ~ est remplacé par le HOME par le shell
cd $HOME       # la variable d'environnement HOME
```

**4. Afficher le répertoire courant.**
```sh
pwd            # affiche le HOME, par ex. /home/eleve
```

**5. Retourner dans `~/sys/tp1`.**
```sh
cd -           # - = le répertoire précédent ; cd - affiche aussi le chemin
```

**6. `ls` dans le HOME, de quatre manières, sans changer de répertoire courant.**
```sh
( cd ; ls )             # cd sans argument = HOME
( cd ~ ; ls )           # ~ = HOME
( cd $HOME ; ls )       # variable HOME
( cd ../.. ; ls )       # relatif : marche seulement depuis ~/sys/tp1
```
- Les **parenthèses** lancent les commandes dans un **sous-shell** (un autre processus). Le `cd` ne change que le répertoire de ce sous-shell. Le terminal reste où il était.
- Avec `{ cd ; ls ; }` (accolades), les commandes tournent dans le shell courant : le terminal changerait de répertoire.
- Le plus simple, sans aucun `cd` : `ls ~`.

**7. Ouvrir un nouveau terminal en tâche de fond.**
```sh
xterm &        # & : lance xterm en arrière-plan, le shell rend la main tout de suite
```

**8. Vérifier que les deux terminaux ont le même répertoire courant.**
```sh
pwd            # dans chaque terminal : ~/sys/tp1 dans les deux
```
Le nouveau xterm est un processus **fils** du premier shell. Un fils hérite du répertoire courant de son père.

**9. Fermer le deuxième terminal sans la souris.**
```sh
exit           # dans le deuxième terminal : termine le shell, donc la fenêtre se ferme
```

**10. Rouvrir un deuxième terminal.**
```sh
xterm          # cette fois sans &
```

**11. Que se passe-t-il dans le premier terminal sans le `&` ?**
xterm est lancé en **avant-plan**. Le premier shell attend qu'il se termine. On ne peut plus taper de commande dans le premier terminal tant que le deuxième est ouvert.

**12. Fermer le deuxième terminal avec un raccourci clavier.**
Taper `<CTRL-D>` dans le deuxième terminal, sur une ligne vide.
`<CTRL-D>` signale la **fin du flux d'entrée** (stdin). Le shell n'a plus rien à lire : il se termine, comme avec `exit`. Le premier terminal retrouve alors son prompt.

---

## Exercice 2 : cp, mv, mkdir, ls

**1. Aller dans le HOME.**
```sh
cd
```

**2. Copier `fich.dat` dans `/tmp` sous le nom `f1`.**
```sh
cp -v /pub/FISE_OSSE11/shell/fich.dat /tmp/f1
```
- `cp SOURCE DEST` : `/tmp/f1` n'existe pas, c'est donc le **nouveau nom** de la copie.
- `-v` affiche ce qui est copié.

**3. Taille en octets de `/tmp/f1`.**
```sh
ls -l /tmp/f1      # -rw-r--r-- 1 eleve eleve 353 ... /tmp/f1
```
- `ls -l` : format long. La 5e colonne est la taille en octets : **353 octets**.
- `cat /tmp/f1` montre le contenu, pas la taille. On ne peut pas compter à l'œil.

**4. Créer `/tmp/d1/d2` puis y déplacer `f1` sous le nom `f1-de-d2`.**
```sh
mkdir -pv /tmp/d1/d2
mv -v /tmp/f1 /tmp/d1/d2/f1-de-d2
```
- `-p` crée `d1` puis `d2` en une commande.
- `mv` déplace **et** renomme en une seule opération.

**5. Copier l'arborescence `/tmp/d1/d2` dans le HOME sous le nom `sys/tp1/exo2`.**
```sh
mkdir -pv sys/tp1
cp -rv /tmp/d1/d2 sys/tp1/exo2
```
- `sys/tp1` est un chemin **relatif** : on est dans le HOME, donc il désigne `~/sys/tp1`.
- **Pourquoi `-r` ?** `d2` est un répertoire. Sans `-r` (récursif), `cp` refuse : `cp: -r not specified; omitting directory '/tmp/d1/d2'`. Avec `-r`, il copie le répertoire et tout son contenu.
- `exo2` n'existe pas : la copie de `d2` s'appelle donc `exo2`.

**6. Déplacer l'arborescence `/tmp/d1` dans `sys/tp1/exo2`.**
```sh
mv -v /tmp/d1 sys/tp1/exo2
```
Ici `exo2` **existe** et c'est un répertoire : `d1` est mis **dedans** (`exo2/d1`), il n'est pas renommé.

Règle de `cp` et `mv` :
- destination = répertoire existant : la source va **dedans** ;
- sinon : la destination est le **nouveau nom**.

**7. Vérifier que `exo2` contient `f1-de-d2` et `d1`.**
```sh
ls -l sys/tp1/exo2
# drwxr-xr-x 3 eleve eleve 4096 ... d1
# -rw-r--r-- 1 eleve eleve  353 ... f1-de-d2
```
Le `d` en tête de ligne indique un répertoire, le `-` un fichier régulier.

**8. Vérifier en une commande que les deux `f1-de-d2` ont la même taille.**
```sh
ls -l sys/tp1/exo2{,/d1/d2}/f1-de-d2
```
- Le shell remplace `a{x,y}b` par `axb ayb` (expansion des accolades de bash). Ici le premier choix est vide, le second `/d1/d2` : on obtient `sys/tp1/exo2/f1-de-d2 sys/tp1/exo2/d1/d2/f1-de-d2`.
- `ls` accepte plusieurs arguments. Les deux lignes affichent 353.

---

## Exercice 3 : cat, echo, sortie redirigée vers un fichier

But : un fichier `a` contenant 1000 fois la lettre `A`.

**1. Aller dans `/tmp`.**
```sh
cd /tmp
```

**2. Créer `a` contenant un seul `A`.**
```sh
echo -n 'A' > a
cat a          # A (le prompt s'affiche juste après, sur la même ligne)
ls -l a        # taille : 1
```
- `> a` : la sortie standard (stdout) d'`echo` va dans le fichier `a`. Le fichier est créé, ou **vidé** s'il existe.
- **Pourquoi `-n` ?** Sans `-n`, `echo` ajoute un saut de ligne : le fichier ferait 2 octets (`A` + `\n`). Après les copies, on aurait 1000 lignes de `A`, et 2000 octets, au lieu de 1000 `A` collés.

**3. Mettre dans `a` 10 fois son contenu, via le fichier intermédiaire `/tmp/1`.**
```sh
cat a a a a a a a a a a > /tmp/1 ; mv /tmp/1 a
```
- `cat` **concatène** ses arguments dans l'ordre et écrit le tout sur stdout. 10 fois `a` = 10 octets.
- `mv` remplace l'ancien `a` par le nouveau.

**4. Répéter la commande.**
Flèche `↑` pour la rappeler, puis `<ENTER>`. `a` contient maintenant 10 × 10 = 100 `A`.

**5. Vérifier.**
```sh
cat a          # 100 fois A
ls -l a        # taille : 100
```

**6. Avoir 1000 `A` dans `/tmp/1`.**
```sh
cat a a a a a a a a a a > /tmp/1     # 10 × 100 = 1000 octets
ls -l /tmp/1                         # taille : 1000
```

**Pourquoi un fichier intermédiaire ?** Avec `cat a a a a a a a a a a > a`, le fichier `a` devient **vide** (0 octet).
Le shell traite les redirections **avant** de lancer la commande. `> a` ouvre `a` en écriture et le tronque à 0 octet. Ensuite seulement, `cat` lit `a`... qui est déjà vide. Aucun message d'erreur (testé).
(Avec `>> a`, le fichier n'est pas vidé, et GNU `cat` refuse : `cat: a: input file is output file`.)

---

## Exercice 4 : variable d'environnement $HOME

**1. Depuis `/tmp`, créer `~/sys/exo4`.**
```sh
cd /tmp
mkdir -pv ~/sys/exo4
```
`~` désigne le HOME même si on est dans `/tmp`.

**2. Ouvrir un second terminal dont le HOME est `exo4`.**
```sh
HOME=~/sys/exo4 xterm &
```
- `VAR=valeur cmd` : la variable est modifiée **seulement pour cette commande** (et ses fils). Le HOME du premier shell ne change pas.
- Le `~` de la valeur est remplacé par le **vrai** HOME, car le shell le traite avant de lancer la commande.

**3. Dans le second terminal, aller dans le HOME et vérifier.**
```sh
cd             # va dans .../sys/exo4
pwd            # /home/eleve/sys/exo4
echo ~ $HOME   # /home/eleve/sys/exo4 /home/eleve/sys/exo4
```
`cd` sans argument, `~` et `$HOME` lisent tous la variable `HOME`.

**4. Toujours dans le second terminal : aller dans `/tmp` et créer `f1` vide dans le vrai HOME.**
```sh
cd /tmp
touch ~/../../f1
```
- Ici `~` vaut `/home/eleve/sys/exo4`. Deux fois `..` remonte à `/home/eleve`, le vrai HOME.
- `touch` crée un fichier vide s'il n'existe pas (sinon il met à jour sa date).

**5. Dans le premier terminal : aller dans `/tmp`, vérifier `f1`, le supprimer.**
```sh
cd /tmp
ls -l ~/f1     # existe, taille 0
rm -v ~/f1     # removed '/home/eleve/f1'
```
Dans le premier terminal, `HOME` n'a pas changé : `~/f1` est bien `/home/eleve/f1`.

**6. Fermer le second terminal sans la souris.**
`exit` ou `<CTRL-D>` dans le second terminal.

À retenir : `HOME` n'est qu'une **variable d'environnement**. La changer change ce que désignent `cd` et `~`, pas le vrai répertoire personnel de l'utilisateur.

---

## Exercice 5 : variable d'environnement $PATH

**1. Créer `~/bin` et y copier `ls` et `cat` sous les noms `myls` et `mycat`.**
```sh
mkdir -pv ~/bin
cp -v /bin/ls ~/bin/myls
cp -v /bin/cat ~/bin/mycat
```
`ls` et `cat` sont des fichiers exécutables comme les autres : on peut les copier.

**2. Lancer `myls`, `mycat`, `~/bin/myls` et `~/bin/mycat`.**
```sh
myls                   # bash: myls: command not found
mycat                  # bash: mycat: command not found
~/bin/myls             # marche : liste le répertoire courant
~/bin/mycat            # marche : recopie chaque ligne tapée ; <CTRL-D> sur une ligne vide pour finir
```
- Un nom de commande **sans `/`** est cherché dans les répertoires de `PATH`. `~/bin` n'y est pas : erreur.
- Un nom **avec un `/`** est un chemin : il est lancé directement, sans passer par `PATH`.
- `mycat` sans argument lit stdin, donc le clavier.
- Remarque : sur beaucoup de systèmes, `~/.profile` ajoute `~/bin` au `PATH` **s'il existe à l'ouverture de la session**. Après une reconnexion, `myls` marcherait donc directement. Ce n'est pas le cas ici : le répertoire vient d'être créé.

**3. Ajouter `~/bin` au `PATH`.**
```sh
export PATH="$PATH:$HOME/bin"
echo $PATH             # /usr/local/bin:/usr/bin:/bin:...:/home/eleve/bin
```
- `PATH` est une liste de répertoires séparés par `:`, parcourus dans l'ordre. Le premier exécutable trouvé est lancé.
- `"$PATH:..."` garde l'ancien contenu et ajoute le nouveau répertoire **à la fin**.
- `export` marque la variable pour qu'elle soit transmise aux processus fils.
- **Correction du sujet.** Le sujet écrit `"$PATH:~/bin"`. Entre guillemets doubles, `~` n'est **pas** remplacé : `PATH` contient littéralement `~/bin`. bash s'en accommode, mais pas les autres programmes (testé : `sh -c myls` et `env myls` échouent). Avec `$HOME`, qui est remplacé entre `"..."`, le chemin est correct partout.

**4. Relancer `myls` et `mycat`.**
```sh
myls                   # marche
mycat /etc/hostname    # marche
```

**5. Nouveau terminal lancé depuis ce shell : `myls` et `mycat` marchent-ils ? Pourquoi ?**
```sh
/usr/bin/xterm &
```
**Oui.** xterm est un fils du shell où on a fait `export`. Il reçoit une copie de l'environnement, donc le nouveau `PATH`, et la transmet au shell qu'il lance.

**6. xterm ouvert depuis le bureau avec `<ALT-F2>` : `myls` et `mycat` marchent-ils ? Pourquoi ?**
**Non.** Ce xterm est lancé par l'environnement graphique, pas par notre shell. Il hérite de l'environnement du bureau, qui n'a pas été modifié.
Un `export` ne vaut que pour le shell courant et ses descendants. Pour un changement permanent, il faut écrire la ligne `export PATH=...` dans `~/.bashrc` (ou `~/.profile`), lu au démarrage de chaque shell.

---

## Exercice 6 : less, cat, echo, calcul, sous-shell

**1. Aller dans le HOME.**
```sh
cd
```

**2. Afficher `expr-arith.dat`.**
```sh
cat /pub/FISE_OSSE11/shell/expr-arith.dat     # ((1+1)*3+4)*10
less /pub/FISE_OSSE11/shell/expr-arith.dat    # pageur : espace = page suivante, q = quitter
```

**3. Calculer cette expression.**
```sh
echo $(( $(cat /pub/FISE_OSSE11/shell/expr-arith.dat) ))    # 100
```
Lecture de l'intérieur vers l'extérieur :
1. `$(cat fichier)` est remplacé par ce que `cat` écrit, ici `((1+1)*3+4)*10`. C'est la **substitution de commande** : elle s'exécute dans un sous-shell.
2. `$(( ... ))` calcule l'expression arithmétique (entiers seulement) : `100`.
3. `echo` affiche le résultat.

**4. Créer `/tmp/expr1` = l'expression multipliée par elle-même, avec `echo`.**
```sh
echo "( $(cat /pub/FISE_OSSE11/shell/expr-arith.dat) ) * ( $(cat /pub/FISE_OSSE11/shell/expr-arith.dat) )" > /tmp/expr1
cat /tmp/expr1     # ( ((1+1)*3+4)*10 ) * ( ((1+1)*3+4)*10 )
```
- Les parenthèses autour de chaque copie gardent la bonne priorité des opérations.
- Les guillemets doubles sont indispensables. Sans eux, le shell interpréterait `(` et `)` comme des parenthèses de sous-shell (erreur de syntaxe), et `*` serait remplacé par les noms des fichiers du répertoire courant.
- `$( )` reste remplacé entre guillemets doubles.

**5. Calculer l'expression de `/tmp/expr1`.**
```sh
echo $(( $(cat /tmp/expr1) ))      # 10000
```

**6. Créer `/tmp/expr2` = l'expression multipliée 3 fois par elle-même, avec `echo` et une variable.**
```sh
x="($(cat /pub/FISE_OSSE11/shell/expr-arith.dat))"
echo $x \* $x \* $x > /tmp/expr2
cat /tmp/expr2     # (((1+1)*3+4)*10) * (((1+1)*3+4)*10) * (((1+1)*3+4)*10)
```
- `x=...` : **pas d'espace** autour du `=`.
- La variable évite de relire le fichier 3 fois.
- Le `\*` empêche le remplacement de `*` par les noms de fichiers. Variante : `echo "$x * $x * $x" > /tmp/expr2`.

**7. Calculer l'expression de `/tmp/expr2`.**
```sh
echo $(( $(cat /tmp/expr2) ))      # 1000000
```

**8. Créer `/tmp/expr3` = somme de expr1 et expr2, avec `cat`.**
```sh
cat - /tmp/expr1 - /tmp/expr2 - > /tmp/expr3
(<ENTER>
<CTRL-D>)+(<ENTER>
<CTRL-D>)<ENTER>
<CTRL-D>
```
- `cat` concatène ses arguments dans l'ordre. L'argument `-` veut dire « lire stdin », ici le clavier.
- Chaque `<CTRL-D>` termine **une** lecture du clavier : `cat` passe alors à l'argument suivant.
- On tape `(`, puis `cat` recopie expr1, puis on tape `)+(`, puis expr2, puis `)`.
- Résultat dans `/tmp/expr3` :
```
(
( ((1+1)*3+4)*10 ) * ( ((1+1)*3+4)*10 )
)+(
(((1+1)*3+4)*10) * (((1+1)*3+4)*10) * (((1+1)*3+4)*10)
)
```

**9. Calculer l'expression de `/tmp/expr3`.**
```sh
echo $(( $(cat /tmp/expr3) ))      # 1010000 (= 10000 + 1000000)
```
Les sauts de ligne ne gênent pas : `$(( ))` les traite comme des espaces.

**10. Supprimer les fichiers `expr*` de `/tmp`.**
```sh
rm -v /tmp/expr*
```
`expr*` est remplacé par le shell par tous les noms de `/tmp` qui commencent par `expr` : `/tmp/expr1 /tmp/expr2 /tmp/expr3`.

---

## Exercice 7 : fg, bg, processus en avant-plan et en arrière-plan

| Commande / touche | Effet |
|---|---|
| `cmd &` | lance `cmd` en arrière-plan : le shell rend la main tout de suite |
| `<CTRL-C>` | demande au processus **en avant-plan** de se terminer (signal SIGINT) |
| `<CTRL-Z>` | met **en pause** le processus en avant-plan (signal SIGTSTP) ; le shell reprend la main |
| `fg` | ramène en avant-plan le dernier processus en arrière-plan (et le relance s'il était en pause) |
| `bg` | relance **en arrière-plan** le dernier processus mis en pause |
| `jobs` | liste les processus lancés depuis ce shell |

**1. atril en avant-plan, puis `<CTRL-C>`.**
```sh
atril /pub/FISE_OSSE11/Supports/sys-poly.pdf     # puis <CTRL-C> : atril se ferme
```

**2. `<CTRL-C>` à nouveau.** Rien ne se passe : le programme en avant-plan est maintenant bash, qui ignore cette demande.

**3. atril en arrière-plan, puis `<CTRL-C>`.**
```sh
atril /pub/FISE_OSSE11/Supports/sys-poly.pdf &   # le shell affiche [1] 12345 (numéro de job, PID)
```
atril ne se ferme pas : il n'est pas en avant-plan, il ne reçoit pas la demande. On peut taper `ls` pendant ce temps.

**4. Ramener atril en avant-plan.**
```sh
fg
```
atril est en avant-plan : le prompt ne revient plus, et `<CTRL-C>` le fermerait.

**5. Taper `ls` puis `<ENTER>`, puis quitter atril par son menu. Que se passe-t-il ?**
- Pendant qu'atril est en avant-plan, bash ne lit pas le clavier. `ls` s'affiche à l'écran (écho du terminal), mais n'est pas exécuté.
- Le terminal **garde en mémoire** les caractères tapés.
- Quand atril se termine, bash reprend la main, lit `ls` + `<ENTER>` dans ce tampon et exécute `ls`. Le résultat apparaît juste après le prompt.

**6. Lancer xterm en avant-plan.**
```sh
xterm
```

**7. Pourquoi ce n'est pas une bonne idée, et comment le passer en arrière-plan ?**
Le premier terminal est bloqué tant que le nouveau est ouvert (comme à l'exercice 1, question 11).
```sh
<CTRL-Z>       # i. xterm est mis en pause ; sa fenêtre ne répond plus ; bash affiche [1]+ Stopped xterm
bg             # ii. xterm repart, en arrière-plan ; les deux terminaux sont utilisables
```
`<CTRL-Z>` puis `bg` donne le même résultat qu'avoir lancé `xterm &` dès le départ.

---

## Exercice 8 : cut, head, tail, sed

Toutes ces commandes lisent le fichier donné, ou **stdin** s'il n'y en a pas, et écrivent sur **stdout**. On peut donc les enchaîner avec `|`.

**1. Afficher `select.dat`.**
```sh
cat /pub/FISE_OSSE11/shell/select.dat
```
`cat -A` montre les tabulations sous la forme `^I`.

### 2. Colonnes avec `cut`

**2a. 3e colonne.**
```sh
cut -f 3 /pub/FISE_OSSE11/shell/select.dat
# Strasbourg
# Nantes
# ...
```
`-f N` (*field*) garde le champ N. Le séparateur par défaut de `cut` est la tabulation.

**2b. Colonnes 1 et 3.**
```sh
cut -f 1,3 /pub/FISE_OSSE11/shell/select.dat
# Joe	Strasbourg
# Alice	Nantes
```

**2c. Et avec `3,1` ?**
```sh
cut -f 3,1 /pub/FISE_OSSE11/shell/select.dat
```
Exactement le **même** résultat que `1,3`. `cut` affiche toujours les champs dans l'ordre du fichier : on ne peut pas échanger des colonnes avec `cut` (il faudra `sed`, question 4l).

**2d. Les numéros de groupe (GID), 4e colonne de `/etc/passwd`.**
```sh
cut -d : -f 4 /etc/passwd
# 0
# 1
# 2
```
- Dans `/etc/passwd`, les champs sont séparés par `:` (`login:x:UID:GID:...`).
- `-d :` (*delimiter*) change le séparateur.
- Pour avoir chaque GID une seule fois, triés : `cut -d : -f 4 /etc/passwd | sort -n -u`.

### 3. Lignes avec `head`, `tail`, `grep`

**3a. Les 2 premières lignes.**
```sh
head -n 2 /pub/FISE_OSSE11/shell/select.dat
```

**3b. Les 3 dernières lignes.**
```sh
tail -n 3 /pub/FISE_OSSE11/shell/select.dat
```

**3c. Les lignes contenant Alice.**
```sh
grep -e 'Alice' /pub/FISE_OSSE11/shell/select.dat
# Alice	05/03/1998	Nantes
# Alice	03/01/2013	Nice
```
`-e MOTIF` donne le motif à chercher (on peut en mettre plusieurs : `-e a -e b` = a **ou** b).

Options de `grep` à connaître :
- `-v` : lignes qui ne contiennent **pas** le motif.
- `-w` : le motif doit être un mot entier.
- `-c` : compte les lignes trouvées.
- `-l` : affiche seulement les noms des fichiers qui contiennent le motif.
- `-n` : numéros de ligne. `-H` : nom du fichier devant chaque ligne.
- `-q` : silencieux, seul le statut de retour compte (0 = trouvé).
- `-i` : ignore majuscules et minuscules.

### 4. Manipulations avec `sed`

Forme générale : `sed -e 'ADRESSE ACTION' fichier`. `sed` lit ligne par ligne, applique l'action aux lignes sélectionnées par l'adresse, et affiche chaque ligne (sauf avec `-n`).

**4a. Les 3 premières lignes.**
```sh
sed -e '4,$d' /pub/FISE_OSSE11/shell/select.dat
```
`d` (*delete*) supprime les lignes 4 à `$` (la dernière). Il reste les 3 premières.

**4b. Sans les 3 premières lignes.**
```sh
sed -e '1,3d' /pub/FISE_OSSE11/shell/select.dat
```

**4c. Sans les 2 dernières lignes.**
```sh
nb=$(wc -l < /pub/FISE_OSSE11/shell/select.dat)          # 6
sed -e "$((nb-1)),\$d" /pub/FISE_OSSE11/shell/select.dat
# sed reçoit '5,$d' : supprime les lignes 5 et 6
```
- Guillemets **doubles** : le shell doit remplacer `$((nb-1))` par `5`.
- `\$` : le `$` est protégé, le shell le laisse tel quel pour `sed`.

**4d. Et sans le `\` devant `$` ?**
```sh
sed -e "$((nb-1)),$d" /pub/FISE_OSSE11/shell/select.dat
# sed: -e expression #1, char 2: unexpected `,'
```
Entre guillemets doubles, le shell prend `$d` pour la variable `d`. Elle n'existe pas, donc elle vaut la chaîne vide. `sed` reçoit `5,` : adresse incomplète et plus d'action, d'où l'erreur. Le `\$` empêche ce remplacement.

**4e. Lignes ne contenant pas Alice.**
```sh
sed -e '/Alice/d' /pub/FISE_OSSE11/shell/select.dat
```
`/Alice/` est une adresse : les lignes qui contiennent `Alice`. `d` les supprime.

**4f. Lignes contenant Alice.**
```sh
sed -e '/Alice/!d' /pub/FISE_OSSE11/shell/select.dat
sed -n -e '/Alice/p' /pub/FISE_OSSE11/shell/select.dat     # équivalent
```
- `!` inverse la sélection : on supprime les lignes **sans** Alice.
- `-n` : `sed` n'affiche plus rien par défaut ; `p` (*print*) affiche les lignes sélectionnées.

**4g. Remplacer Alice par Anne.**
```sh
sed -e 's/Alice/Anne/g' /pub/FISE_OSSE11/shell/select.dat
```
- `s/motif1/motif2/options` (*substitute*) remplace `motif1` par `motif2`.
- Sans option, seule la **première** occurrence de chaque ligne est remplacée. `g` (*global*) les remplace toutes.

**4h. Remplacer la date 01/08/2001 par 03/08/2001.**
```sh
sed -e 's,01/08/2001,03/08/2001,' /pub/FISE_OSSE11/shell/select.dat
```
Les motifs contiennent `/`. On prend un autre séparateur, ici `,`. N'importe quel caractère convient (`/`, `,`, `|` sont les plus courants).

**4i. 1re colonne.**
```sh
sed -e 's/\t.*//' /pub/FISE_OSSE11/shell/select.dat
# Joe
# Alice
```
- `\t` = tabulation, `.` = n'importe quel caractère, `*` = le motif précédent 0 fois ou plus. `.*` = n'importe quelle suite de caractères.
- On remplace « de la 1re tabulation à la fin de la ligne » par rien.
- `sed` prend la correspondance qui commence le plus tôt possible et qui est la plus longue : c'est bien la 1re tabulation, et `.*` va jusqu'à la fin.

**4j. 3e colonne.**
```sh
sed -e 's/[^\t]*\t[^\t]*\t\([^\t]*\)/\1/' \
    /pub/FISE_OSSE11/shell/select.dat
```
- `[^\t]` = tout caractère sauf la tabulation. `[^\t]*` = le contenu d'une colonne.
- `\( ... \)` mémorise ce qui correspond ; `\1` le réutilise dans le remplacement (`\2` pour le 2e groupe, etc.).
- Le motif décrit « colonne 1, tab, colonne 2, tab, (colonne 3) », remplacé par la colonne 3 seule.
- Le `\` en fin de ligne permet de continuer la commande sur la ligne suivante.

**4k. Colonnes 1 et 3.**
```sh
sed -e 's/\([^\t]*\)\t[^\t]*\t\([^\t]*\)/\1\t\2/' \
    /pub/FISE_OSSE11/shell/select.dat
```

**4l. Échanger les colonnes 1 et 3.**
```sh
sed -e 's/\([^\t]*\)\t[^\t]*\t\([^\t]*\)/\2\t\1/' \
    /pub/FISE_OSSE11/shell/select.dat
# Strasbourg	Joe
# Nantes	Alice
```
Comme en 4k, mais on écrit `\2` avant `\1`. La colonne 2 (date) disparaît, comme dans l'exemple du sujet.

**4m.** Lecture conseillée : https://www.grymoire.com/Unix/Sed.html

### 5. À vous de jouer

**5a. 1re ligne contenant Alice, avec `grep` et `head`.**
```sh
grep -e 'Alice' /pub/FISE_OSSE11/shell/select.dat | head -n 1
# Alice	05/03/1998	Nantes
```

**5b. Même chose avec `sed` (et éventuellement `head`).**
```sh
sed -n -e '/Alice/{p;q}' /pub/FISE_OSSE11/shell/select.dat
sed -e '/Alice/!d' -e 'q' /pub/FISE_OSSE11/shell/select.dat     # sans accolades
sed -e '/Alice/!d' /pub/FISE_OSSE11/shell/select.dat | head -n 1   # avec head
```
- 1re forme : sur la 1re ligne avec Alice, on affiche (`p`) puis on quitte (`q`). Les accolades groupent les deux actions sous la même adresse.
- 2e forme : les lignes sans Alice sont supprimées (et `d` passe directement à la ligne suivante). La 1re ligne qui atteint `q` est donc la 1re avec Alice : `q` l'affiche puis arrête `sed`.

**5c. Destination de la 1re ligne avec Alice, avec `grep`, `head` et `cut`.**
```sh
grep -e 'Alice' /pub/FISE_OSSE11/shell/select.dat | head -n 1 | cut -f 3
# Nantes
```

**5d. Même chose avec `sed` et `head`.**
```sh
sed -n -e '/Alice/s/.*\t//p' /pub/FISE_OSSE11/shell/select.dat | head -n 1
# Nantes
```
- Sur les lignes avec Alice, `s/.*\t//` supprime tout jusqu'à la **dernière** tabulation (`.*` est le plus long possible). Il reste la destination.
- `p` affiche le résultat, `-n` cache le reste, `head` garde la 1re.
- Équivalent : `sed -e '/Alice/!d' -e 's/.*\t//' fichier | head -n 1`.

**5e. Destination de la dernière ligne avec Alice.**
```sh
grep -e 'Alice' /pub/FISE_OSSE11/shell/select.dat | tail -n 1 | cut -f 3
# Nice
```
On remplace `head` par `tail`. Avec `sed` : `sed -n -e '/Alice/s/.*\t//p' fichier | tail -n 1`.

---

## Exercice 9 : wc, stat

But : mettre dans la variable `sz` la taille du fichier `gen-projet.sh`.

**1a. Taille en octets avec `wc -c`.**
```sh
wc -c /pub/FISE_OSSE11/shell/gen-projet.sh
# 3464 /pub/FISE_OSSE11/shell/gen-projet.sh
```
- `wc` (*word count*) compte. `-c` : les octets, `-l` : les lignes, `-w` : les mots.
- Avec un nom de fichier en argument, `wc` affiche aussi ce nom.

**1b. Uniquement la taille.**
```sh
wc -c < /pub/FISE_OSSE11/shell/gen-projet.sh
# 3464
```
Avec `<`, c'est le **shell** qui ouvre le fichier et le branche sur l'entrée standard (stdin) de `wc`. `wc` lit stdin sans connaître le nom du fichier : il n'affiche que le nombre.

**1c. Définir `sz`.**
```sh
sz=$(wc -c < /pub/FISE_OSSE11/shell/gen-projet.sh)
echo "sz = $sz"        # sz = 3464
```
- `$(cmd)` est remplacé par ce que `cmd` écrit sur stdout.
- Pas d'espace autour du `=`.
- Inconvénient : `wc` lit **tout** le fichier pour compter. Sur un gros fichier, c'est très lent.

**2a. Avec `stat`.**
```sh
sz=$(stat -c '%s' /pub/FISE_OSSE11/shell/gen-projet.sh)
echo "sz = $sz"        # sz = 3464
```
- `stat` lit les **méta-données** du fichier (taille, propriétaire, droits, dates...) sans lire son contenu. C'est instantané, quelle que soit la taille.
- `-c FORMAT` choisit ce qu'on affiche. `%s` = taille en octets.
- Sur BSD/Mac, la syntaxe est différente : `stat -f '%z' fichier`.

**2b. Taille réellement occupée sur le disque.**
```sh
man stat               # /size puis n... : on trouve %b et %B
echo $(( $(stat -c '%b * %B' /pub/FISE_OSSE11/shell/gen-projet.sh) ))
# 4096
```
- `%b` = nombre de blocs alloués, `%B` = taille en octets d'un de ces blocs (en général 512).
- `stat` écrit le texte `8 * 512`. `$(( ))` le calcule : 4096 octets.
- Le fichier fait 3464 octets mais occupe 4096 octets : le disque alloue la place par blocs entiers, le dernier bloc n'est pas plein.
- `%S` ne marche pas ici : il concerne les systèmes de fichiers (`stat -f`), pas les fichiers.
- Le résultat dépend du système de fichiers. 4096 est le cas courant (ext4).

Formats utiles de `stat -c` : `%s` taille, `%U` propriétaire, `%G` groupe, `%a` droits en octal, `%A` droits en `rwx`, `%F` type, `%n` nom.

---

## Exercice 10 : sort, uniq, wc

**1. Afficher `unsort.dat`.**
```sh
cat /pub/FISE_OSSE11/shell/unsort.dat     # 12 lignes, par ex. "zzz 01 il fait beau"
less /pub/FISE_OSSE11/shell/unsort.dat    # q pour quitter
```

**2. Trier dans `/tmp/1`.**
```sh
sort /pub/FISE_OSSE11/shell/unsort.dat > /tmp/1
```
`sort` trie les lignes par ordre alphabétique et écrit le résultat sur stdout. `>` l'envoie dans `/tmp/1`.

**3. Même nombre de lignes ? Différence entre les deux syntaxes.**
```sh
wc -l /pub/FISE_OSSE11/shell/unsort.dat   # 12 /pub/FISE_OSSE11/shell/unsort.dat
wc -l < /tmp/1                            # 12
```
- Avec un **argument**, c'est `wc` qui ouvre le fichier : il connaît son nom et l'affiche.
- Avec `<`, c'est le **shell** qui ouvre le fichier et le branche sur stdin. `wc` ne voit qu'un flux sans nom : il n'affiche que le nombre. C'est la forme à utiliser dans `n=$(wc -l < f)`.

**4. `/tmp/2` = `/tmp/1` sans les lignes semblables.**
```sh
uniq /tmp/1 > /tmp/2
cat /tmp/2        # 8 lignes
```
`uniq` ne supprime que les doublons **consécutifs**. Il faut donc trier avant : c'est pour cela qu'on part de `/tmp/1`.

**5. Le même résultat en une seule commande.**
```sh
man sort          # /unique puis n
sort -u /pub/FISE_OSSE11/shell/unsort.dat
```
`-u` (*unique*) : trie et ne garde qu'un exemplaire de chaque ligne. Le résultat est identique à `/tmp/2` (vérifié avec `diff`).

**6. Nombre de lignes enlevées, avec des variables.**
```sh
n1=$(wc -l < /tmp/1)
n2=$(wc -l < /tmp/2)
echo $((n1 - n2))     # 4
```
Dans `$(( ))`, on peut écrire `n1` sans `$`.

**7. Même calcul, une seule commande, sans fichier intermédiaire.**
```sh
echo $(( $(sort /pub/FISE_OSSE11/shell/unsort.dat | wc -l) - $(sort -u /pub/FISE_OSSE11/shell/unsort.dat | wc -l) ))
# 4
```
- `|` (pipe) branche stdout de la commande de gauche sur stdin de celle de droite. Pas de fichier écrit.
- Plus court, le tri n'est pas nécessaire pour compter les lignes : `echo $(( $(wc -l < /pub/FISE_OSSE11/shell/unsort.dat) - $(sort -u /pub/FISE_OSSE11/shell/unsort.dat | wc -l) ))`.

---

## Exercice 11 : find

Syntaxe : `find REPERTOIRE FILTRES... ACTIONS...`. Sans action, `find` fait `-print` (affiche le chemin).
`find` parcourt **récursivement** toute l'arborescence sous le répertoire donné.

**1. Tout ce qui est dans le HOME.**
```sh
find $HOME -print          # chemins absolus : /home/eleve/...
( cd ; find . -print )     # chemins relatifs : ./...
```
Les parenthèses lancent un sous-shell : le `cd` ne change pas le répertoire du terminal. Les chemins relatifs sont plus courts et réutilisables ailleurs (voir exercice 12, question 5).

**2. Les fichiers réguliers du répertoire courant.**
```sh
find . -type f -print
```
`-type f` : fichier régulier. `-type d` : répertoire. `-type l` : lien symbolique.

**3. Les répertoires.**
```sh
find . -type d -print
```

**4. Fichiers de plus de 10 ko.**
```sh
find . -type f -size +10k -print
```
`-size +N` : plus que N ; `-size -N` : moins que N ; `-size N` : exactement N. Unités : `c` = octets, `k` = kio, `M` = Mio.

**5. Fichiers de moins de 100 octets.**
```sh
find . -type f -size -100c -print
```
Utiliser `c` pour un seuil en octets. Piège : avec `k` ou `M`, la taille est arrondie **au-dessus** dans l'unité ; `-size -1k` ne trouve donc que les fichiers vides.

**6. Fichiers dont le nom finit par `.c` ou `.h`.**
```sh
find . -type f -name '*.[hc]' -print
```
- `-name` compare le **nom de base** (sans les répertoires) à un motif du shell : `*` = n'importe quelle suite, `[hc]` = `h` ou `c`.
- `-iname` fait la même chose sans tenir compte de la casse.

**7. Pourquoi les `'` autour de `*.[hc]` ?**
Sans quotes, c'est le **shell** qui remplace `*.[hc]` par les noms des fichiers du **répertoire courant**, avant de lancer `find`.
- Aucun fichier ne correspond dans le répertoire courant : bash laisse le motif tel quel, et ça marche par chance.
- Un seul, par ex. `a.c` : `find` reçoit `-name a.c` et ne cherche que les fichiers nommés `a.c`. Résultat faux, sans erreur.
- Plusieurs, par ex. `a.c b.h` : `find` reçoit `-name a.c b.h` et répond `find: paths must precede expression: 'b.h'` (testé).

Avec les quotes, `find` reçoit le motif intact et l'applique lui-même à chaque fichier de l'arborescence.

**8. Les `.c` de `projet` qui appellent `strcmp`.**
```sh
find /pub/FISE_OSSE11/shell/projet -type f -name '*.c' \
     -exec grep -w -l -e strcmp {} \;
# /pub/FISE_OSSE11/shell/projet/src/util/table.c
# /pub/FISE_OSSE11/shell/projet/src/base/data-in.c
```
- `-exec CMD ... {} \;` lance `CMD` **une fois par fichier** trouvé, en remplaçant `{}` par son chemin.
- `\;` marque la fin de la commande. Le `\` empêche le shell de prendre `;` pour un séparateur de commandes.
- `grep -w` : `strcmp` en mot entier (pas `strcmpi`). `-l` : afficher seulement le nom du fichier.

**9. Afficher aussi les lignes et leurs numéros.**
```sh
find /pub/FISE_OSSE11/shell/projet -type f -name '*.c' \
     -exec grep -w -n -H -e strcmp {} \;
# .../projet/src/util/table.c:8:    return strcmp("bonjour",t[i].datat);
# .../projet/src/base/data-in.c:9:    if ( strcmp("bonjour",name) == 0 )
# .../projet/src/base/data-in.c:11:    if ( strcmp("hello",name) == 0 )
```
- On enlève `-l`, qui n'affichait que les noms.
- `-n` : numéro de ligne.
- `-H` : nom du fichier devant chaque ligne. Indispensable ici : `grep` est appelé avec **un seul** fichier à la fois, et dans ce cas il n'affiche pas le nom par défaut.

---

## Exercice 12 : applications de find

**1. Nombre de fichiers `.c` ou `.h` dans `projet`.**
```sh
find /pub/FISE_OSSE11/shell/projet -type f -name '*.[ch]' | wc -l
# 11
```
`find` écrit un chemin par ligne ; `wc -l` compte les lignes.

**2. Nombre total de lignes de ces fichiers.**
```sh
find /pub/FISE_OSSE11/shell/projet -type f -name '*.[ch]' -exec cat {} \; | wc -l
# 9099
```
Chaque `cat` écrit un fichier sur stdout. Toutes ces sorties passent dans le même pipe, et `wc -l` compte le total.

**3. Nombre de ces lignes contenant `atoi`.**
```sh
find /pub/FISE_OSSE11/shell/projet -type f -name '*.[ch]' -exec cat {} \; | grep -w -c atoi
# 2
```
`grep -c` compte les **lignes** qui contiennent le motif.

**4. Copie de travail dans `/tmp/projet`.**
```sh
rm -rfv /tmp/projet
cp -rv /pub/FISE_OSSE11/shell/projet /tmp/projet
```
`rm -r` : récursif, `-f` : pas d'erreur si ça n'existe pas.

**4a. Sauvegarder chaque `.c` et `.h` en `.c.orig` / `.h.orig`.**
```sh
find /tmp/projet -type f -name '*.[ch]' -exec cp {} {}.orig \;
```
GNU `find` remplace aussi `{}` quand il est collé à du texte : `{}.orig` devient `.../liste.c.orig`.

**4b. Autant de `.orig` que de `.c` et `.h` ?**
```sh
find /tmp/projet -type f -name '*.orig' | wc -l      # 11
find /tmp/projet -type f -name '*.[ch]' | wc -l      # 11
```
`*.[ch]` ne prend pas les `.orig` : le nom doit **finir** par `.c` ou `.h`.

**4c. Remplacer `dupont` par `Dupont` et `jean` par `Jean` dans tous les `.c` et `.h`.**
```sh
find /tmp/projet -type f -name '*.[ch]' \
     -exec sed -i -e 's/dupont/Dupont/g' -e 's/jean/Jean/g' {} \;
```
- `sed -i` (*in place*) modifie le fichier lui-même au lieu d'afficher le résultat.
- Deux `-e` = deux substitutions appliquées à chaque ligne.

**4d. Vérifier qu'aucun `.c` ou `.h` ne contient plus `jean` ni `dupont`.**
```sh
find /tmp/projet -type f -name '*.[ch]' -exec grep -w -l -e 'jean' -e 'dupont' {} \;
# (rien)
```
Attention : la commande du sujet n'a pas de `-name`. Elle cherche dans **tous** les fichiers, donc aussi dans les `.orig`, les `Makefile` et `bug.c.save`, qu'on n'a pas modifiés. Elle affiche ces 7 fichiers (testé). C'est normal. Pour vérifier seulement les `.c` et `.h`, on ajoute `-name '*.[ch]'` : rien ne doit s'afficher.

**4e. Restaurer depuis les `.orig` les `.c` et `.h` qui contiennent `Jean`.**
Étape 1, lister :
```sh
find /tmp/projet -type f -name '*.[ch]' -exec grep -q -w Jean {} \; -print
# /tmp/projet/src/util/bug.c
# /tmp/projet/src/include/data.h
```
Étape 2, remplacer `-print` par la copie :
```sh
find /tmp/projet -type f -name '*.[ch]' -exec grep -q -w Jean {} \; -exec cp {}.orig {} \;
```
- Les filtres et actions de `find` s'enchaînent comme un **ET**. Une action n'a lieu que si tout ce qui précède est vrai.
- Un `-exec` est vrai si la commande réussit (statut 0). `grep -q` réussit si le motif est trouvé : il sert de **filtre**.
- Le `-name '*.[ch]'` évite de traiter les `.orig` (sinon on chercherait des `.orig.orig`).

**4f. Plus aucun fichier avec `Jean`.**
```sh
find /tmp/projet -type f -exec grep -w -l -e 'Jean' {} \;
# (rien)
```

**4g. Les fichiers avec `Dupont`.**
```sh
find /tmp/projet -type f -exec grep -w -l -e 'Dupont' {} \;
# /tmp/projet/src/util/liste.c
# /tmp/projet/src/include/liste.h
```

**5. Recopier `projet` dans `/tmp/proj`, seulement les répertoires, les `.c` et les `.h`.**
```sh
( cd /pub/FISE_OSSE11/shell/projet ; find . -type d -exec mkdir -p /tmp/proj/{} \; )
( cd /pub/FISE_OSSE11/shell/projet ; find . -type f -name '*.[ch]' -exec cp {} /tmp/proj/{} \; )
```
- On se place **dans** `projet` pour que `find` donne des chemins relatifs (`./src/util`, `./src/main.c`...).
- `/tmp/proj/{}` devient alors `/tmp/proj/./src/util` : le même chemin, sous `/tmp/proj`.
- 1re commande : recrée tous les répertoires (`-p` : parents et pas d'erreur si existant). `.` donne `/tmp/proj` lui-même.
- 2e commande : copie chaque `.c` et `.h` au même endroit relatif. Les répertoires existent déjà grâce à la 1re.
- Les parenthèses (sous-shell) évitent de changer le répertoire du terminal.

---

## Exercice 13 : tar

| Option | Sens |
|---|---|
| `-c` | créer une archive |
| `-x` | extraire |
| `-t` | lister le contenu |
| `-f F` | nom du fichier archive (`-` = stdin ou stdout) |
| `-v` | verbeux |
| `-C dir` | se placer dans `dir` avant de travailler |
| `-z` / `-j` | compression gzip / bzip2 |

**1. Archive de `projet` dans `/tmp/projet.tar`.**
```sh
( cd $(dirname /pub/FISE_OSSE11/shell/projet) ; tar -cvf /tmp/projet.tar projet )
tar -C $(dirname /pub/FISE_OSSE11/shell/projet) -cvf /tmp/projet.tar projet     # équivalent
```
- `dirname chemin` donne le répertoire parent : `/pub/FISE_OSSE11/shell`.
- **Pourquoi se placer dans le parent ?** L'archive garde les chemins tels qu'on les donne. Avec `projet`, elle contient `projet/...` et pourra être extraite n'importe où. Avec le chemin complet, elle contiendrait `pub/FISE_OSSE11/shell/projet/...`.
- `-f` doit être suivi du nom de l'archive : dans `-cvf`, le `f` est en dernier.

**2. Lister les fichiers de l'archive.**
```sh
tar -tf /tmp/projet.tar        # projet/  projet/README  projet/doc/ ...
tar -tvf /tmp/projet.tar       # avec droits, propriétaire, taille, date (comme ls -l)
```

**3. Restaurer l'archive dans `/tmp`.**
```sh
tar -C /tmp -xf /tmp/projet.tar
ls /tmp/projet
```
L'archive contient `projet/...` : l'extraction dans `/tmp` crée `/tmp/projet`.

**4. Supprimer `/tmp/projet` et l'archive.**
```sh
rm -rfv /tmp/projet /tmp/projet.tar
```

**5. Archive `/tmp/code.tar` des seuls `.c` et `.h`, avec `tar` et `find`.**
```sh
( cd /pub/FISE_OSSE11/shell ; tar -cvf /tmp/code.tar $(find projet -type f -name '*.[ch]') )
tar -tf /tmp/code.tar          # projet/src/util/table.c ... (11 fichiers)
```
- `$(find ...)` est remplacé par la liste des 11 fichiers, qui deviennent les arguments de `tar`.
- On lance `find projet` depuis le parent, pour avoir des chemins `projet/...` comme en question 1.
- Variante qui supporte les noms avec espaces : `find projet -type f -name '*.[ch]' | tar -cf /tmp/code.tar -T -` (`-T -` : lire la liste des fichiers sur stdin).

---

## Exercice 14 : commandes shell (examen 2022-2023)

Corrigé complet de cet examen : `../partiels/2023/README.md`.

```sh
rmdir /tmp/log                                   # 1. supprimer /tmp/log s'il est vide
head -n 5 projet.c                               # 2. les 5 premières lignes de projet.c
grep -w Array main.ml                            # 3. les lignes de main.ml contenant le mot Array
sed -i -e 's/IBD/CBDR11/g' maquette.html         # 4. remplacer IBD par CBDR11 dans maquette.html
find ~ -mindepth 1 -maxdepth 1 -type d | wc -l   # 5. nombre de sous-répertoires du HOME
find /tmp -mindepth 1 -maxdepth 1 -exec stat -c '%U' {} \; | sort -u   # 6. propriétaires des fichiers de /tmp, triés
```
- 1 : `rmdir` refuse un répertoire non vide. C'est exactement la condition demandée : pas de risque d'effacer du contenu.
- 3 : `-w` évite de trouver `ArrayList`.
- 4 : `-i` modifie le fichier ; `g` remplace toutes les occurrences de chaque ligne.
- 5 : `-mindepth 1` exclut le HOME lui-même ; `-maxdepth 1` se limite aux sous-répertoires directs (sans lui, on les compte tous, récursivement). `find` voit aussi les répertoires cachés, pas `ls`.
- 6 : `sort -u` trie par ordre alphabétique et garde chaque nom une fois. Forme courte `stat -c '%U' /tmp/* | sort -u`, mais `/tmp/*` ne voit pas les fichiers cachés.

---

## Exercice 15 : simplification de commandes (examen 2017)

Réécrire chaque commande de façon plus simple, avec le même effet.

**1. `cat < 1 | cat | cat > 2`**
```sh
cp 1 2          # ou : cat 1 > 2   ou : cat < 1 > 2
```
Les deux `cat` du milieu recopient le flux sans le modifier. Au final, le contenu du fichier `1` est écrit dans le fichier `2`. Un seul processus suffit au lieu de trois.

**2. `x="1$(echo 2 3)1"`**
```sh
x="12 31"
```
`$(echo 2 3)` est remplacé par la sortie d'`echo`, soit `2 3`. On colle `1` devant et `1` derrière. Inutile de lancer un sous-shell pour une valeur connue d'avance.

**3. `cat < $(echo 1)`**
```sh
cat 1           # ou : cat < 1
```
`$(echo 1)` vaut `1`. La commande est donc `cat < 1` : afficher le fichier `1`.

**4. `cat "$(echo 1 > 2)2"`**
```sh
echo 1 > 2 ; cat 2
```
- Dans `$(echo 1 > 2)`, la sortie d'`echo` part dans le **fichier** `2`. La substitution ne capture donc rien : elle vaut la chaîne vide.
- L'argument de `cat` devient `""2`, soit `2`.
- Effet : écrire `1` dans le fichier `2`, puis l'afficher. Testé : la commande d'origine affiche bien `1`.
- Variante en une commande : `echo 1 | tee 2` (`tee` écrit dans le fichier **et** sur stdout).

---

## Exercice 16 : révisions

Pour abréger, on pose `P=/pub/FISE_OSSE11/shell/projet` (le résultat est le même avec le chemin complet).

**1. Compiler `bug.c` et trouver la 1re erreur.**
```sh
gcc -c /pub/FISE_OSSE11/shell/projet/src/util/bug.c 2>&1 | less
```
- Les erreurs de `gcc` sont écrites sur la **sortie d'erreur** (stderr, flux 2). Un pipe ne transmet que stdout.
- `2>&1` redirige stderr vers stdout : les erreurs passent alors dans le pipe vers `less`.
- `-c` : compiler seulement, sans édition de liens.
- 1re erreur :
```
In file included from .../projet/src/util/bug.c:4:
.../projet/src/util/../include/liste.h:4:8: error: expected ';' before 'struct'
    4 | Typedef struct _Tcxl {
```
La faute est dans `liste.h` (inclus par `bug.c`), ligne 4 : `Typedef` au lieu de `typedef`.

**2. Copier `data.h` dans le HOME.**
```sh
cp -v /pub/FISE_OSSE11/shell/projet/src/include/data.h ~
```

**3. Y a-t-il un fichier de taille nulle ?**
```sh
find $P -type f -size 0
find $P -type f -empty          # équivalent
```
Rien ne s'affiche : **non**, aucun fichier vide.

**4. Taille du plus grand `.c`.**
```sh
find $P -type f -name '*.c' -exec stat -c '%s' {} \; | sort -n -r | head -n 1
# 117073
```
- `stat -c '%s'` écrit la taille de chaque fichier, une par ligne.
- `sort -n` : tri **numérique** (sans `-n`, `9` passerait après `10`). `-r` : du plus grand au plus petit.
- `head -n 1` garde la 1re ligne, donc le maximum.

**5. Les `.c` qui ont cette taille.**
```sh
max=$(find $P -type f -name '*.c' -exec stat -c '%s' {} \; | sort -n -r | head -n 1)
find $P -type f -name '*.c' -size ${max}c
# .../projet/src/util/bug.c
```
`-size 117073c` : exactement 117073 octets. Les accolades de `${max}c` séparent le nom de la variable du `c` qui suit.
Variante en une commande : `find $P -type f -name '*.c' -exec stat -c '%s %n' {} \; | sort -n -r | head -n 1` (`%n` = nom).

**6. Utilisateurs qui ont des fichiers réguliers dans `/pub/FISE_OSSE11`.**
```sh
find /pub/FISE_OSSE11 -type f -exec stat -c '%U' {} \; | sort -u
```
`%U` = nom du propriétaire. `sort -u` trie et supprime les doublons : chaque utilisateur une seule fois. Ajouter `2>/dev/null` après le `find` pour masquer d'éventuels « Permission denied ».

**7. Nombre de fichiers réguliers de `/pub/FISE_OSSE11` appartenant à `christophe.mouilleron`.**
```sh
find /pub/FISE_OSSE11 -type f -user christophe.mouilleron | wc -l
```
`-user nom` : fichiers dont le propriétaire est `nom`.

**8. Taille cumulée de ces fichiers.**
```sh
echo $(( $(find /pub/FISE_OSSE11 -type f -user christophe.mouilleron -exec stat -c '%s +' {} \;) 0 ))
```
- Chaque `stat` écrit `taille +`. La substitution donne `12 + 300 + ... +`, et le `0` final termine l'expression.
- `$(( ))` calcule la somme.
- Variante : `find ... -exec stat -c '%s' {} \; | paste -s -d + | bc` (`paste -s -d +` met toutes les lignes sur une seule, séparées par `+` ; `bc` calcule).

**9. Les `.c` qui incluent directement `table.h`.**
```sh
find $P -type f -name '*.c' -exec grep -l -e '#include.*table\.h' {} \;
# .../src/util/table.c
# .../src/main.c
# .../src/base/data-in.c
# .../src/base/data-out.c
```
- « Directement » : la ligne `#include` est dans le `.c` lui-même (pas via un autre `.h`).
- `.*` accepte n'importe quoi entre `#include` et le nom (`"../include/table.h"`).
- `\.` : un vrai point. Seul, `.` veut dire « n'importe quel caractère ».

**10. Archive `/tmp/burger.tar` des fichiers réguliers contenant `Patrice Burger`.**
```sh
( cd $(dirname $P) ; tar -cvf /tmp/burger.tar \
    $(find projet -type f -exec grep -q -e 'Patrice Burger' {} \; -print) )
# projet/src/Makefile
# projet/src/main.c
# projet/src/base/data-in.c
# projet/src/base/data-out.c
# projet/src/include/main-util.h
# projet/src/main-util.c
```
- Le `find` liste les fichiers pour lesquels `grep -q` réussit (même principe qu'à l'exercice 12, question 4e).
- `$( )` transforme cette liste en arguments de `tar`.
- Le motif contient une espace : les quotes sont indispensables.

**11. Afficher `select.dat` avec les dates au format `aaaa/mm/jj`.**
```sh
cat /pub/FISE_OSSE11/shell/select.dat
sed -e 's,\([0-9][0-9]\)/\([0-9][0-9]\)/\([0-9]\{4\}\),\3/\2/\1,' /pub/FISE_OSSE11/shell/select.dat
# Joe	1990/12/10	Strasbourg
# Alice	1998/03/05	Nantes
```
- `[0-9]` = un chiffre. `\{4\}` = exactement 4 fois le motif précédent.
- On mémorise le jour (`\1`), le mois (`\2`) et l'année (`\3`), puis on les réécrit dans l'ordre `\3/\2/\1`.
- Séparateur `,` car les motifs contiennent `/`.

**12. Afficher `select.dat` trié par date croissante.**
```sh
sed -e 's,\([0-9][0-9]\)/\([0-9][0-9]\)/\([0-9]\{4\}\),\3/\2/\1,' /pub/FISE_OSSE11/shell/select.dat | sort -k 2,2
# Joe	1990/12/10	Strasbourg
# Alice	1998/03/05	Nantes
# Charles	1999/03/24	Berlin
# Bob	2001/08/01	Amsterdam
# Paul	2010/09/11	Paris
# Alice	2013/01/03	Nice
```
- Au format `aaaa/mm/jj`, l'ordre alphabétique est aussi l'ordre chronologique. Au format `jj/mm/aaaa`, non : on trierait par jour.
- `sort -k 2,2` trie selon le champ 2 seulement (la date). Par défaut, les champs sont séparés par des blancs (espaces ou tabulations).
- Pour retrouver le format d'origine, on remet les dates dans l'autre sens après le tri :
```sh
sed -e 's,\([0-9][0-9]\)/\([0-9][0-9]\)/\([0-9]\{4\}\),\3/\2/\1,' /pub/FISE_OSSE11/shell/select.dat \
  | sort -k 2,2 \
  | sed -e 's,\([0-9]\{4\}\)/\([0-9][0-9]\)/\([0-9][0-9]\),\3/\2/\1,'
```

---

## Exercice 17 : /dev/pts/*, tty, stty

Un terminal est un **fichier spécial** de `/dev/pts/`. Lire ce fichier = lire le clavier de ce terminal ; écrire dedans = afficher dans sa fenêtre.

**1. Fichier spécial du terminal.**
```sh
tty            # par ex. /dev/pts/3
```

**2. Nouveau terminal nommé A.**
```sh
xterm -name A &
```
`-name A` donne le nom `A` à cette fenêtre xterm, pour la distinguer des autres.

**3. Fichier spécial du terminal A.**
```sh
tty            # dans A ; par ex. /dev/pts/5, noté /dev/pts/N-A
```

**4. Dans A : retour arrière sur la touche `m`, fin de fichier sur la touche `f`.**
```sh
stty erase m   # dans A
stty eof f     # dans A
```
`stty` règle le **pilote du terminal** : c'est lui qui gère l'édition de la ligne avant de la donner au programme. `erase` = caractère qui efface, `eof` = caractère de fin de fichier.

**5. Écrire quelque chose dans A et essayer retour arrière et `m`.**
- `m` **efface** le caractère précédent. On ne peut plus taper de `m` !
- La touche retour arrière n'efface plus : elle insère le caractère DEL, affiché `^?`.
- C'est vrai à l'invite de bash comme dans un programme comme `cat` (testé). bash édite sa ligne lui-même (bibliothèque readline), mais il reprend les réglages de `stty`.

**6. `cat`, puis fin de saisie avec `f`.**
```sh
cat            # dans A
aaa            # tapé
aaa            # recopié par cat
f              # f sur une ligne vide : fin de fichier, cat se termine
```
`f` joue maintenant le rôle de `<CTRL-D>`. Attention : `f` sur une ligne vide à l'invite de bash ferme le shell, donc le terminal A (testé).

**7. Restaurer les valeurs initiales.**
```sh
stty -g               # dans A
stty -g               # dans un autre terminal, pour comparer
stty erase 0x7f       # dans A
stty eof 0x04         # dans A
```
- `stty -g` affiche tous les réglages sous une forme compacte (nombres en hexadécimal, séparés par `:`). En comparant, on voit les deux valeurs changées : `6d` (`m`) et `66` (`f`) dans A, `7f` et `4` dans l'autre terminal.
- `0x7f` = caractère DEL, envoyé par la touche retour arrière. `0x04` = `<CTRL-D>`.
- Formes équivalentes : `stty erase '^?'`, `stty eof '^D'`, ou `stty sane` qui remet des valeurs raisonnables.
- Astuce : `old=$(stty -g)` avant de modifier, puis `stty "$old"` pour tout restaurer.

**8. Terminal B et son fichier spécial.**
```sh
xterm -name B &
tty            # dans B ; par ex. /dev/pts/6, noté /dev/pts/N-B
```

**9. Dans A, un `cat` dont la saisie s'affiche dans B.**
```sh
cat > /dev/pts/N-B     # dans A, avec le vrai numéro
```
`cat` lit le clavier de A et écrit dans le fichier spécial de B. Chaque ligne tapée dans A apparaît dans la fenêtre B après `<ENTER>`.

**10. Terminer la saisie.**
`<CTRL-D>` dans A (en début de ligne).

**11. Depuis B, écrire `hello world` sur A.**
```sh
echo 'hello world' > /dev/pts/N-A     # dans B
```
Le texte s'affiche dans A. On ne peut écrire que dans ses propres terminaux : les fichiers `/dev/pts/*` des autres utilisateurs ne sont pas accessibles en écriture.

**12. Expliquer `stty -echo ; read -p 'Password: ' pass ; stty echo ; echo`.**
1. `stty -echo` désactive l'**écho** : les caractères tapés ne s'affichent plus.
2. `read -p 'Password: ' pass` affiche l'invite `Password: `, puis lit une ligne sur stdin et la range dans la variable `pass`. Le mot de passe est saisi sans être visible.
3. `stty echo` réactive l'écho. Sinon le terminal resterait muet pour la suite.
4. `echo` seul affiche un saut de ligne. Le `<ENTER>` du mot de passe n'a pas été affiché non plus : sans ce `echo`, le prompt suivant serait collé à `Password: `.

Le `;` enchaîne les commandes l'une après l'autre. `read` est une commande interne du shell : sa documentation est dans `man sh` (ou `help read` dans bash).

---

## Mémo des commandes

| Commande | Usage | Options clés |
|---|---|---|
| `cd [dir]` | change de répertoire | sans arg : HOME ; `-` : précédent |
| `ls` | liste | `-l` détail, `-a` cachés, `-t` par date, `-r` inverse, `-R` récursif |
| `mkdir` / `rmdir` | crée / supprime un répertoire vide | `-p` parents, `-v` |
| `cp` / `mv` / `rm` | copie / déplace / supprime | `-r` récursif, `-f` forcer, `-v` |
| `touch f` | crée un fichier vide | |
| `cat f...` | concatène vers stdout (`-` = stdin) | `-n` numéros |
| `less f` | pageur | `/` chercher, `q` quitter |
| `head` / `tail` | début / fin | `-n N` |
| `wc` | compte | `-l` lignes, `-w` mots, `-c` octets |
| `grep` | lignes contenant un motif | `-e -v -w -c -l -n -H -q -i` |
| `cut` | colonnes | `-f N`, `-d SEP` |
| `sed` | édition de flux | `d p q s///g`, `-n`, `-i` |
| `sort` / `uniq` | tri / doublons consécutifs | `-n -r -u -k -t` |
| `stat -c FMT` | méta-données | `%s %U %a %b %B %n` |
| `find` | recherche | `-type -name -size -user -empty -exec ... {} \;` |
| `tar` | archives | `-c -x -t -f -v -C -z` |

| Syntaxe shell | Sens |
|---|---|
| `> f` / `>> f` / `< f` | stdout vers f (écrase) / à la fin de f / stdin depuis f |
| `2> f` / `2>&1` | stderr vers f / stderr vers stdout |
| `a \| b` | stdout de a vers stdin de b |
| `a ; b` / `a && b` / `a \|\| b` | à la suite / b si a réussit / b si a échoue |
| `( ... )` / `{ ... ; }` | sous-shell / shell courant |
| `$(cmd)` / `$(( expr ))` | sortie de cmd / calcul entier |
| `VAR=val` / `export VAR` / `VAR=val cmd` | variable / transmise aux fils / seulement pour cmd |
| `* ? [abc] {x,y} ~` | expansions du shell |
| `\c` `"..."` `'...'` | protège un caractère / partiellement / totalement |
| `cmd &`, `fg`, `bg`, `<CTRL-Z>`, `<CTRL-C>` | contrôle des processus |
| `$?` | statut de la dernière commande (0 = succès) |
