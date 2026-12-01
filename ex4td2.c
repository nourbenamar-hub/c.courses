#include <stdio.h>
#include <string.h>
#define MAX 100
typedef struct {
    char nom[50];
    float prix;
    int quantite;
} Produit;
void ajouter(Produit stock[], int *n) {
    if (*n >= MAX) { 
        printf("Inventaire plein.\n"); 
        return;
    }
    printf("Nom : ");
    scanf("%s", stock[*n].nom);
    printf("Prix : ");
    scanf("%f", &stock[*n].prix);
    printf("Quantite : ");
    scanf("%d", &stock[*n].quantite);
    (*n)++;
    printf("Produit ajoute.\n");
}

void afficher(Produit stock[], int n) {
    int i;
    printf("\n%s %s %s\n", "Nom", "Prix", "Quantite");
    for (i = 0; i < n; i++)
        printf("%s %.2f %d\n", stock[i].nom, stock[i].prix, stock[i].quantite);
}

void acheter(Produit stock[], int n) {
    char nom[50];
    int q, i;
    printf("Nom du produit a acheter : ");
    scanf("%49s", nom);
    for (i = 0; i < n; i++) {
        if 
            return;
        }
    }
    printf("Produit introuvable.\n");
}

int main(void) {
    Produit stock[MAX];
    int n = 0, choix;

    do {
        printf("\n--- MAGASIN ---\n1. Ajouter un produit\n2. Afficher le stock\n"
               "3. Acheter un produit\n0. Quitter\nChoix : ");
        scanf("%d", &choix);
        switch (choix) {
            case 1: ajouter(stock, &n); break;
            case 2: afficher(stock, n); break;
            case 3: acheter(stock, n); break;
            case 0: printf("Au revoir.\n"); break;
            default: printf("Choix invalide.\n");
        }
    } while (choix != 0);
    return 0;
}
