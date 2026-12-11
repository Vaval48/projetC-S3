#include "generateur-niveaux/generateur-scenario.h"
#include "generateur-niveaux/generateur-carte.h"
#include "generateur-niveaux/generateur-robot.h"
#include "generateur-niveaux/generateur-produit.h"
#include "generateur-niveaux/generateur-commande.h"

void genererScenarioAleatoire(const char *dossier){
    generateurCarte(dossier);
    generateurRobot(dossier);
    generateurProduit(dossier);
    generateurCommande(dossier);
}