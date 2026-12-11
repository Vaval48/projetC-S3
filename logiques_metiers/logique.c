#include "donnees/robot/robot.h"
#include "donnees/carte/carte.h"
#include "donnees/produit/produit.h"
#include "donnees/commande/commande.h"
#include "logiques_metiers/logique.h"
#include "donnees/historique/historique.h"
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

/* Valeurs par défaut si elles ne sont pas définies dans logique.h */
int affichageActif = 1;   // 1 = affichage tick par tick, 0 = mode rapide + rapport final
#ifndef TICKS_BLOCAGE
#define TICKS_BLOCAGE   20    // ticks après la première panne avant l'arrêt
#endif

#define BATTERIE_MAX     100
#define SEUIL_RECHARGE   50    // en dessous, le robot se recharge s'il passe devant une station libre
#define VITESSE_RECHARGE 5     // % par tick

// cases où un robot a le droit d'être : flèches + zone de dépôt P + stations de charge C
static int estCaseRobot(char c){
    return c == '>' || c == '<' || c == '^' || c == 'v' || c == 'P' || c == 'C';
}

// 1 si un autre robot que "moi" est sur la case (x, y)
static int caseOccupee(Robot * liste, Robot * moi, int x, int y){
    for (Robot * t = liste; t != NULL; t = t->suivant){
        if (t != moi && t->x == x && t->y == y){
            return 1;
        }
    }
    return 0;
}

// cherche une station C dans les 4 cases voisines
static int stationAdjacente(const char * carte, int x, int y, int longueur, int largeur,
                            int * sx, int * sy){
    int dx[4] = {1, -1, 0, 0};
    int dy[4] = {0, 0, 1, -1};
    for (int i = 0; i < 4; i++){
        int vx = x + dx[i];
        int vy = y + dy[i];
        if (vx >= 0 && vx < longueur && vy >= 0 && vy < largeur
            && carte[indiceCarte(vx, vy, longueur)] == 'C'){
            *sx = vx;
            *sy = vy;
            return 1;
        }
    }
    return 0;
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
            // un robot en panne s'affiche en X
            carte[indiceCarte(x, y, longueurCarte)] = (tmp->etat == EN_PANNE) ? 'X' : 'R';
        } else if (affichageActif){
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
        // en panne ou en train de charger : il ne bouge pas
        if (r->etat == EN_PANNE || r->etat == EN_CHARGE){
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
            case 'C': nx = r->x + 1; break;   // sortie de la station de charge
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

        // recharge : batterie basse et station libre juste à côté
        int sx, sy;
        if ((c == '>' || c == '<' || c == '^' || c == 'v')
            && r->batterie <= SEUIL_RECHARGE
            && stationAdjacente(carte, r->x, r->y, longueurCarte, largeurCarte, &sx, &sy)
            && !caseOccupee(listeRobots, r, sx, sy)){
            nx = sx;
            ny = sy;
        }

        // le déplacement n'a lieu que si la case est dans la carte et libre
        if ((nx != r->x || ny != r->y)
            && nx >= 0 && nx < longueurCarte
            && ny >= 0 && ny < largeurCarte
            && !caseOccupee(listeRobots, r, nx, ny)){
            r->x = nx;
            r->y = ny;
            r->batterie--;                               // 1 % par case parcourue

            if (carte[indiceCarte(nx, ny, longueurCarte)] == 'C'){
                r->etatAvant = r->etat;                  // on mémorise pour la reprise
                r->etat = EN_CHARGE;
            }
        }
    }
}

