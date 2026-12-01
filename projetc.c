#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_CHAR 256

/* ---------- Structures ---------- */
typedef struct Ligne {
    char *texte;
    struct Ligne *suivant;
} Ligne;

typedef struct {
    Ligne *tete;
    int nb;
    int modifie;      
} Document;

typedef enum { 
    INSERT,
    DELETE,
    MODIF,
    INS_TXT,
    DEL_TXT } typeAction;

typedef struct Action {
    typeAction type;
    int pos;                /* numero de ligne */
    int col;                /* colonne (0-based) pour INS_TXT / DEL_TXT */
    char *ancien;
    char *nouveau;
    struct Action *suivant;
} Action;

/* ---------- Utilitaires ---------- */
char *dupliquer(const char *s) {
    if (!s){
        return NULL;
    } 
    char *p = malloc(strlen(s) + 1);
    if (!p){
        return NULL;
    } 
    strcpy(p, s);
    return p;
}

void lire_texte(char *buf) {
    if (!buf){
        return;
    }
    if (!fgets(buf, MAX_CHAR, stdin)) {
        buf[0] = '\0';
    }
    buf[strcspn(buf, "\n")] = '\0';
}

int lire_entier() {
    char buf[32];
    int n;
    if (!fgets(buf, sizeof buf, stdin)) {
        return -1;
    }
    return sscanf(buf, "%d", &n) == 1 ? n : -1;
}

/* ---------- Document (liste chainee) ---------- */
void initialiser(Document *d) { 
    d->tete = NULL; 
    d->nb = 0; 
    d->modifie = 0; 
}

Ligne *trouver(Document *d, int pos) {
    if (pos < 1 || pos > d->nb){
        return NULL;
    }
    Ligne *p = d->tete;
    for (int i = 1; i < pos; i++) {
        p = p->suivant;
    }
    return p;
}

int inserer_ligne(Document *d, int pos, const char *t) {
    if (pos < 1 || pos > d->nb + 1) {
        return 0;
    }
    Ligne *n = malloc(sizeof(Ligne));
    if (!n){
        return 0;
    } 
    n->texte = dupliquer(t);
    if (!n->texte) { 
        free(n); 
        return 0; 
    }
    if (pos == 1) {
        n->suivant = d->tete;
        d->tete = n;
    } else {
        Ligne *p = trouver(d, pos - 1);
        n->suivant = p->suivant;
        p->suivant = n;
    }
    d->nb++;
    d->modifie = 1;
    return 1;
}

int modifier_ligne(Document *d, int pos, const char *t) {
    Ligne *l = trouver(d, pos);
    if (!l) {
        return 0;
    }
    char *nv = dupliquer(t);
    if (!nv){
        return 0;
    }
    free(l->texte);
    l->texte = nv;
    d->modifie = 1;
    return 1;
}

int supprimer_ligne(Document *d, int pos) {
    if (pos < 1 || pos > d->nb){
        return 0;
    }
    Ligne *s;
    if (pos == 1) {
        s = d->tete;
        d->tete = s->suivant;
    } else {
        Ligne *p = trouver(d, pos - 1);
        s = p->suivant;
        p->suivant = s->suivant;
    }
    free(s->texte);
    free(s);
    d->nb--;
    d->modifie = 1;
    return 1;
}

/* Insere du texte a l'interieur d'une ligne (col = 0..longueur) */
int inserer_texte(Document *d, int pos, int col, const char *t) {
    Ligne *l = trouver(d, pos);
    if (!l){
        return 0;
    }
    int len = strlen(l->texte);
    if (col < 0 || col > len){
        return 0;
    }
    int lt = strlen(t);
    char *nv = malloc(len + lt + 1);
    if (!nv){
        return 0;
    }
    memcpy(nv, l->texte, col);
    memcpy(nv + col, t, lt);
    strcpy(nv + col + lt, l->texte + col);
    free(l->texte);
    l->texte = nv;
    d->modifie = 1;
    return 1;
}

