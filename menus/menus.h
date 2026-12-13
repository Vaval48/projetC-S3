#ifndef MENUS_H
#define MENUS_H

typedef struct{
    int niveau;        // 1 à 4 : scénarios normaux, 5 à 10 : scénarios d'erreurs
    float vitesse;     // ticks par seconde (0.5 à 10)
    int aleatoire;     // 1 = on génère un scénario aléatoire
    int affichage;     // 0 = mode sans affichage
    int pauseTous;     // pause tous les N ticks (0 = jamais)
}Config;

void configDefaut(Config * cfg);
const char * dossierNiveau(int niveau);
int menuPrincipal(Config * cfg);     // 1 = lancer la simulation, 0 = quitter
void attendreEntree();

#endif