// Recharge les robots en station, et met en panne ceux à 0 % hors station.
void gestionBatterie(Robot * robots, const char * carte, int longueurCarte){
    for (Robot * r = robots; r != NULL; r = r->suivant){
        if (r->etat == EN_CHARGE){
            r->batterie += VITESSE_RECHARGE;
            if (r->batterie >= BATTERIE_MAX){
                r->batterie = BATTERIE_MAX;
                r->etat = r->etatAvant;                  // repart à 100 %
            }
        } else if (r->etat != EN_PANNE && r->batterie <= 0
                   && carte[indiceCarte(r->x, r->y, longueurCarte)] != 'C'){
            r->etat = EN_PANNE;                          // définitif : il bloque sa case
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
        if (affichageActif) printf("produit %s inconnu\n", r->ligne->produit);
        return;
    }
    if (!estAdjacent(r->x, r->y, p->Xetagere, p->Yetagere)) return;

    float poidsLigne = p->poids * r->ligne->quantite;

    if (p->stock < r->ligne->quantite){
        if (affichageActif) printf("stock insuffisant pour %s\n", p->reference);
        return;
    }

    if (r->charge + poidsLigne > capaciteRobot(r->type)){
        if (r->charge > 0){
            r->etat = EN_LIVRAISON;             // surchargé : on va livrer en P
        } else {
            // trop lourd même à vide : la commande est refusée
            if (affichageActif){
                printf("commande %d refusée : ligne %s trop lourde pour %s\n",
                       r->commande->id, p->reference, r->id);
            }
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

void afficherStatistiques(Commande *commandes, Robot *robots, int tickFinal, const char * motif) {

    int total = 0;
    int terminees = 0;
    int refusees = 0;
    int enCours = 0;

    int nbRobots = 0;
    int nbPannes = 0;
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
        if (r->etat == EN_PANNE) {
            nbPannes++;
        }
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
    printf("Robots en panne           : %d\n", nbPannes);
    printf("Poids actuellement transporte : %.2f kg\n", poidsTotal);

    printf("----------------------------------------\n");

    printf("Simulation terminee au tick : %d\n", tickFinal);
    printf("Motif de fin : %s\n", motif);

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

// affiche la carte et les robots du tick (c'était le bloc d'affichage de la boucle)
void afficherTick(const char * carteOrigine, char * copie, Robot * robots, Produit * produits,
                  int longueurCarte, int largeurCarte, int tick){
    memcpy(copie, carteOrigine, longueurCarte * largeurCarte);
    ajoutDesRobotsCarte(copie, robots, longueurCarte, largeurCarte);

    system("clear");
    printf("Tick %d\n", tick);
    affichageCarte(copie, longueurCarte, largeurCarte);

    for (Robot * r = robots; r != NULL; r = r->suivant){
        printf("robot %s (%d,%d) etat=%d batterie=%d%% poids=%.2f kg ligne=%s",
               r->id, r->x, r->y, r->etat, r->batterie, r->charge,
               r->ligne ? r->ligne->produit : "aucune");

        if (r->ligne){
            Produit * p = rechercherProduitReference(produits, r->ligne->produit);
            if (p){
                printf(" -> etagere (%d,%d)", p->Xetagere, p->Yetagere);
            } else {
                printf(" -> PRODUIT INTROUVABLE");
            }
        }
        printf("\n");
    }
    printf("\n");
}

// Pause : on peut revoir les ticks déjà passés.
// Renvoie 0 = continuer en automatique, 1 = calculer un seul tick puis revenir en pause, 2 = retour au menu
int pauseSimulation(Historique * h, const char * carteOrigine, char * copie, Robot * robots,
                    Commande * commandes, Produit * produits, int longueurCarte, int largeurCarte){
    char touche;

    while (1){
        afficherTick(carteOrigine, copie, robots, produits, longueurCarte, largeurCarte, h->courant->tick);
        printf("PAUSE - ticks memorises : %d a %d\n", h->debut->tick, h->fin->tick);
        printf("[a] tick precedent   [d] tick suivant   [c] continuer   [m] menu\n");
        printf("> ");

        if (scanf(" %c", &touche) != 1){
            return 2;                                   // fin de la saisie
        }
        if (touche == 'a'){
            historiqueReculer(h, robots, commandes, produits);
        } else if (touche == 'd'){
            if (!historiqueAvancer(h, robots, commandes, produits)){
                return 1;                               // on est déjà au dernier tick : on calcule le suivant
            }
        } else if (touche == 'c'){
            return 0;
        } else if (touche == 'm'){
            return 2;
        }
    }
}

void simulationRobots(const char *carteOrigine, Robot *robots, Commande *commandes,
                      Produit *produits, int longueurCarte, int largeurCarte,
                      int tickMax, float vitesse, int affichage, int pauseTous) {

    int taille = longueurCarte * largeurCarte;
    char *copie = malloc(taille);

    if (copie == NULL) {
        return;
    }

    affichageActif = affichage;

    Historique historique;
    historiqueInit(&historique, robots, commandes, produits);

    int tickFinal = 0;
    int ticksDepuisPanne = 0;                 // ticks écoulés depuis la première panne
    int pauseSuivante = 0;                    // 1 = on se remet en pause au tick suivant
    int retourMenu = 0;
    const char * motif = "limite de ticks atteinte";

    for (int tick = 0; tick < tickMax; tick++) {

        arriveeCommandes(commandes, tick);
        affectationCommandes(robots, commandes);

        if (affichageActif) {
            // on mémorise le tick (sauf si on vient de reprendre sur un tick déjà mémorisé)
            if (historique.courant == NULL || historique.courant->tick != tick) {
                historiqueAjouter(&historique, tick, ticksDepuisPanne, robots, commandes, produits);
            }

            afficherTick(carteOrigine, copie, robots, produits, longueurCarte, largeurCarte, tick);

            if (pauseSuivante || (pauseTous > 0 && tick % pauseTous == 0)) {
                int action = pauseSimulation(&historique, carteOrigine, copie, robots, commandes,
                                             produits, longueurCarte, largeurCarte);
                if (action == 2) {
                    retourMenu = 1;
                    break;
                }
                pauseSuivante = (action == 1);

                // on reprend au tick où on s'est arrêté dans l'historique
                tick = historique.courant->tick;
                ticksDepuisPanne = historique.courant->ticksDepuisPanne;
            }
        }

        deplacementRobot(carteOrigine, robots, produits, longueurCarte, largeurCarte);
        gestionBatterie(robots, carteOrigine, longueurCarte);

        for (Robot *r = robots; r != NULL; r = r->suivant) {
            traiterMission(r, produits, tick);
            traiterLivraison(r, carteOrigine, longueurCarte, tick);
        }

        tickFinal = tick + 1;

        // fin normale : tout est traité
        if (toutesCommandesTerminees(commandes)) {
            motif = "toutes les commandes ont ete traitees";
            break;
        }

        // blocage : au moins un robot en panne (X) depuis TICKS_BLOCAGE ticks
        int unePanne = 0;
        for (Robot *r = robots; r != NULL; r = r->suivant) {
            if (r->etat == EN_PANNE) {
                unePanne = 1;
            }
        }
        if (unePanne) {
            ticksDepuisPanne++;
            if (ticksDepuisPanne >= TICKS_BLOCAGE) {
                motif = "blocage : robot en panne de batterie";
                if (affichageActif) {
                    printf("\nUn robot est en panne depuis %d ticks : la circulation est bloquee.\n",
                           TICKS_BLOCAGE);
                    printf("Fin de la simulation au tick %d.\n", tick);
                }
                break;
            }
        }

        if (affichageActif && vitesse > 0) {
            usleep((useconds_t)(1000000.0f / vitesse));
        }
    }

    historiqueLibere(&historique);

    if (!retourMenu) {
        afficherStatistiques(commandes, robots, tickFinal, motif);
    }

    free(copie);
}