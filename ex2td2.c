#include <stdio.h>
#define max 10
int main(void){
    int a[max][max],r[max][max],n,i,j,k;
    printf("donnez %d taille du tableau :" , max);
    scanf("%d",&n);
    if(n<1 || n>max){
        printf("taille invalide !.\n");
        return 1;
    }
    for(i=0 ; i<n ; i++){
        for (j=0 ; j<n ; j++){
            printf("a[%d][%d]=",i , j);
            scanf("%d",&a[i][j]);
        }
    }
    for (i=0 ; i<n ; i++){
        for (j=0 ;j<n ; j++){
            r[i][j]=0;
            for (k=0 ; k<n ; k++){
                r[i][j]+=a[i][k]*a[j][k];
            }
        }
    }
    printf("resultat de a* a^t :\n");
    for (i=0 ; i<n ; i++){
        for (j=0 ; j<n ; j++){
            printf("%6d",r[i][j]);
        }
        printf("\n");
    }
    int sym=1;
    for (i=0 ; i<n && sym ; i++){
        for (j=0 ; j<n ; j++){
            if (r[i][j] != r[j][i]){
                sym=0;
                break;
            }
        }
    }
    printf(" la matrice resultante %s symetrique .\n", sym? "est" :"n'est pas");
    return 0;
}
 
