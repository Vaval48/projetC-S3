#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "donnees/validation/validation.h"

#define MAX_LIGNE 4096
#define MAX_CHAMPS 16
#define MAX_REFS 5000

static int nbErreurs;
static char dossierCourant[200];
static char fichierCourant[40];

static void erreur(int ligne, const char * format, const char * detail){
    nbErreurs++;
    printf("Erreur : %s/%s ligne %d : ", dossierCourant, fichierCourant, ligne);
    printf(format, detail);
    printf("\n");
}

static void erreurNum(int ligne, const char * texte, int a, int b){
    char buf[200];
    snprintf(buf, sizeof(buf), texte, a, b);
    erreur(ligne, "%s", buf);
}

static FILE * ouvrirFichier(const char * nom){
    char chemin[300];
    snprintf(fichierCourant, sizeof(fichierCourant), "%s", nom);
    snprintf(chemin, sizeof(chemin), "%s/%s", dossierCourant, nom);
    FILE * f = fopen(chemin, "r");
    if (f == NULL){
        erreur(0, "%s", "fichier introuvable ou illisible");
    }
    return f;
}

static void retirerFinLigne(char * s){
    size_t n = strlen(s);
    while (n > 0 && (s[n-1] == '\n' || s[n-1] == '\r')){
        s[--n] = '\0';
    }
}

/* decoupe en champs separes par ';' (champs vides conserves) */
static int decouper(char * ligne, char * champs[]){
    int n = 0;
    champs[n++] = ligne;
    for (char * p = ligne; *p != '\0'; p++){
        if (*p == ';'){
            *p = '\0';
            if (n < MAX_CHAMPS) champs[n++] = p + 1;
        }
    }
    return n;
}

static int estEntier(const char * s){
    if (*s == '-' || *s == '+') s++;
    if (*s == '\0') return 0;
    for (; *s != '\0'; s++){
        if (*s < '0' || *s > '9') return 0;
    }
    return 1;
}

static int estReel(const char * s){
    char * fin;
    if (*s == '\0') return 0;
    strtod(s, &fin);
    return *fin == '\0';
}

/* ---------------- carte ---------------- */

static char * carteValide = NULL;
static int carteL = 0, carteH = 0;

