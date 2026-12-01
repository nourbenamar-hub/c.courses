#include <stdio.h>
#define Max 50
int main(void){
    int t[Max],n,ordre,x,i;
    printf(" donnez %d Taille du tableau :", Max);
    scanf("%d",&n);
    if (n<1 || n>Max ){
        printf("taille invalide .\n");
        return 1;
    }
    printf("ordre du tableau (1=croissant , 2= decroissant):");
    scanf("%d",&ordre);
    printf("saisissez %d entiers tries:\n",n);
    for (i=0; i<n;i++){
        printf ("t[%d]=",i);
        scanf("%d",&t[i]);
    }
    printf("element a rechercher:");
    scanf("%d",&x);
    int debut=0 , fin=n-1 , pos=-1;
    while(debut<=fin){
        int milieu=(debut+fin)/2;
        if (t[milieu]==x){
            pos=milieu;
            break;
        }
        if(ordre==1){
            if (t[milieu]<x){
                debut=milieu+1;
            }
            else{
                fin=milieu-1;
            }
        }else{
            if(t[milieu]>x){
                debut=milieu+1;
            }else{
                fin=milieu-1;
            }
        }
    }
    if(pos!=-1){
        printf("%d existe dand le tableau à la position %d.\n",x,pos+1);
    }else{
        printf("%d n'existe pas dans le tableau.\n",x);
    }
    return 0;
}