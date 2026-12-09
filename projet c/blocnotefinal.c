#include "blocnote.h"     
#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *dupliquer(const char *s) {
    char *p = malloc(strlen(s) + 1);
    if (p) strcpy(p, s);
    return p;
}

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

#define EST_SUITE(c) ((((unsigned char)(c)) & 0xC0) == 0x80) 

typedef struct {
    GtkWidget     *fenetre;
    GtkWidget     *vue;        
    GtkWidget     *recherche;      
    GtkWidget     *label_fichier;
    GtkWidget     *label_stats;
    GtkTextBuffer *buffer;
    Editeur        ed;       
    char          *chemin;        
    gboolean       en_cours;       
} App;

static void ui_message(App *app, GtkMessageType type, const char *texte)
{
    GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(app->fenetre), GTK_DIALOG_MODAL,
                                          type, GTK_BUTTONS_OK, "%s", texte);
    gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);
}

static char *chemin_local(const char *utf8)
{
#ifdef G_OS_WIN32
    char *l = g_win32_locale_filename_from_utf8(utf8);
    if (l) return l;
#endif
    return g_strdup(utf8);
}

static char *ui_lire_buffer(App *app)
{
    GtkTextIter debut, fin;
    gtk_text_buffer_get_bounds(app->buffer, &debut, &fin);
    return gtk_text_buffer_get_text(app->buffer, &debut, &fin, FALSE);
}

static void ui_maj_titre(App *app)
{
    char *base = app->chemin ? g_path_get_basename(app->chemin) : NULL;
    char *txt = g_strdup_printf("%s%s", base ? base : "Nouveau document",
                                app->ed.doc.modifie ? " *" : "");
    gtk_label_set_text(GTK_LABEL(app->label_fichier), txt);
    gtk_window_set_title(GTK_WINDOW(app->fenetre), txt);
    g_free(txt);
    g_free(base);
}

static void ui_maj_stats(App *app)
{
    int mots = 0, car = 0;
    for (Ligne *l = app->ed.doc.tete; l; l = l->suivant) {
        car += (int)g_utf8_strlen(l->texte, -1);
        gboolean dans_mot = FALSE;
        for (const char *p = l->texte; *p; p++) {
            if (g_ascii_isspace(*p)) dans_mot = FALSE;
            else if (!dans_mot) { dans_mot = TRUE; mots++; }
        }
    }
    char *s = g_strdup_printf("Mots: %d | Caractères: %d | Lignes: %d",
                              mots, car, app->ed.doc.nb);
    gtk_label_set_text(GTK_LABEL(app->label_stats), s);
    g_free(s);
}

static void ui_surligner(App *app)
{
    GtkTextIter debut, fin, a, b;
    gtk_text_buffer_get_bounds(app->buffer, &debut, &fin);
    gtk_text_buffer_remove_tag_by_name(app->buffer, "surbrillance", &debut, &fin);

    const char *mot = gtk_entry_get_text(GTK_ENTRY(app->recherche));
    if (!mot || !*mot) return;

    int total = rechercher(&app->ed.doc, mot, NULL, 0);
    if (total <= 0) return;

    Occurrence *res = g_new(Occurrence, total);
    rechercher(&app->ed.doc, mot, res, total);

    int lg = (int)strlen(mot);
    for (int i = 0; i < total; i++) {
        gtk_text_buffer_get_iter_at_line_index(app->buffer, &a, res[i].ligne - 1, res[i].col - 1);
        gtk_text_buffer_get_iter_at_line_index(app->buffer, &b, res[i].ligne - 1, res[i].col - 1 + lg);
        gtk_text_buffer_apply_tag_by_name(app->buffer, "surbrillance", &a, &b);
    }
    g_free(res);
}

static void ui_infos(App *app)
{
    ui_maj_titre(app);
    ui_maj_stats(app);
    ui_surligner(app);
}

