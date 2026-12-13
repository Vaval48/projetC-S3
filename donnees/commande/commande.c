#include <stdio.h>
#include <stdlib.h>
#include "donnees/robot/robot.h"
#include <string.h>
#include "commande.h"

int convertirPrioriteCommande(const char * texte, PRIORITE * priorite){
    if (strcmp(texte, "STANDARD") == 0){      // texte du CSV
        *priorite = STANDARD_PRIORITE;        // valeur de l'enum
        return 1;
    }
    if (strcmp(texte, "EXPRESS") == 0){
        *priorite = EXPRESS;
        return 1;
    }
    return 0;
}

LigneCommande * ajoutLigneCommande(LigneCommande * liste, const char * produit, int quantite){
    LigneCommande * nouvelle = malloc(sizeof(LigneCommande));
    if (nouvelle == NULL){
        printf("Problème d'allocation pour une ligne de commande.\n");
        return liste;
    }
    strncpy(nouvelle->produit, produit, sizeof(nouvelle->produit) - 1);
    nouvelle->produit[sizeof(nouvelle->produit) - 1] = '\0';
    nouvelle->quantite = quantite;
    nouvelle->suivant = NULL;

    if (liste == NULL){
        return nouvelle;
    }
    LigneCommande * tmp = liste;
    while (tmp->suivant != NULL){
        tmp = tmp->suivant;
    }
    tmp->suivant = nouvelle;
    return liste;
}

void libereLignesCommande(LigneCommande * liste){
    LigneCommande * tmp;
    while (liste != NULL){
        tmp = liste;
        liste = liste->suivant;
        free(tmp);
    }
}

/* Découpe "P0001x4|P0002x1" et construit la liste de lignes */
LigneCommande * parseLignes(char * texte){
    LigneCommande * lignes = NULL;

    // retire un éventuel \r (fichier Windows)
    texte[strcspn(texte, "\r\n")] = '\0';

    char * token = strtok(texte, "|");
    while (token != NULL){
        char produit[10];
        int quantite;
        if (sscanf(token, "%9[^x]x%d", produit, &quantite) == 2){
            lignes = ajoutLigneCommande(lignes, produit, quantite);
        } else {
            printf("ligne de commande mal formée : %s\n", token);
        }
        token = strtok(NULL, "|");
    }
    return lignes;
}

/* ---------- Commandes ---------- */

Commande * ajoutCommande(Commande * liste, int id, int tickarrive,
     PRIORITE priorite, int echeance, Station * station_affectee,
     ETAT_COMMANDE etat, int tick_fin){

    Commande * nouveau = malloc(sizeof(Commande));
    if (nouveau == NULL){
        printf("Problème au cours de l'allocation de mémoire pour une commande.\n");
        return liste;
    }
    nouveau->id = id;
    nouveau->tickarrive = tickarrive;
    nouveau->priorite = priorite;
    nouveau->echeance = echeance;
    nouveau->station_affectee = station_affectee;
    nouveau->etat = etat;
    nouveau->tick_fin = tick_fin;
    nouveau->lignes = NULL;          // rempli ensuite par creationListeCommande
    nouveau->suivant = NULL;

    if (liste == NULL){
        return nouveau;
    }
    Commande * tmp = liste;          // ajout à la fin de la liste
    while (tmp->suivant != NULL){
        tmp = tmp->suivant;
    }
    tmp->suivant = nouveau;
    return liste;
}

Commande *insererCommandeTrieeTick(Commande *liste, Commande *commande){
    if (commande == NULL){
        return liste;
    }
    if (liste == NULL || commande->tickarrive < liste->tickarrive){
        commande->suivant = liste;
        return commande;
    }
    Commande *tmp = liste;
    while (tmp->suivant != NULL && tmp->suivant->tickarrive <= commande->tickarrive){
        tmp = tmp->suivant;
    }
    commande->suivant = tmp->suivant;
    tmp->suivant = commande;
    return liste;
}

Commande *rechercherCommandeId(Commande *liste, int id){
    Commande *tmp = liste;
    while (tmp != NULL){
        if (tmp->id == id){
            return tmp;
        }
        tmp = tmp->suivant;
    }
    return NULL;
}

Commande *supprimerCommandeId(Commande *liste, int id){
    if (liste == NULL){
        return NULL;
    }

    if (liste->id == id){
        Commande *tmp = liste;
        liste = liste->suivant;
        libereLignesCommande(tmp->lignes);
        free(tmp);
        return liste;
    }

    Commande *tmp = liste;
    while (tmp->suivant != NULL && tmp->suivant->id != id){
        tmp = tmp->suivant;
    }
    Commande *supprimer = tmp->suivant;
    if (supprimer != NULL){
        tmp->suivant = supprimer->suivant;
        libereLignesCommande(supprimer->lignes);
        free(supprimer);
    }
    return liste;
}