/* Supprime n caracteres a partir de col. Si supprime != NULL, y met une copie du texte supprime */
int supprimer_texte(Document *d, int pos, int col, int n, char **supprime) {
    Ligne *l = trouver(d, pos);
    if (!l){
        return 0;
    }
    int len = strlen(l->texte);
    if (col < 0 || n <= 0 || col + n > len) {
        return 0;
    }
    char *nv = malloc(len - n + 1);
    if (!nv) {
        return 0;
    }
    if (supprime) {
        *supprime = malloc(n + 1);
        if (!*supprime) { 
            free(nv); 
            return 0; 
        }
        memcpy(*supprime, l->texte + col, n);
        (*supprime)[n] = '\0';
    }
    memcpy(nv, l->texte, col);
    strcpy(nv + col, l->texte + col + n);
    free(l->texte);
    l->texte = nv;
    d->modifie = 1;
    return 1;
}

void afficher(Document *d) {
    if (d->nb == 0) { 
        printf("(document vide)\n"); 
        return; 
    }
    int i = 1;
    for (Ligne *p = d->tete; p; p = p->suivant)
        printf("%d | %s\n", i++, p->texte);
}

void liberer_document(Document *d) {
    while (d->tete) {
        supprimer_ligne(d, 1);
    }
}

/* ---------- Recherche d'un mot ---------- */
void rechercher(Document *d, const char *mot) {
    if (mot[0] == '\0') { 
        printf("Mot vide.\n"); 
        return; 
    }
    int total = 0, i = 1;
    for (Ligne *l = d->tete; l; l = l->suivant, i++) {
        char *p = l->texte;
        while ((p = strstr(p, mot)) != NULL) {
            printf("Ligne %d, colonne %d: %s\n", i, (int)(p - l->texte) + 1, l->texte);
            total++;
            p++;
        }
    }
    if (total == 0){
        printf("Mot introuvable.\n");
    } 
    else{
        printf("%d occurrence(s) trouvee(s).\n", total);
    } 
}

/* ---------- Piles Undo/Redo (liste chainee) ---------- */
Action *creer_action(typeAction type, int pos, int col, const char *ancien, const char *nouveau) {
    Action *a = malloc(sizeof(Action));
    if (!a) return NULL;
    a->type = type;
    a->pos = pos;
    a->col = col;
    a->ancien = ancien ? dupliquer(ancien) : NULL;
    a->nouveau = nouveau ? dupliquer(nouveau) : NULL;
    a->suivant = NULL;
    return a;
}

void liberer_action(Action *a) {
    free(a->ancien);
    free(a->nouveau);
    free(a);
}

void empiler(Action **pile, Action *a) {
    if (!a) return;
    a->suivant = *pile;
    *pile = a;
}

Action *depiler(Action **pile) {
    Action *a = *pile;
    if (a) *pile = a->suivant;
    return a;
}

void vider_pile(Action **pile) {
    Action *a;
    while ((a = depiler(pile)) != NULL) liberer_action(a);
}

/* Enregistre une nouvelle action: elle va dans undo, et redo devient vide */
void enregistrer(Action **undo, Action **redo, Action *a) {
    empiler(undo, a);
    vider_pile(redo);
}

void annuler(Document *d, Action **undo, Action **redo) {
    Action *a = depiler(undo);
    if (!a) { printf("Rien a annuler.\n"); return; }
    switch (a->type) {
        case INSERT:  supprimer_ligne(d, a->pos); break;
        case DELETE:  inserer_ligne(d, a->pos, a->ancien); break;
        case MODIF:   modifier_ligne(d, a->pos, a->ancien); break;
        case INS_TXT: supprimer_texte(d, a->pos, a->col, strlen(a->nouveau), NULL); break;
        case DEL_TXT: inserer_texte(d, a->pos, a->col, a->ancien); break;
    }
    empiler(redo, a);
    printf("Annulation OK.\n");
}