static void ui_afficher_document(App *app)
{
    GString *s = g_string_new("");
    for (Ligne *l = app->ed.doc.tete; l; l = l->suivant) {
        g_string_append(s, l->texte);
        if (l->suivant) g_string_append_c(s, '\n');
    }
    char *ok = g_utf8_make_valid(s->str, -1);

    app->en_cours = TRUE;
    gtk_text_buffer_set_text(app->buffer, ok, -1);
    app->en_cours = FALSE;

    g_free(ok);
    g_string_free(s, TRUE);
}

static void ui_placer_curseur(App *app, int ligne, int col)
{
    int nb = app->ed.doc.nb;
    GtkTextIter it;

    if (nb == 0) { ligne = 1; col = 0; }
    else {
        if (ligne < 1) ligne = 1;
        if (ligne > nb) ligne = nb;
        Ligne *l = trouver(&app->ed.doc, ligne);
        int len = (int)strlen(l->texte);
        if (col < 0) col = 0;
        if (col > len) col = len;
    }
    gtk_text_buffer_get_iter_at_line_index(app->buffer, &it, ligne - 1, col);
    gtk_text_buffer_place_cursor(app->buffer, &it);
    gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(app->vue), &it, 0.1, FALSE, 0, 0);
    gtk_widget_grab_focus(app->vue);
}

static int ui_ligne_courante(App *app)
{
    GtkTextIter it;
    gtk_text_buffer_get_iter_at_mark(app->buffer, &it, gtk_text_buffer_get_insert(app->buffer));
    return gtk_text_iter_get_line(&it) + 1;
}

static void ui_maj_ligne(App *app, int pos, const char *nouveau)
{
    Ligne *l = trouver(&app->ed.doc, pos);
    if (!l || strcmp(l->texte, nouveau) == 0) return;

    const char *ancien = l->texte;
    int la = (int)strlen(ancien), lb = (int)strlen(nouveau);
    int min = la < lb ? la : lb;

    int p = 0;                               
    while (p < min && ancien[p] == nouveau[p]) p++;
    while (p > 0 && (EST_SUITE(ancien[p]) || EST_SUITE(nouveau[p]))) p--;

    int s = 0;                           
    while (s < la - p && s < lb - p && ancien[la - 1 - s] == nouveau[lb - 1 - s]) s++;
    while (s > 0 && (EST_SUITE(ancien[la - s]) || EST_SUITE(nouveau[lb - s]))) s--;

    int retire = la - p - s, ajoute = lb - p - s;

    if (retire == 0 && ajoute > 0) {
        char *t = g_strndup(nouveau + p, ajoute);
        ed_inserer_texte(&app->ed, pos, p + 1, t);
        g_free(t);
    } else if (ajoute == 0 && retire > 0) {
        ed_supprimer_texte(&app->ed, pos, p + 1, retire);
    } else {
        ed_modifier_ligne(&app->ed, pos, nouveau);
    }
}

static void ui_synchroniser(App *app)
{
    Document *d = &app->ed.doc;

    char *txt = ui_lire_buffer(app);
    gchar **nl = NULL;
    int nn = 0;
    if (txt[0] != '\0') {
        nl = g_strsplit(txt, "\n", -1);
        nn = (int)g_strv_length(nl);
    }
    g_free(txt);

    int no = d->nb;
    const char **old = g_new(const char *, no > 0 ? no : 1);
    Ligne *l = d->tete;
    for (int i = 0; i < no; i++, l = l->suivant) old[i] = l->texte;

    int p = 0;                                 
    while (p < no && p < nn && strcmp(old[p], nl[p]) == 0) p++;
    int s = 0;                                   /* lignes identiques a la fin */
    while (s < no - p && s < nn - p && strcmp(old[no - 1 - s], nl[nn - 1 - s]) == 0) s++;
    g_free(old);

    int mo = no - p - s;                    
    int mn = nn - p - s;                    
    int k = mo < mn ? mo : mn;

    for (int i = 0; i < k; i++)  ui_maj_ligne(app, p + 1 + i, nl[p + i]);
    for (int i = k; i < mn; i++) ed_inserer_ligne(&app->ed, p + 1 + i, nl[p + i]);
    for (int i = k; i < mo; i++) ed_supprimer_ligne(&app->ed, p + 1 + k);

    g_strfreev(nl);
}

