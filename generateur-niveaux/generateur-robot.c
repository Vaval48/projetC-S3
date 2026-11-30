#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include "donnees/robot/robot.h"
#include "generateur-robot.h"


int verificationCase(int x, int y) {
    if (x < 0) //faire generateur-carte.c avant
}

void generateurRobot(int nombreRobot) {
    FILE *fic = fopen(" ../scenarios/robots.csv", "w");
    if (fic == NULL){
        printf("Erreur lors de la création du fichier\n");
        return;
    }

    fprintf(fic, "id;type;x;y;batterie\n");
    for (int i = 0; i < nombreRobot; i++){

        char id[10];
        int numero = i + 1;
        sprintf(id, "R%02d", numero);
        
        //Generation aléatoire pour le type de robot
        TYPE_ROBOT type = rand() % 3;
        if (type == 2) {
            type = LOURD;
        }
        if (type == 1) {
            type = STANDARD;
        }
        if (type == 0) {
            type = LEGER;
        }

        //Generation aléatoire pour les coordonnées du robot


    }
    
}

