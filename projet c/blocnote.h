#ifndef BLOCNOTE_H
#define BLOCNOTE_H

#define MAX_CHAR 256

typedef struct Ligne {
    char *texte;
    struct Ligne *suivant;
} Ligne;

typedef struct {
    Ligne *tete;
    int nb;
    int modifie;           
} Document;

typedef enum { INSERT, DELETE, MODIF, INS_TXT, DEL_TXT } TypeAction;

typedef struct Action {
    TypeAction type;
    int pos;                
    int col;               
    char *ancien;
    char *nouveau;
    struct Action *suivant;
} Action;

typedef struct {
    int ligne;
    int col;               
} Occurrence;

typedef struct {
    Document doc;
    Action *undo;
    Action *redo;
    char *presse;
} Editeur;

void  initialiser(Document *d);
Ligne *trouver(Document *d, int pos);
int   inserer_ligne(Document *d, int pos, const char *t);
int   modifier_ligne(Document *d, int pos, const char *t);
int   supprimer_ligne(Document *d, int pos);
int   inserer_texte(Document *d, int pos, int col, const char *t);          /* col 0-based */
int   supprimer_texte(Document *d, int pos, int col, int n, char **supprime);
void  liberer_document(Document *d);
int   rechercher(Document *d, const char *mot, Occurrence *res, int max);   /* retourne le total */
int   sauvegarder(Document *d, const char *nom);
int   ouvrir(Document *d, const char *nom);

Action *creer_action(TypeAction type, int pos, int col, const char *ancien, const char *nouveau);
void    liberer_action(Action *a);
void    empiler(Action **pile, Action *a);
Action *depiler(Action **pile);
void    vider_pile(Action **pile);

void editeur_init(Editeur *e);
void editeur_liberer(Editeur *e);
int  ed_inserer_ligne(Editeur *e, int pos, const char *t);
int  ed_modifier_ligne(Editeur *e, int pos, const char *t);
int  ed_supprimer_ligne(Editeur *e, int pos);
int  ed_inserer_texte(Editeur *e, int pos, int col, const char *t);
int  ed_supprimer_texte(Editeur *e, int pos, int col, int n);
int  ed_copier(Editeur *e, int pos);
int  ed_couper(Editeur *e, int pos);
int  ed_coller(Editeur *e, int pos);
int  ed_annuler(Editeur *e);
int  ed_retablir(Editeur *e);
int  ed_sauvegarder(Editeur *e, const char *nom);
int  ed_ouvrir(Editeur *e, const char *nom);

#endif
