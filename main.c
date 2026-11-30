#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "menus/menus.h"
#include "donnees/robot/robot.h"
#include "donnees/produit/produit.h"
#include "donnees/commande/commande.h"
#include "donnees/carte/carte.h"
#include "logiques_metiers/logique.h"

int main(){
    Robot * listeRobot = creationListeRobot(fopen("scenarios/erreurs/e5_robot_sur_mur/robots.csv","r"));
    Commande * listeCommande = creationListeCommande(fopen("scenarios/01_exemple/commandes.csv","r"));
    afficheListeRobot(listeRobot);
    afficherListeCommandes(listeCommande);

    int longueur, largeur;
    char * carte = creationListeCarte(fopen("scenarios/erreurs/e5_robot_sur_mur/carte.txt","r"), &longueur, &largeur);
    if (carte == NULL){
        return 1;
    }

    // simulation sur 20 ticks
    simulationRobots(carte, listeRobot, longueur, largeur, 20);

    free(carte);
    libereListeCommandes(listeCommande);
    return 0;
}