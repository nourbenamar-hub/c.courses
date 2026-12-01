#include <stdio.h>
int main ()
{
    int a , s =0;
    printf("donner votre nombre");
    scanf("%d",&a);
    if (a<0)
    {
        a=a*(-1);
    }
    while (a!=0)
    {
        s=s+(a%10);
        a=a/10;
    }
    printf("la somme des chiffres est:",s);
    scanf("%d",&s)
    return 0;
}