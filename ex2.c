#include <stdio.h>
int main()
{
    int k=1 , j=1  , c,n,i ;
    do
    {
        printf("donner le rang de suite :");
        scanf("%d",&n);
    }while(n<=0);
    if (n==1)
    {
        printf(u1=%d",k);

    }else if (n==2){
        printf("u2=%d",j);
    }else
    {
        for (i=3 ;i<=n;i++)
        {
            c=k+j;
            k=j;
            j=c;
        }
        printf(" %d","%d",&n,&c");
    }
    return 0;
}