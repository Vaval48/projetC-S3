#ifndef GENERATEUR_ROBOT_H
#define GENERATEUR_ROBOT_H

#include "donnees/robot/robot.h"

typedef struct {
    int x;
    int y;
} Position_robot;

int lireCasesRobots(const char *chemin, Position_robot **cases);
Robot *creerRobots(int nbRobots);
void placerRobots(Robot *robots, int nbRobots, Position_robot *cases, int nbCases);
int ecrireRobots(const char *chemin, Robot *robots, int nbRobots);
void generateurRobot(const char *dossier);

#endif
