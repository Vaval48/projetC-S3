CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -g -D_DEFAULT_SOURCE

EXEC = projetC

SRC = main.c affichages/affichages.c menus/menus.c donnees/robot/robot.c donnees/produit/produit.c donnees/commande/commande.c donnees/carte/carte.c donnees/validation/validation.c logiques_metiers/logique.c donnees/historique/historique.c generateur-niveaux/generateur-carte.c generateur-niveaux/generateur-robot.c generateur-niveaux/generateur-produit.c generateur-niveaux/generateur-commande.c generateur-niveaux/generateur-scenario.c


OBJ = $(SRC:.c=.o)
HDR = $(wildcard *.h */*.h */*/*.h)

all: $(EXEC)

$(EXEC): $(OBJ)
	$(CC) $(CFLAGS) -o $(EXEC) $(OBJ)

%.o: %.c $(HDR)
	$(CC) $(CFLAGS) -I. -c $< -o $@

clean:
	rm -f $(OBJ) $(EXEC)

.PHONY: all clean