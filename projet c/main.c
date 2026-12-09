#include <gtk/gtk.h>
#include <glib/gstdio.h>   /* g_fopen: gere les chemins UTF-8 sous Windows */
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ================================================================== */
/*  PARTIE 1: logique du document (C pur, sans interface)              */
/* ================================================================== */

typedef struct {
    char *chemin;   /* NULL si le document n'a pas encore de fichier */
    bool  modifie;  /* true si des changements ne sont pas enregistres */
} Document;

void doc_init(Document *d)
{
    d->chemin = NULL;
    d->modifie = false;
}

void doc_liberer(Document *d)
{
    free(d->chemin);
    d->chemin = NULL;
}

void doc_set_chemin(Document *d, const char *chemin)
{
    /* On copie d'abord: chemin peut pointer vers d->chemin lui-meme */
    char *copie = chemin ? strdup(chemin) : NULL;
    free(d->chemin);
    d->chemin = copie;
}

char *doc_lire(const char *chemin)
{
    FILE *f = g_fopen(chemin, "rb");
    if (!f) return NULL;

    fseek(f, 0, SEEK_END);
    long taille = ftell(f);
    rewind(f);
    if (taille < 0) { fclose(f); return NULL; }

    char *buf = malloc((size_t)taille + 1);
    if (!buf) { fclose(f); return NULL; }

    size_t lu = fread(buf, 1, (size_t)taille, f);
    buf[lu] = '\0';
    fclose(f);
    return buf;
}

bool doc_ecrire(const char *chemin, const char *texte)
{
    FILE *f = g_fopen(chemin, "wb");
    if (!f) return false;

    size_t n = strlen(texte);
    bool ok = (fwrite(texte, 1, n, f) == n);
    if (fclose(f) != 0) ok = false;
    return ok;
}

void doc_stats(const char *texte, int *mots, int *caracteres, int *lignes)
{
    *mots = 0;
    *caracteres = 0;
    *lignes = 1;
    bool dans_mot = false;

    for (const unsigned char *p = (const unsigned char *)texte; *p; p++) {
        if ((*p & 0xC0) != 0x80) (*caracteres)++;   /* compte les caracteres UTF-8 */
        if (*p == '\n') (*lignes)++;

        if (isspace(*p)) {
            dans_mot = false;
        } else if (!dans_mot) {
            dans_mot = true;
            (*mots)++;
        }
    }
}


/* ================================================================== */
/*  PARTIE 2: interface GTK                                            */
/* ================================================================== */

typedef struct {
    GtkWidget     *fenetre;
    GtkWidget     *vue;            /* GtkTextView */
    GtkWidget     *recherche;      /* GtkEntry */
    GtkWidget     *label_fichier;
    GtkWidget     *label_stats;
    GtkTextBuffer *buffer;
    Document       doc;
    gboolean       chargement;     /* TRUE pendant set_text: ne pas marquer "modifie" */
} App;

/* ------------------------------------------------------------------ */
/*  Utilitaires                                                        */
/* ------------------------------------------------------------------ */

static char *lire_zone_texte(App *app)   /* a liberer avec g_free() */
{
    GtkTextIter debut, fin;
    gtk_text_buffer_get_bounds(app->buffer, &debut, &fin);
    return gtk_text_buffer_get_text(app->buffer, &debut, &fin, FALSE);
}

static void message(App *app, GtkMessageType type, const char *texte)
{
    GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(app->fenetre), GTK_DIALOG_MODAL,
                                          type, GTK_BUTTONS_OK, "%s", texte);
    gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);
}

static void maj_titre(App *app)
{
    char *base = NULL;
    const char *nom = "Nouveau document";
    if (app->doc.chemin) {
        base = g_path_get_basename(app->doc.chemin);
        nom = base;
    }
    char *txt = g_strdup_printf("%s%s", nom, app->doc.modifie ? " *" : "");
    gtk_label_set_text(GTK_LABEL(app->label_fichier), txt);
    gtk_window_set_title(GTK_WINDOW(app->fenetre), txt);
    g_free(txt);
    g_free(base);
}

static void maj_stats(App *app)
{
    char *t = lire_zone_texte(app);
    int mots, car, lignes;
    doc_stats(t, &mots, &car, &lignes);
    g_free(t);

    char *s = g_strdup_printf("Mots: %d | Caractères: %d | Lignes: %d", mots, car, lignes);
    gtk_label_set_text(GTK_LABEL(app->label_stats), s);
    g_free(s);
}

