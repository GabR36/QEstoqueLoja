#ifndef RELATORIOS_H
#define RELATORIOS_H

#include <QWidget>
#include <QSqlQueryModel>
#include <QItemSelection>
#include "mainwindow.h"
#include <QPainter>
#include <QFileDialog>
#include <QPdfWriter>
#include <QDesktopServices>
#include <QLocale>
#include <QStandardItemModel>
#include <QMenu>
#include <QAction>
#include <QDate>
#include <QComboBox>
#include <QDateEdit>
#include "services/config_service.h"
#include "services/relatorios_service.h"
#include "util/graficohelper.h"

namespace Ui {
class relatorios;
}

class relatorios : public QWidget
{
    Q_OBJECT

public:
    explicit relatorios(QWidget *parent = nullptr);
    ~relatorios();

protected:
    QMap<QString,QString> fiscalValues;

private slots:

private:
    Ui::relatorios *ui;
    QLocale portugues;
    ConfigDTO configDTO;
    Relatorios_service relatoriosServ;
    QStandardItemModel *modelInadimplentes = nullptr;

    bool existeProdutoVendido();
    void configurarJanelaQuantVendas();
    void configurarJanelaValorVendas();
    void configurarJanelaTopProdutosVendas();
    void configurarJanelaFormasPagamentoAno();
    void configurarJanelaNFValor();
    void configurarJanelaProdutoLucroValor();
    void configurarJanelaInventario();
    void configurarJanelaLucroGeral();
    void configurarJanelaInadimplentes();
    void configurarJanelaCategorias();

    // pagina "Categorias" (montada no codigo, ultima do Stacked_Vendas)
    int idxPaginaCategorias = -1;
    QDateEdit *DE_InicioCat = nullptr;
    QDateEdit *DE_FimCat = nullptr;
    QComboBox *CBox_OrdemCat = nullptr;
    Relatorios_service::OrdemCategoria ordemCategoriaAtual() const;

    static Agrupamento agrupFromCombo(QComboBox *cb, bool semDia = false);

    QChartView *chartViewAtual();
    void exportarPdfAtual();
    void exportarCsvAtual();
};

#endif // RELATORIOS_H
