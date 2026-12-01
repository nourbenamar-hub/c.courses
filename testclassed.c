#include <stdio.h>
#include <string.h>
#define max_produits 50
typedef struct {
    int id;
    char nom[50];
    int quantité;
    float prix;
}produit;
int main(void){
    stoc=[];
    if (*n>max_produits){
        printf("inventaire plein");
        return 0;
    }
    printf("nom:");
    scanf("%s",stoc[*n].nom);
    printf("quantité:");
    scanf("%d",stoc[*n].quantité);
    printf("prix:");
    scanf ("%f",stoc[*n].prix);
    int i;
    printf(" %s %d %f" ,"nom"," quantité"," prix");
    for (i=0 ; i<n ; i++){
        printf("%s %d %f" , stoc[i].nom, stoc[i].quantité , stoc[i].prix);
    }
    printf("donnez le produit a achetee:");
    scanf("%s",nom);
    int i , q;
    for(i=0 i<n ,i++){
        if strcmp(stoc[i].nom=nom){
            printf("quantité souhaitée:");
            scanf("%d",&d);
            if (q<0){
                printf("quantité invalide");
            }
            if(q>stoc[i].quantité){
                printf("quantité du stock insuffisante!")
            }else{
                printf("quantité suffisante")
            }
        }

    }
}