static void surligner(App *app)
{
    GtkTextIter debut, fin, cur, ms, me;
    gtk_text_buffer_get_bounds(app->buffer, &debut, &fin);
    gtk_text_buffer_remove_tag_by_name(app->buffer, "surbrillance", &debut, &fin);

    const char *motif = gtk_entry_get_text(GTK_ENTRY(app->recherche));
    if (!motif || !*motif) return;

    cur = debut;
    while (gtk_text_iter_forward_search(&cur, motif,
                GTK_TEXT_SEARCH_TEXT_ONLY | GTK_TEXT_SEARCH_CASE_INSENSITIVE,
                &ms, &me, NULL)) {
        gtk_text_buffer_apply_tag_by_name(app->buffer, "surbrillance", &ms, &me);
        cur = me;
    }
}

static void tout_rafraichir(App *app)
{
    maj_titre(app);
    maj_stats(app);
    surligner(app);
}

/* ------------------------------------------------------------------ */
/*  Fichiers                                                           */
/* ------------------------------------------------------------------ */

static gboolean charger_fichier(App *app, const char *chemin)
{
    char *contenu = doc_lire(chemin);
    if (!contenu) return FALSE;

    if (!g_utf8_validate(contenu, -1, NULL)) {
        free(contenu);
        message(app, GTK_MESSAGE_ERROR, "Ce fichier n'est pas en UTF-8.");
        return FALSE;
    }

    app->chargement = TRUE;
    gtk_text_buffer_set_text(app->buffer, contenu, -1);
    app->chargement = FALSE;
    free(contenu);

    doc_set_chemin(&app->doc, chemin);
    app->doc.modifie = FALSE;
    tout_rafraichir(app);
    return TRUE;
}

static gboolean ecrire_vers(App *app, const char *chemin)   /* silencieux */
{
    char *t = lire_zone_texte(app);
    gboolean ok = doc_ecrire(chemin, t);
    g_free(t);
    if (!ok) return FALSE;

    doc_set_chemin(&app->doc, chemin);
    app->doc.modifie = FALSE;
    maj_titre(app);
    return TRUE;
}

static gboolean enregistrer_sous(App *app)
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
        ok = ecrire_vers(app, f);
        g_free(f);
        if (!ok) message(app, GTK_MESSAGE_ERROR, "Impossible d'enregistrer le fichier.");
    }
    gtk_widget_destroy(d);
    return ok;
}

static gboolean enregistrer(App *app)
{
    if (!app->doc.chemin) return enregistrer_sous(app);

    if (ecrire_vers(app, app->doc.chemin)) return TRUE;
    message(app, GTK_MESSAGE_ERROR, "Impossible d'enregistrer le fichier.");
    return FALSE;
}

/* TRUE si on peut continuer (rien a perdre, ou l'utilisateur a choisi) */
static gboolean peut_continuer(App *app)
{
    if (!app->doc.modifie) return TRUE;

    GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(app->fenetre), GTK_DIALOG_MODAL,
            GTK_MESSAGE_QUESTION, GTK_BUTTONS_NONE, "Enregistrer les modifications ?");
    gtk_dialog_add_buttons(GTK_DIALOG(d),
            "Oui", GTK_RESPONSE_YES,
            "Non", GTK_RESPONSE_NO,
            "Annuler", GTK_RESPONSE_CANCEL, NULL);
    int r = gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);

    if (r == GTK_RESPONSE_YES) return enregistrer(app);
    return r == GTK_RESPONSE_NO;
}

/* ------------------------------------------------------------------ */
/*  Callbacks                                                          */
/* ------------------------------------------------------------------ */

static void on_nouveau(GtkButton *b, gpointer data)
{
    (void)b;
    App *app = data;
    if (!peut_continuer(app)) return;

    app->chargement = TRUE;
    gtk_text_buffer_set_text(app->buffer, "", -1);
    app->chargement = FALSE;

    doc_set_chemin(&app->doc, NULL);
    app->doc.modifie = FALSE;
    tout_rafraichir(app);
}

