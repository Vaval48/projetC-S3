#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include "generateur-niveaux/generateur-carte.h"

void generateurCarte(const char *dossier){
    char chemin[200];
    snprintf(chemin, sizeof(chemin), "%s/carte.txt", dossier);
    FILE *fic = fopen(chemin, "w");
    if (fic == NULL){
        printf("Erreur lors de la création du fichier\n");
        return;
    }

    int largeur = 20 + 3 * (rand() % 14); // largeur % 3 == 2 : derniere colonne = allee 'v'
    int hauteur = 9 + rand() % 22;

    fprintf(fic, "%d %d\n", largeur, hauteur);

    //1ere ligne
    for (int i = 0; i < largeur; i++){
        fprintf(fic, "#");
    }
    fprintf(fic, "\n");

    //ligne directionnelle haute
    fprintf(fic, "#");
    for (int i = 0; i < largeur - 3; i++){
        fprintf(fic, ">");
    }
    fprintf(fic, "v#\n");

    //lignes suivantes
    for (int j = 0; j < hauteur - 4; j++){

        //Premiere colonne, 1/4 chance d'avoir une case C
        if (rand() % 4 == 0){
            fprintf(fic, "C");
        }
        else{
            fprintf(fic, "#");
        }
        for(int i = 0; i < largeur - 2 ; i++){
            if (i == 0){
                fprintf(fic, "^");
            }
            else if (i % 3 == 2){
                fprintf(fic, "v");
            }
            else {
                fprintf(fic, "S");
            }
        }
        fprintf(fic, "#\n");
    }
    //ligne directionnelle basse
    fprintf(fic, "#^");
    for (int i = 0; i < largeur - 3; i ++){
        fprintf(fic, "<");
    }
    fprintf(fic, "#\n");

    //Derniere ligne (1/8 chance d'avoir une case P)
    for (int i = 0; i < largeur; i++){
        if (i > 0 && i < largeur - 1 && rand() % 8 == 0){
            fprintf(fic, "P");
        }
        else{
            fprintf(fic, "#");
        }
    }
    fprintf(fic, "\n");
    fclose(fic);
}