static void cb_texte_change(GtkTextBuffer *buf, gpointer data)
{
    (void)buf;
    App *app = data;
    if (app->en_cours) return;
    ui_synchroniser(app);
    ui_infos(app);
}

static void cb_recherche_change(GtkEditable *e, gpointer data)
{
    (void)e;
    ui_surligner(data);
}

static void ui_undo_redo(App *app, gboolean annuler)
{
    Action *a = annuler ? app->ed.undo : app->ed.redo;
    if (!a) return;
    int pos = a->pos, col = 0;
    if (a->type == INS_TXT)
        col = a->col + (annuler ? 0 : (int)strlen(a->nouveau));
    else if (a->type == DEL_TXT)
        col = a->col + (annuler ? (int)strlen(a->ancien) : 0);

    if (annuler) ed_annuler(&app->ed);
    else         ed_retablir(&app->ed);

    ui_afficher_document(app);
    ui_placer_curseur(app, pos, col);
    ui_infos(app);
}

static void cb_annuler(GtkButton *b, gpointer data) { (void)b; ui_undo_redo(data, TRUE); }
static void cb_retablir(GtkButton *b, gpointer data) { (void)b; ui_undo_redo(data, FALSE); }

static void cb_copier(GtkButton *b, gpointer data)
{
    (void)b;
    App *app = data;
    if (app->ed.doc.nb == 0) return;
    ed_copier(&app->ed, CLAMP(ui_ligne_courante(app), 1, app->ed.doc.nb));
    gtk_widget_grab_focus(app->vue);
}

static void cb_couper(GtkButton *b, gpointer data)
{
    (void)b;
    App *app = data;
    if (app->ed.doc.nb == 0) return;
    int pos = CLAMP(ui_ligne_courante(app), 1, app->ed.doc.nb);
    if (ed_couper(&app->ed, pos)) {
        ui_afficher_document(app);
        ui_placer_curseur(app, pos, 0);
        ui_infos(app);
    }
}

static void cb_coller(GtkButton *b, gpointer data)
{
    (void)b;
    App *app = data;
    int nb = app->ed.doc.nb;
    int pos = nb == 0 ? 1 : CLAMP(ui_ligne_courante(app), 1, nb);  
    if (ed_coller(&app->ed, pos)) {
        ui_afficher_document(app);
        ui_placer_curseur(app, pos, 0);
        ui_infos(app);
    }
}

static gboolean ui_enregistrer_vers(App *app, const char *chemin_utf8)
{
    char *loc = chemin_local(chemin_utf8);
    int ok = ed_sauvegarder(&app->ed, loc);
    g_free(loc);
    if (!ok) return FALSE;

    if (app->chemin != chemin_utf8) {
        char *copie = g_strdup(chemin_utf8);
        g_free(app->chemin);
        app->chemin = copie;
    }
    ui_maj_titre(app);
    return TRUE;
}

static gboolean ui_enregistrer_sous(App *app)
{
    gboolean ok = FALSE;
    GtkWidget *d = gtk_file_chooser_dialog_new("Enregistrer", GTK_WINDOW(app->fenetre),
            GTK_FILE_CHOOSER_ACTION_SAVE,
            "_Annuler", GTK_RESPONSE_CANCEL,
            "_Enregistrer", GTK_RESPONSE_ACCEPT, NULL);
    gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(d), TRUE);
    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(d), "note.txt");

    if (gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_ACCEPT) {
        char *f = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(d));
        ok = ui_enregistrer_vers(app, f);
        g_free(f);
        if (!ok) ui_message(app, GTK_MESSAGE_ERROR, "Impossible d'enregistrer le fichier.");
    }
    gtk_widget_destroy(d);
    return ok;
}

static gboolean ui_enregistrer(App *app)
{
    if (!app->chemin) return ui_enregistrer_sous(app);
    if (ui_enregistrer_vers(app, app->chemin)) return TRUE;
    ui_message(app, GTK_MESSAGE_ERROR, "Impossible d'enregistrer le fichier.");
    return FALSE;
}

