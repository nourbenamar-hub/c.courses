#include <stdio.h>
#include <string.h>
struct Etudiant {
    char nom[30];
    float note ;
};
void lireEtudiant(struct Etudiant *e){
    printf("Entrez le nom de l'étudiant:");
    scanf("%s",e->nom);
    do{
        printf("entrez la note de &s (entre 0.0 et 20.0) :");
        scanf("%f",&e->note);
    }while (e->note<0.0 || e->note>20.0);
}
void afficherEtudiant(struct Etudiant e){
    printf("-Nom:%-15s | Note:%.2f/20\n",e.nom ,e.note);
}
float calculerMoyenneClasse(struct Etudiant promo[],int n){
    float somme=0.0;
    for (int i=0 ; i<n;i++){
        somme+=promo[i].note;
    }
    return somme/n;
}
int chercherMajor(struct Etudiant promo[],int n ){
    int id_max=0;
    for (int i=0;i<n;i++){
        if (promo[i].note >promo[id_max].note){
            id_max=i;
        }
    }
    return id_max;
}
int compterAdmis(struct Etudiant promo[],int n ){
    int nbAdmis=0;
    for (int i=0 ; i<n ; i++){
        if(promo[i].note >=10.0){
            nbAdmis++;
        }
    }
    return nbAdmis;
}
int main(){
    struct Etudiant promo[30];
    int n;
    do{
        printf(" donnez le nombre d'etudiants (entre 1 et 30)");
        scanf("%d",&n);
    }while (n<1 || n>30);
    printf("\n=== SAISIE DES ETUDIANTS===\n");
    for (int i=0;i<n ; i++){
        printf("\n Etudiant n°%d:\n",i+1);
        lireEtudiant(&promo[i]);
    }printf("\n=== LISTE DE LA PROMOTION ===\n");
    for  (int i=0 ; i<n ; i++){
        afficherEtudiant(promo[i]);
    }
    float moyenne=calculerMoyenneClasse(promo,n);
    int idxMajor=chercherMajor(promo,n);
    int admis=compterAdmis(promo,n);


}