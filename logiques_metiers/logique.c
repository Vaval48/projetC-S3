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
// Consommation : un robot perd ce pourcentage de batterie par case parcourue (sujet).
#define CONSO_LEGER      0.1f
#define CONSO_STANDARD   0.2f
#define CONSO_LOURD      0.3f

#ifndef MARGE_SECURITE
#define MARGE_SECURITE   20    // réserve (en CASES) gardée pour rentrer en station : stations occupées, détours
#endif
#ifndef MARGE_MISSION
#define MARGE_MISSION    MARGE_SECURITE   // même marge en mission : sinon le robot abandonnerait un trajet jugé réalisable
#endif
#ifndef SEUIL_DYNAMIQUE
#define SEUIL_DYNAMIQUE  60    // en dessous, le robot tient compte des stations occupées
#endif
#ifndef SEUIL_SORTIE
#define SEUIL_SORTIE     100   // un robot sans mission repart de la station à ce niveau
#endif
#ifndef SEUIL_OPPORTUNISTE
#define SEUIL_OPPORTUNISTE 50  // en dessous, le robot en profite s'il passe devant une station libre
#endif
#define DISTANCE_INCONNUE 1000000
#define VITESSE_RECHARGE 5     // % par tick

// pourcentage de batterie consommé par case selon le type de robot
static float consoParCase(TYPE_ROBOT t){
    switch (t){
        case LEGER:    return CONSO_LEGER;
        case STANDARD: return CONSO_STANDARD;
        default:       return CONSO_LOURD;
    }
}

// batterie nécessaire (en %) pour parcourir 'cases' cases avec ce robot
static float batterieNecessaire(const Robot * r, int cases){
    return cases * consoParCase(r->type);
}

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

// ---------- Calcul des trajets vers les stations de charge ----------

// champDistance[case] = nombre de cases à parcourir (en suivant les flèches, en pouvant
// descendre dans un couloir 'v' depuis la ligne du haut ou du bas) pour atteindre
// une case d'où l'on peut entrer dans une station. Calculé une seule fois par simulation.
static int * champDistance = NULL;
static const char * champCarte = NULL;

static int estFleche(char c){
    return c == '>' || c == '<' || c == '^' || c == 'v';
}

// Cases où un robot peut aller depuis (x, y). Renvoie le nombre de cases (0, 1 ou 2).
static int successeurs(const char * carte, int x, int y, int longueur, int largeur,
                       int sx[2], int sy[2]){
    int n = 0;
    int nx = x, ny = y;
    char c = carte[indiceCarte(x, y, longueur)];
    switch (c){
        case '>': nx = x + 1; break;
        case '<': nx = x - 1; break;
        case '^': ny = y - 1; break;
        case 'v': ny = y + 1; break;
        case 'P': ny = y - 1; break;
        default:  return 0;
    }
    if (nx >= 0 && nx < longueur && ny >= 0 && ny < largeur
        && estFleche(carte[indiceCarte(nx, ny, longueur)])){
        sx[n] = nx; sy[n] = ny; n++;
    }
    // raccourci : descendre dans un couloir 'v' situé juste en dessous
    if ((c == '>' || c == '<') && y + 1 < largeur
        && carte[indiceCarte(x, y + 1, longueur)] == 'v'){
        sx[n] = x; sy[n] = y + 1; n++;
    }
    return n;
}

void libererDistances(void){
    free(champDistance);
    champDistance = NULL;
    champCarte = NULL;
}

void preparerDistances(const char * carte, int longueur, int largeur){
    libererDistances();
    int taille = longueur * largeur;
    champDistance = malloc(taille * sizeof(int));
    if (champDistance == NULL){
        return;
    }
    champCarte = carte;

    int sx[2], sy[2], tx, ty;
    for (int i = 0; i < taille; i++){
        champDistance[i] = DISTANCE_INCONNUE;
    }
    for (int y = 0; y < largeur; y++){
        for (int x = 0; x < longueur; x++){
            if (estFleche(carte[indiceCarte(x, y, longueur)])
                && stationAdjacente(carte, x, y, longueur, largeur, &tx, &ty)){
                champDistance[indiceCarte(x, y, longueur)] = 0;
            }
        }
    }
    // on propage jusqu'à ce que plus rien ne change
    int change = 1;
    while (change){
        change = 0;
        for (int y = 0; y < largeur; y++){
            for (int x = 0; x < longueur; x++){
                int n = successeurs(carte, x, y, longueur, largeur, sx, sy);
                for (int k = 0; k < n; k++){
                    int d = champDistance[indiceCarte(sx[k], sy[k], longueur)];
                    int i = indiceCarte(x, y, longueur);
                    if (d < DISTANCE_INCONNUE && d + 1 < champDistance[i]){
                        champDistance[i] = d + 1;
                        change = 1;
                    }
                }
            }
        }
    }
}

