#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "menus/menus.h"
#include "donnees/robot/robot.h"
#include "donnees/produit/produit.h"
#include "donnees/commande/commande.h"
#include "donnees/carte/carte.h"
#include "logiques_metiers/logique.h"
#include "donnees/validation/validation.h"
#include "generateur-niveaux/generateur-scenario.h"

#define TICKS_MAX 500000

static FILE * ouvrir(const char * dossier, const char * nom){
    char chemin[200];
    snprintf(chemin, sizeof(chemin), "%s/%s", dossier, nom);
    FILE * f = fopen(chemin, "r");
    if (f == NULL){
        printf("Erreur : impossible d'ouvrir %s\n", chemin);
    }
    return f;
}

static void libereListeRobot(Robot * r){
    while (r != NULL){
        Robot * suivant = r->suivant;
        free(r);
        r = suivant;
    }
}

static void libereListeProduit(Produit * p){
    while (p != NULL){
        Produit * suivant = p->suivant;
        free(p->nom);
        free(p);
        p = suivant;
    }
}

static int erreurScenario = 0;

static void lancerSimulation(Config * cfg){
    const char * dossier = dossierNiveau(cfg->niveau);

    if (cfg->aleatoire){
        dossier = "scenarios/aleatoire";
        genererScenarioAleatoire(dossier);
    }

    if (validerScenario(dossier) > 0){
        printf("Scenario invalide : simulation annulee.\n");
        erreurScenario = 1;
        attendreEntree();
        return;
    }

    FILE * fCarte = ouvrir(dossier, "carte.txt");
    FILE * fRobots = ouvrir(dossier, "robots.csv");
    FILE * fProduits = ouvrir(dossier, "produits.csv");
    FILE * fCommandes = ouvrir(dossier, "commandes.csv");

    Robot * robots = NULL;
    Produit * produits = NULL;
    Commande * commandes = NULL;
    char * carte = NULL;
    int longueur = 0, largeur = 0;

    if (fCarte != NULL && fRobots != NULL && fProduits != NULL && fCommandes != NULL){
        robots = creationListeRobot(fRobots);
        produits = creationListeProduit(fProduits);
        commandes = creationListeCommande(fCommandes);
        carte = creationListeCarte(fCarte, &longueur, &largeur);
    }
    if (fCarte != NULL) fclose(fCarte);
    if (fRobots != NULL) fclose(fRobots);
    if (fProduits != NULL) fclose(fProduits);
    if (fCommandes != NULL) fclose(fCommandes);

    if (carte != NULL){
        simulationRobots(carte, robots, commandes, produits, longueur, largeur,
                         TICKS_MAX, cfg->vitesse, cfg->affichage, cfg->pauseTous);
    } else {
        printf("Impossible de lancer ce scenario.\n");
    }
    attendreEntree();

    free(carte);
    libereListeRobot(robots);
    libereListeProduit(produits);
    libereListeCommandes(commandes);
}

int main(){
    srand(time(NULL));

    Config cfg;
    configDefaut(&cfg);

    while (menuPrincipal(&cfg)){
        lancerSimulation(&cfg);
    }
    printf("\nAu revoir !\n");
    return erreurScenario ? 1 : 0;
}