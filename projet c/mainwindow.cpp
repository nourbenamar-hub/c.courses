#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QCloseEvent>
#include <QFileDialog>
#include <QMessageBox>
#include <vector>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    editeur_init(&ed);
    refresh();
}

MainWindow::~MainWindow()
{
    editeur_liberer(&ed);
    delete ui;
}

/* Re-remplit la liste a partir de la liste chainee */
void MainWindow::refresh()
{
    int courant = ui->listLignes->currentRow();
    ui->listLignes->blockSignals(true);
    ui->listLignes->clear();
    int i = 1;
    for (Ligne *p = ed.doc.tete; p; p = p->suivant, i++)
        ui->listLignes->addItem(QString("%1 | %2").arg(i).arg(QString::fromUtf8(p->texte)));
    if (courant >= 0 && courant < ed.doc.nb)
        ui->listLignes->setCurrentRow(courant);
    ui->listLignes->blockSignals(false);

    QString titre = "Bloc-notes";
    if (!fichierCourant.isEmpty()) titre += " - " + fichierCourant;
    if (ed.doc.modifie) titre += " *";
    setWindowTitle(titre);

    ui->btnAnnuler->setEnabled(ed.undo != nullptr);
    ui->btnRetablir->setEnabled(ed.redo != nullptr);
    ui->btnColler->setEnabled(ed.presse != nullptr);
}

void MainWindow::message(const QString &msg, bool ok)
{
    ui->statusbar->showMessage((ok ? "OK: " : "Erreur: ") + msg, 4000);
}

bool MainWindow::confirmerPerte()
{
    if (!ed.doc.modifie) return true;
    auto r = QMessageBox::question(this, "Document non sauvegarde",
                                   "Les changements non sauvegardes seront perdus. Continuer ?");
    return r == QMessageBox::Yes;
}

void MainWindow::on_listLignes_currentRowChanged(int row)
{
    if (row >= 0) ui->spinLigne->setValue(row + 1);
}

/* ---------- Lignes ---------- */
void MainWindow::on_btnInserer_clicked()
{
    QByteArray t = ui->editTexte->text().toUtf8();
    bool ok = ed_inserer_ligne(&ed, ui->spinLigne->value(), t.constData());
    message(ok ? "Ligne inseree" : "position invalide", ok);
    refresh();
}

void MainWindow::on_btnModifier_clicked()
{
    QByteArray t = ui->editTexte->text().toUtf8();
    bool ok = ed_modifier_ligne(&ed, ui->spinLigne->value(), t.constData());
    message(ok ? "Ligne modifiee" : "ligne inexistante", ok);
    refresh();
}

void MainWindow::on_btnSupprimer_clicked()
{
    bool ok = ed_supprimer_ligne(&ed, ui->spinLigne->value());
    message(ok ? "Ligne supprimee" : "ligne inexistante", ok);
    refresh();
}

/* ---------- Texte dans une ligne ---------- */
void MainWindow::on_btnInsTxt_clicked()
{
    QByteArray t = ui->editTexte->text().toUtf8();
    bool ok = ed_inserer_texte(&ed, ui->spinLigne->value(), ui->spinCol->value(), t.constData());
    message(ok ? "Texte insere" : "ligne/colonne invalide ou texte vide", ok);
    refresh();
}

void MainWindow::on_btnSupTxt_clicked()
{
    bool ok = ed_supprimer_texte(&ed, ui->spinLigne->value(), ui->spinCol->value(), ui->spinNb->value());
    message(ok ? "Texte supprime" : "ligne/colonne/nombre invalide", ok);
    refresh();
}

/* ---------- Undo / Redo ---------- */
void MainWindow::on_btnAnnuler_clicked()
{
    bool ok = ed_annuler(&ed);
    message(ok ? "Annulation" : "rien a annuler", ok);
    refresh();
}

void MainWindow::on_btnRetablir_clicked()
{
    bool ok = ed_retablir(&ed);
    message(ok ? "Retablissement" : "rien a retablir", ok);
    refresh();
}

/* ---------- Recherche ---------- */
void MainWindow::on_btnChercher_clicked()
{
    QByteArray mot = ui->editRecherche->text().toUtf8();
    std::vector<Occurrence> res(1000);
    int total = rechercher(&ed.doc, mot.constData(), res.data(), (int)res.size());
    if (total == 0) {
        QMessageBox::information(this, "Recherche", "Mot introuvable.");
        return;
    }
    QString txt;
    for (int i = 0; i < total && i < (int)res.size(); i++)
        txt += QString("Ligne %1, colonne %2\n").arg(res[i].ligne).arg(res[i].col);
    txt += QString("\n%1 occurrence(s).").arg(total);
    ui->listLignes->setCurrentRow(res[0].ligne - 1);
    QMessageBox::information(this, "Recherche", txt);
}

/* ---------- Copier / Couper / Coller ---------- */
void MainWindow::on_btnCopier_clicked()
{
    bool ok = ed_copier(&ed, ui->spinLigne->value());
    message(ok ? "Ligne copiee" : "ligne inexistante", ok);
    refresh();
}

void MainWindow::on_btnCouper_clicked()
{
    bool ok = ed_couper(&ed, ui->spinLigne->value());
    message(ok ? "Ligne coupee" : "ligne inexistante", ok);
    refresh();
}

void MainWindow::on_btnColler_clicked()
{
    bool ok = ed_coller(&ed, ui->spinLigne->value());
    message(ok ? "Ligne collee" : "presse-papiers vide ou position invalide", ok);
    refresh();
}

/* ---------- Fichiers ---------- */
void MainWindow::on_actionOuvrir_triggered()
{
    if (!confirmerPerte()) return;
    QString nom = QFileDialog::getOpenFileName(this, "Ouvrir", QString(), "Texte (*.txt);;Tous (*)");
    if (nom.isEmpty()) return;
    if (ed_ouvrir(&ed, nom.toLocal8Bit().constData())) {
        fichierCourant = nom;
        message("Ouverture reussie");
    } else {
        message("impossible d'ouvrir le fichier", false);
    }
    refresh();
}

void MainWindow::on_actionEnregistrer_triggered()
{
    QString nom = fichierCourant;
    if (nom.isEmpty())
        nom = QFileDialog::getSaveFileName(this, "Enregistrer", "document.txt", "Texte (*.txt)");
    if (nom.isEmpty()) return;
    if (ed_sauvegarder(&ed, nom.toLocal8Bit().constData())) {
        fichierCourant = nom;
        message("Sauvegarde reussie");
    } else {
        message("erreur de sauvegarde", false);
    }
    refresh();
}

void MainWindow::on_actionQuitter_triggered()
{
    close();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (confirmerPerte()) event->accept();
    else event->ignore();
}
