#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

extern "C" {
#include "document.h"
}

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void on_btnInserer_clicked();
    void on_btnModifier_clicked();
    void on_btnSupprimer_clicked();
    void on_btnInsTxt_clicked();
    void on_btnSupTxt_clicked();
    void on_btnAnnuler_clicked();
    void on_btnRetablir_clicked();
    void on_btnChercher_clicked();
    void on_btnCopier_clicked();
    void on_btnCouper_clicked();
    void on_btnColler_clicked();
    void on_actionOuvrir_triggered();
    void on_actionEnregistrer_triggered();
    void on_actionQuitter_triggered();
    void on_listLignes_currentRowChanged(int row);

private:
    void refresh();
    void message(const QString &msg, bool ok = true);
    bool confirmerPerte();

    Ui::MainWindow *ui;
    Editeur ed;
    QString fichierCourant;
};

#endif
