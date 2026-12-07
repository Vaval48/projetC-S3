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

typedef struct {
    int x;
    int y;
} Position;

ModeleProduit modeles[] = {                 //TABLEAU DE STRUCTURE DES PRODUITS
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

void generateurProduit(){
    FILE *ficCarte = fopen("../scenarios/carte.txt", "r");
    if (ficCarte == NULL){
        printf("Erreur lors de l'ouverture de la carte\n");
        return;
    }

    int largeur;
    int hauteur;

    if(fscanf(ficCarte, "%d %d", &largeur, &hauteur) != 2){
        printf("Erreur de lecture des dimensions\n");
        fclose(ficCarte);
        return;
    }

    Position *etageres = malloc(largeur * hauteur * sizeof(Position));

    if (etageres == NULL){
        printf("Erreur d'allocation mémoire\n");
        fclose(ficCarte);
        return;
    }

    int nbEtageres = 0;
    char ligne[100];

    fgets(ligne, sizeof(ligne), ficCarte);

    for (int y = 0; y < hauteur; y++){
        if (fgets(ligne,sizeof(ligne), ficCarte) == NULL){
            printf("Erreur de lecture de carte");
            free(etageres);
            fclose(ficCarte);
            return;
        }

        for (int x = 0; x < largeur; x++){
            if (ligne[x] == 'S'){           //S => emplacement d'une etagere
                etageres[nbEtageres].x = x;
                etageres[nbEtageres].y = y;
                nbEtageres++;
            }
        }
    }
    fclose(ficCarte);
    
    if (nbEtageres == 0){
        printf("Aucune etagere trouvee\n");
        free(etageres);
        return;
    }

    int minimumNbProduits = nbEtageres;

    if (minimumNbProduits > MAX_PRODUITS){
        minimumNbProduits = MAX_PRODUITS;
    }

    //Le nombre de produits est entre (nbEtageres) et (MAX_PRODUITS)
    int nbProduits = minimumNbProduits + rand() % (MAX_PRODUITS - minimumNbProduits + 1); 

    FILE *ficProduit = fopen("../scenarios/produits.csv", "w");
    if (ficProduit == NULL){
        printf("Erreur lors de la création du fichier produits.csv\n");
        free(etageres);
        return;
    }

    fprintf(ficProduit, "reference;nom;poids_kg;categorie;x;y;stock\n");
    
    //Generation des produits
    for (int i = 0; i < nbProduits; i++){

        ModeleProduit modele = modeles[rand() % NB_MODELES];
        Position position = etageres[rand() % nbEtageres];

        //reference;nom;poids_kg;categorie;x;y;stock
        fprintf(ficProduit, "P%04d;%s;%.1f;%s;%d;%d;%d\n", i + 1, modele.nom, modele.poids, modele.categorie, position.x, position.y, rand() % (MAX_STOCK + 1));  


    }
    fclose(ficProduit);
    free(etageres);

    printf("%d produits generes\n", nbProduits);
}
