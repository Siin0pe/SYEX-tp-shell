#!/bin/sh
# usage    : my_service.sh <name> <cmd>
#            my_service.sh <cmd> <name>
# fonction : wrapper de "service" (rattrapage 2025-2026, exercice 4,
#            questions 1 et 2). Accepte les deux arguments dans n'importe
#            quel ordre et appelle toujours "service <name> <cmd>".

# --- Question 1 : is_a_command arg ---
# Renvoie le statut 0 (vrai) si arg est une des 5 commandes de service,
# 1 (faux) sinon.
is_a_command() {
    # case compare "$1" à chaque motif ; | sépare les alternatives
    case "$1" in
        # Une des 5 commandes : vrai
        start|onestart|stop|restart|status) return 0 ;;
        # Tout le reste (motif * = n'importe quoi) : faux
        *) return 1 ;;
    esac
}

# Affiche l'aide sur stderr. Le { } regroupe les 3 echo pour ne faire
# qu'une seule redirection >&2.
usage() {
    {
        echo "usage:"
        # $0 = nom sous lequel le script a été appelé
        echo "    $0 <name> <cmd>"
        echo "    $0 <cmd> <name>"
    } >&2
}

# --- Question 2 : le script ---
# Il faut exactement 2 arguments ($# = nombre d'arguments)
if [ $# -ne 2 ] ; then
    # Message d'aide sur la sortie d'erreur
    usage
    # Statut d'erreur
    exit 1
fi

# Les deux arguments sont des commandes : impossible de choisir
if is_a_command "$1" && is_a_command "$2" ; then
    # >&2 : le message part sur stderr, pas sur stdout
    echo "error: two commands provided" >&2
    exit 2
fi

# Aucun des deux n'est une commande
if ! is_a_command "$1" && ! is_a_command "$2" ; then
    echo "error: no command provided" >&2
    exit 3
fi

# Ici, exactement un des deux arguments est une commande.
if is_a_command "$1" ; then
    # Ordre "<cmd> <name>" : on inverse.
    # exec : le shell est remplacé par service, le statut du script est
    # donc celui de service. Guillemets : chaque argument reste intact.
    exec service "$2" "$1"
else
    # Ordre "<name> <cmd>" : déjà le bon ordre
    exec service "$1" "$2"
fi