static gboolean ui_peut_continuer(App *app)
{
    if (!app->ed.doc.modifie) return TRUE;

    GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(app->fenetre), GTK_DIALOG_MODAL,
            GTK_MESSAGE_QUESTION, GTK_BUTTONS_NONE, "Enregistrer les modifications ?");
    gtk_dialog_add_buttons(GTK_DIALOG(d),
            "Oui", GTK_RESPONSE_YES,
            "Non", GTK_RESPONSE_NO,
            "Annuler", GTK_RESPONSE_CANCEL, NULL);
    int r = gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);

    if (r == GTK_RESPONSE_YES) return ui_enregistrer(app);
    return r == GTK_RESPONSE_NO;
}

static void cb_nouveau(GtkButton *b, gpointer data)
{
    (void)b;
    App *app = data;
    if (!ui_peut_continuer(app)) return;

    char *presse = app->ed.presse;     
    app->ed.presse = NULL;
    editeur_liberer(&app->ed);
    editeur_init(&app->ed);
    app->ed.presse = presse;

    g_free(app->chemin);
    app->chemin = NULL;

    ui_afficher_document(app);
    ui_infos(app);
}

static void cb_ouvrir(GtkButton *b, gpointer data)
{
    (void)b;
    App *app = data;
    if (!ui_peut_continuer(app)) return;

    GtkWidget *d = gtk_file_chooser_dialog_new("Ouvrir", GTK_WINDOW(app->fenetre),
            GTK_FILE_CHOOSER_ACTION_OPEN,
            "_Annuler", GTK_RESPONSE_CANCEL,
            "_Ouvrir", GTK_RESPONSE_ACCEPT, NULL);

    if (gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_ACCEPT) {
        char *f = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(d));
        char *loc = chemin_local(f);
        if (ed_ouvrir(&app->ed, loc)) {
            g_free(app->chemin);
            app->chemin = g_strdup(f);
            ui_afficher_document(app);
            ui_placer_curseur(app, 1, 0);
            ui_infos(app);
        } else {
            ui_message(app, GTK_MESSAGE_ERROR, "Impossible d'ouvrir le fichier.");
        }
        g_free(loc);
        g_free(f);
    }
    gtk_widget_destroy(d);
}

static void cb_enregistrer(GtkButton *b, gpointer data)
{
    (void)b;
    ui_enregistrer(data);
}

static gboolean cb_fermer(GtkWidget *w, GdkEvent *ev, gpointer data)
{
    (void)w; (void)ev;
    return !ui_peut_continuer(data);    /* TRUE = on annule la fermeture */
}

static gboolean cb_touche(GtkWidget *w, GdkEventKey *ev, gpointer data)
{
    (void)w;
    App *app = data;
    if (!(ev->state & GDK_CONTROL_MASK)) return FALSE;

    switch (ev->keyval) {
        case GDK_KEY_z: case GDK_KEY_Z: ui_undo_redo(app, TRUE);  return TRUE;
        case GDK_KEY_y: case GDK_KEY_Y: ui_undo_redo(app, FALSE); return TRUE;
        case GDK_KEY_s: case GDK_KEY_S: ui_enregistrer(app);      return TRUE;
        case GDK_KEY_o: case GDK_KEY_O: cb_ouvrir(NULL, app);     return TRUE;
        case GDK_KEY_n: case GDK_KEY_N: cb_nouveau(NULL, app);    return TRUE;
    }
    return FALSE;
}

static gboolean cb_autosave(gpointer data)
{
    App *app = data;
    if (app->ed.doc.modifie && app->chemin)
        ui_enregistrer_vers(app, app->chemin);
    return G_SOURCE_CONTINUE;
}

static void appliquer_css(void)
{
    const char *css =
        "window { background-color: #2b2b2b; }"
        "label { color: #dddddd; }"
        "button { background-image: none; background-color: #424242; color: white;"
        "         border: none; border-radius: 8px; padding: 6px 14px; }"
        "button:hover { background-color: #5a5a5a; }"
        "button:active { background-color: #282828; }"
        "entry { background-image: none; background-color: #424242; color: white;"
        "        border: 1px solid #646464; border-radius: 8px; padding: 6px 10px; }"
        "entry:focus { border-color: #3498db; }"
        "textview, textview text { background-color: #424242; color: white; }"
        "scrolledwindow { border: 1px solid #646464; border-radius: 12px; }";

    GtkCssProvider *p = gtk_css_provider_new();
    gtk_css_provider_load_from_data(p, css, -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),
            GTK_STYLE_PROVIDER(p), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(p);
}

