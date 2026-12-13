#include <stdio.h>
#include <stdlib.h>
#include "menus/menus.h"

void configDefaut(Config * cfg){
    cfg->niveau = 2;
    cfg->vitesse = 2;
    cfg->aleatoire = 0;
    cfg->affichage = 1;
    cfg->pauseTous = 0;
}

// niveaux 1 à 4 : scénarios normaux, niveaux 5 à 10 : scénarios volontairement invalides
static const char * nomNiveau(int niveau){
    switch (niveau){
        case 1: return "Exemple";
        case 2: return "Petit";
        case 3: return "Moyen";
        case 4: return "Grand";
        case 5: return "Erreur e1 fleche";
        case 6: return "Erreur e2 reference";
        case 7: return "Erreur e3 ligne";
        case 8: return "Erreur e4 etagere";
        case 9: return "Erreur e5 robot/mur";
        default: return "Erreur e6 dimensions";
    }
}

const char * dossierNiveau(int niveau){
    switch (niveau){
        case 1: return "scenarios/01_exemple";
        case 2: return "scenarios/02_petit";
        case 3: return "scenarios/03_moyen";
        case 4: return "scenarios/04_grand";
        case 5: return "scenarios/erreurs/e1_fleche_incoherente";
        case 6: return "scenarios/erreurs/e2_reference_inconnue";
        case 7: return "scenarios/erreurs/e3_ligne_mal_formee";
        case 8: return "scenarios/erreurs/e4_produit_hors_etagere";
        case 9: return "scenarios/erreurs/e5_robot_sur_mur";
        default: return "scenarios/erreurs/e6_dimensions_fausses";
    }
}

static void viderSaisie(){
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

// laisse le temps de lire l'écran avant que le menu ne l'efface
void attendreEntree(){
    printf("\nAppuyez sur Entree pour revenir au menu...");
    viderSaisie();      // fin de la ligne déjà tapée
    viderSaisie();      // attend la nouvelle touche Entrée
}

static void afficherMenu(Config * cfg){
    char valeur[30];

    system("clear");
    printf("╔══════════════════════════════════════════════════╗\n");
    printf("║        SIMULATEUR D'ENTREPOT LOGISTIQUE          ║\n");
    printf("╠══════════════════════════════════════════════════╣\n");
    printf("║                                                  ║\n");
    if (cfg->aleatoire){
        printf("║  %-26s: %-20s║\n", "[1] Niveau", "(aleatoire)");
    } else {
        printf("║  %-26s: %-20s║\n", "[1] Niveau", nomNiveau(cfg->niveau));
    }
    sprintf(valeur, "%.1f ticks/s", cfg->vitesse);
    printf("║  %-26s: %-20s║\n", "[2] Vitesse", valeur);
    printf("║  %-26s: %-20s║\n", "[3] Generateur aleatoire", cfg->aleatoire ? "OUI" : "NON");
    printf("║  %-26s: %-20s║\n", "[4] Sans affichage", cfg->affichage ? "NON" : "OUI");
    if (cfg->pauseTous == 0){
        sprintf(valeur, "jamais");
    } else {
        sprintf(valeur, "tous les %d ticks", cfg->pauseTous);
    }
    printf("║  %-26s: %-20s║\n", "[5] Pause automatique", valeur);
    printf("║                                                  ║\n");
    printf("║  [L] Lancer la simulation                        ║\n");
    printf("║  [0] Quitter                                     ║\n");
    printf("╚══════════════════════════════════════════════════╝\n\n");
    printf(" > Votre choix : ");
}

static void choisirNiveau(Config * cfg){
    int n = 0;
    printf("\n [1] Exemple   [2] Petit   [3] Moyen   [4] Grand\n");
    printf(" Scenarios d'erreurs :\n");
    printf(" [5] e1 fleche incoherente      [6] e2 reference inconnue\n");
    printf(" [7] e3 ligne mal formee        [8] e4 produit hors etagere\n");
    printf(" [9] e5 robot sur un mur        [10] e6 dimensions fausses\n");
    while (n < 1 || n > 10){
        printf(" Numero du niveau : ");
        if (scanf("%d", &n) != 1){
            viderSaisie();
            n = 0;
        }
    }
    cfg->niveau = n;
    cfg->aleatoire = 0;      // choisir un niveau désactive le générateur
}

static void choisirVitesse(Config * cfg){
    float v = 0;
    while (v < 0.5 || v > 10){
        printf("\n Vitesse de simulation entre 0.5 et 10 (en ticks par seconde) : ");
        if (scanf("%f", &v) != 1){
            viderSaisie();
            v = 0;
        }
    }
    cfg->vitesse = v;
}

static void choisirPause(Config * cfg){
    int n = -1;
    while (n < 0 || n > 9999){
        printf("\n Pause tous les combien de ticks ? (0 = jamais, 1 = pas a pas) : ");
        if (scanf("%d", &n) != 1){
            viderSaisie();
            n = -1;
        }
    }
    cfg->pauseTous = n;
}

int menuPrincipal(Config * cfg){
    char choix;

    while (1){
        afficherMenu(cfg);
        if (scanf(" %c", &choix) != 1){
            return 0;                       // fin de la saisie
        }
        if (choix == '1'){
            choisirNiveau(cfg);
        } else if (choix == '2'){
            choisirVitesse(cfg);
        } else if (choix == '3'){
            cfg->aleatoire = !cfg->aleatoire;
        } else if (choix == '4'){
            cfg->affichage = !cfg->affichage;
        } else if (choix == '5'){
            choisirPause(cfg);
        } else if (choix == 'l' || choix == 'L'){
            return 1;
        } else if (choix == '0'){
            return 0;
        }
    }
}