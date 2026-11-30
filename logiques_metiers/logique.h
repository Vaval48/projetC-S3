#include "donnees/robot/robot.h"
char * ajoutDesRobotsCarte(char * carte, Robot * listeRobots, int longueurCarte, int largeurCarte);
void deplacementRobot(const char * carte, Robot * listeRobots, int longueurCarte, int largeurCarte);
void simulationRobots(const char * carteOrigine, Robot * listeRobots, int longueurCarte, int largeurCarte, int tickMax,float vitesse);