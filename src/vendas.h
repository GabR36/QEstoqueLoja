#ifndef VENDAS_H
#define VENDAS_H

#include <QWidget>
#include <QSqlDatabase>
#include <QSqlQueryModel>
#include <QItemSelection>
#include "mainwindow.h"
#include <QLocale>
#include "entradasvendasprazo.h"
#include "nota/DanfeUtil.h"
#include "nota/nfeacbr.h"
#include "services/vendas_service.h"
#include "services/produtovenda_service.h"
#include "services/notafiscal_service.h"
#include "services/eventofiscal_service.h"
#include "services/Produto_service.h"
#include "services/fiscalemitter_service.h"
#include "services/cliente_service.h"
#include "services/orcamento_service.h"
#include <QStyledItemDelegate>
#include "subclass/modelovendasrascunho.h"
#include "services/rascunhovenda_service.h"

class venda;

namespace Ui {
class Vendas;
}

class Vendas : public QWidget
{
    Q_OBJECT


public:
    //MainWindow *janelaPrincipal;
    QSqlDatabase db = QSqlDatabase::database();
    explicit Vendas(QWidget *parent = nullptr, int idCliente = 0);
    ~Vendas();
    void atualizarTabelas();
    QLocale portugues;
    QList<QList<QVariant>> rowDataList;
    static bool imprimirReciboVenda(qlonglong idvenda);
    void actionAbrirPagamentosVenda(QString id_venda);


    void AtualizarTabelasSinal();
    void deletarVenda(bool cancelarNf);
    void mostrarOrcamentos();
public slots:
    void imprimirReciboVendaSelec(QString id); //precisa ser slot :(

private slots:
    void on_Btn_InserirVenda_clicked();

    void handleSelectionChange(const QItemSelection &selected, const QItemSelection &deselected);

    void on_Btn_DeletarVenda_clicked();


    void on_DateEdt_De_dateChanged(const QDate &date);

    void on_DateEdt_Ate_dateChanged(const QDate &date);

    void on_Tview_Vendas2_customContextMenuRequested(const QPoint &pos);

    void on_cb_BuscaVendasPrazo_stateChanged(int arg1);

    void on_Btn_AbrirPag_clicked();

    void on_Btn_RefazerVenda_clicked();

    void on_Tview_ProdutosVendidos_customContextMenuRequested(const QPoint &pos);

    void on_cb_BuscaVendasPrazo_checkStateChanged(const Qt::CheckState &arg1);

    void on_CBox_Periodo_currentIndexChanged(int index);

    void on_CBox_Tipo_currentIndexChanged(int index);

    void on_Btn_AbrirOrcamento_clicked();

    void on_Btn_ImprimirOrcamento_clicked();

private:
    // indices do CBox_Periodo (mesma ordem do vendas.ui)
    enum PeriodoVendas {
        TodoPeriodo = 0,
        Hoje,
        Ontem,
        Ultimos7Dias,
        Ultimos30Dias,
        EsteMes,
        MesPassado,
        EsteAno,
        UltimoAno,
        Personalizado
    };
    void selecionarPersonalizado();
    // indices do CBox_Tipo
    enum TipoListagem { ListarVendas = 0, ListarOrcamentos };
    bool modoOrcamentos() const;
    void configurarModo();
    void configurarCabecalhos();
    QPair<QDate, QDate> getMinMaxDataModo();
    qlonglong idSelecionado();
    void abrirOrcamento(qlonglong id);
    void refazerVenda(qlonglong id);
    void imprimirOrcamento(qlonglong id);
    void copiarOrcamentoWhatsapp(qlonglong id);
    void deletarOrcamento();
    venda *criarJanelaVenda(qlonglong idOrcamento, bool restaurarRascunho = false);
    Orcamento_service orcServ;
    QStyledItemDelegate *delegatePagoCol = nullptr;
    // view da listagem: modeloVendas2 com o rascunho (rascunho_venda) na primeira linha
    ModeloVendasRascunho *modeloView = nullptr;
    RascunhoVenda_service rascunhoServ;
    void atualizarRascunhoView();
    void selecionarPrimeiraLinha();
    void mostrarProdutosLista(const QList<ProdutoVendidoDTO> &produtos);
    void restaurarRascunho();
    void descartarRascunho();
    // void LabelLucro();
    void LabelLucro(QString de, QString ate);
    QSqlQueryModel *modeloProdVendidos = new QSqlQueryModel;
    QSqlQueryModel *modeloVendas2 = new QSqlQueryModel;
    Ui::Vendas *ui;
    void filtrarData(QString de1, QString ate1);
    QAction *actionMenuDeletarVenda;
    QAction *actionImprimirRecibo;
    QAction *actionAbrirPagamentos;
    QAction *actionMenuDevolverProd;
    QAction *actionMenuAbrirDanfe;
    QString de, ate;
    void Teste();
    QString idVendaSelec;
    void devolverProdutoVenda(QString id_venda, QString id_prod_vend);
    void mostrarVendasCliente(qlonglong idCliente);
    int IDCLIENTE = 0;
    void abrirDanfeXml(QString id_Venda);
    QString dataGlobal;
    Vendas_service vendaServ;
    ProdutoVenda_service prodVendaServ;
    NotaFiscal_service notaServ;
    EventoFiscal_service eventoServ;
    Produto_Service prodServ;
    FiscalEmitter_service fiscalServ;
    Cliente_service cliServ;

signals:
    void vendaConcluidaVendas();
    void pagamentosConcluidos();
    void devolvidoProduto();
    void vendaDeletada();
};

#endif // VENDAS_H
