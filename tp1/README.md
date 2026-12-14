# TP1 : Les bases du Shell (corrigé)

Sujet : `../sujets/tp1-suj.txt` (9 exercices, faire au moins les exercices 1 à 8).
Aucun script ici : ce sont des commandes à taper dans un terminal.

Comment s'en servir :
- Chaque section reprend un exercice du sujet, dans l'ordre, avec les mêmes numéros de questions.
- Essayez d'abord seul, puis comparez. Lisez surtout les explications : à l'examen, il faut savoir refaire, pas recopier.
- `sh$` est le prompt : il ne faut pas le taper. `<CTRL-X>` = Ctrl et X en même temps. `# ...` est un commentaire.
- Les fichiers de `/pub/FISE_OSSE11/shell` sont copiés dans `../fichiers/shell`. Hors salle de TP, remplacez le chemin `/pub/FISE_OSSE11/shell` par celui de ce dossier.
- Les commandes ont été testées sous Ubuntu (bash), sauf mention contraire.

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

---

## Exercice 1 : cd, pwd, HOME, xterm, exit

**1. Créer et aller dans `~/OSSE11/tp1`.**
```sh
mkdir -pv ~/OSSE11/tp1
cd ~/OSSE11/tp1
```
- `mkdir -p` crée aussi les répertoires parents manquants (`~/OSSE11`), et ne fait pas d'erreur si le répertoire existe déjà.
- `-v` (verbose) affiche chaque répertoire créé.
- `cd` change le répertoire courant (CWD, *Current Working Directory*).

**2. Afficher le répertoire courant.**
```sh
pwd            # Print Working Directory, affiche par ex. /home/eleve/OSSE11/tp1
```

**3. Retourner dans le HOME.** Trois formes équivalentes :
```sh
cd             # sans argument : va dans le HOME
cd ~           # ~ est remplacé par le HOME par le shell
cd $HOME       # la variable d'environnement HOME
```

**4. Afficher le répertoire courant.**
```sh
pwd            # affiche le HOME, par ex. /home/eleve
```

**5. Retourner dans `~/OSSE11/tp1`.**
```sh
cd -           # - = le répertoire précédent ; cd - affiche aussi le chemin
```

**6. Ouvrir un nouveau terminal en tâche de fond.**
```sh
xterm &        # & : lance xterm en arrière-plan, le shell rend la main tout de suite
```

**7. Vérifier que les deux terminaux ont le même répertoire courant.**
```sh
pwd            # dans chaque terminal : ~/OSSE11/tp1 dans les deux
```
Le nouveau xterm est un processus **fils** du premier shell. Un fils hérite du répertoire courant de son père.

**8. Fermer le deuxième terminal sans la souris.**
```sh
exit           # dans le deuxième terminal : termine le shell, donc la fenêtre se ferme
```

**9. Rouvrir un deuxième terminal.**
```sh
xterm          # cette fois sans &
```

**10. Que se passe-t-il dans le premier terminal sans le `&` ?**
xterm est lancé en **avant-plan**. Le premier shell attend qu'il se termine. On ne peut plus taper de commande dans le premier terminal tant que le deuxième est ouvert.

