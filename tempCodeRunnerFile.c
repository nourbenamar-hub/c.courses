#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Action {
    char nom[100];
    struct Action *suivant;
} Action;

void lire_texte(const char *invite, char *buf, int taille) {
    printf("%s", invite);
    if (fgets(buf, taille, stdin) == NULL) buf[0] = '\0';
    buf[strcspn(buf, "\n")] = '\0';
}

int lire_entier(void) {
    char buf[32];
    int n = 0;
    if (fgets(buf, sizeof buf, stdin) == NULL || sscanf(buf, "%d", &n) != 1) return -1;
    return n;
}

/* Empiler : insertion au sommet */
Action *empiler(Action *sommet, const char *nom) {
    Action *a = malloc(sizeof(Action));
    if (a == NULL) { printf("Erreur memoire.\n"); exit(1); }
    strncpy(a->nom, nom, sizeof(a->nom) - 1);
    a->nom[sizeof(a->nom) - 1] = '\0';
    a->suivant = sommet;
    return a;
}

/* Depiler : retire le sommet */
Action *depiler(Action *sommet) {
    if (sommet == NULL) { printf("La pile est vide : rien a annuler.\n"); return NULL; }
    printf("Action annulee : %s\n", sommet->nom);
    Action *suiv = sommet->suivant;
    free(sommet);
    return suiv;
}

void afficher_sommet(Action *sommet) {
    if (sommet == NULL) printf("La pile est vide.\n");
    else printf("Prochaine action annulee : %s\n", sommet->nom);
}

void afficher_tout(Action *sommet) {
    if (sommet == NULL) { printf("La pile est vide.\n"); return; }
    printf("Actions (de la plus recente a la plus ancienne) :\n");
    int i = 1;
    for (Action *p = sommet; p != NULL; p = p->suivant)
        printf("%d. %s\n", i++, p->nom);
}

void liberer(Action *sommet) {
    while (sommet != NULL) {
        Action *tmp = sommet;
        sommet = sommet->suivant;
        free(tmp);
    }
}

int main(void) {
    Action *pile = NULL;
    char nom[100];
    int choix;
    do {
        printf("\n--- Historique d'annulations ---\n");
        printf("1. Ajouter une nouvelle action\n");
        printf("2. Annuler la derniere action\n");
        printf("3. Afficher l'action qui sera annulee\n");
        printf("4. Afficher toutes les actions\n");
        printf("5. Quitter\n");
        printf("Choix : ");
        choix = lire_entier();
        switch (choix) {
            case 1:
                lire_texte("Nom de l'action : ", nom, sizeof nom);
                pile = empiler(pile, nom);
                break;
            case 2: pile = depiler(pile); break;
            case 3: afficher_sommet(pile); break;
            case 4: afficher_tout(pile); break;
            case 5: printf("Au revoir !\n"); break;
            default: printf("Choix invalide.\n");
        }
    } while (choix != 5);
    liberer(pile);
    return 0;
}