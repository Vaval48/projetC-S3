#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "robot.h"

int convertirTypeRobot(const char * texte, TYPE_ROBOT * type){ //va regarder le texte du fichier csv pour assigner le type du robot//
    if (strcmp(texte, "LEGER") == 0){ // elle sert d'intermédiaire pour chnager le type du robot//
        *type = LEGER;
        return 1;
    }
    if (strcmp(texte, "STANDARD") == 0){
        *type = STANDARD;
        return 1;
    }
    if (strcmp(texte, "LOURD") == 0){
        *type = LOURD;
        return 1;
    }
    return 0;
}

const char * nomTypeRobot(TYPE_ROBOT t){ //va lire le type du robot pour le renvoyer sous forme de texte pour par exemple l'affichage//
    switch (t){
        case LEGER:    return "léger";
        case STANDARD: return "standard";
        case LOURD:    return "lourd";
        default:       return "inconnu";
    }
}

Robot * ajoutRobot(Robot * liste, const char * id, TYPE_ROBOT type, int x, int y, float batterie){//ajout classique d'un élément d'une liste chainée//
    Robot * nouveau = malloc(sizeof(Robot));
    if (nouveau == NULL){
        printf("erreur d'allocation\n");
        return liste;
    }

    strcpy(nouveau->id, id);
    nouveau->type = type;
    nouveau->x = x;
    nouveau->y = y;
    nouveau->batterie = batterie;
    nouveau->suivant = NULL;
    nouveau->etat = LIBRE;
    nouveau->charge = 0;
    nouveau->distance = 0;
    nouveau->bac = NULL;
    nouveau->commande = NULL;
    nouveau->ligne = NULL;
    nouveau->etatAvant = LIBRE;
    if (liste == NULL){
        return nouveau;
    }

    Robot * tmp = liste;
    while (tmp->suivant != NULL){
        tmp = tmp->suivant;
    }
    tmp->suivant = nouveau;

    return liste;
}

Robot * creationListeRobot(FILE * robot){
    if (robot == NULL){
        printf("erreur de création de la liste de robot\n");
        return NULL;
    }

    char id[10];
    char typeTexte[20];
    TYPE_ROBOT type;
    int x, y;
    float batterie;
    int c;
    Robot * tete = NULL;

    // on saute la première ligne (en-tête)
    while ((c = fgetc(robot)) != '\n' && c != EOF) {
    }

    while (fscanf(robot, " %9[^;];%19[^;];%d;%d;%f", id, typeTexte, &x, &y, &batterie) == 5){
        if (convertirTypeRobot(typeTexte, &type)){
            tete = ajoutRobot(tete, id, type, x, y, batterie);
        } else {
            printf("type de robot inconnu : %s (robot %s ignoré)\n", typeTexte, id);
        }
    }

    return tete;
}

void afficheListeRobot(Robot * liste){ // surtout pour tester le chargement
    if (liste == NULL){
        printf("Aucun robot chargé\n");
        return;
    }
    Robot * tmp = liste;
    while (tmp != NULL){
        printf("id : %s , type de robot : %s , x : %d , y : %d , batterie : %.1f\n",
               tmp->id, nomTypeRobot(tmp->type), tmp->x, tmp->y, tmp->batterie);
        tmp = tmp->suivant;
    }
}