static void validerCarte(void){
    FILE * f = ouvrirFichier("carte.txt");
    if (f == NULL) return;

    char ligne[MAX_LIGNE];
    if (fgets(ligne, sizeof(ligne), f) == NULL){
        erreur(1, "%s", "fichier vide");
        fclose(f);
        return;
    }
    retirerFinLigne(ligne);
    int L, H;
    char reste;
    if (sscanf(ligne, "%d %d %c", &L, &H, &reste) != 2 || L < 5 || H < 5){
        erreur(1, "%s", "premiere ligne attendue : \"largeur hauteur\" (entiers >= 5)");
        fclose(f);
        return;
    }

    char * grille = malloc((size_t)L * H);
    if (grille == NULL){
        fclose(f);
        return;
    }
    memset(grille, '?', (size_t)L * H);

    int nbLignes = 0;
    while (fgets(ligne, sizeof(ligne), f) != NULL){
        retirerFinLigne(ligne);
        nbLignes++;
        int noLigne = nbLignes + 1;
        if (nbLignes > H) continue;
        if ((int)strlen(ligne) != L){
            erreurNum(noLigne, "longueur %d au lieu de %d", (int)strlen(ligne), L);
            continue;
        }
        for (int x = 0; x < L; x++){
            char c = ligne[x];
            grille[(nbLignes-1)*L + x] = c;
            if (strchr("#>v<^SCP", c) == NULL){
                char buf[80];
                snprintf(buf, sizeof(buf), "caractere invalide '%c' (colonne %d)", c, x);
                erreur(noLigne, "%s", buf);
            }
        }
    }
    fclose(f);

    if (nbLignes != H){
        erreurNum(1, "la carte annonce %d lignes mais le fichier en contient %d", H, nbLignes);
        free(grille);
        return;
    }

    /* structure de l'entrepot (annexe du sujet) */
    #define G(x, y) grille[(y)*L + (x)]
    #define BAD(y, x, msg) do { char b[120]; snprintf(b, sizeof(b), msg " (case %d,%d : '%c')", x, y, G(x, y)); erreur((y)+2, "%s", b); } while (0)

    for (int y = 0; y < H; y++){
        for (int x = 0; x < L; x++){
            char c = G(x, y);
            if (c == '?') continue;
            int bordure = (x == 0 || x == L-1 || y == 0 || y == H-1);

            if (y == 0){
                if (c != '#') BAD(y, x, "le mur du haut doit etre '#'");
            } else if (y == H-1){
                if (c != '#' && c != 'P') BAD(y, x, "le bas doit etre '#' ou 'P'");
            } else if (x == 0){
                if (c != '#' && c != 'C') BAD(y, x, "la colonne de gauche doit etre '#' ou 'C'");
            } else if (x == L-1){
                if (c != '#') BAD(y, x, "le mur de droite doit etre '#'");
            } else if (y == 1){
                char attendu = (x == L-2) ? 'v' : '>';
                if (c != attendu) BAD(y, x, x == L-2 ? "le couloir du haut doit finir par 'v'" : "le couloir du haut doit etre '>'");
            } else if (y == H-2){
                char attendu = (x == 1) ? '^' : '<';
                if (c != attendu) BAD(y, x, x == 1 ? "le couloir du bas doit commencer par '^'" : "le couloir du bas doit etre '<'");
            } else if (x == 1){
                if (c != '^') BAD(y, x, "la colonne de retour doit etre '^'");
            } else {
                if (c != 'S' && c != 'v') BAD(y, x, "zone d'etageres : seuls 'S' et 'v' sont autorises");
            }
            if (!bordure && (c == 'C' || c == 'P')){
                BAD(y, x, "'C' et 'P' doivent etre sur le bord");
            }
        }
    }

    /* chaque etagere doit etre voisine d'une allee 'v' ; station accessible */
    for (int y = 2; y < H-2; y++){
        for (int x = 2; x < L-1; x++){
            if (G(x, y) == 'S' && G(x-1, y) != 'v' && G(x+1, y) != 'v'){
                BAD(y, x, "etagere sans allee 'v' voisine");
            }
        }
    }
    for (int y = 1; y < H-1; y++){
        if (G(0, y) == 'C' && G(1, y) != '^') BAD(y, 0, "station 'C' non reliee a la colonne de retour");
    }
    for (int x = 1; x < L-1; x++){
        if (G(x, H-1) == 'P' && G(x, H-2) == '#') BAD(H-1, x, "zone de depot 'P' non accessible");
    }
    #undef BAD
    #undef G

    {
        free(carteValide);
        carteValide = grille;
        carteL = L;
        carteH = H;
    }
}

/* ---------------- robots ---------------- */