**11. Fermer le deuxième terminal avec un raccourci clavier.**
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
cat /tmp/f1        # affiche le contenu (lignes "bonjour monsieur"...)
ls -l /tmp/f1      # -rw-r--r-- 1 eleve eleve 353 ... /tmp/f1
```
- `ls -l` : format long. La 5e colonne est la taille en octets : **353 octets**.
- `cat` montre le contenu, pas la taille. On ne peut pas compter à l'œil.

**4. Créer `/tmp/d1/d2` puis y déplacer `f1` sous le nom `f1-de-d2`.**
```sh
mkdir -pv /tmp/d1/d2
mv -v /tmp/f1 /tmp/d1/d2/f1-de-d2
```
- `-p` crée `d1` puis `d2` en une commande.
- `mv` déplace **et** renomme en une seule opération.

**5. Copier l'arborescence `/tmp/d1/d2` dans le HOME sous le nom `OSSE11/tp1/exo2`.**
```sh
mkdir -pv OSSE11/tp1
cp -rv /tmp/d1/d2 OSSE11/tp1/exo2
```
- `OSSE11/tp1` est un chemin **relatif** : on est dans le HOME, donc il désigne `~/OSSE11/tp1`.
- **Pourquoi `-r` ?** `d2` est un répertoire. Sans `-r` (récursif), `cp` refuse : `cp: -r not specified; omitting directory '/tmp/d1/d2'`. Avec `-r`, il copie le répertoire et tout son contenu.
- `exo2` n'existe pas : la copie de `d2` s'appelle donc `exo2`.

**6. Déplacer l'arborescence `/tmp/d1` dans `OSSE11/tp1/exo2`.**
```sh
mv -v /tmp/d1 OSSE11/tp1/exo2
```
Ici `exo2` **existe** et c'est un répertoire : `d1` est mis **dedans** (`exo2/d1`), il n'est pas renommé.

Règle de `cp` et `mv` :
- destination = répertoire existant : la source va **dedans** ;
- sinon : la destination est le **nouveau nom**.

**7. Vérifier que `exo2` contient `f1-de-d2` et `d1`.**
```sh
ls -l OSSE11/tp1/exo2
# drwxr-xr-x 3 eleve eleve 4096 ... d1
# -rw-r--r-- 1 eleve eleve  353 ... f1-de-d2
```
Le `d` en tête de ligne indique un répertoire, le `-` un fichier régulier.

**8. Vérifier en une commande que les deux `f1-de-d2` ont la même taille.**
```sh
ls -l OSSE11/tp1/exo2/f1-de-d2 OSSE11/tp1/exo2/d1/d2/f1-de-d2
```
`ls` accepte plusieurs arguments. Les deux lignes affichent 353.

Version plus courte avec l'expansion des accolades de bash :
```sh
ls -l OSSE11/tp1/exo2{,/d1/d2}/f1-de-d2
```
Le shell remplace `a{x,y}b` par `axb ayb`. Ici le premier choix est vide, le second `/d1/d2` : on obtient exactement les deux chemins ci-dessus.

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
```
- `> a` : la sortie standard (stdout) d'`echo` va dans le fichier `a`. Le fichier est créé, ou **vidé** s'il existe.
- **Pourquoi `-n` ?** Sans `-n`, `echo` ajoute un saut de ligne : le fichier ferait 2 octets (`A` + `\n`). Après les copies, on aurait 1000 lignes de `A`, et 2000 octets, au lieu de 1000 `A` collés.

**3. Vérifier contenu et taille.**
```sh
cat a          # A (le prompt s'affiche juste après, sur la même ligne)
ls -l a        # taille : 1
```

**4. Mettre dans `a` 10 fois son contenu, via le fichier intermédiaire `/tmp/1`.**
```sh
cat a a a a a a a a a a > /tmp/1
mv -v /tmp/1 a
```
- `cat` **concatène** ses arguments dans l'ordre et écrit le tout sur stdout. 10 fois `a` = 10 octets.
- `mv` remplace l'ancien `a` par le nouveau.

**5. Rejouer les commandes de la question 4.**
Flèche `↑` pour rappeler chaque commande, puis `<ENTER>`. `a` contient maintenant 10 × 10 = 100 `A`.

**6. Vérifier.**
```sh
cat a          # 100 fois A
ls -l a        # taille : 100
```

**7. Avoir 1000 `A` dans `/tmp/1`.**
```sh
cat a a a a a a a a a a > /tmp/1     # 10 × 100 = 1000 octets
ls -l /tmp/1                         # taille : 1000
```

