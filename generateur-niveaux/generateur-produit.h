#ifndef GENERATEUR_PRODUIT_H
#define GENERATEUR_PRODUIT_H

typedef struct {
    int x;
    int y;
} Position_produit;

typedef struct {
    char reference[10];
    char nom[80];
    float poids;
    char categorie[20];
    int x;
    int y;
    int stock;
} Produit;

int lireEtageres(const char *chemin, Position_produit **etageres);
Produit *creerProduits(int nbProduits);
void placerProduits(Produit *produits, int nbProduits, Position_produit *etageres, int nbEtageres);
int ecrireProduits(const char *chemin, Produit *produits, int nbProduits);
void generateurProduit();

#endif