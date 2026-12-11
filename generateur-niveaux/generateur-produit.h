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
} ProduitGen;

int lireEtageres(const char *chemin, Position_produit **etageres);
ProduitGen *creerProduits(int nbProduits);
void placerProduits(ProduitGen *produits, int nbProduits, Position_produit *etageres, int nbEtageres);
int ecrireProduits(const char *chemin, ProduitGen *produits, int nbProduits);
void generateurProduit(const char *dossier);

#endif