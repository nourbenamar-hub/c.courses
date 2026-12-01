#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct Livre {
    char titre[50];
    struct Livre *suivant;
} Livre;


Livre *ajouter_debut(Livre *tete, char *titre) {
    Livre *nouveau = (Livre *)malloc(sizeof(Livre));
    if (nouveau == NULL) {
        return tete;
    }
    strcpy(nouveau->titre, titre);
    nouveau->suivant = tete;
    return nouveau;
}

Livre *ajouter_fin(Livre *tete, char *titre) {
    Livre *nouveau = (Livre *)malloc(sizeof(Livre));
    strcpy(nouveau->titre, titre);
    nouveau->suivant = NULL;
    if (nouveau == NULL) {
        return tete;
    }
    if (tete == NULL){
        return nouveau;
    }
    else{
        Livre *tempo = tete;
        while (tempo->suivant != NULL) {
        tempo = tempo->suivant;
        }
        tempo->suivant = nouveau;
        return tete;
    }
}

void rechercher(Livre *tete, char *titre) {
    Livre *temp = tete;
    int pos = 1;
    while(temp !=NULL){
        if (strcmp(temp->titre, titre) == 0) {
            printf("Trouve a la position %d.\n", pos);
            return;
        }
        temp=temp->suivant;
        pos++;
    }
     printf("Titre introuvable.\n");
}

void afficher(Livre *tete) {
    if (tete == NULL) { 
        printf("La liste est vide.\n"); 
        return;
    }
    printf("\n--- Liste des livres ---\n");
    Livre* temp = tete;
    int i = 1;
    while (temp != NULL) {
        printf("%d. %s\n", i, temp->titre);
        temp = temp->suivant;
        i++;
    }
    printf("--\n");
}

void liberer(Livre *tete) {
    while (tete != NULL) {
        Livre *temp = tete;
        tete = tete->suivant;
        free(temp);
    }
}
int main(void) {
    Livre *bibliothéque = NULL;
    char titre[50];
    int choix;
    do {
        printf("\n--- Bibliotheque ---\n");
        printf("1. Ajouter un livre au debut\n");
        printf("2. Ajouter un livre a la fin\n");
        printf("3. Rechercher un titre\n");
        printf("4. Afficher tous les titres\n");
        printf("5. Quitter\n");
        printf("Choix : ");
        choix = lire_entier();
        switch (choix) {
            case 1:
                printf("entrer le titre du livre : ");
                fgets(titre, sizeof titre, stdin);
                bibliothéque  = ajouter_debut(bibliothéque, titre);
                break;
            case 2:
                printf("entrer le titre du livre : ");
                fgets(titre, sizeof titre, stdin);
                bibliothéque = ajouter_fin(bibliothéque, titre);
                break;
            case 3: 
                printf("entrer le titre du livre : ");
                fgets(titre, sizeof titre, stdin);
                rechercher(bibliothéque, titre);
                break;
            
            case 4:
                afficher(bibliothéque);
                break;

            case 5: 
                liberer(bibliothéque);
                break;
            default: 
                printf("Choix invalide.\n");
        }
    } while (choix != 5);
    return 0;
}