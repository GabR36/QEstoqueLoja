#ifndef ENTRADASVENDASPRAZO_H
#define ENTRADASVENDASPRAZO_H

#include <QDialog>
#include <QSqlQueryModel>
#include <QLocale>
#include "services/entradasvendas_service.h"
#include "services/vendas_service.h"

namespace Ui {
class EntradasVendasPrazo;
}

class EntradasVendasPrazo : public QDialog
{
    Q_OBJECT

public:
    explicit EntradasVendasPrazo(QWidget *parent = nullptr, QString id_venda = "1");
    ~EntradasVendasPrazo();
    double valorDevidoGlobal = 0;
    void atualizarTabelaPag();

private slots:
    void on_btn_AddValor_clicked();

    void onPgmntFechado();

    void on_btn_DeletarEntrada_clicked();

private:
    Ui::EntradasVendasPrazo *ui;
    QLocale portugues;
    EntradasVendas_service entradaServ;
    Vendas_service vendasServ;
    QString idVenda, valorVenda, dataHoraVenda, clienteVenda;
    double valor_Venda = 0;
    QSqlQueryModel *modeloEntradas = new QSqlQueryModel;
    QString idEntradaSelec; //id global da entrada selecionada da tabela
signals:
    void entradaConcluida();




};

#endif // ENTRADASVENDASPRAZO_H
