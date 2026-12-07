#include "donnees/robot/robot.h"
#include "donnees/carte/carte.h"
#include "donnees/produit/produit.h"
#include "donnees/commande/commande.h"
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

// cases où un robot a le droit d'être : flèches + zone de dépôt P
static int estCaseRobot(char c){
    return c == '>' || c == '<' || c == '^' || c == 'v' || c == 'P';
}

//a utiliser sur des copies de carte , on veut garder la carte d'origine pour ne pas écraser de caractères des couloirs//
char * ajoutDesRobotsCarte(char * carte, Robot * listeRobots, int longueurCarte, int largeurCarte){
    if (carte == NULL){
        return NULL;
    }

    Robot * tmp = listeRobots;
    while (tmp != NULL){
        int x = tmp->x;
        int y = tmp->y;
        if (x >= 0 && x < longueurCarte && y >= 0 && y < largeurCarte
            && estCaseRobot(carte[indiceCarte(x, y, longueurCarte)])){
            carte[indiceCarte(x, y, longueurCarte)] = 'R';
        } else {
            printf("robot %s hors de la carte (%d, %d)\n", tmp->id, x, y);
        }
        tmp = tmp->suivant;
    }
    return carte;
}

Produit * rechercherProduitReference(Produit * liste, const char * ref){
    for (Produit * p = liste; p != NULL; p = p->suivant){
        if (strcmp(p->reference, ref) == 0){
            return p;
        }
    }
    return NULL;
}

void deplacementRobot(const char * carte, Robot * listeRobots, Produit * produits,
                      int longueurCarte, int largeurCarte){
    for (Robot * r = listeRobots; r != NULL; r = r->suivant){
        // robot hors carte : on ne lit rien
        if (r->x < 0 || r->x >= longueurCarte || r->y < 0 || r->y >= largeurCarte){
            continue;
        }

        int nx = r->x;
        int ny = r->y;
        char c = carte[indiceCarte(r->x, r->y, longueurCarte)];

        switch (c){
            case '>': nx = r->x + 1; break;
            case '<': nx = r->x - 1; break;
            case '^': ny = r->y - 1; break;
            case 'v': ny = r->y + 1; break;
            case 'P': ny = r->y - 1; break;   // sortie de la zone de dépôt (impasse)
            default:  break;
        }

        // embranchement : descendre dans un couloir si la cible est à côté
        if ((c == '>' || c == '<')
            && r->etat == EN_MISSION && r->ligne != NULL
            && r->y + 1 < largeurCarte
            && carte[indiceCarte(r->x, r->y + 1, longueurCarte)] == 'v'){

            Produit * p = rechercherProduitReference(produits, r->ligne->produit);
            if (p != NULL && abs(r->x - p->Xetagere) == 1){
                nx = r->x;          // on annule l'avance horizontale
                ny = r->y + 1;      // on descend dans le couloir
            }
        }

        // livraison : descendre en zone P si elle est juste en dessous
        if ((c == '>' || c == '<')
            && r->etat == EN_LIVRAISON
            && r->y + 1 < largeurCarte
            && carte[indiceCarte(r->x, r->y + 1, longueurCarte)] == 'P'){
            nx = r->x;
            ny = r->y + 1;
        }

        if ((nx != r->x || ny != r->y)
            && nx >= 0 && nx < longueurCarte
            && ny >= 0 && ny < largeurCarte){
            r->x = nx;
            r->y = ny;
        }
    }
}

// 1 si (x, y) est juste à côté de (ex, ey), sans diagonale
int estAdjacent(int x, int y, int ex, int ey){
    return abs(x - ex) + abs(y - ey) == 1;
}

int capaciteRobot(TYPE_ROBOT t){
    switch (t){
        case LEGER:    return 10;
        case STANDARD: return 40;
        case LOURD:    return 150;
        default:       return 0;
    }
}

void traiterMission(Robot * r, Produit * produits, int tick){
    if (r->etat != EN_MISSION || r->ligne == NULL) return;

    Produit * p = rechercherProduitReference(produits, r->ligne->produit);
    if (p == NULL){
        printf("produit %s inconnu\n", r->ligne->produit);
        return;
    }
    if (!estAdjacent(r->x, r->y, p->Xetagere, p->Yetagere)) return;

    float poidsLigne = p->poids * r->ligne->quantite;

    if (p->stock < r->ligne->quantite){
        printf("stock insuffisant pour %s\n", p->reference);
        return;
    }

    if (r->charge + poidsLigne > capaciteRobot(r->type)){
        if (r->charge > 0){
            r->etat = EN_LIVRAISON;             // surchargé : on va livrer en P
        } else {
            // trop lourd même à vide : la commande est refusée
            printf("commande %d refusée : ligne %s trop lourde pour %s\n",
                   r->commande->id, p->reference, r->id);
            r->commande->etat = REFUSEE;
            r->commande->tick_fin = tick;
            r->commande = NULL;
            r->ligne = NULL;
            r->etat = LIBRE;
        }
        return;
    }

    p->stock -= r->ligne->quantite;
    r->charge += poidsLigne;
    r->ligne = r->ligne->suivant;

    if (r->ligne == NULL){
        r->etat = EN_LIVRAISON;                 // terminée à la livraison
    }
}