static void validerRobots(void){
    FILE * f = ouvrirFichier("robots.csv");
    if (f == NULL) return;

    char ligne[MAX_LIGNE], * champs[MAX_CHAMPS];
    char ids[MAX_REFS][20];
    int posX[MAX_REFS], posY[MAX_REFS], nb = 0, no = 0;

    while (fgets(ligne, sizeof(ligne), f) != NULL){
        no++;
        retirerFinLigne(ligne);
        if (no == 1 || ligne[0] == '\0') continue;
        int n = decouper(ligne, champs);
        if (n != 5){
            erreurNum(no, "%d champs au lieu de 5 (id;type;x;y;batterie)", n, 0);
            continue;
        }
        if (champs[0][0] == '\0') erreur(no, "%s", "identifiant vide");
        for (int i = 0; i < nb; i++){
            if (strcmp(ids[i], champs[0]) == 0){
                erreur(no, "identifiant en double : %s", champs[0]);
                break;
            }
        }
        if (nb < MAX_REFS){
            snprintf(ids[nb], sizeof(ids[nb]), "%s", champs[0]);
        }
        if (strcmp(champs[1], "LEGER") && strcmp(champs[1], "STANDARD") && strcmp(champs[1], "LOURD")){
            erreur(no, "type de robot inconnu : %s", champs[1]);
        }
        int posOk = 0;
        if (!estEntier(champs[2]) || !estEntier(champs[3])){
            erreur(no, "%s", "position non entiere");
        } else {
            int x = atoi(champs[2]), y = atoi(champs[3]);
            if (carteValide != NULL){
                if (x < 0 || y < 0 || x >= carteL || y >= carteH){
                    erreurNum(no, "position (%d,%d) hors de la carte", x, y);
                } else {
                    char c = carteValide[y*carteL + x];
                    if (strchr("><^v", c) == NULL){
                        char buf[100];
                        snprintf(buf, sizeof(buf), "robot place sur une case non circulable '%c' (%d,%d)", c, x, y);
                        erreur(no, "%s", buf);
                    } else posOk = 1;
                }
            } else posOk = 1;
            if (posOk && nb < MAX_REFS){
                for (int i = 0; i < nb; i++){
                    if (posX[i] == x && posY[i] == y){
                        erreurNum(no, "deux robots sur la meme case (%d,%d)", x, y);
                        break;
                    }
                }
                posX[nb] = x;
                posY[nb] = y;
            } else if (nb < MAX_REFS){
                posX[nb] = posY[nb] = -1;
            }
        }
        if (!estReel(champs[4]) || atof(champs[4]) < 0 || atof(champs[4]) > 100){
            erreur(no, "batterie invalide (0 a 100 attendu) : %s", champs[4]);
        }
        if (nb < MAX_REFS) nb++;
    }
    fclose(f);
    if (nb == 0) erreur(0, "%s", "aucun robot dans le fichier");
}

/* ---------------- produits ---------------- */

static char refs[MAX_REFS][20];
static int nbRefs = 0;

static void validerProduits(void){
    nbRefs = 0;
    FILE * f = ouvrirFichier("produits.csv");
    if (f == NULL) return;

    char ligne[MAX_LIGNE], * champs[MAX_CHAMPS];
    int no = 0;

    while (fgets(ligne, sizeof(ligne), f) != NULL){
        no++;
        retirerFinLigne(ligne);
        if (no == 1 || ligne[0] == '\0') continue;
        int n = decouper(ligne, champs);
        if (n != 7){
            erreurNum(no, "%d champs au lieu de 7 (reference;nom;poids_kg;categorie;x;y;stock)", n, 0);
            continue;
        }
        if (champs[0][0] == '\0') erreur(no, "%s", "reference vide");
        for (int i = 0; i < nbRefs; i++){
            if (strcmp(refs[i], champs[0]) == 0){
                erreur(no, "reference en double : %s", champs[0]);
                break;
            }
        }
        if (nbRefs < MAX_REFS){
            snprintf(refs[nbRefs++], sizeof(refs[0]), "%s", champs[0]);
        }
        if (champs[1][0] == '\0') erreur(no, "%s", "nom vide");
        if (!estReel(champs[2]) || atof(champs[2]) <= 0){
            erreur(no, "poids invalide (> 0 attendu) : %s", champs[2]);
        }
        if (strcmp(champs[3], "STANDARD") && strcmp(champs[3], "FRAGILE") && strcmp(champs[3], "VOLUMINEUX")){
            erreur(no, "categorie inconnue : %s", champs[3]);
        }
        if (!estEntier(champs[4]) || !estEntier(champs[5])){
            erreur(no, "%s", "position non entiere");
        } else if (carteValide != NULL){
            int x = atoi(champs[4]), y = atoi(champs[5]);
            if (x < 0 || y < 0 || x >= carteL || y >= carteH){
                erreurNum(no, "position (%d,%d) hors de la carte", x, y);
            } else {
                char c = carteValide[y*carteL + x];
                if (c != 'S'){
                    char buf[100];
                    snprintf(buf, sizeof(buf), "produit place sur '%c' (%d,%d) au lieu d'une etagere 'S'", c, x, y);
                    erreur(no, "%s", buf);
                }
            }
        }
        if (!estEntier(champs[6]) || atoi(champs[6]) < 0){
            erreur(no, "stock invalide (entier >= 0 attendu) : %s", champs[6]);
        }
    }
    fclose(f);
}

