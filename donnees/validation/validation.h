#ifndef VALIDATION_H
#define VALIDATION_H

/* Verifie les 4 fichiers d'un scenario (carte.txt, robots.csv, produits.csv,
   commandes.csv). Affiche pour chaque erreur : fichier, ligne et cause.
   Retourne le nombre d'erreurs trouvees (0 = scenario valide). */
int validerScenario(const char * dossier);

#endif
