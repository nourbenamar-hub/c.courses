#include <stdio.h>
int main()
{
    int m , c , a , b , d ;
    do 
    {
        printf("tapez votre montant à retirer:");
        scanf("%d",&m);
        if ((m%10)!=0)
        {printf("ce montant ne peut pas étre distribué \n");
        }else 
        {
            a=m/50;
            b=(m%50)/20;
            c=((m%50)%20)/10;
            printf("votre montant sera distribué ....");
        }
        do
        {
            printf("si vous voulez une autre operation tapez 0 si non 1:");
            scanf("%d",&d);
        }while (d!=0 && d!=1);
    }while (d==0);
    printf(" ok merci");
    return 0;
}