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
    float vitesse= 0;
    while (vitesse < 0.5 || vitesse > 10){
    printf("Entrez la vitesse de simulation entre 0.5 et 10 (en ticks par seconde) : ");
    if (scanf("%f", &vitesse) != 1){
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {}   // vide la saisie invalide
        vitesse = 0;
    }
    }
    Robot * listeRobot = creationListeRobot(fopen("scenarios/02_petit/robots.csv","r"));
    Produit * listeProduit = creationListeProduit(fopen("scenarios/02_petit/produits.csv","r"));
    Commande * listeCommande = creationListeCommande(fopen("scenarios/02_petit/commandes.csv","r"));
    afficheListeRobot(listeRobot);
    afficherListeCommandes(listeCommande);

    int longueur, largeur;
    char * carte = creationListeCarte(fopen("scenarios/02_petit/carte.txt","r"), &longueur, &largeur);
    if (carte == NULL){
        return 1;
    }

    // simulation sur 1300 ticks
    simulationRobots(carte, listeRobot, listeCommande, listeProduit, longueur, largeur, 100000, vitesse);

    free(carte);
    libereListeCommandes(listeCommande);
    return 0;
}