// distance (en cases) jusqu'à la station la plus proche depuis (x, y)
static int distanceStation(const char * carte, int x, int y, int longueur, int largeur){
    if (champDistance == NULL || champCarte != carte){
        preparerDistances(carte, longueur, largeur);
        if (champDistance == NULL){
            return DISTANCE_INCONNUE;
        }
    }
    return champDistance[indiceCarte(x, y, longueur)];
}

// Combien de cases jusqu'à une station LIBRE (aucun robot dedans) en suivant les trajets
// possibles depuis (x0, y0) ? Renvoie DISTANCE_INCONNUE s'il n'y en a pas.
static int distanceStationLibre(const char * carte, Robot * robots, Robot * moi,
                                int x0, int y0, int longueur, int largeur){
    int taille = longueur * largeur;
    int * dist = malloc(taille * sizeof(int));
    int * file = malloc(taille * sizeof(int));
    if (dist == NULL || file == NULL){
        free(dist);
        free(file);
        return DISTANCE_INCONNUE;
    }
    for (int i = 0; i < taille; i++){
        dist[i] = DISTANCE_INCONNUE;
    }
    int debut = 0, fin = 0, sx[2], sy[2], ax, ay;
    int resultat = DISTANCE_INCONNUE;
    dist[indiceCarte(x0, y0, longueur)] = 0;
    file[fin++] = indiceCarte(x0, y0, longueur);
    while (debut < fin && resultat == DISTANCE_INCONNUE){
        int i = file[debut++];
        int cx = i % longueur;
        int cy = i / longueur;
        if (stationAdjacente(carte, cx, cy, longueur, largeur, &ax, &ay)
            && !caseOccupee(robots, moi, ax, ay)){
            resultat = dist[i];
            break;
        }
        int n = successeurs(carte, cx, cy, longueur, largeur, sx, sy);
        for (int k = 0; k < n; k++){
            int j = indiceCarte(sx[k], sy[k], longueur);
            if (dist[j] == DISTANCE_INCONNUE){
                dist[j] = dist[i] + 1;
                file[fin++] = j;
            }
        }
    }
    free(dist);
    free(file);
    return resultat;
}

// Coût d'une ligne de commande depuis (x, y) : cases jusqu'à une case d'où l'on peut
// prélever le produit (étagère en ex, ey), puis cases pour rejoindre une station.
// Renvoie DISTANCE_INCONNUE si l'étagère est inatteignable.
static int coutMission(const char * carte, int x, int y, int ex, int ey,
                       int longueur, int largeur){
    if (distanceStation(carte, x, y, longueur, largeur) == DISTANCE_INCONNUE
        && champDistance == NULL){
        return DISTANCE_INCONNUE;
    }
    int taille = longueur * largeur;
    int * aller = malloc(taille * sizeof(int));
    int * file = malloc(taille * sizeof(int));
    if (aller == NULL || file == NULL){
        free(aller);
        free(file);
        return DISTANCE_INCONNUE;
    }
    for (int i = 0; i < taille; i++){
        aller[i] = DISTANCE_INCONNUE;
    }
    int debut = 0, fin = 0, sx[2], sy[2];
    aller[indiceCarte(x, y, longueur)] = 0;
    file[fin++] = indiceCarte(x, y, longueur);
    int meilleur = DISTANCE_INCONNUE;
    while (debut < fin){
        int i = file[debut++];
        int cx = i % longueur;
        int cy = i / longueur;
        if (abs(cx - ex) + abs(cy - ey) == 1 && champDistance[i] < DISTANCE_INCONNUE){
            int total = aller[i] + champDistance[i];
            if (total < meilleur){
                meilleur = total;
            }
        }
        int n = successeurs(carte, cx, cy, longueur, largeur, sx, sy);
        for (int k = 0; k < n; k++){
            int j = indiceCarte(sx[k], sy[k], longueur);
            if (aller[j] == DISTANCE_INCONNUE){
                aller[j] = aller[i] + 1;
                file[fin++] = j;
            }
        }
    }
    free(aller);
    free(file);
    return meilleur;
}

