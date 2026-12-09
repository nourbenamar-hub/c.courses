/* Version console: gcc main_console.c document.c -o editeur */
#include <stdio.h>
#include <string.h>
#include "document.h"

static void lire_texte(char *buf) {
    if (!fgets(buf, MAX_CHAR, stdin)) buf[0] = '\0';
    buf[strcspn(buf, "\n")] = '\0';
}

static int lire_entier(void) {
    char buf[32];
    int n;
    if (!fgets(buf, sizeof buf, stdin)) return -1;
    return sscanf(buf, "%d", &n) == 1 ? n : -1;
}

static void afficher(Document *d) {
    if (d->nb == 0) { printf("(document fargh)\n"); return; }
    int i = 1;
    for (Ligne *p = d->tete; p; p = p->suivant)
        printf("%d | %s\n", i++, p->texte);
}

static void resultat(int ok, const char *msg_ok, const char *msg_err) {
    printf("%s\n", ok ? msg_ok : msg_err);
}

int main(void) {
    Editeur ed;
    editeur_init(&ed);
    int choix, p, c, n;
    char texte[MAX_CHAR], nom[100];

    do {
        printf("\n===== BLOC-NOTES %s=====\n", ed.doc.modifie ? "(*) " : "");
        printf(" 1. Inserer ligne     2. Modifier ligne   3. Supprimer ligne\n");
        printf(" 4. Afficher          5. Annuler          6. Retablir\n");
        printf(" 7. Inserer texte dans une ligne\n");
        printf(" 8. Supprimer texte dans une ligne\n");
        printf(" 9. Rechercher un mot\n");
        printf("10. Copier  11. Couper  12. Coller\n");
        printf("13. Sauvegarder  14. Ouvrir  0. Quitter\n");
        printf("Choix: ");
        choix = lire_entier();

        switch (choix) {
        case 1:
            printf("Position (1 a %d): ", ed.doc.nb + 1);
            p = lire_entier();
            printf("Texte: ");
            lire_texte(texte);
            resultat(ed_inserer_ligne(&ed, p, texte), "Ligne inseree.", "Erreur: position invalide.");
            break;
        case 2:
            printf("Numero de ligne: ");
            p = lire_entier();
            printf("Nouveau texte: ");
            lire_texte(texte);
            resultat(ed_modifier_ligne(&ed, p, texte), "Ligne modifiee.", "Erreur: ligne inexistante.");
            break;
        case 3:
            printf("Numero de ligne: ");
            p = lire_entier();
            resultat(ed_supprimer_ligne(&ed, p), "Ligne supprimee.", "Erreur: ligne inexistante.");
            break;
        case 4: afficher(&ed.doc); break;
        case 5: resultat(ed_annuler(&ed), "Annulation OK.", "Rien a annuler."); break;
        case 6: resultat(ed_retablir(&ed), "Retablissement OK.", "Rien a retablir."); break;
        case 7:
            printf("Numero de ligne: ");
            p = lire_entier();
            printf("Colonne d'insertion (1 = debut): ");
            c = lire_entier();
            printf("Texte a inserer: ");
            lire_texte(texte);
            resultat(ed_inserer_texte(&ed, p, c, texte), "Texte insere.", "Erreur: ligne/colonne invalide ou texte vide.");
            break;
        case 8:
            printf("Numero de ligne: ");
            p = lire_entier();
            printf("Colonne de debut: ");
            c = lire_entier();
            printf("Nombre de caracteres a supprimer: ");
            n = lire_entier();
            resultat(ed_supprimer_texte(&ed, p, c, n), "Texte supprime.", "Erreur: ligne/colonne/nombre invalide.");
            break;
        case 9: {
            Occurrence res[100];
            printf("Mot a chercher: ");
            lire_texte(texte);
            int total = rechercher(&ed.doc, texte, res, 100);
            if (total == 0) { printf("Mot introuvable.\n"); break; }
            for (int i = 0; i < total && i < 100; i++)
                printf("Ligne %d, colonne %d\n", res[i].ligne, res[i].col);
            printf("%d occurrence(s).\n", total);
            break;
        }
        case 10:
            printf("Numero de ligne: ");
            p = lire_entier();
            resultat(ed_copier(&ed, p), "Ligne copiee.", "Erreur: ligne inexistante.");
            break;
        case 11:
            printf("Numero de ligne: ");
            p = lire_entier();
            resultat(ed_couper(&ed, p), "Ligne coupee.", "Erreur: ligne inexistante.");
            break;
        case 12:
            printf("Position (1 a %d): ", ed.doc.nb + 1);
            p = lire_entier();
            resultat(ed_coller(&ed, p), "Ligne collee.", "Erreur: presse-papiers vide ou position invalide.");
            break;
        case 13:
            printf("Nom du fichier: ");
            lire_texte(nom);
            resultat(ed_sauvegarder(&ed, nom), "Sauvegarde OK.", "Erreur sauvegarde.");
            break;
        case 14:
            if (ed.doc.modifie) {
                printf("Changements non sauvegardes seront perdus. Continuer? (o/n): ");
                lire_texte(texte);
                if (texte[0] != 'o' && texte[0] != 'O') break;
            }
            printf("Nom du fichier: ");
            lire_texte(nom);
            resultat(ed_ouvrir(&ed, nom), "Ouverture OK.", "Erreur ouverture.");
            break;
        case 0:
            if (ed.doc.modifie) {
                printf("Document non sauvegarde. Quitter quand meme? (o/n): ");
                lire_texte(texte);
                if (texte[0] != 'o' && texte[0] != 'O') { choix = -1; break; }
            }
            printf("Au revoir!\n");
            break;
        default: printf("Choix invalide.\n");
        }
    } while (choix != 0);

    editeur_liberer(&ed);
    return 0;
}