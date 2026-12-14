#!/bin/sh
# usage    : existants.sh arg1 ... argk
# fonction : examen 2022-2023, exercice 3. Affiche sur la sortie standard
#            ceux des arguments qui correspondent à un fichier existant.

# "$@" : un élément par argument, même s'il contient des espaces
# ('mon fichier' reste UN argument). Avec 0 argument, la boucle ne fait rien.
for f in "$@" ; do
    # -e : le fichier existe (fichier régulier, répertoire, etc.).
    # Remplacer par -f pour ne garder que les fichiers réguliers.
    # "$f" entre guillemets : sinon un nom vide ou avec espaces casse le test.
    if [ -e "$f" ] ; then
        # printf '%s\n' plutôt que echo : un nom comme -n s'affiche tel quel
        printf '%s\n' "$f"
    fi
done