static void on_ouvrir(GtkButton *b, gpointer data)
{
    (void)b;
    App *app = data;
    if (!peut_continuer(app)) return;

    GtkWidget *d = gtk_file_chooser_dialog_new("Ouvrir", GTK_WINDOW(app->fenetre),
            GTK_FILE_CHOOSER_ACTION_OPEN,
            "_Annuler", GTK_RESPONSE_CANCEL,
            "_Ouvrir", GTK_RESPONSE_ACCEPT, NULL);

    if (gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_ACCEPT) {
        char *f = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(d));
        if (!charger_fichier(app, f))
            message(app, GTK_MESSAGE_ERROR, "Impossible d'ouvrir le fichier.");
        g_free(f);
    }
    gtk_widget_destroy(d);
}

static void on_enregistrer(GtkButton *b, gpointer data)
{
    (void)b;
    enregistrer(data);
}

static void on_texte_change(GtkTextBuffer *buf, gpointer data)
{
    (void)buf;
    App *app = data;
    if (!app->chargement) app->doc.modifie = TRUE;
    tout_rafraichir(app);
}

static void on_recherche_change(GtkEditable *e, gpointer data)
{
    (void)e;
    surligner(data);
}

static gboolean on_fermer(GtkWidget *w, GdkEvent *ev, gpointer data)
{
    (void)w; (void)ev;
    return !peut_continuer(data);   /* TRUE = on annule la fermeture */
}

static gboolean autosave(gpointer data)
{
    App *app = data;
    if (app->doc.modifie && app->doc.chemin)
        ecrire_vers(app, app->doc.chemin);
    return G_SOURCE_CONTINUE;
}

/* ------------------------------------------------------------------ */
/*  Interface                                                          */
/* ------------------------------------------------------------------ */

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

static void construire_interface(App *app)
{
    app->fenetre = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_default_size(GTK_WINDOW(app->fenetre), 700, 500);
    g_signal_connect(app->fenetre, "delete-event", G_CALLBACK(on_fermer), app);
    g_signal_connect(app->fenetre, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 12);
    gtk_container_add(GTK_CONTAINER(app->fenetre), vbox);

    app->label_fichier = gtk_label_new("");
    gtk_widget_set_halign(app->label_fichier, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(vbox), app->label_fichier, FALSE, FALSE, 0);

    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_start(GTK_BOX(vbox), hbox, FALSE, FALSE, 0);

    GtkWidget *b_nouveau = gtk_button_new_with_label("nouveau");
    GtkWidget *b_ouvrir = gtk_button_new_with_label("ouvrir");
    GtkWidget *b_enreg = gtk_button_new_with_label("enregistrer");
    gtk_box_pack_start(GTK_BOX(hbox), b_nouveau, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox), b_ouvrir, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox), b_enreg, FALSE, FALSE, 0);

    app->recherche = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->recherche), "Recherche...");
    gtk_box_pack_start(GTK_BOX(hbox), app->recherche, TRUE, TRUE, 0);

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    app->vue = gtk_text_view_new();
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(app->vue), GTK_WRAP_WORD_CHAR);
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

    g_signal_connect(b_nouveau, "clicked", G_CALLBACK(on_nouveau), app);
    g_signal_connect(b_ouvrir, "clicked", G_CALLBACK(on_ouvrir), app);
    g_signal_connect(b_enreg, "clicked", G_CALLBACK(on_enregistrer), app);
    g_signal_connect(app->buffer, "changed", G_CALLBACK(on_texte_change), app);
    g_signal_connect(app->recherche, "changed", G_CALLBACK(on_recherche_change), app);
}

/* ------------------------------------------------------------------ */

int main(int argc, char **argv)
{
    gtk_init(&argc, &argv);

    static App app;
    memset(&app, 0, sizeof app);
    doc_init(&app.doc);

    appliquer_css();
    construire_interface(&app);

    /* Fichier par defaut: ~/note.txt */
    char *defaut = g_build_filename(g_get_home_dir(), "note.txt", NULL);
    if (!charger_fichier(&app, defaut)) {
        doc_set_chemin(&app.doc, defaut);   /* sera cree au premier enregistrement */
        tout_rafraichir(&app);
    }
    g_free(defaut);

    g_timeout_add_seconds(10, autosave, &app);

    gtk_widget_show_all(app.fenetre);
    gtk_main();

    doc_liberer(&app.doc);
    return 0;
}