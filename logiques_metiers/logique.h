#include "donnees/robot/robot.h"
char * ajoutDesRobotsCarte(char * carte, Robot * listeRobots, int longueurCarte, int largeurCarte);
void deplacementRobot(const char * carte, Robot * listeRobots, Produit * produits,int longueurCarte, int largeurCarte);
void simulationRobots(const char * carteOrigine, Robot * robots, Commande * commandes,Produit * produits, int longueurCarte, int largeurCarte,int tickMax, int vitesse);
void traiterMission(Robot * r, Produit * produits, int tick);
int capaciteRobot(TYPE_ROBOT t);
int estAdjacent(int x, int y, int ex, int ey);
Produit * rechercherProduitReference(Produit * liste, const char * ref);