static void ui_bouton(GtkWidget *boite, const char *titre, GCallback cb, App *app)
{
    GtkWidget *b = gtk_button_new_with_label(titre);
    g_signal_connect(b, "clicked", cb, app);
    gtk_box_pack_start(GTK_BOX(boite), b, FALSE, FALSE, 0);
}

static void construire_interface(App *app)
{
    app->fenetre = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_default_size(GTK_WINDOW(app->fenetre), 760, 540);
    g_signal_connect(app->fenetre, "delete-event", G_CALLBACK(cb_fermer), app);
    g_signal_connect(app->fenetre, "key-press-event", G_CALLBACK(cb_touche), app);
    g_signal_connect(app->fenetre, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 12);
    gtk_container_add(GTK_CONTAINER(app->fenetre), vbox);

    app->label_fichier = gtk_label_new("");
    gtk_widget_set_halign(app->label_fichier, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(vbox), app->label_fichier, FALSE, FALSE, 0);
    GtkWidget *h1 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_start(GTK_BOX(vbox), h1, FALSE, FALSE, 0);
    ui_bouton(h1, "nouveau", G_CALLBACK(cb_nouveau), app);
    ui_bouton(h1, "ouvrir", G_CALLBACK(cb_ouvrir), app);
    ui_bouton(h1, "enregistrer", G_CALLBACK(cb_enregistrer), app);

    app->recherche = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->recherche), "Recherche...");
    gtk_box_pack_start(GTK_BOX(h1), app->recherche, TRUE, TRUE, 0);
    GtkWidget *h2 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_start(GTK_BOX(vbox), h2, FALSE, FALSE, 0);
    ui_bouton(h2, "annuler", G_CALLBACK(cb_annuler), app);
    ui_bouton(h2, "rétablir", G_CALLBACK(cb_retablir), app);
    ui_bouton(h2, "copier ligne", G_CALLBACK(cb_copier), app);
    ui_bouton(h2, "couper ligne", G_CALLBACK(cb_couper), app);
    ui_bouton(h2, "coller ligne", G_CALLBACK(cb_coller), app);

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    app->vue = gtk_text_view_new();
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(app->vue), GTK_WRAP_NONE);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(app->vue), 10);
    gtk_text_view_set_right_margin(GTK_TEXT_VIEW(app->vue), 10);
    gtk_text_view_set_top_margin(GTK_TEXT_VIEW(app->vue), 8);
    gtk_container_add(GTK_CONTAINER(scroll), app->vue);
    gtk_box_pack_start(GTK_BOX(vbox), scroll, TRUE, TRUE, 0);

    app->label_stats = gtk_label_new("");
    gtk_widget_set_halign(app->label_stats, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(vbox), app->label_stats, FALSE, FALSE, 0);

    app->buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app->vue));
    gtk_text_buffer_create_tag(app->buffer, "surbrillance",
            "background", "#FAC775", "foreground", "#412402", NULL);

    g_signal_connect(app->buffer, "changed", G_CALLBACK(cb_texte_change), app);
    g_signal_connect(app->recherche, "changed", G_CALLBACK(cb_recherche_change), app);
}

int main(int argc, char **argv)
{
    gtk_init(&argc, &argv);

    static App app;
    memset(&app, 0, sizeof app);
    editeur_init(&app.ed);

    appliquer_css();
    construire_interface(&app);
    app.chemin = g_build_filename(g_get_home_dir(), "note.txt", NULL);
    char *loc = chemin_local(app.chemin);
    if (ed_ouvrir(&app.ed, loc)) ui_afficher_document(&app);
    g_free(loc);
    ui_infos(&app);

    g_timeout_add_seconds(10, cb_autosave, &app);

    gtk_widget_show_all(app.fenetre);
    gtk_main();

    editeur_liberer(&app.ed);
    g_free(app.chemin);
    return 0;
}