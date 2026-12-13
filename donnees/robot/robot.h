#ifndef ROBOT_H
#define ROBOT_H
 
#include <stdio.h>
typedef struct Robot Robot;
typedef struct Produit Produit;
typedef struct Commande Commande;
typedef struct Station Station;
typedef struct Entrepot Entrepot;
typedef struct ElementPile ElementPile;
typedef struct LigneCommande LigneCommande;
 
typedef enum{
    LEGER,
    STANDARD,
    LOURD
}TYPE_ROBOT;
 
typedef enum{
    LIBRE,
    EN_MISSION,
    EN_LIVRAISON,   // nouveau : le robot va déposer sa charge en zone P
    EN_ATTENTE,
    EN_CHARGE,
    EN_PANNE
}ETAT_ROBOT;
 
 
struct Robot{
    char id[10];
    TYPE_ROBOT type;
    ETAT_ROBOT etat;
    int x;
    int y;
    float batterie;               // en %, décimale : un robot perd 0,1 à 0,3 % par case
    ETAT_ROBOT etatAvant;
    float charge; //charge en kg (!= de batterie)
    int distance;                 // cases parcourues depuis le début (statistiques)
    Robot * suivant;
    ElementPile * bac;
    Commande * commande;          // commande en cours (NULL si aucune)
    LigneCommande * ligne;        // ligne en cours (NULL si aucune)
};
 
Robot * ajoutRobot(Robot * liste, const char * id, TYPE_ROBOT type, int x, int y, float batterie);
Robot * creationListeRobot(FILE * robot);
void afficheListeRobot(Robot * liste);
int convertirTypeRobot(const char * texte, TYPE_ROBOT * type);
 
#endif