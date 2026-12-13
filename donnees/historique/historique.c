#include <stdio.h>
#include <stdlib.h>
#include "donnees/historique/historique.h"

void historiqueInit(Historique * h, Robot * robots, Commande * commandes, Produit * produits){
    h->debut = NULL;
    h->fin = NULL;
    h->courant = NULL;
    h->taille = 0;
    h->nbRobots = 0;
    h->nbCommandes = 0;
    h->nbProduits = 0;
    for (Robot * r = robots; r != NULL; r = r->suivant){
        h->nbRobots++;
    }
    for (Commande * c = commandes; c != NULL; c = c->suivant){
        h->nbCommandes++;
    }
    for (Produit * p = produits; p != NULL; p = p->suivant){
        h->nbProduits++;
    }
}

static void libereNoeud(NoeudHisto * n){
    free(n->robots);
    free(n->commandes);
    free(n->stocks);
    free(n);
}

// ajoute le tick à la fin de la liste et le prend comme tick courant
int historiqueAjouter(Historique * h, int tick, int ticksDepuisPanne, Robot * robots, Commande * commandes, Produit * produits){
    NoeudHisto * n = malloc(sizeof(NoeudHisto));
    if (n == NULL){
        return 0;
    }
    n->robots = malloc(sizeof(EtatRobot) * (h->nbRobots + 1));
    n->commandes = malloc(sizeof(EtatCommande) * (h->nbCommandes + 1));
    n->stocks = malloc(sizeof(int) * (h->nbProduits + 1));
    if (n->robots == NULL || n->commandes == NULL || n->stocks == NULL){
        libereNoeud(n);
        return 0;
    }
    n->tick = tick;
    n->ticksDepuisPanne = ticksDepuisPanne;

    int i = 0;
    for (Robot * r = robots; r != NULL; r = r->suivant){
        n->robots[i].x = r->x;
        n->robots[i].y = r->y;
        n->robots[i].batterie = r->batterie;
        n->robots[i].charge = r->charge;
        n->robots[i].distance = r->distance;
        n->robots[i].etat = r->etat;
        n->robots[i].etatAvant = r->etatAvant;
        n->robots[i].commande = r->commande;
        n->robots[i].ligne = r->ligne;
        i++;
    }
    i = 0;
    for (Commande * c = commandes; c != NULL; c = c->suivant){
        n->commandes[i].etat = c->etat;
        n->commandes[i].tickFin = c->tick_fin;
        n->commandes[i].station = c->station_affectee;
        i++;
    }
    i = 0;
    for (Produit * p = produits; p != NULL; p = p->suivant){
        n->stocks[i] = p->stock;
        i++;
    }

    // si on avait reculé, les ticks "du futur" ne sont plus valables : on les supprime
    while (h->fin != NULL && h->fin != h->courant){
        NoeudHisto * ancien = h->fin;
        h->fin = ancien->precedent;
        h->fin->suivant = NULL;
        libereNoeud(ancien);
        h->taille--;
    }

    n->precedent = h->fin;
    n->suivant = NULL;
    if (h->fin == NULL){
        h->debut = n;
    } else {
        h->fin->suivant = n;
    }
    h->fin = n;
    h->courant = n;
    h->taille++;

    // plus de 300 ticks : on supprime le plus ancien
    if (h->taille > HISTORIQUE_MAX){
        NoeudHisto * vieux = h->debut;
        h->debut = vieux->suivant;
        h->debut->precedent = NULL;
        libereNoeud(vieux);
        h->taille--;
    }
    return 1;
}

// recopie l'état mémorisé dans les vrais robots, commandes et produits
static void restaurer(NoeudHisto * n, Robot * robots, Commande * commandes, Produit * produits){
    int i = 0;
    for (Robot * r = robots; r != NULL; r = r->suivant){
        r->x = n->robots[i].x;
        r->y = n->robots[i].y;
        r->batterie = n->robots[i].batterie;
        r->charge = n->robots[i].charge;
        r->distance = n->robots[i].distance;
        r->etat = n->robots[i].etat;
        r->etatAvant = n->robots[i].etatAvant;
        r->commande = n->robots[i].commande;
        r->ligne = n->robots[i].ligne;
        i++;
    }
    i = 0;
    for (Commande * c = commandes; c != NULL; c = c->suivant){
        c->etat = n->commandes[i].etat;
        c->tick_fin = n->commandes[i].tickFin;
        c->station_affectee = n->commandes[i].station;
        i++;
    }
    i = 0;
    for (Produit * p = produits; p != NULL; p = p->suivant){
        p->stock = n->stocks[i];
        i++;
    }
}

// renvoie 0 s'il n'y a pas de tick précédent
int historiqueReculer(Historique * h, Robot * robots, Commande * commandes, Produit * produits){
    if (h->courant == NULL || h->courant->precedent == NULL){
        return 0;
    }
    h->courant = h->courant->precedent;
    restaurer(h->courant, robots, commandes, produits);
    return 1;
}

// renvoie 0 s'il n'y a pas de tick suivant
int historiqueAvancer(Historique * h, Robot * robots, Commande * commandes, Produit * produits){
    if (h->courant == NULL || h->courant->suivant == NULL){
        return 0;
    }
    h->courant = h->courant->suivant;
    restaurer(h->courant, robots, commandes, produits);
    return 1;
}

void historiqueLibere(Historique * h){
    NoeudHisto * n = h->debut;
    while (n != NULL){
        NoeudHisto * suivant = n->suivant;
        libereNoeud(n);
        n = suivant;
    }
    h->debut = NULL;
    h->fin = NULL;
    h->courant = NULL;
    h->taille = 0;
}