// Une ligne de commande est-elle réalisable avec une batterie pleine ?
// Appelée quand le robot est devant une station : sinon la commande est refusée.
void verifierMissionsRealisables(Robot * robots, const char * carte, Produit * produits,
                                 int longueur, int largeur, int tick){
    for (Robot * r = robots; r != NULL; r = r->suivant){
        if (r->etat != EN_MISSION || r->ligne == NULL || r->commande == NULL){
            continue;
        }
        if (r->x < 0 || r->x >= longueur || r->y < 0 || r->y >= largeur
            || distanceStation(carte, r->x, r->y, longueur, largeur) != 0){
            continue;                                    // on vérifie devant une station
        }
        Produit * p = rechercherProduitReference(produits, r->ligne->produit);
        if (p == NULL){
            continue;
        }
        int cout = coutMission(carte, r->x, r->y, p->Xetagere, p->Yetagere, longueur, largeur);
        // +1 pour sortir de la station, +1 pour y rentrer, + la marge de sécurité
        if (cout == DISTANCE_INCONNUE || batterieNecessaire(r, cout + 4 + MARGE_MISSION) > BATTERIE_MAX){
            if (affichageActif){
                printf("commande %d refusee : etagere de %s hors de portee (batterie)\n",
                       r->commande->id, p->reference);
            }
            r->commande->etat = REFUSEE;
            r->commande->tick_fin = tick;
            r->commande = NULL;
            r->ligne = NULL;
            r->charge = 0;
            r->etat = LIBRE;
        }
    }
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

// Un robot lourd n'avance qu'une fois tous les 2 ticks (ticks pairs). Calculé à partir du tick,
// donc rien à mémoriser : le retour en arrière de l'historique fonctionne sans changement.
static int peutAvancerCeTick(const Robot * r, int tick){
    return r->type != LOURD || tick % 2 == 0;
}

void deplacementRobot(const char * carte, Robot * listeRobots, Produit * produits,
                      int longueurCarte, int largeurCarte, int tick){
    for (Robot * r = listeRobots; r != NULL; r = r->suivant){
        // robot hors carte : on ne lit rien
        if (r->x < 0 || r->x >= longueurCarte || r->y < 0 || r->y >= largeurCarte){
            continue;
        }
        // en panne ou en train de charger : il ne bouge pas
        if (r->etat == EN_PANNE || r->etat == EN_CHARGE){
            continue;
        }
        // robot lourd : il ne bouge pas un tick sur deux
        if (!peutAvancerCeTick(r, tick)){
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
        int descenteP = 0;
        if ((c == '>' || c == '<')
            && r->etat == EN_LIVRAISON
            && r->y + 1 < largeurCarte
            && carte[indiceCarte(r->x, r->y + 1, longueurCarte)] == 'P'){
            nx = r->x;
            ny = r->y + 1;
            descenteP = 1;
        }

        // ----- batterie : on calcule si elle suffit pour rejoindre une station -----
        int sx, sy;
        int dist = DISTANCE_INCONNUE;
        if (estFleche(c)){
            dist = distanceStation(carte, r->x, r->y, longueurCarte, largeurCarte);
        }
        // trajet jusqu'à la station + 1 (entrée) + marge de sécurité
        int surAcces = (dist == 0);                      // une station est juste à côté
        int versStation = 0;
        if (dist < DISTANCE_INCONNUE){
            int reste = dist;                            // cases avant d'atteindre une station
            if (surAcces){
                // devant une station : si je ne m'arrête pas ici, jusqu'où ma batterie doit-elle tenir ?
                int cx[2], cy[2];
                int n = successeurs(carte, r->x, r->y, longueurCarte, largeurCarte, cx, cy);
                reste = DISTANCE_INCONNUE;
                for (int k = 0; k < n; k++){
                    int d = champDistance[indiceCarte(cx[k], cy[k], longueurCarte)];
                    if (d < DISTANCE_INCONNUE && d + 1 < reste){
                        reste = d + 1;
                    }
                }
            }
            // trajet jusqu'à la station + 1 (entrée) + marge de sécurité
            int marge = (r->etat == EN_MISSION && r->ligne != NULL) ? MARGE_MISSION : MARGE_SECURITE;
            versStation = (reste >= DISTANCE_INCONNUE
                           || r->batterie <= batterieNecessaire(r, reste + 1 + marge));
        }

        // même calcul, mais en ne comptant que les stations libres en ce moment :
        // si les plus proches sont occupées, la batterie doit tenir jusqu'à une station libre
        if (!versStation && estFleche(c) && r->batterie <= SEUIL_DYNAMIQUE){
            int libre = distanceStationLibre(carte, listeRobots, r, r->x, r->y,
                                             longueurCarte, largeurCarte);
            int marge = (r->etat == EN_MISSION && r->ligne != NULL) ? MARGE_MISSION : MARGE_SECURITE;
            versStation = (libre >= DISTANCE_INCONNUE
                           || r->batterie <= batterieNecessaire(r, libre + 1 + marge));
        }

        // avant de partir en mission : la batterie suffit-elle pour aller prélever et revenir ?
        int missionTropLongue = 0;
        if (surAcces && r->etat == EN_MISSION && r->ligne != NULL && r->batterie < BATTERIE_MAX){
            Produit * pm = rechercherProduitReference(produits, r->ligne->produit);
            if (pm != NULL){
                int cout = coutMission(carte, r->x, r->y, pm->Xetagere, pm->Yetagere,
                                       longueurCarte, largeurCarte);
                missionTropLongue = (cout < DISTANCE_INCONNUE
                                     && r->batterie < batterieNecessaire(r, cout + 3 + MARGE_MISSION));
            }
        }

        if (surAcces
            && r->batterie < BATTERIE_MAX
            && (versStation || missionTropLongue || r->batterie <= SEUIL_OPPORTUNISTE)
            && stationAdjacente(carte, r->x, r->y, longueurCarte, largeurCarte, &sx, &sy)
            && !caseOccupee(listeRobots, r, sx, sy)){
            nx = sx;                                     // on entre en station
            ny = sy;
        } else if (versStation && !surAcces && !(descenteP && r->batterie >= batterieNecessaire(r, dist + 1 + 2 + 3))){
            // il faut rentrer : on prend le chemin le plus court (couloir compris)
            int cx[2], cy[2];
            int n = successeurs(carte, r->x, r->y, longueurCarte, largeurCarte, cx, cy);
            int meilleur = DISTANCE_INCONNUE;
            for (int k = 0; k < n; k++){
                int d = champDistance[indiceCarte(cx[k], cy[k], longueurCarte)];
                if (d < meilleur){
                    meilleur = d;
                    nx = cx[k];
                    ny = cy[k];
                }
            }
        }

        // file d'attente : un robot qui doit se recharger attend (sans consommer) avant la case
        // d'accès si la station est occupée, au lieu de la dépasser et de tomber en panne
        if (versStation && !surAcces && (nx != r->x || ny != r->y)
            && nx >= 0 && nx < longueurCarte && ny >= 0 && ny < largeurCarte
            && estFleche(carte[indiceCarte(nx, ny, longueurCarte)])
            && stationAdjacente(carte, nx, ny, longueurCarte, largeurCarte, &sx, &sy)
            && caseOccupee(listeRobots, r, sx, sy)){
            // il n'attend que s'il ne peut pas atteindre une autre station libre avec sa batterie
            int libre = distanceStationLibre(carte, listeRobots, r, nx, ny,
                                             longueurCarte, largeurCarte);
            if (libre >= DISTANCE_INCONNUE || r->batterie < batterieNecessaire(r, 1 + libre + 1 + 3)){
                nx = r->x;
                ny = r->y;
            }
        }

        // échange avec le robot qui sort de la zone P pendant que j'y entre (sinon blocage mutuel)
        if (nx == r->x && ny == r->y + 1 && nx >= 0 && nx < longueurCarte && ny < largeurCarte
            && carte[indiceCarte(nx, ny, longueurCarte)] == 'P'){
            for (Robot * q = listeRobots; q != NULL; q = q->suivant){
                if (q != r && q->x == nx && q->y == ny && q->etat != EN_PANNE && q->etat != EN_CHARGE
                    && peutAvancerCeTick(q, tick)){
                    q->x = r->x;                         // il remonte sur la case que je quitte
                    q->y = r->y;
                    q->batterie -= consoParCase(q->type);
            q->distance++;
                    break;
                }
            }
        }

        // le déplacement n'a lieu que si la case est dans la carte et libre
        if ((nx != r->x || ny != r->y)
            && nx >= 0 && nx < longueurCarte
            && ny >= 0 && ny < largeurCarte
            && !caseOccupee(listeRobots, r, nx, ny)){
            r->x = nx;
            r->y = ny;
            r->batterie -= consoParCase(r->type);        // 0,1 / 0,2 / 0,3 % par case selon le type
            r->distance++;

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
            int seuil = (r->etatAvant == EN_MISSION) ? BATTERIE_MAX : SEUIL_SORTIE;
            if (r->batterie >= seuil){
                if (r->batterie > BATTERIE_MAX){
                    r->batterie = BATTERIE_MAX;
                }
                r->etat = r->etatAvant;                  // repart avec une batterie suffisante
            }
        } else if (r->etat != EN_PANNE && r->batterie <= 0.0f
                   && carte[indiceCarte(r->x, r->y, longueurCarte)] != 'C'){
            r->batterie = 0.0f;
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

    int total = 0, terminees = 0, refusees = 0, enCours = 0;
    int enRetard = 0;                 // terminées après l'échéance, ou pas finies alors qu'elle est dépassée
    long sommeTemps = 0;              // somme (tick_fin - tick d'arrivée) des commandes terminées
    int nbRobots = 0, nbPannes = 0;
    long distanceTotale = 0;
    float poidsTotal = 0;

    for (Commande *c = commandes; c != NULL; c = c->suivant) {
        total++;
        if (c->etat == TERMINEE) {
            terminees++;
            sommeTemps += c->tick_fin - c->tickarrive;
            if (c->tick_fin > c->echeance) {
                enRetard++;
            }
        }
        else if (c->etat == REFUSEE) {
            refusees++;
        }
        else {
            enCours++;
            if (c->etat != A_VENIR && tickFinal > c->echeance) {
                enRetard++;
            }
        }
    }

    for (Robot *r = robots; r != NULL; r = r->suivant) {
        nbRobots++;
        poidsTotal += r->charge;
        distanceTotale += r->distance;
        if (r->etat == EN_PANNE) {
            nbPannes++;
        }
    }

    printf("\n");
    printf("========================================\n");
    printf("       STATISTIQUES DE FIN\n");
    printf("========================================\n");

    printf("Nombre total de commandes : %d\n", total);
    printf("Commandes terminees       : %d\n", terminees);
    printf("Commandes en retard       : %d\n", enRetard);
    printf("Commandes refusees        : %d\n", refusees);
    printf("Commandes restantes       : %d\n", enCours);
    if (terminees > 0) {
        printf("Temps moyen de preparation: %.1f ticks\n", (float)sommeTemps / terminees);
    } else {
        printf("Temps moyen de preparation: -\n");
    }

    printf("----------------------------------------\n");

    printf("Nombre total de robots    : %d\n", nbRobots);
    printf("Robots en panne           : %d\n", nbPannes);
    printf("Distance totale parcourue : %ld cases\n", distanceTotale);
    printf("Poids actuellement transporte : %.2f kg\n", poidsTotal);

    printf("----------------------------------------\n");

    printf("Simulation terminee au tick : %d\n", tickFinal);
    printf("Motif de fin : %s\n", motif);

    if (total > 0) {
        printf("Taux de reussite : %.2f %%\n", (float)terminees / total * 100);
        printf("Taux de refus    : %.2f %%\n", (float)refusees / total * 100);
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

static const char * nomEtatRobot(ETAT_ROBOT e){
    switch (e){
        case LIBRE:       return "libre";
        case EN_MISSION:  return "en mission";
        case EN_LIVRAISON:return "livraison";
        case EN_ATTENTE:  return "attente";
        case EN_CHARGE:   return "en charge";
        case EN_PANNE:    return "PANNE";
        default:          return "?";
    }
}

// Résumé affiché sous la carte : commandes, robots par état, stations de charge.
static void afficherResume(const char * carte, Robot * robots, Commande * commandes,
                           int longueurCarte, int largeurCarte){
    int aVenir = 0, enAttente = 0, enCours = 0, terminees = 0, refusees = 0;
    for (Commande * c = commandes; c != NULL; c = c->suivant){
        switch (c->etat){
            case A_VENIR:             aVenir++;    break;
            case EN_ATTENTE_COMMANDE: enAttente++; break;
            case EN_PREPARATION:      enCours++;   break;
            case REFUSEE:             refusees++;  break;
            default:                  terminees++; break;   // TERMINEE ou EN_RETARD
        }
    }
    printf("Commandes : a venir %d | en attente %d | en cours %d | terminees %d | refusees %d\n",
           aVenir, enAttente, enCours, terminees, refusees);

    int parEtat[6] = {0};
    for (Robot * r = robots; r != NULL; r = r->suivant){
        if ((int) r->etat >= 0 && (int) r->etat < 6){
            parEtat[r->etat]++;
        }
    }
    printf("Robots    : libre %d | en mission %d | livraison %d | attente %d | en charge %d | en panne %d\n",
           parEtat[LIBRE], parEtat[EN_MISSION], parEtat[EN_LIVRAISON],
           parEtat[EN_ATTENTE], parEtat[EN_CHARGE], parEtat[EN_PANNE]);

    // stations de charge, numérotées C1, C2... dans l'ordre de lecture de la carte
    printf("Stations de charge :");
    int numero = 0;
    for (int y = 0; y < largeurCarte; y++){
        for (int x = 0; x < longueurCarte; x++){
            if (carte[indiceCarte(x, y, longueurCarte)] != 'C'){
                continue;
            }
            numero++;
            Robot * dedans = NULL;
            for (Robot * r = robots; r != NULL; r = r->suivant){
                if (r->x == x && r->y == y){
                    dedans = r;
                }
            }
            if (dedans != NULL){
                printf(" C%d(%d,%d) %s %.0f%% |", numero, x, y, dedans->id, dedans->batterie);
            } else {
                printf(" C%d(%d,%d) libre |", numero, x, y);
            }
        }
    }
    printf("\n\n");
}

// affiche la carte, le résumé et les robots du tick
void afficherTick(const char * carteOrigine, char * copie, Robot * robots, Commande * commandes,
                  Produit * produits, int longueurCarte, int largeurCarte, int tick){
    memcpy(copie, carteOrigine, longueurCarte * largeurCarte);
    ajoutDesRobotsCarte(copie, robots, longueurCarte, largeurCarte);

    system("clear");
    printf("Tick %d\n", tick);
    affichageCarte(copie, longueurCarte, largeurCarte);
    afficherResume(carteOrigine, robots, commandes, longueurCarte, largeurCarte);

    for (Robot * r = robots; r != NULL; r = r->suivant){
        printf("%s %-8s (%2d,%2d) %-10s bat=%5.1f%% charge=%5.2f kg",
               r->id, r->type == LEGER ? "leger" : (r->type == STANDARD ? "standard" : "lourd"),
               r->x, r->y, nomEtatRobot(r->etat), r->batterie, r->charge);
        if (r->commande != NULL){
            printf(" | commande %d", r->commande->id);
        }
        if (r->ligne){
            printf(" | prend %s x%d", r->ligne->produit, r->ligne->quantite);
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
        afficherTick(carteOrigine, copie, robots, commandes, produits, longueurCarte, largeurCarte, h->courant->tick);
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
    preparerDistances(carteOrigine, longueurCarte, largeurCarte);   // trajets vers les stations

    Historique historique;
    historiqueInit(&historique, robots, commandes, produits);

    int tickFinal = 0;
    int ticksDepuisPanne = 0;                 // ticks écoulés depuis la première panne
    int pauseSuivante = 0;                    // 1 = on se remet en pause au tick suivant
    int retourMenu = 0;
    const char * motif = "limite de ticks atteinte";

    for (int tick = 0; tick < tickMax; tick++) {

        arriveeCommandes(commandes, tick);
        affectationCommandes(robots, commandes, produits, tick);

        if (affichageActif) {
            // on mémorise le tick (sauf si on vient de reprendre sur un tick déjà mémorisé)
            if (historique.courant == NULL || historique.courant->tick != tick) {
                historiqueAjouter(&historique, tick, ticksDepuisPanne, robots, commandes, produits);
            }

            afficherTick(carteOrigine, copie, robots, commandes, produits, longueurCarte, largeurCarte, tick);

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

        verifierMissionsRealisables(robots, carteOrigine, produits, longueurCarte, largeurCarte, tick);
        deplacementRobot(carteOrigine, robots, produits, longueurCarte, largeurCarte, tick);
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
    libererDistances();

    if (!retourMenu) {
        afficherStatistiques(commandes, robots, tickFinal, motif);
    }

    free(copie);
}