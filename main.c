#include <stdio.h>
#include <unistd.h>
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

    char * copie = malloc(longueur * largeur);       // allocation
    if (copie == NULL){
        free(carte);
        return 1;
    }

    // état initial
    memcpy(copie, carte, longueur * largeur);
    ajoutDesRobotsCarte(copie, listeRobot, longueur, largeur);
    affichageCarte(copie, longueur, largeur);

    // un déplacement, lecture des flèches sur la carte d'origine
    deplacementRobot(carte, listeRobot, longueur, largeur);

    // nouvel état
    memcpy(copie, carte, longueur * largeur);
    ajoutDesRobotsCarte(copie, listeRobot, longueur, largeur);
    affichageCarte(copie, longueur, largeur);

    free(copie);
    free(carte);
    libereListeCommandes(listeCommande);
    return 0;
}