void traiterLivraison(Robot * r, const char * carte, int longueurCarte, int tick){
    if (r->etat != EN_LIVRAISON) return;
    if (carte[indiceCarte(r->x, r->y, longueurCarte)] != 'P') return;

    r->charge = 0;                              // dépôt effectué
    if (r->ligne == NULL){                      // dernière livraison : commande terminée
        r->commande->etat = TERMINEE;
        r->commande->tick_fin = tick;
        r->commande = NULL;
        r->etat = LIBRE;
    } else {
        r->etat = EN_MISSION;                   // il retourne chercher les lignes restantes
    }
}
void afficherStatistiques(Commande *commandes, Robot *robots, int tickFinal) {

    int total = 0;
    int terminees = 0;
    int refusees = 0;
    int enCours = 0;

    int nbRobots = 0;
    float poidsTotal = 0;

    // Statistiques des commandes
    for (Commande *c = commandes; c != NULL; c = c->suivant) {

        total++;

        if (c->etat == TERMINEE) {
            terminees++;
        }
        else if (c->etat == REFUSEE) {
            refusees++;
        }
        else {
            enCours++;
        }
    }

    // Statistiques des robots
    for (Robot *r = robots; r != NULL; r = r->suivant) {
        nbRobots++;
        poidsTotal += r->charge;
    }

    // Affichage
    printf("\n");
    printf("========================================\n");
    printf("       STATISTIQUES DE FIN\n");
    printf("========================================\n");

    printf("Nombre total de commandes : %d\n", total);
    printf("Commandes terminees       : %d\n", terminees);
    printf("Commandes refusees        : %d\n", refusees);
    printf("Commandes restantes       : %d\n", enCours);

    printf("----------------------------------------\n");

    printf("Nombre total de robots    : %d\n", nbRobots);
    printf("Poids actuellement transporte : %.2f kg\n", poidsTotal);

    printf("----------------------------------------\n");

    printf("Simulation terminee au tick : %d\n", tickFinal);

    if (total > 0) {
        printf("Taux de reussite : %.2f %%\n",
               (float)terminees / total * 100);
        printf("Taux de refus    : %.2f %%\n",
               (float)refusees / total * 100);
    }

    printf("========================================\n");
}
// Vérifie si toutes les commandes sont terminées ou refusées
int toutesCommandesTerminees(Commande *commandes) {
    for (Commande *c = commandes; c != NULL; c = c->suivant) {
        if (c->etat != TERMINEE && c->etat != REFUSEE) {
            return 0;
        }
    }

    return 1;
}
void simulationRobots(const char *carteOrigine, Robot *robots, Commande *commandes,
                      Produit *produits, int longueurCarte, int largeurCarte,
                      int tickMax, int vitesse) {

    int taille = longueurCarte * largeurCarte;
    char *copie = malloc(taille);

    if (copie == NULL) {
        return;
    }

    int tickFinal = 0;

    for (int tick = 0; tick < tickMax; tick++) {

        arriveeCommandes(commandes, tick);
        affectationCommandes(robots, commandes);

        memcpy(copie, carteOrigine, taille);

        ajoutDesRobotsCarte(copie, robots, longueurCarte, largeurCarte);

        system("clear");

        printf("Tick %d\n", tick);

        affichageCarte(copie, longueurCarte, largeurCarte);

        // Affichage des informations des robots
        for (Robot *r = robots; r != NULL; r = r->suivant) {

            printf("robot %s (%d,%d) etat=%d poids=%.2f kg ligne=%s",
                   r->id, r->x, r->y, r->etat, r->charge,
                   r->ligne ? r->ligne->produit : "aucune");

            if (r->ligne) {
                Produit *p = rechercherProduitReference(produits, r->ligne->produit);

                if (p) {
                    printf(" -> etagere (%d,%d)", p->Xetagere, p->Yetagere);
                } else {
                    printf(" -> PRODUIT INTROUVABLE");
                }
            }

            printf("\n");
        }

        printf("\n");

        deplacementRobot(carteOrigine, robots, produits,
                         longueurCarte, largeurCarte);

        for (Robot *r = robots; r != NULL; r = r->suivant) {
            traiterMission(r, produits, tick);
            traiterLivraison(r, carteOrigine, longueurCarte, tick);
        }

        tickFinal = tick + 1;

        if (toutesCommandesTerminees(commandes)) {
            printf("\nToutes les commandes ont été traitées !\n");
            printf("Fin de la simulation au tick %d.\n", tick);
            break;
        }

        if (vitesse > 0) {
            usleep((useconds_t)(1000000.0f / vitesse));
        }
    }

    afficherStatistiques(commandes, robots, tickFinal);

    free(copie);
}