/* ---------------- commandes ---------------- */

static int refConnue(const char * ref){
    for (int i = 0; i < nbRefs; i++){
        if (strcmp(refs[i], ref) == 0) return 1;
    }
    return 0;
}

static void validerLignesCommande(int no, char * lignes){
    if (lignes[0] == '\0'){
        erreur(no, "%s", "commande sans aucune ligne");
        return;
    }
    char * p = lignes;
    while (p != NULL){
        char * suite = strchr(p, '|');
        if (suite != NULL) *suite++ = '\0';
        char * x = strrchr(p, 'x');
        if (x == NULL || x == p){
            erreur(no, "ligne de commande mal formee (REFxQTE attendu) : %s", p);
        } else {
            *x = '\0';
            if (!estEntier(x + 1) || atoi(x + 1) <= 0){
                erreur(no, "quantite invalide (entier > 0 attendu) : %s", x + 1);
            }
            if (!refConnue(p)){
                erreur(no, "reference inconnue : %s", p);
            }
        }
        p = suite;
    }
}

static void validerCommandes(void){
    FILE * f = ouvrirFichier("commandes.csv");
    if (f == NULL) return;

    char ligne[MAX_LIGNE], * champs[MAX_CHAMPS];
    char ids[MAX_REFS][20];
    int nb = 0, no = 0;

    while (fgets(ligne, sizeof(ligne), f) != NULL){
        no++;
        retirerFinLigne(ligne);
        if (no == 1 || ligne[0] == '\0') continue;
        int n = decouper(ligne, champs);
        if (n != 5){
            erreurNum(no, "%d champs au lieu de 5 (id;tick_arrivee;priorite;echeance;lignes)", n, 0);
            continue;
        }
        if (champs[0][0] == '\0') erreur(no, "%s", "identifiant vide");
        for (int i = 0; i < nb; i++){
            if (strcmp(ids[i], champs[0]) == 0){
                erreur(no, "identifiant en double : %s", champs[0]);
                break;
            }
        }
        if (nb < MAX_REFS){
            snprintf(ids[nb++], sizeof(ids[0]), "%s", champs[0]);
        }
        if (!estEntier(champs[1]) || atoi(champs[1]) < 0){
            erreur(no, "tick d'arrivee invalide : %s", champs[1]);
        }
        if (strcmp(champs[2], "STANDARD") && strcmp(champs[2], "EXPRESS")){
            erreur(no, "priorite inconnue : %s", champs[2]);
        }
        if (!estEntier(champs[3]) || atoi(champs[3]) < 0){
            erreur(no, "echeance invalide : %s", champs[3]);
        } else if (estEntier(champs[1]) && atoi(champs[3]) < atoi(champs[1])){
            erreur(no, "%s", "echeance avant le tick d'arrivee");
        }
        validerLignesCommande(no, champs[4]);
    }
    fclose(f);
}

int validerScenario(const char * dossier){
    nbErreurs = 0;
    snprintf(dossierCourant, sizeof(dossierCourant), "%s", dossier);
    free(carteValide);
    carteValide = NULL;

    validerCarte();
    validerProduits();
    validerRobots();
    validerCommandes();

    free(carteValide);
    carteValide = NULL;
    return nbErreurs;
}
