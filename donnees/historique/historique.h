#ifndef HISTORIQUE_H
#define HISTORIQUE_H

#include "donnees/robot/robot.h"
#include "donnees/produit/produit.h"
#include "donnees/commande/commande.h"

#define HISTORIQUE_MAX 300

typedef struct{
    int x;
    int y;
    float batterie;
    float charge;
    int distance;
    ETAT_ROBOT etat;
    ETAT_ROBOT etatAvant;
    Commande * commande;
    LigneCommande * ligne;
}EtatRobot;

typedef struct{
    ETAT_COMMANDE etat;
    int tickFin;
    Station * station;
}EtatCommande;

typedef struct NoeudHisto NoeudHisto;

struct NoeudHisto{
    int tick;
    int ticksDepuisPanne;
    EtatRobot * robots;          // un élément par robot (même ordre que la liste)
    EtatCommande * commandes;    // un élément par commande
    int * stocks;                // un élément par produit
    NoeudHisto * precedent;
    NoeudHisto * suivant;
};

typedef struct{
    NoeudHisto * debut;          // tick le plus ancien
    NoeudHisto * fin;            // tick le plus récent
    NoeudHisto * courant;        // tick affiché
    int taille;
    int nbRobots;
    int nbCommandes;
    int nbProduits;
}Historique;

void historiqueInit(Historique * h, Robot * robots, Commande * commandes, Produit * produits);
int historiqueAjouter(Historique * h, int tick, int ticksDepuisPanne, Robot * robots, Commande * commandes, Produit * produits);
int historiqueReculer(Historique * h, Robot * robots, Commande * commandes, Produit * produits);
int historiqueAvancer(Historique * h, Robot * robots, Commande * commandes, Produit * produits);
void historiqueLibere(Historique * h);

#endif