void retablir(Document *d, Action **undo, Action **redo) {
    Action *a = depiler(redo);
    if (!a) { printf("Rien a retablir.\n"); return; }
    switch (a->type) {
        case INSERT:  inserer_ligne(d, a->pos, a->nouveau); break;
        case DELETE:  supprimer_ligne(d, a->pos); break;
        case MODIF:   modifier_ligne(d, a->pos, a->nouveau); break;
        case INS_TXT: inserer_texte(d, a->pos, a->col, a->nouveau); break;
        case DEL_TXT: supprimer_texte(d, a->pos, a->col, strlen(a->ancien), NULL); break;
    }
    empiler(undo, a);
    printf("Retablissement OK.\n");
}

/* ---------- Fichiers ---------- */
int sauvegarder(Document *d, const char *nom) {
    FILE *f = fopen(nom, "w");
    if (!f) return 0;
    for (Ligne *p = d->tete; p; p = p->suivant)
        fprintf(f, "%s\n", p->texte);
    fclose(f);
    d->modifie = 0;
    return 1;
}

int ouvrir(Document *d, const char *nom) {
    FILE *f = fopen(nom, "r");
    if (!f) return 0;
    liberer_document(d);
    char buf[MAX_CHAR];
    while (fgets(buf, MAX_CHAR, f)) {
        buf[strcspn(buf, "\n")] = '\0';
        inserer_ligne(d, d->nb + 1, buf);
    }
    fclose(f);
    d->modifie = 0;
    return 1;
}

