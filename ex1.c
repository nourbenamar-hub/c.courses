#include <stdio.h>
int main()
{
    int =0;
    float a,b,r;
    char oper;
    printf("donnez votre expression:");
    scanf("%f","%c","%f",&a , &oper , &b );
    switch (oper)
    {
        case '+':r=a+b ;
        break;
        case '-':r=a-b ;
        break ;
        case '*':r=a*b ; 
        break ;
        case '/':
             if (b!=0)
             {r=a/b};
             else
             {printf("error");
                i=1;}
            break ;
        defaut:printf("error");
        break;
    }
    if (i==0)
    {printf ("%f","%c","%f" , a ,oper ,b);}
    return 0;
}