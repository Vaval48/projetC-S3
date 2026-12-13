#ifndef LOGIQUE_H
#define LOGIQUE_H
#define TICKS_BLOCAGE   20
#include "donnees/robot/robot.h"
#include "donnees/produit/produit.h"
#include "donnees/commande/commande.h"

char * ajoutDesRobotsCarte(char * carte, Robot * listeRobots, int longueurCarte, int largeurCarte);
Produit * rechercherProduitReference(Produit * liste, const char * ref);
void deplacementRobot(const char * carte, Robot * listeRobots, Produit * produits, int longueurCarte, int largeurCarte, int tick);
int estAdjacent(int x, int y, int ex, int ey);
int capaciteRobot(TYPE_ROBOT t);
void traiterMission(Robot * r, Produit * produits, int tick);
void traiterLivraison(Robot * r, const char * carte, int longueurCarte, int tick);
void simulationRobots(const char * carteOrigine, Robot * robots, Commande * commandes,
                      Produit * produits, int longueurCarte, int largeurCarte,
                      int tickMax, float vitesse, int affichage, int pauseTous);
int toutesCommandesTerminees(Commande *commandes);
void gestionBatterie(Robot * robots, const char * carte, int longueurCarte);
void preparerDistances(const char * carte, int longueur, int largeur);
void libererDistances(void);
void verifierMissionsRealisables(Robot * robots, const char * carte, Produit * produits,
                                 int longueur, int largeur, int tick);
#endif