/* ---------- Main ---------- */
int main() {
    Document doc;
    Action *undo = NULL, *redo = NULL;
    char *presse = NULL;                 /* presse-papiers */
    initialiser(&doc);
    int choix, p, c, n;
    char texte[MAX_CHAR], nom[100];

    do {
        printf("\n===== BLOC-NOTES %s=====\n", doc.modifie ? "(*) " : "");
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
            printf("Position (1 a %d): ", doc.nb + 1);
            p = lire_entier();
            printf("Texte: ");
            lire_texte(texte);
            if (inserer_ligne(&doc, p, texte))
                enregistrer(&undo, &redo, creer_action(INSERT, p, 0, NULL, texte));
            else printf("Erreur: position invalide.\n");
            break;

        case 2: {
            printf("Numero de ligne: ");
            p = lire_entier();
            Ligne *l = trouver(&doc, p);
            if (!l) { printf("Erreur: ligne inexistante.\n"); break; }
            printf("Nouveau texte: ");
            lire_texte(texte);
            Action *a = creer_action(MODIF, p, 0, l->texte, texte);
            if (modifier_ligne(&doc, p, texte)) enregistrer(&undo, &redo, a);
            else if (a) liberer_action(a);
            break;
        }

        case 3: {
            printf("Numero de ligne: ");
            p = lire_entier();
            Ligne *l = trouver(&doc, p);
            if (!l) { printf("Erreur: ligne inexistante.\n"); break; }
            Action *a = creer_action(DELETE, p, 0, l->texte, NULL);
            if (supprimer_ligne(&doc, p)) enregistrer(&undo, &redo, a);
            else if (a) liberer_action(a);
            break;
        }

        case 4: afficher(&doc); break;
        case 5: annuler(&doc, &undo, &redo); break;
        case 6: retablir(&doc, &undo, &redo); break;

        case 7: {   /* inserer du texte au milieu d'une ligne */
            printf("Numero de ligne: ");
            p = lire_entier();
            Ligne *l = trouver(&doc, p);
            if (!l) { printf("Erreur: ligne inexistante.\n"); break; }
            printf("Ligne: %s\n", l->texte);
            printf("Colonne d'insertion (1 a %d): ", (int)strlen(l->texte) + 1);
            c = lire_entier();
            printf("Texte a inserer: ");
            lire_texte(texte);
            if (texte[0] == '\0') { printf("Texte vide.\n"); break; }
            if (inserer_texte(&doc, p, c - 1, texte))
                enregistrer(&undo, &redo, creer_action(INS_TXT, p, c - 1, NULL, texte));
            else printf("Erreur: colonne invalide.\n");
            break;
        }

        case 8: {   /* supprimer du texte au milieu d'une ligne */
            printf("Numero de ligne: ");
            p = lire_entier();
            Ligne *l = trouver(&doc, p);
            if (!l) { printf("Erreur: ligne inexistante.\n"); break; }
            printf("Ligne: %s\n", l->texte);
            printf("Colonne de debut (1 a %d): ", (int)strlen(l->texte));
            c = lire_entier();
            printf("Nombre de caracteres a supprimer: ");
            n = lire_entier();
            char *sup = NULL;
            if (supprimer_texte(&doc, p, c - 1, n, &sup)) {
                enregistrer(&undo, &redo, creer_action(DEL_TXT, p, c - 1, sup, NULL));
                free(sup);
            } else printf("Erreur: colonne ou nombre invalide.\n");
            break;
        }

        case 9:
            printf("Mot a chercher: ");
            lire_texte(texte);
            rechercher(&doc, texte);
            break;

        case 10: {  /* copier */
            printf("Numero de ligne: ");
            p = lire_entier();
            Ligne *l = trouver(&doc, p);
            if (!l) { printf("Erreur: ligne inexistante.\n"); break; }
            free(presse);
            presse = dupliquer(l->texte);
            printf("Ligne copiee.\n");
            break;
        }

        case 11: {  /* couper = copier + supprimer (annulable) */
            printf("Numero de ligne: ");
            p = lire_entier();
            Ligne *l = trouver(&doc, p);
            if (!l) { printf("Erreur: ligne inexistante.\n"); break; }
            free(presse);
            presse = dupliquer(l->texte);
            Action *a = creer_action(DELETE, p, 0, l->texte, NULL);
            if (supprimer_ligne(&doc, p)) {
                enregistrer(&undo, &redo, a);
                printf("Ligne coupee.\n");
            } else if (a) liberer_action(a);
            break;
        }

        case 12:    /* coller = inserer la ligne du presse-papiers (annulable) */
            if (!presse) { printf("Presse-papiers vide.\n"); break; }
            printf("Position (1 a %d): ", doc.nb + 1);
            p = lire_entier();
            if (inserer_ligne(&doc, p, presse))
                enregistrer(&undo, &redo, creer_action(INSERT, p, 0, NULL, presse));
            else printf("Erreur: position invalide.\n");
            break;

        case 13:
            printf("Nom du fichier: ");
            lire_texte(nom);
            printf(sauvegarder(&doc, nom) ? "Sauvegarde OK.\n" : "Erreur sauvegarde.\n");
            break;

        case 14:
            if (doc.modifie) {
                printf("Changements non sauvegardes seront perdus. Continuer? (o/n): ");
                lire_texte(texte);
                if (texte[0] != 'o' && texte[0] != 'O') break;
            }
            printf("Nom du fichier: ");
            lire_texte(nom);
            if (ouvrir(&doc, nom)) {
                vider_pile(&undo);
                vider_pile(&redo);
                printf("Ouverture OK.\n");
            } else printf("Erreur ouverture.\n");
            break;

        case 0:
            if (doc.modifie) {
                printf("Document non sauvegarde. Quitter quand meme? (o/n): ");
                lire_texte(texte);
                if (texte[0] != 'o' && texte[0] != 'O') {
                    choix = -1;     /* on reste dans le programme */
                    break;
                }
            }
            printf("Au revoir!\n");
            break;

        default: printf("Choix invalide.\n");
        }
    } while (choix != 0);

    liberer_document(&doc);
    vider_pile(&undo);
    vider_pile(&redo);
    free(presse);
    return 0;
}