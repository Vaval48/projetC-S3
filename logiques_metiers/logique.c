#include "donnees/robot/robot.h"
#include "donnees/carte/carte.h"
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
//a utiliser sur des copies de carte , on veut garder la carte d'origine pour ne pas écraser de caractères des couloirs//
char * ajoutDesRobotsCarte(char * carte, Robot * listeRobots, int longueurCarte, int largeurCarte){
    if (carte == NULL){
        return NULL;
    }

    Robot * tmp = listeRobots;
    while (tmp != NULL){
        int x = tmp->x;
        int y = tmp->y;
        //gros if pour tester les cases valides de la carte pour le robot//
        if (x >= 0 && x < longueurCarte && y >= 0 && y < largeurCarte && (carte[indiceCarte(x, y, longueurCarte)] == '>' ||carte[indiceCarte(x, y, longueurCarte)] == '<' ||carte[indiceCarte(x, y, longueurCarte)] == '^' ||carte[indiceCarte(x, y, longueurCarte)] == 'v')){
            carte[indiceCarte(x, y, longueurCarte)] = 'R';
        } else {
            printf("robot %s hors de la carte (%d, %d)\n", tmp->id, x, y);
        }

        tmp = tmp->suivant;
    }
    return carte;
}

void deplacementRobot(const char * carte, Robot * listeRobots, int longueurCarte, int largeurCarte){
    Robot * r = listeRobots;

    while (r != NULL){
        int nx = r->x;
        int ny = r->y;

        switch (carte[indiceCarte(r->x, r->y, longueurCarte)]){
            case '>':
                nx = r->x + 1;
                break;
            case '<':
                nx = r->x - 1;
                break;
            case '^':
                ny = r->y - 1;
                break;
            case 'v':
                ny = r->y + 1;
                break;
            default:
                break;
        }

        // on applique le déplacement seulement s'il reste dans la carte
        if ((nx != r->x || ny != r->y)
            && nx >= 0 && nx < longueurCarte
            && ny >= 0 && ny < largeurCarte){
            r->x = nx;
            r->y = ny;
        }

        r = r->suivant;
    }
}

void simulationRobots(const char * carteOrigine, Robot * listeRobots, int longueurCarte, int largeurCarte, int tickMax, float vitesse){
    int taille = longueurCarte * largeurCarte;
    char * copie = malloc(taille);
    if (copie == NULL){
        return;
    }

    for (int tick = 0; tick < tickMax; tick++){
        memcpy(copie, carteOrigine, taille);

        ajoutDesRobotsCarte(copie, listeRobots, longueurCarte, largeurCarte);
        system("clear");
        printf("Tick %d\n", tick);
        affichageCarte(copie, longueurCarte, largeurCarte);
        printf("\n");

        deplacementRobot(carteOrigine, listeRobots, longueurCarte, largeurCarte);
        sleep(vitesse);
    }

    free(copie);
}


