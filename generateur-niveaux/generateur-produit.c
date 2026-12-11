#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include "generateur-niveaux/generateur-produit.h"

#define MAX_PRODUITS 400
#define MAX_STOCK 75
#define MAX_NOM 80
#define MAX_CATEGORIE 20

typedef struct {
    char nom[MAX_NOM];
    char categorie[MAX_CATEGORIE];
    float poids;
} ModeleProduit;

ModeleProduit modeles[] = { //TABLEAU DE STRUCTURE DES PRODUITS
    {"Parfum standard", "FRAGILE", 1.3},
    {"Batterie rouge", "STANDARD", 2.1},
    {"Miroir blanc", "FRAGILE", 3.2},
    {"Etagere bois", "VOLUMINEUX", 113.2},
    {"Pot de peinture XL", "STANDARD", 31.4},
    {"Parfum rouge", "FRAGILE", 2.3},
    {"Livre mini", "STANDARD", 7.8},
    {"Rouleau de scotch verre", "STANDARD", 22.3},
    {"Machine a laver lot de 3", "VOLUMINEUX", 115.8},
    {"Vase rouge", "FRAGILE", 3.6},
    {"Pneu standard", "VOLUMINEUX", 35.1},
    {"Pot de peinture bleu", "STANDARD", 0.9},
    {"Sac a dos bleu", "STANDARD", 19.1},
    {"Lampe noir", "FRAGILE", 3.6},
    {"Table basse compact", "VOLUMINEUX", 105.0},
    {"Rouleau de scotch luxe", "STANDARD", 12.2},
    {"Parfum pro", "FRAGILE", 1.2},
    {"Chaise rouge", "VOLUMINEUX", 59.3},
    {"Table basse pro", "VOLUMINEUX", 75.1},
    {"Micro-ondes lot de 3", "STANDARD", 5.0},
    {"Machine a laver eco", "VOLUMINEUX", 25.6},
    {"Chaise noir", "VOLUMINEUX", 31.8},
    {"Tasse verre", "STANDARD", 31.5},
    {"Tournevis compact", "STANDARD", 2.3},
    {"Machine a laver mini", "VOLUMINEUX", 68.6},
    {"Tapis XL", "VOLUMINEUX", 52.7},
    {"Jouet en bois luxe", "STANDARD", 3.6},
    {"Cadre photo pliable", "FRAGILE", 6.9},
    {"Tapis noir", "VOLUMINEUX", 116.0},
    {"Aspirateur XL", "STANDARD", 1.7},
    {"Parfum inox", "FRAGILE", 2.6},
    {"Carton de papier bleu", "STANDARD", 0.1},
    {"Tasse noir", "STANDARD", 1.7},
    {"Clavier inox", "STANDARD", 2.8},
    {"Verre a pied rouge", "FRAGILE", 7.8},
    {"Carton de papier rouge", "STANDARD", 1.7},
    {"Ventilateur pro", "STANDARD", 2.3},
    {"Puzzle mini", "STANDARD", 1.0},
    {"Vase inox", "FRAGILE", 2.1},
    {"Trottinette bois", "VOLUMINEUX", 106.8},
    {"Gourde lot de 3", "STANDARD", 17.6}
};

#define NB_MODELES (sizeof(modeles) / sizeof(ModeleProduit))

int lireEtageres(const char *chemin, Position_produit **etageres){
    FILE *ficCarte = fopen(chemin, "r");
    if (ficCarte == NULL){
        printf("Erreur lors de l'ouverture de la carte\n");
        return -1;
    }

    int largeur;
    int hauteur;

    if (fscanf(ficCarte, "%d %d", &largeur, &hauteur) != 2){
        printf("Erreur de lecture des dimensions\n");
        fclose(ficCarte);
        return -1;
    }

    if (largeur <= 0 ||hauteur <= 0){
        printf("Dimensions invalides\n");
        fclose(ficCarte);
        return -1;
    }

    *etageres = malloc(largeur * hauteur * sizeof(Position_produit));
    if (*etageres == NULL){
        printf("Erreur d'allocation memoire\n");
        fclose(ficCarte);
        return -1;
    }

    int nbEtageres = 0;
    char ligne[100];

    fgets(ligne, sizeof(ligne), ficCarte);

    for (int y = 0; y < hauteur; y++){
        if (fgets(ligne, sizeof(ligne), ficCarte) == NULL){
            printf("Erreur de lecture de carte\n");
            free(*etageres);
            *etageres = NULL;
            fclose(ficCarte);
            return -1;
        }

        for (int x = 0; x < largeur; x++){
            if (ligne[x] == 'S'){
                (*etageres)[nbEtageres].x = x;
                (*etageres)[nbEtageres].y = y;
                nbEtageres++;
            }
        }
    }

    fclose(ficCarte);
    return nbEtageres;
}

