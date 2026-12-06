#include "donnees/robot/robot.h"
#include "donnees/carte/carte.h"
#include "donnees/produit/produit.h"
#include "donnees/commande/commande.h"
#include "donnees/produit/produit.h"
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
//a utiliser sur des copies de carte , on veut garder la carte d'origine pour ne pas écraser de caractères des couloirs//

char * ajoutDesRobotsCarte(char * carte, Robot * listeRobots, int longueurCarte, int largeurCarte){
    if (carte == NULL){
        return NULL;
    }

    Robot * tmp = listeRobots;
    while (tmp != NULL){
        int x = tmp->x;
        int y = tmp->y;
        //gros if pour tester les cases valides de la carte pour le robot//
        if (x >= 0 && x < longueurCarte && y >= 0 && y < largeurCarte && (carte[indiceCarte(x, y, longueurCarte)] == '>' ||carte[indiceCarte(x, y, longueurCarte)] == '<' ||carte[indiceCarte(x, y, longueurCarte)] == '^' ||carte[indiceCarte(x, y, longueurCarte)] == 'v')){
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
        return;                                 // à décider : REFUSEE ou attente
    }
    if (r->charge + poidsLigne > capaciteRobot(r->type)){
        printf("robot %s : charge maximale atteinte\n", r->id);
        return;                                 // à décider : livrer d'abord en zone P
    }

    p->stock -= r->ligne->quantite;
    r->charge += (int) poidsLigne;
    r->ligne = r->ligne->suivant;

    if (r->ligne == NULL){                      // toutes les lignes sont prises
        r->commande->etat = TERMINEE;
        r->commande->tick_fin = tick;
        r->commande = NULL;
        r->charge = 0;                          // provisoire : sans livraison en P
        r->etat = LIBRE;
    }
}

void simulationRobots(const char * carteOrigine, Robot * robots, Commande * commandes,
                      Produit * produits, int longueurCarte, int largeurCarte,
                      int tickMax, int vitesse){
    int taille = longueurCarte * largeurCarte;
    char * copie = malloc(taille);
    if (copie == NULL){
        return;
    }

    for (int tick = 0; tick < tickMax; tick++){
        arriveeCommandes(commandes, tick);
        affectationCommandes(robots, commandes);

        memcpy(copie, carteOrigine, taille);
        ajoutDesRobotsCarte(copie, robots, longueurCarte, largeurCarte);
        system("clear");
        printf("Tick %d\n", tick);
        affichageCarte(copie, longueurCarte, largeurCarte);
        for (Robot * r = robots; r != NULL; r = r->suivant){
        printf("robot %s (%d,%d) etat=%d ligne=%s", r->id, r->x, r->y, r->etat,
           r->ligne ? r->ligne->produit : "aucune");
        if (r->ligne){
        Produit * p = rechercherProduitReference(produits, r->ligne->produit);
        if (p) printf(" -> etagere (%d,%d)", p->Xetagere, p->Yetagere);
        else   printf(" -> PRODUIT INTROUVABLE");
        }
    printf("\n");
}
        printf("\n");

        deplacementRobot(carteOrigine, robots, produits, longueurCarte, largeurCarte);
        for (Robot * r = robots; r != NULL; r = r->suivant){
            traiterMission(r, produits, tick);
        }

        sleep(vitesse);
    }

    free(copie);
}