void afficherListeCommandes(Commande *liste){
    Commande *tmp = liste;
    while (tmp != NULL){
        printf("Commande ID: %d | Tick arrivée: %d | Priorité: %d | Echéance: %d | ",
               tmp->id, tmp->tickarrive, tmp->priorite, tmp->echeance);
        if (tmp->station_affectee != NULL){
            printf("Station affectée: %d | ", tmp->station_affectee->id);
        } else {
            printf("Station affectée: aucune | ");
        }
        printf("Etat: %d | Tick fin: %d\n", tmp->etat, tmp->tick_fin);

        printf("   Lignes :");
        LigneCommande * l = tmp->lignes;
        while (l != NULL){
            printf(" %s x%d", l->produit, l->quantite);
            l = l->suivant;
        }
        printf("\n");

        tmp = tmp->suivant;
    }
}

void libereListeCommandes(Commande *liste){
    Commande *tmp;
    while (liste != NULL){
        tmp = liste;
        liste = liste->suivant;
        libereLignesCommande(tmp->lignes);
        free(tmp);
    }
}

Commande * creationListeCommande(FILE * fichier){
    if (fichier == NULL){
        printf("erreur de création de la liste de commandes\n");
        return NULL;
    }

    int id, tickarrive, echeance;
    char prioriteTexte[20];
    char lignesTexte[100];
    PRIORITE priorite;
    int c;
    Commande * tete = NULL;

    // on saute l'en-tête
    while ((c = fgetc(fichier)) != '\n' && c != EOF) {
    }

    while (fscanf(fichier, " C%d;%d;%19[^;];%d;%99[^\n]",
                  &id, &tickarrive, prioriteTexte, &echeance, lignesTexte) == 5){
        if (convertirPrioriteCommande(prioriteTexte, &priorite)){
            tete = ajoutCommande(tete, id, tickarrive, priorite, echeance,
                                 NULL, A_VENIR, -1);

            // on rattache les lignes à la commande qui vient d'être ajoutée
            Commande * cmd = rechercherCommandeId(tete, id);
            if (cmd != NULL){
                cmd->lignes = parseLignes(lignesTexte);
            }
        } else {
            printf("priorité inconnue : %s (commande %d ignorée)\n", prioriteTexte, id);
        }
    }

    return tete;
}
void arriveeCommandes(Commande * commandes, int tick){
    for (Commande * c = commandes; c != NULL; c = c->suivant){
        if (c->etat == A_VENIR && c->tickarrive <= tick){
            c->etat = EN_ATTENTE_COMMANDE;
        }
    }
}

Commande * prochaineCommande(Commande * commandes){
    Commande * choix = NULL;
    for (Commande * c = commandes; c != NULL; c = c->suivant){
        if (c->etat != EN_ATTENTE_COMMANDE) continue;
        if (choix == NULL || (c->priorite == EXPRESS && choix->priorite != EXPRESS)){
            choix = c;
        }
    }
    return choix;
}

// Stock réellement disponible pour un produit : stock en rayon moins ce que les robots
// en cours de mission ont encore à prélever (réservé pour eux).
static int stockDisponible(Robot * robots, Produit * p){
    int disponible = p->stock;
    for (Robot * r = robots; r != NULL; r = r->suivant){
        if (r->commande == NULL){
            continue;
        }
        for (LigneCommande * l = r->ligne; l != NULL; l = l->suivant){
            if (strcmp(l->produit, p->reference) == 0){
                disponible -= l->quantite;
            }
        }
    }
    return disponible;
}

// 1 si le stock permet de préparer toute la commande (quantités d'un même produit cumulées)
static int stockSuffisant(Robot * robots, Produit * produits, Commande * c){
    for (LigneCommande * l = c->lignes; l != NULL; l = l->suivant){
        Produit * p = produits;
        while (p != NULL && strcmp(p->reference, l->produit) != 0){
            p = p->suivant;
        }
        if (p == NULL){
            return 0;                          // produit inconnu
        }
        int besoin = 0;
        for (LigneCommande * m = c->lignes; m != NULL; m = m->suivant){
            if (strcmp(m->produit, l->produit) == 0){
                besoin += m->quantite;
            }
        }
        if (stockDisponible(robots, p) < besoin){
            return 0;
        }
    }
    return 1;
}

void affectationCommandes(Robot * robots, Commande * commandes, Produit * produits, int tick){
    for (Robot * r = robots; r != NULL; r = r->suivant){
        if (r->etat != LIBRE) continue;

        Commande * c = prochaineCommande(commandes);
        // une commande dont le stock est insuffisant est refusée : on passe à la suivante
        while (c != NULL && !stockSuffisant(robots, produits, c)){
            c->etat = REFUSEE;
            c->tick_fin = tick;
            c = prochaineCommande(commandes);
        }
        if (c == NULL) return;                 // plus de commande en attente

        c->etat = EN_PREPARATION;              // tout de suite : un seul robot la prend
        r->commande = c;
        r->ligne = c->lignes;
        r->etat = EN_MISSION;
    }
}
