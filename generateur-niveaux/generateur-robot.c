
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "generateur-niveaux/generateur-robot.h"

#define MIN_ROBOTS 3
#define MAX_ROBOTS 6

int lireCasesRobots(const char *chemin, Position_robot **cases){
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

    if (largeur <= 0 || hauteur <= 0){
        printf("Dimensions de carte invalides\n");
        fclose(ficCarte);
        return -1;
    }

    *cases = malloc(largeur * hauteur * sizeof(Position_robot));
    if (*cases == NULL){
        printf("Erreur d'allocation memoire\n");
        fclose(ficCarte);
        return -1;
    }

    int nbCases = 0;
    char ligne[100];

    fgets(ligne, sizeof(ligne), ficCarte);

    for (int y = 0; y < hauteur; y++){
        if (fgets(ligne, sizeof(ligne), ficCarte) == NULL){
            printf("Erreur de lecture de carte\n");
            free(*cases);
            *cases = NULL;
            fclose(ficCarte);
            return -1;
        }

        for (int x = 0; x < largeur; x++){
            char c = ligne[x];

            if (c == '<' || c == '>' || c == '^' || c == 'v'){
                (*cases)[nbCases].x = x;
                (*cases)[nbCases].y = y;
                nbCases++;
            }
        }
    }

    fclose(ficCarte);
    return nbCases;
}

Robot *creerRobots(int nbRobots){
    if (nbRobots < MIN_ROBOTS || nbRobots > MAX_ROBOTS){ 
        return NULL;
    }

    Robot *robots = malloc(nbRobots * sizeof(Robot));
    if (robots == NULL){
        printf("Erreur d'allocation memoire\n");
        return NULL;
    }

    for (int i = 0; i < nbRobots; i++){
        snprintf(robots[i].id, sizeof(robots[i].id), "R%02d", i + 1);

        int robotType = rand() % 3;
        if (robotType == 0){
            robots[i].type = LOURD;
        }

        else if (robotType == 1){
            robots[i].type = STANDARD;
        }
        else{
            robots[i].type = LEGER;
        }

        robots[i].etat = LIBRE;
        robots[i].batterie = 10 * (5 + rand() % 6);
        robots[i].charge = 0.0;

        robots[i].x = -1;
        robots[i].y = -1;

        robots[i].suivant = NULL;
        robots[i].bac = NULL;
        robots[i].commande = NULL;
        robots[i].ligne = NULL;
    }

    return robots;
}

void placerRobots(Robot *robots, int nbRobots, Position_robot *cases, int nbCases){

    if (robots == NULL || cases == NULL ||
        nbRobots < MIN_ROBOTS || nbRobots > nbCases){
        return;
    }

    for (int i = 0; i < nbRobots; i++){
        int choix = i + rand() % (nbCases - i);

        Position_robot temp = cases[i];
        cases[i] = cases[choix];
        cases[choix] = temp;

        robots[i].x = cases[i].x;
        robots[i].y = cases[i].y;
    }
}

int ecrireRobots(const char *chemin, Robot *robots, int nbRobots){
    FILE *ficRobot = fopen(chemin, "w");
    if (ficRobot == NULL){
        printf("Erreur lors de la creation du fichier robots.csv\n");
        return 0;
    }

    fprintf(ficRobot, "id;type;x;y;batterie\n");

    for (int i = 0; i < nbRobots; i++){
        const char *type;

        if (robots[i].type == LEGER){
            type = "LEGER";
        }
        else if (robots[i].type == STANDARD){
            type = "STANDARD";
        }
        else{
            type = "LOURD";
        }

        fprintf(ficRobot, "%s;%s;%d;%d;%.0f\n",
                robots[i].id, type, robots[i].x,
                robots[i].y, robots[i].batterie);
    }

    fclose(ficRobot);
    return 1;
}

void generateurRobot(const char *dossier){
    char chemin[200];
    snprintf(chemin, sizeof(chemin), "%s/carte.txt", dossier);
    Position_robot *cases = NULL;
    int nbCases = lireCasesRobots(chemin, &cases);

    if (nbCases < 0){
        return;
    }

    if (nbCases == 0){
        printf("Aucune case de deplacement trouvee\n");
        free(cases);
        return;
    }

    int nbRobots = MIN_ROBOTS + rand() % (MAX_ROBOTS - MIN_ROBOTS + 1);

    if (nbRobots > nbCases){
        nbRobots = nbCases;
    }

    Robot *robots = creerRobots(nbRobots);
    if (robots == NULL){
        free(cases);
        return;
    }

    placerRobots(robots, nbRobots, cases, nbCases);

    snprintf(chemin, sizeof(chemin), "%s/robots.csv", dossier);
    ecrireRobots(chemin, robots, nbRobots);

    free(robots);
    free(cases);
}
