#include <stdio.h>
#define n 10
int main(void){
    float notes[n] , somme=0,max , min ;
    int i , nbmoy=0;
    for (i=0 ; i<n ; i++){
        do{
            printf("note de l'etudiant %d :",i+1);
            scanf("%f",&notes[i]);
        }while (notes[i]<0 || notes[i]>20);
    }
    max=min=notes[0];
    for (i=0 ; i<n ; i++){
        somme+=notes[i];
        if( notes[i]>max){
            max=notes[i];
        }
        if (notes[i]<min){
            min=notes[i];
        }
        if(notes[i]>=10){
            nbmoy++;
        }
    }
    printf("moyenne de la classe:%2f\n",somme/n);
    printf("note la plus élevéé:%2f\n",max);
    printf("note la plus élevée:%2f\n",min);
    printf("les etudiants ayant la moyenne (>=10):%d\n",nbmoy);
    return 0;
}