**8. Et avec `cat a a a a a a a a a a > a` ?**
Le fichier `a` devient **vide** (0 octet).
Le shell traite les redirections **avant** de lancer la commande. `> a` ouvre `a` en écriture et le tronque à 0 octet. Ensuite seulement, `cat` lit `a`... qui est déjà vide. On a tout perdu.
Aucun message d'erreur : `cat` a simplement lu un fichier vide (testé). C'est pour cela qu'on passe par un fichier temporaire.
(Avec `>> a`, le fichier n'est pas vidé, et GNU `cat` refuse : `cat: a: input file is output file`.)

---

## Exercice 4 : aide et man

Dans `man` : `/mot<ENTER>` cherche, `n` / `N` occurrence suivante / précédente, `g` / `G` début / fin, `q` quitte. `LANG=C man cmd` force la page en anglais.
`cmd --help` donne une aide plus courte.

**1a. Afficher `/etc/services` avec les numéros de lignes, avec `cat`.**
```sh
man cat              # puis /number<ENTER>
cat -n /etc/services
#      1  # Network services, Internet style
#      2  #
```
- `-n` (`--number`) numérote **toutes** les lignes.
- `-b` (`--number-nonblank`) ne numérote que les lignes non vides.

**1b. Afficher le nom de la machine avec `uname`.**
```sh
man uname            # chercher /name
uname -n             # nom de la machine sur le réseau (nodename), par ex. ensiie-tp-042
```
- `uname` seul affiche seulement le nom du noyau (`Linux`).
- `uname -a` affiche tout : noyau, nom de machine, version, architecture...
- La commande `hostname` donne le même nom.

**1c. Afficher la version de Firefox.**
```sh
firefox --help       # liste les options
firefox --version    # par ex. Mozilla Firefox 128.5.0esr
```
`-v` est la forme courte de `--version`. Firefox affiche la version puis se termine, sans ouvrir de fenêtre.

**1d. Lister tous les fichiers du HOME triés par dates croissantes, avec `ls`.**
```sh
man ls               # chercher /sort puis /time
ls -latr $HOME
```
- `-l` : format long, pour voir les dates.
- `-a` : **tous** les fichiers, y compris les fichiers cachés (nom commençant par `.`).
- `-t` : trie par date de modification, **la plus récente en premier**.
- `-r` : inverse l'ordre du tri. Avec `-t`, on a donc la plus ancienne en premier : dates **croissantes**.
- `-A` au lieu de `-a` cache `.` et `..`.

**2. Le logo `/pub/FISE_OSSE11/logo_bad.png`, mal généré.**
Les commandes `identify`, `display` et `convert` font partie d'ImageMagick.

**2a. Taille du logo avec `identify`.**
```sh
identify /pub/FISE_OSSE11/logo_bad.png
# /pub/FISE_OSSE11/logo_bad.png PNG 50x150 50x150+0+0 8-bit sRGB ...
identify -format '%wx%h\n' /pub/FISE_OSSE11/logo_bad.png    # 50x150
```
Le 3e champ est la taille en pixels, **largeur x hauteur** : **50×150**, donc plus haut que large. Pour un logo, c'est suspect. `%w` et `%h` dans `-format` donnent la largeur et la hauteur.

**2b. Afficher le logo.**
```sh
display /pub/FISE_OSSE11/logo_bad.png      # q pour quitter
```
Le défaut : le logo « ensiie » est **couché**, tourné d'un quart de tour vers la gauche. Le texte se lit de bas en haut.

**2c. Produire `/tmp/logo.jpg` dans le bon sens.**
Il faut le tourner d'un quart de tour **dans le sens horaire** :
```sh
convert /pub/FISE_OSSE11/logo_bad.png -rotate 90 /tmp/logo.jpg
identify /tmp/logo.jpg                     # 150x50 : plus large que haut
```
- Syntaxe : `convert ENTREE OPERATIONS... SORTIE`.
- `-rotate 90` tourne de 90° dans le sens horaire (`-rotate -90` dans l'autre sens, `-rotate 180` met à l'endroit une image tête en bas, `-flip`/`-flop` font des miroirs).
- Le format de sortie est choisi d'après l'extension : `.jpg` donne un JPEG.
- Vérifier avec `display /tmp/logo.jpg`.

**2d. Produire `/tmp/logo_large.jpg` dans le bon sens, en 450×150.**
```sh
convert /pub/FISE_OSSE11/logo_bad.png -rotate 90 -resize 450x150 /tmp/logo_large.jpg
identify /tmp/logo_large.jpg               # 450x150
```
- Après rotation, l'image fait 150×50, exactement le rapport 3:1 de 450×150 : l'agrandir ×3 ne déforme rien.
- L'ordre compte : on remet d'abord l'image dans le bon sens, puis on la redimensionne.
- `-resize 450x150` **garde les proportions** : l'image tient dans un cadre de 450×150.
- Pour forcer exactement 450×150 (quitte à déformer) : `-resize '450x150!'`. Les quotes sont nécessaires : dans bash, `!` sert à l'historique.

---

## Exercice 5 : fg, bg, processus en avant-plan et en arrière-plan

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
Le premier terminal est bloqué tant que le nouveau est ouvert (comme à l'exercice 1, question 10).
```sh
<CTRL-Z>       # i. xterm est mis en pause ; sa fenêtre ne répond plus ; bash affiche [1]+ Stopped xterm
bg             # ii. xterm repart, en arrière-plan ; les deux terminaux sont utilisables
```
`<CTRL-Z>` puis `bg` donne le même résultat qu'avoir lancé `xterm &` dès le départ.

---

## Exercice 6 : variable d'environnement $HOME

**1. Depuis `/tmp`, créer `~/OSSE11/exo6`.**
```sh
cd /tmp
mkdir -pv ~/OSSE11/exo6
```
`~` désigne le HOME même si on est dans `/tmp`.

**2. Ouvrir un second terminal dont le HOME est `exo6`.**
```sh
HOME=~/OSSE11/exo6 xterm &
```
- `VAR=valeur cmd` : la variable est modifiée **seulement pour cette commande** (et ses fils). Le HOME du premier shell ne change pas.
- Le `~` de la valeur est remplacé par le **vrai** HOME, car le shell le traite avant de lancer la commande.

**3. Dans le second terminal, aller dans le HOME et vérifier.**
```sh
cd             # va dans .../OSSE11/exo6
pwd            # /home/eleve/OSSE11/exo6
echo ~         # /home/eleve/OSSE11/exo6
echo $HOME     # /home/eleve/OSSE11/exo6
```
`cd` sans argument, `~` et `$HOME` lisent tous la variable `HOME`.

**4. Toujours dans le second terminal : aller dans `/tmp` et créer `f1` vide dans le vrai HOME.**
```sh
cd /tmp
touch ~/../../f1
```
- Ici `~` vaut `/home/eleve/OSSE11/exo6`. Deux fois `..` remonte à `/home/eleve`, le vrai HOME.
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

## Exercice 7 : variable d'environnement $PATH

**1. Créer `~/OSSE11/bin` et y copier `ls` et `cat` sous les noms `myls` et `mycat`.**
```sh
mkdir -pv ~/OSSE11/bin
cp -v /bin/ls ~/OSSE11/bin/myls
cp -v /bin/cat ~/OSSE11/bin/mycat
```
`ls` et `cat` sont des fichiers exécutables comme les autres : on peut les copier.

**2. Lancer `myls`, `mycat`, `~/OSSE11/bin/myls` et `~/OSSE11/bin/mycat`.**
```sh
myls                   # bash: myls: command not found
mycat                  # bash: mycat: command not found
~/OSSE11/bin/myls      # marche : liste le répertoire courant
~/OSSE11/bin/mycat     # marche : recopie chaque ligne tapée ; <CTRL-D> sur une ligne vide pour finir
```
- Un nom de commande **sans `/`** est cherché dans les répertoires de `PATH`. `~/OSSE11/bin` n'y est pas : erreur.
- Un nom **avec un `/`** est un chemin : il est lancé directement, sans passer par `PATH`.
- `mycat` sans argument lit stdin, donc le clavier.

**3. Ajouter `~/OSSE11/bin` au `PATH`.**
```sh
export PATH="$PATH:$HOME/OSSE11/bin"
echo $PATH             # /usr/local/bin:/usr/bin:/bin:...:/home/eleve/OSSE11/bin
```
- `PATH` est une liste de répertoires séparés par `:`, parcourus dans l'ordre. Le premier exécutable trouvé est lancé.
- `"$PATH:..."` garde l'ancien contenu et ajoute le nouveau répertoire **à la fin**.
- `export` marque la variable pour qu'elle soit transmise aux processus fils.
- **Correction du sujet.** Le sujet écrit `"$PATH:~/OSSE11/bin"`. Entre guillemets doubles, `~` n'est **pas** remplacé : `PATH` contient littéralement `~/OSSE11/bin`. bash s'en accommode, mais pas les autres programmes (testé : `sh -c myls` et `env myls` échouent). Avec `$HOME`, qui est remplacé entre `"..."`, le chemin est correct partout.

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

## Exercice 8 : less, cat, echo, calcul, sous-shell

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
echo "$x * $x * $x" > /tmp/expr2
cat /tmp/expr2     # (((1+1)*3+4)*10) * (((1+1)*3+4)*10) * (((1+1)*3+4)*10)
```
- `x=...` : **pas d'espace** autour du `=`.
- La variable évite de relire le fichier 3 fois.
- Variante sans guillemets : `echo $x \* $x \* $x > /tmp/expr2`. Le `\*` empêche le remplacement par les noms de fichiers.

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

**10. Supprimer les fichiers `exprN` de `/tmp`.**
```sh
rm -v /tmp/expr*
```
`expr*` est remplacé par le shell par tous les noms de `/tmp` qui commencent par `expr` : `/tmp/expr1 /tmp/expr2 /tmp/expr3`.

---

## Exercice 9 : simplification de commandes (examen 2017)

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

## Compléments (ancien sujet)

Question de l'ancien TP1 (exercice 1, question 6), absente du nouveau sujet.

**Faire `ls` dans le HOME, de quatre manières, sans changer le répertoire courant du terminal.**
```sh
( cd ; ls )             # cd sans argument = HOME
( cd ~ ; ls )           # ~ = HOME
( cd $HOME ; ls )       # variable HOME
( cd ../.. ; ls )       # relatif : marche seulement depuis ~/OSSE11/tp1
```
- Les **parenthèses** lancent les commandes dans un **sous-shell** (un autre processus). Le `cd` ne change que le répertoire de ce sous-shell. Le terminal reste où il était.
- Avec `{ cd ; ls ; }` (accolades), les commandes tournent dans le shell courant : le terminal changerait de répertoire.
- Le plus simple, sans aucun `cd` : `ls ~`.