ProduitGen *creerProduits(int nbProduits){
    if (nbProduits <= 0 || nbProduits > MAX_PRODUITS){
        printf("Le nombre de produits est invalide\n");
        return NULL;
    }

    ProduitGen *produits = malloc(nbProduits * sizeof(ProduitGen));
    if (produits == NULL){
        printf("Erreur d'allocation memoire\n");
        return NULL;
    }

    for (int i = 0; i < nbProduits; i++){
        ModeleProduit modele = modeles[rand() % NB_MODELES];

        sprintf(produits[i].reference, "P%04d", i + 1);
        strcpy(produits[i].nom, modele.nom);
        strcpy(produits[i].categorie, modele.categorie);
        produits[i].poids = modele.poids;
        produits[i].stock = rand() % (MAX_STOCK + 1);
        produits[i].x = -1;
        produits[i].y = -1;
    }
    return produits;
}

void placerProduits(ProduitGen *produits, int nbProduits, Position_produit *etageres, int nbEtageres){
    if (produits == NULL || etageres == NULL || nbProduits <= 0 || nbEtageres <= 0){
        printf("Probleme avec le nombre de produit ou d'etagere\n");
        return;
    }

    for (int i = 0; i < nbProduits; i++){
        int position_etagere = rand() % nbEtageres;
        produits[i].x = etageres[position_etagere].x;
        produits[i].y = etageres[position_etagere].y;
    }
}


int ecrireProduits(const char *chemin, ProduitGen *produits, int nbProduits){
    FILE *ficProduit = fopen(chemin, "w");
    if (ficProduit == NULL){
        printf("Erreur lors de la creation du fichier produits.csv\n");
        return 0;
    }

    fprintf(ficProduit, "reference;nom;poids_kg;categorie;x;y;stock\n");

    for (int i = 0; i < nbProduits; i++){
        fprintf(ficProduit, "%s;%s;%.1f;%s;%d;%d;%d\n", 
            produits[i].reference, produits[i].nom, 
            produits[i].poids, produits[i].categorie, 
            produits[i].x, produits[i].y, produits[i].stock);
    }

    fclose(ficProduit);
    return 1;
}

void generateurProduit(const char *dossier){
    char chemin[200];
    snprintf(chemin, sizeof(chemin), "%s/carte.txt", dossier);
    Position_produit *etageres = NULL;
    int nbEtageres = lireEtageres(chemin, &etageres);

    if (nbEtageres < 0){
        return;
    }
    if (nbEtageres == 0){
        printf("Aucune etagere trouvee\n");
        free(etageres);
        return;
    }

    //Le nombre de produits est entre (nbEtageres) et (MAX_PRODUITS)
    int minimumNbProduits = nbEtageres;
    if (minimumNbProduits > MAX_PRODUITS){
        minimumNbProduits = MAX_PRODUITS;
    }
    int nbProduits = minimumNbProduits + rand() % (MAX_PRODUITS - minimumNbProduits + 1);

    ProduitGen *produits = creerProduits(nbProduits);
    if (produits == NULL){
        free(etageres);
        return;
    }

    placerProduits(produits, nbProduits, etageres, nbEtageres);

    snprintf(chemin, sizeof(chemin), "%s/produits.csv", dossier);
    ecrireProduits(chemin, produits, nbProduits);

    free(produits);
    free(etageres);
}