#include <stdio.h>
#include <stdlib.h>
#include "donnees/produit/produit.h"
#include "generateur-niveaux/generateur-commande.h"

#define MIN_COMMANDES 20
#define MAX_COMMANDES 60

// renvoie un produit au hasard parmi ceux qui ont du stock (NULL s'il n'y en a aucun)
static Produit * produitAuHasard(Produit * liste){
    int nbEnStock = 0;
    for (Produit * p = liste; p != NULL; p = p->suivant){
        if (p->stock > 0){
            nbEnStock++;
        }
    }
    if (nbEnStock == 0){
        return NULL;
    }

    int choix = rand() % nbEnStock;
    for (Produit * p = liste; p != NULL; p = p->suivant){
        if (p->stock > 0){
            if (choix == 0){
                return p;
            }
            choix--;
        }
    }
    return NULL;
}

void generateurCommande(const char *dossier){
    char chemin[200];
    snprintf(chemin, sizeof(chemin), "%s/produits.csv", dossier);
    FILE *fProduits = fopen(chemin, "r");
    if (fProduits == NULL){
        printf("Erreur : produits.csv introuvable\n");
        return;
    }
    Produit *produits = creationListeProduit(fProduits);
    fclose(fProduits);

    snprintf(chemin, sizeof(chemin), "%s/commandes.csv", dossier);
    FILE *fic = fopen(chemin, "w");
    if (fic == NULL){
        printf("Erreur lors de la creation de commandes.csv\n");
        return;
    }
    fprintf(fic, "id;tick_arrivee;priorite;echeance;lignes\n");

    int nbCommandes = MIN_COMMANDES + rand() % (MAX_COMMANDES - MIN_COMMANDES + 1);
    int tick = 0;

    for (int i = 1; i <= nbCommandes; i++){
        int express = (rand() % 5 == 0);          // 1 commande sur 5 est express
        int echeance;
        if (express){
            echeance = tick + 80 + rand() % 120;
        } else {
            echeance = tick + 250 + rand() % 400;
        }
        fprintf(fic, "C%04d;%d;%s;%d;", i, tick, express ? "EXPRESS" : "STANDARD", echeance);

        int nbLignes = 1 + rand() % 3;
        for (int l = 0; l < nbLignes; l++){
            Produit *p = produitAuHasard(produits);
            if (p == NULL){
                break;
            }
            int quantiteMax = 3;
            if (p->stock < quantiteMax){
                quantiteMax = p->stock;
            }
            if (l > 0){
                fprintf(fic, "|");
            }
            fprintf(fic, "%sx%d", p->reference, 1 + rand() % quantiteMax);
        }
        fprintf(fic, "\n");
        tick += rand() % 15;
    }
    fclose(fic);

    while (produits != NULL){                      // libération de la liste
        Produit *suivant = produits->suivant;
        free(produits->nom);
        free(produits);
        produits = suivant;
    }
}