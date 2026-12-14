# projetC-S3 — Simulateur d'entrepôt logistique

Simulation en C, au tour par tour (*ticks*), d'un entrepôt dans lequel des robots
préparent des commandes : ils suivent des couloirs à sens unique, vont prélever
les produits sur les étagères, les déposent en zone de préparation et se rechargent
en station quand leur batterie baisse.

## Membres du projet

- Valentin Dubois
- Baptiste Decome
- Malo Ozimina
- Manon Brouquier

---

## Sommaire

1. [Compilation et lancement](#1-compilation-et-lancement)
2. [Vue d'ensemble de l'architecture](#2-vue-densemble-de-larchitecture)
3. [Arborescence](#3-arborescence)
4. [Modules](#4-modules)
5. [Modèle de données](#5-modèle-de-données)
6. [Déroulement d'une simulation](#6-déroulement-dune-simulation)
7. [Format des scénarios](#7-format-des-scénarios)
8. [Paramètres et constantes](#8-paramètres-et-constantes)

---

## 1. Compilation et lancement

```bash
make          # compile l'exécutable ./projetC (gcc -Wall -Wextra -std=c11 -g)
./projetC     # ouvre le menu principal
make clean    # supprime les .o et l'exécutable
```

Le programme doit être lancé **depuis la racine du projet** : les chemins des
scénarios (`scenarios/...`) sont relatifs.

Code de retour : `1` si un scénario invalide a été lancé pendant la session, `0` sinon.

---

## 2. Vue d'ensemble de l'architecture

Le code est découpé en couches. Chaque couche ne dépend que des couches situées en dessous.

```mermaid
flowchart TD
    main["main.c<br/>boucle menu → simulation"]

    subgraph IHM["Interface"]
        menus["menus/<br/>configuration (Config)"]
    end

    subgraph Prep["Préparation du scénario"]
        gen["generateur-niveaux/<br/>scénario aléatoire"]
        valid["donnees/validation/<br/>contrôle des 4 fichiers"]
    end

    subgraph Metier["Logique métier"]
        logique["logiques_metiers/logique.c<br/>boucle de ticks, déplacements,<br/>batterie, missions, affichage"]
    end

    subgraph Donnees["Données"]
        robot["robot/"]
        produit["produit/"]
        commande["commande/<br/>+ affectation"]
        carte["carte/"]
        histo["historique/"]
        casesH["case.h"]
    end

    main --> menus
    main --> gen
    main --> valid
    main --> Donnees
    main --> logique
    logique --> Donnees
    gen --> robot
```

| Couche | Rôle |
|---|---|
| **Point d'entrée** (`main.c`) | Boucle `menu → lancerSimulation`, ouverture des fichiers, création et libération des listes. |
| **Interface** (`menus/`) | Menu texte, saisie et stockage des paramètres dans une structure `Config`. |
| **Préparation** (`generateur-niveaux/`, `donnees/validation/`) | Génère un scénario aléatoire et/ou vérifie qu'un scénario est valide avant de le charger. |
| **Données** (`donnees/`) | Structures (listes chaînées) et fonctions de chargement depuis les fichiers CSV/TXT. |
| **Logique métier** (`logiques_metiers/`) | Moteur de simulation : un tick = arrivée des commandes, affectation, déplacements, batterie, prélèvement, livraison. |

---

## 3. Arborescence

```
projetC-S3/
├── Makefile
├── main.c                         # point d'entrée
├── menus/                         # menu principal et Config
│   ├── menus.h
│   └── menus.c
├── donnees/
│   ├── case.h                     # enum TYPE_CASE
│   ├── carte/                     # chargement + affichage coloré de la carte
│   ├── robot/                     # struct Robot, chargement robots.csv
│   ├── produit/                   # struct Produit, chargement produits.csv
│   ├── commande/                  # struct Commande/LigneCommande, chargement,
│   │                              # arrivée et affectation des commandes
│   ├── historique/                # sauvegarde des ticks (retour arrière en pause)
│   ├── validation/                # vérification complète d'un scénario
│   └── stats/                     # (non compilé, voir §9)
├── logiques_metiers/
│   ├── logique.h
│   └── logique.c                  # moteur de simulation (~900 lignes)
├── generateur-niveaux/            # génération d'un scénario aléatoire
│   ├── generateur-scenario.c      # orchestre les 4 générateurs
│   ├── generateur-carte.c
│   ├── generateur-robot.c
│   ├── generateur-produit.c
│   └── generateur-commande.c
├── affichages/                    # (vide en pratique, voir §9)
└── scenarios/
    ├── 01_exemple/ 02_petit/ 03_moyen/ 04_grand/   # scénarios valides
    ├── aleatoire/                                  # écrit par le générateur (ignoré par git)
    └── erreurs/e1_… à e6_…/                        # scénarios volontairement invalides
```

Les `#include` sont écrits depuis la racine (`#include "donnees/robot/robot.h"`),
d'où l'option `-I.` dans le `Makefile`.

---

## 4. Modules

### 4.1 `main.c` — point d'entrée

- `main()` initialise le générateur aléatoire (`srand(time(NULL))`), charge la
  configuration par défaut, puis répète `menuPrincipal()` → `lancerSimulation()`.
- `lancerSimulation()` :
  1. choisit le dossier du scénario (`dossierNiveau()`) ou génère un scénario
     aléatoire dans `scenarios/aleatoire` ;
  2. appelle `validerScenario()` et **annule** la simulation s'il y a des erreurs ;
  3. ouvre les 4 fichiers et construit les listes (`creationListeRobot`,
     `creationListeProduit`, `creationListeCommande`, `creationListeCarte`) ;
  4. lance `simulationRobots()` ;
  5. libère toute la mémoire.

### 4.2 `menus/` — interface utilisateur

Structure de configuration :

```c
typedef struct {
    int   niveau;     // 1-4 : scénarios normaux, 5-10 : scénarios d'erreurs
    float vitesse;    // ticks par seconde (0.5 à 10)
    int   aleatoire;  // 1 = générer un scénario aléatoire
    int   affichage;  // 0 = mode sans affichage (calcul seul)
    int   pauseTous;  // pause tous les N ticks (0 = jamais, 1 = pas à pas)
} Config;
```

Le menu affiche la configuration courante et permet de modifier chaque champ
(`[1]` à `[5]`), de lancer (`[L]`) ou de quitter (`[0]`).

### 4.3 `donnees/` — structures et chargement

| Module | Contenu |
|---|---|
| `case.h` | `TYPE_CASE` : `MUR`, `ETAGERE`, `VERS_HAUT/BAS/GAUCHE/DROITE`, `STATION_PREPARATION`, `STATION_CHARGE`. |
| `carte/` | `creationListeCarte()` lit `carte.txt` dans un tableau 1D de `char` (`longueur × largeur`), `indiceCarte(x, y)` convertit des coordonnées en indice, `affichageCarte()` affiche la carte en couleurs ANSI. |
| `robot/` | `struct Robot`, `ajoutRobot()`, `creationListeRobot()`, `convertirTypeRobot()` (texte → `TYPE_ROBOT`). |
| `produit/` | `struct Produit`, `creationListeProduit()`, `convertirTypeProduit()`, `nomTypeProduit()`. |
| `commande/` | `struct Commande` et `LigneCommande` (liste de lignes par commande), chargement (`creationListeCommande()` + découpage `P0001x4\|P0002x1`), et la **logique d'ordonnancement** : `arriveeCommandes()`, `prochaineCommande()`, `affectationCommandes()`. |
| `historique/` | Liste doublement chaînée de « photos » de l'état (robots, commandes, stocks) à chaque tick, limitée à `HISTORIQUE_MAX = 300` ticks. Sert à reculer/avancer pendant une pause. |
| `validation/` | `validerScenario(dossier)` : contrôle complet des 4 fichiers, affiche *fichier, ligne, cause* pour chaque erreur et renvoie le nombre d'erreurs. |

### 4.4 `logiques_metiers/logique.c` — moteur de simulation

C'est le cœur du projet. Il regroupe :

| Bloc | Fonctions principales |
|---|---|
| Boucle principale | `simulationRobots()` |
| Calcul des trajets | `preparerDistances()`, `successeurs()`, `distanceStation()`, `distanceStationLibre()`, `coutMission()` |
| Déplacement | `deplacementRobot()`, `peutAvancerCeTick()`, `caseOccupee()` |
| Batterie | `gestionBatterie()`, `consoParCase()`, `batterieNecessaire()` |
| Missions | `verifierMissionsRealisables()`, `traiterMission()`, `traiterLivraison()`, `capaciteRobot()` |
| Fin de simulation | `toutesCommandesTerminees()`, `afficherStatistiques()` |
| Affichage / pause | `afficherTick()`, `afficherResume()`, `ajoutDesRobotsCarte()`, `pauseSimulation()` |

**Champ de distances.** Au début de la simulation, `preparerDistances()` calcule
une fois pour toutes, pour chaque case, le nombre de cases à parcourir (en suivant
les flèches, avec le raccourci de descente dans un couloir `v`) pour atteindre une
case d'accès à une station de charge. Le calcul se fait par propagation itérative
jusqu'à stabilité. Le résultat (`champDistance`) sert ensuite à chaque tick pour
décider si un robot doit aller se recharger, sans recalculer de chemin.

**Règles de déplacement** (`deplacementRobot()`), pour chaque robot à chaque tick :

1. un robot `EN_PANNE` ou `EN_CHARGE` ne bouge pas ; un robot `LOURD` n'avance
   qu'aux ticks pairs ;
2. direction par défaut = la flèche de la case (`> < ^ v`) ; on sort de `P` vers le
   haut et de `C` vers la droite ;
3. **embranchement** : un robot en mission descend dans un couloir `v` si l'étagère
   visée est dans la colonne voisine ;
4. **livraison** : un robot `EN_LIVRAISON` descend dans une zone `P` située juste en dessous ;
5. **batterie** : si la batterie ne suffit pas pour rejoindre une station
   (+ marge), le robot prend le chemin le plus court vers une station, attend devant
   une station occupée si besoin, ou entre en station de manière opportuniste
   sous 50 % ;
6. **anti-blocage en zone P** : échange de place avec un robot qui sort de `P` ;
7. le déplacement n'a lieu que si la case cible est dans la carte et libre ; il
   consomme de la batterie et incrémente `distance`.

### 4.5 `generateur-niveaux/` — scénario aléatoire

`genererScenarioAleatoire(dossier)` appelle dans l'ordre (chaque étape relit les
fichiers déjà écrits) :

1. `generateurCarte()` — carte de largeur `20 + 3k` et de hauteur 9 à 30, couloirs
   conformes aux règles de validation, stations `C` et zones `P` placées au hasard ;
2. `generateurRobot()` — 3 à 6 robots de type aléatoire, placés sur des cases
   de circulation, batterie entre 50 et 100 % ;
3. `generateurProduit()` — produits tirés d'une liste de modèles, placés sur les
   étagères `S` lues dans `carte.txt` ;
4. `generateurCommande()` — 20 à 60 commandes (1 sur 5 en `EXPRESS`), 1 à 3 lignes
   chacune, uniquement sur des produits en stock.

---

## 5. Modèle de données

Toutes les entités sont stockées en **listes simplement chaînées** (champ `suivant`).
La carte est un tableau 1D de `char`, indexé par `y * longueur + x`.

```mermaid
classDiagram
    class Robot {
        char id[10]
        TYPE_ROBOT type
        ETAT_ROBOT etat / etatAvant
        int x, y
        float batterie
        float charge
        int distance
        Commande* commande
        LigneCommande* ligne
    }
    class Commande {
        int id
        int tickarrive
        PRIORITE priorite
        int echeance
        ETAT_COMMANDE etat
        int tick_fin
        LigneCommande* lignes
    }
    class LigneCommande {
        char produit[10]
        int quantite
    }
    class Produit {
        char reference[10]
        char* nom
        float poids
        CATEGORIE_PRODUIT categorie
        int Xetagere, Yetagere
        int stock
    }
    Robot --> Commande : commande en cours
    Robot --> LigneCommande : ligne en cours
    Commande "1" --> "*" LigneCommande : lignes
    LigneCommande ..> Produit : référence (texte)
```

Le lien `LigneCommande → Produit` se fait par la **référence texte**
(`rechercherProduitReference()`), pas par un pointeur.

### Types de robots

| Type | Capacité | Consommation | Vitesse |
|---|---|---|---|
| `LEGER` | 10 kg | 0,1 % / case | 1 case / tick |
| `STANDARD` | 40 kg | 0,2 % / case | 1 case / tick |
| `LOURD` | 150 kg | 0,3 % / case | 1 case / 2 ticks |

### Cycle de vie d'un robot

```mermaid
stateDiagram-v2
    [*] --> LIBRE
    LIBRE --> EN_MISSION : commande affectée
    EN_MISSION --> EN_LIVRAISON : toutes les lignes prélevées<br/>ou capacité atteinte
    EN_LIVRAISON --> EN_MISSION : dépôt en P, lignes restantes
    EN_LIVRAISON --> LIBRE : dépôt en P, commande TERMINEE
    EN_MISSION --> LIBRE : commande REFUSEE<br/>(trop lourde / hors de portée)
    LIBRE --> EN_CHARGE : entre sur une case C
    EN_MISSION --> EN_CHARGE : entre sur une case C
    EN_LIVRAISON --> EN_CHARGE : entre sur une case C
    EN_CHARGE --> LIBRE : batterie rechargée (etatAvant)
    EN_CHARGE --> EN_MISSION : batterie à 100 % (etatAvant)
    EN_CHARGE --> EN_LIVRAISON : batterie rechargée (etatAvant)
    LIBRE --> EN_PANNE : batterie à 0 hors station
    EN_MISSION --> EN_PANNE : batterie à 0 hors station
    EN_LIVRAISON --> EN_PANNE : batterie à 0 hors station
    EN_PANNE --> [*]
```

`etatAvant` mémorise l'état avant la recharge pour que le robot reprenne sa tâche.

### Cycle de vie d'une commande

```mermaid
stateDiagram-v2
    [*] --> A_VENIR
    A_VENIR --> EN_ATTENTE_COMMANDE : tick >= tick_arrivee
    EN_ATTENTE_COMMANDE --> EN_PREPARATION : affectée à un robot LIBRE
    EN_ATTENTE_COMMANDE --> REFUSEE : stock insuffisant
    EN_PREPARATION --> TERMINEE : dernière livraison en P
    EN_PREPARATION --> REFUSEE : ligne trop lourde<br/>ou étagère hors de portée
    TERMINEE --> [*]
    REFUSEE --> [*]
```

**Ordonnancement** (`affectationCommandes()`) : chaque robot `LIBRE` reçoit la
prochaine commande en attente, les `EXPRESS` en priorité. Le stock disponible tient
compte des quantités déjà réservées par les robots en mission.

---

## 6. Déroulement d'une simulation

```mermaid
sequenceDiagram
    participant U as Utilisateur
    participant M as main.c
    participant V as validation
    participant D as donnees
    participant L as logique

    U->>M: [L] Lancer
    opt Générateur aléatoire activé
        M->>M: genererScenarioAleatoire("scenarios/aleatoire")
    end
    M->>V: validerScenario(dossier)
    alt erreurs > 0
        V-->>U: liste des erreurs, retour au menu
    else scénario valide
        M->>D: création des listes + carte
        M->>L: simulationRobots(...)
        L->>L: preparerDistances()
        loop chaque tick (max 500 000)
            L->>D: arriveeCommandes / affectationCommandes
            L->>L: historique + affichage + pause éventuelle
            L->>L: verifierMissionsRealisables
            L->>L: deplacementRobot
            L->>L: gestionBatterie
            L->>L: traiterMission / traiterLivraison
            L->>L: test de fin
        end
        L-->>U: statistiques finales
        M->>D: libération mémoire
    end
```

### Conditions d'arrêt

| Motif | Condition |
|---|---|
| Fin normale | toutes les commandes sont `TERMINEE` ou `REFUSEE` |
| Blocage | au moins un robot `EN_PANNE` depuis `TICKS_BLOCAGE = 20` ticks |
| Limite | `TICKS_MAX = 500 000` ticks atteints |
| Utilisateur | touche `[m]` pendant une pause (pas de statistiques) |

### Mode pause et historique

Quand `pauseTous > 0`, la simulation s'arrête tous les N ticks :

- `[a]` recule d'un tick (restauration depuis l'historique) ;
- `[d]` avance d'un tick (rejoue l'historique, ou calcule un nouveau tick si on est au bout) ;
- `[c]` continue en automatique, `[m]` revient au menu.

L'historique n'est alimenté que lorsque l'affichage est actif. Il garde les 300
derniers ticks.

### Mode sans affichage

Avec `affichage = 0`, il n'y a ni rafraîchissement d'écran, ni `usleep`, ni
historique : la simulation tourne à pleine vitesse et seules les statistiques
finales sont affichées.

---

## 7. Format des scénarios

Un scénario est un dossier contenant 4 fichiers.

**`carte.txt`** — première ligne `largeur hauteur`, puis la grille :

| Caractère | Signification |
|---|---|
| `#` | mur |
| `S` | étagère |
| `>` `<` `^` `v` | couloir à sens unique |
| `C` | station de charge (bord gauche) |
| `P` | zone de préparation / dépôt (bord bas) |

Structure imposée (vérifiée par `validation.c`) : ligne 1 = `>>>…v`, avant-dernière
ligne = `^<<<…`, colonne 1 = `^` (retour), zone centrale composée uniquement de `S`
et de couloirs `v`, chaque étagère voisine d'un couloir `v`.

**`robots.csv`** : `id;type;x;y;batterie` (`LEGER|STANDARD|LOURD`, batterie 0-100)

**`produits.csv`** : `reference;nom;poids_kg;categorie;x;y;stock`
(`STANDARD|FRAGILE|VOLUMINEUX`, `x;y` = position de l'étagère `S`)

**`commandes.csv`** : `id;tick_arrivee;priorite;echeance;lignes`
(`STANDARD|EXPRESS`, lignes au format `REFxQTE|REFxQTE`)

### Scénarios d'erreurs fournis

| Niveau | Dossier | Erreur testée |
|---|---|---|
| 5 | `e1_fleche_incoherente` | flèche contraire à la structure des couloirs |
| 6 | `e2_reference_inconnue` | commande sur une référence absente de `produits.csv` |
| 7 | `e3_ligne_mal_formee` | ligne CSV mal formée |
| 8 | `e4_produit_hors_etagere` | produit placé ailleurs que sur une case `S` |
| 9 | `e5_robot_sur_mur` | robot positionné sur un mur |
| 10 | `e6_dimensions_fausses` | dimensions annoncées différentes de la grille |

---

## 8. Paramètres et constantes

Définis en tête de `logiques_metiers/logique.c` (sauf mention contraire) :

| Constante | Valeur | Rôle |
|---|---|---|
| `TICKS_MAX` (`main.c`) | 500 000 | durée maximale d'une simulation |
| `TICKS_BLOCAGE` (`logique.h`) | 20 | ticks de panne avant l'arrêt pour blocage |
| `HISTORIQUE_MAX` (`historique.h`) | 300 | ticks conservés pour le retour arrière |
| `VITESSE_RECHARGE` | 5 % / tick | recharge en station |
| `MARGE_SECURITE` / `MARGE_MISSION` | 20 cases | réserve de batterie pour rentrer en station |
| `SEUIL_DYNAMIQUE` | 60 % | en dessous, on ne compte que les stations **libres** |
| `SEUIL_OPPORTUNISTE` | 50 % | en dessous, le robot se recharge s'il passe devant une station libre |
| `SEUIL_SORTIE` | 100 % | niveau de sortie de station pour un robot sans mission |

---

L'usage de l'IA pendant le projet est documenté dans [`ia.md`](ia.md).