#!/bin/sh
# usage    : my_service2.sh <name> <cmd>
#            my_service2.sh <cmd> <name>
#            my_service2.sh <cmd>          (noms des services lus sur stdin)
# fonction : my_service.sh + question 3 (rattrapage 2025-2026, exercice 4).
#            Avec un seul argument, celui-ci doit être une commande ; le
#            script lit alors des noms de service sur l'entrée standard,
#            un par ligne, et applique la commande à chacun.

# Vrai (0) si $1 est une des 5 commandes de service, faux (1) sinon
is_a_command() {
    case "$1" in
        start|onestart|stop|restart|status) return 0 ;;
        *) return 1 ;;
    esac
}

# Aide sur stderr
usage() {
    {
        echo "usage:"
        echo "    $0 <name> <cmd>"
        echo "    $0 <cmd> <name>"
        echo "    $0 <cmd>          (one service name per line on stdin)"
    } >&2
}

# --- Question 3 : un seul argument ---
if [ $# -eq 1 ] ; then
    # L'unique argument doit être une commande
    if ! is_a_command "$1" ; then
        # Erreur sur stderr, en citant l'argument fautif
        echo "error: '$1' is not a command" >&2
        exit 4
    fi
    # Nom significatif
    cmd="$1"
    # Lit stdin ligne par ligne jusqu'à la fin du flux (read renvoie
    # alors un statut non nul et la boucle s'arrête).
    # -r : un \ dans la ligne reste un \ (pas d'échappement).
    while read -r name ; do
        # Ligne vide : on passe à la suivante
        if [ -z "$name" ] ; then
            continue
        fi
        # Pas de exec ici : il faut revenir dans la boucle après service.
        # < /dev/null : service ne doit pas lire (et consommer) la suite
        # des noms sur notre stdin.
        service "$name" "$cmd" < /dev/null
    done
    # Fin : statut 0
    exit 0
fi

# --- Questions 1 et 2 : deux arguments (inchangé) ---
if [ $# -ne 2 ] ; then
    usage
    exit 1
fi

if is_a_command "$1" && is_a_command "$2" ; then
    echo "error: two commands provided" >&2
    exit 2
fi

if ! is_a_command "$1" && ! is_a_command "$2" ; then
    echo "error: no command provided" >&2
    exit 3
fi

if is_a_command "$1" ; then
    exec service "$2" "$1"
else
    exec service "$1" "$2"
fi
