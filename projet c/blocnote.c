#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "document.h"

/* ---------- Utilitaires ---------- */
static char *dupliquer(const char *s) {
    char *p = malloc(strlen(s) + 1);
    if (p) strcpy(p, s);
    return p;
}

/* ---------- Document (liste chainee) ---------- */
void initialiser(Document *d) { d->tete = NULL; d->nb = 0; d->modifie = 0; }

Ligne *trouver(Document *d, int pos) {
    if (pos < 1 || pos > d->nb) return NULL;
    Ligne *p = d->tete;
    for (int i = 1; i < pos; i++) p = p->suivant;
    return p;
}

int inserer_ligne(Document *d, int pos, const char *t) {
    if (pos < 1 || pos > d->nb + 1) return 0;
    Ligne *n = malloc(sizeof(Ligne));
    if (!n) return 0;
    n->texte = dupliquer(t);
    if (!n->texte) { free(n); return 0; }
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
    if (!l) return 0;
    char *nv = dupliquer(t);
    if (!nv) return 0;
    free(l->texte);
    l->texte = nv;
    d->modifie = 1;
    return 1;
}

int supprimer_ligne(Document *d, int pos) {
    if (pos < 1 || pos > d->nb) return 0;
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

int inserer_texte(Document *d, int pos, int col, const char *t) {
    Ligne *l = trouver(d, pos);
    if (!l) return 0;
    int len = (int)strlen(l->texte);
    int lt = (int)strlen(t);
    if (col < 0 || col > len || lt == 0) return 0;
    char *nv = malloc(len + lt + 1);
    if (!nv) return 0;
    memcpy(nv, l->texte, col);
    memcpy(nv + col, t, lt);
    strcpy(nv + col + lt, l->texte + col);
    free(l->texte);
    l->texte = nv;
    d->modifie = 1;
    return 1;
}

int supprimer_texte(Document *d, int pos, int col, int n, char **supprime) {
    Ligne *l = trouver(d, pos);
    if (!l) return 0;
    int len = (int)strlen(l->texte);
    if (col < 0 || n <= 0 || col + n > len) return 0;
    char *nv = malloc(len - n + 1);
    if (!nv) return 0;
    if (supprime) {
        *supprime = malloc(n + 1);
        if (!*supprime) { free(nv); return 0; }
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

void liberer_document(Document *d) {
    while (d->tete) supprimer_ligne(d, 1);
    d->modifie = 0;
}

int rechercher(Document *d, const char *mot, Occurrence *res, int max) {
    if (!mot || mot[0] == '\0') return 0;
    int total = 0, i = 1;
    for (Ligne *l = d->tete; l; l = l->suivant, i++) {
        const char *p = l->texte;
        while ((p = strstr(p, mot)) != NULL) {
            if (res && total < max) {
                res[total].ligne = i;
                res[total].col = (int)(p - l->texte) + 1;
            }
            total++;
            p++;
        }
    }
    return total;
}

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
        buf[strcspn(buf, "\r\n")] = '\0';
        inserer_ligne(d, d->nb + 1, buf);
    }
    fclose(f);
    d->modifie = 0;
    return 1;
}

/* ---------- Piles (liste chainee) ---------- */
Action *creer_action(TypeAction type, int pos, int col, const char *ancien, const char *nouveau) {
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
    if (!a) return;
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

/* ---------- Editeur (niveau haut) ---------- */
void editeur_init(Editeur *e) {
    initialiser(&e->doc);
    e->undo = NULL;
    e->redo = NULL;
    e->presse = NULL;
}

void editeur_liberer(Editeur *e) {
    liberer_document(&e->doc);
    vider_pile(&e->undo);
    vider_pile(&e->redo);
    free(e->presse);
    e->presse = NULL;
}

/* nouvelle action: va dans undo, redo devient vide */
static void enregistrer(Editeur *e, Action *a) {
    empiler(&e->undo, a);
    vider_pile(&e->redo);
}

int ed_inserer_ligne(Editeur *e, int pos, const char *t) {
    if (!inserer_ligne(&e->doc, pos, t)) return 0;
    enregistrer(e, creer_action(INSERT, pos, 0, NULL, t));
    return 1;
}

int ed_modifier_ligne(Editeur *e, int pos, const char *t) {
    Ligne *l = trouver(&e->doc, pos);
    if (!l) return 0;
    Action *a = creer_action(MODIF, pos, 0, l->texte, t);
    if (!modifier_ligne(&e->doc, pos, t)) { liberer_action(a); return 0; }
    enregistrer(e, a);
    return 1;
}

int ed_supprimer_ligne(Editeur *e, int pos) {
    Ligne *l = trouver(&e->doc, pos);
    if (!l) return 0;
    Action *a = creer_action(DELETE, pos, 0, l->texte, NULL);
    if (!supprimer_ligne(&e->doc, pos)) { liberer_action(a); return 0; }
    enregistrer(e, a);
    return 1;
}

int ed_inserer_texte(Editeur *e, int pos, int col, const char *t) {
    if (!inserer_texte(&e->doc, pos, col - 1, t)) return 0;
    enregistrer(e, creer_action(INS_TXT, pos, col - 1, NULL, t));
    return 1;
}

int ed_supprimer_texte(Editeur *e, int pos, int col, int n) {
    char *sup = NULL;
    if (!supprimer_texte(&e->doc, pos, col - 1, n, &sup)) return 0;
    enregistrer(e, creer_action(DEL_TXT, pos, col - 1, sup, NULL));
    free(sup);
    return 1;
}

int ed_copier(Editeur *e, int pos) {
    Ligne *l = trouver(&e->doc, pos);
    if (!l) return 0;
    char *c = dupliquer(l->texte);
    if (!c) return 0;
    free(e->presse);
    e->presse = c;
    return 1;
}

int ed_couper(Editeur *e, int pos) {
    if (!ed_copier(e, pos)) return 0;
    return ed_supprimer_ligne(e, pos);
}

int ed_coller(Editeur *e, int pos) {
    if (!e->presse) return 0;
    return ed_inserer_ligne(e, pos, e->presse);
}

int ed_annuler(Editeur *e) {
    Action *a = depiler(&e->undo);
    if (!a) return 0;
    switch (a->type) {
        case INSERT:  supprimer_ligne(&e->doc, a->pos); break;
        case DELETE:  inserer_ligne(&e->doc, a->pos, a->ancien); break;
        case MODIF:   modifier_ligne(&e->doc, a->pos, a->ancien); break;
        case INS_TXT: supprimer_texte(&e->doc, a->pos, a->col, (int)strlen(a->nouveau), NULL); break;
        case DEL_TXT: inserer_texte(&e->doc, a->pos, a->col, a->ancien); break;
    }
    empiler(&e->redo, a);
    return 1;
}

int ed_retablir(Editeur *e) {
    Action *a = depiler(&e->redo);
    if (!a) return 0;
    switch (a->type) {
        case INSERT:  inserer_ligne(&e->doc, a->pos, a->nouveau); break;
        case DELETE:  supprimer_ligne(&e->doc, a->pos); break;
        case MODIF:   modifier_ligne(&e->doc, a->pos, a->nouveau); break;
        case INS_TXT: inserer_texte(&e->doc, a->pos, a->col, a->nouveau); break;
        case DEL_TXT: supprimer_texte(&e->doc, a->pos, a->col, (int)strlen(a->ancien), NULL); break;
    }
    empiler(&e->undo, a);
    return 1;
}

int ed_sauvegarder(Editeur *e, const char *nom) {
    return sauvegarder(&e->doc, nom);
}

int ed_ouvrir(Editeur *e, const char *nom) {
    if (!ouvrir(&e->doc, nom)) return 0;
    vider_pile(&e->undo);
    vider_pile(&e->redo);
    return 1;
}