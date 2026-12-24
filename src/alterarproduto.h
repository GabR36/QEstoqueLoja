#ifndef ALTERARPRODUTO_H
#define ALTERARPRODUTO_H

#include <QDialog>
#include "mainwindow.h"
#include <QLocale>
#include <QSet>
#include "util/ibptutil.h"
#include "../services/Produto_service.h"
#include "dto/Produto_dto.h"
#include "services/imagestorage_service.h"


namespace Ui {
class AlterarProduto;
}

class AlterarProduto : public QDialog
{
    Q_OBJECT

public:
    MainWindow *janelaPrincipal;
    QString idAlt;
    QString descAlt;
    QString precoAlt;
    QString quantAlt;
    QString barrasAlt;
    QString ucomAlt,precoFornAlt,porcentLucroAlt,ncmAlt,cestAlt,aliquotaImpAlt;
    QString csosnAlt, pisAlt;
    bool nfAlt;
    explicit AlterarProduto(QWidget *parent = nullptr);
    ~AlterarProduto();
    QLocale portugues;

    void TrazerInfo(const ProdutoDTO &produto);
private slots:
    void on_Btn_AltAceitar_accepted();

    void on_Btn_GerarCod_clicked();

    void on_Ledit_AltNCM_editingFinished();

    void on_Ledit_AltPrecoFornecedor_textChanged(const QString &arg1);

    void on_Ledit_AltPercentualLucro_textChanged(const QString &arg1);

    void on_Ledit_AltPreco_textChanged(const QString &arg1);

    void on_BtnAltSelecionarImagem_clicked();
    void on_BtnAltRemoverImagem_clicked();

protected:
    Ui::AlterarProduto *ui;

private:
    QSet<QString> generatedNumbers;
    bool atualizando = false;
    IbptUtil *util = new IbptUtil();
    Produto_Service *produtoService;
    QSqlDatabase db;
    ImageStorage_service imageStorage;
    QString imagemAtualPath;
    QString imagemSelecionada;
    bool removerImagem = false;
    void atualizarPreviaImagem(const QString &caminho);

signals:
    void produtoAlterado();
};

#endif // ALTERARPRODUTO_H
