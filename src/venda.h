#ifndef VENDA_H
#define VENDA_H

#include <QVector>
#include <QSqlDatabase>
#include <QStandardItemModel>
#include <QTimer>
#include "services/rascunhovenda_service.h"
#include "services/orcamento_service.h"
#include "vendas.h"
#include <QItemSelection>
#include "mainwindow.h"
#include <QLocale>
#include "dto/Config_dto.h"
#include "dto/Cliente_dto.h"
#include "services/Produto_service.h"
#include "services/cliente_service.h"
#include "services/vendas_service.h"
#include "services/notafiscal_service.h"
#include "services/financeiro_service.h"
#include "subclass/waitdialog.h"


namespace Ui {
class venda;
}

class venda : public QWidget
{
    Q_OBJECT

public:
    QSqlDatabase db = QSqlDatabase::database();
    // idOrcamento > 0 abre um orcamento salvo (para atualizar ou virar venda);
    // restaurarRascunho carrega o rascunho (venda em andamento); sem ele a venda
    // comeca vazia e o rascunho automatico desta janela substitui o anterior
    explicit venda(QWidget *parent = nullptr, qlonglong idOrcamento = -1,
                   bool restaurarRascunho = false);
    ~venda();
    bool carregarVendaAnterior(const VendasDTO &vendaAnterior,
                               const QList<ProdutoVendidoDTO> &produtos);
    QString Total();
    QLocale portugues;
    QIcon deletar;

protected:
    void handleSelectionChangeProdutos(const QItemSelection &selected, const QItemSelection &deselected);
    void keyPressEvent(QKeyEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    qlonglong validarCliente(bool mostrarMensagens);
    void atualizarListaCliente();
    void atualizarTotalProduto();
    void selecionarClienteNovo();

private slots:
    void on_Btn_SelecionarProduto_clicked();
    void handleSelectionChange(const QItemSelection &selected, const QItemSelection &deselected);
    void on_Btn_Pesquisa_clicked();
    void on_Btn_Aceitar_clicked();
    void on_Btn_Voltar_clicked();
    void on_Ledit_Pesquisa_textChanged(const QString &arg1);
    void on_Tview_ProdutosSelecionados_customContextMenuRequested(const QPoint &pos);
    void deletarProd();
    void on_Ledit_Pesquisa_returnPressed();
    void on_Btn_CancelarVenda_clicked();
    void on_Btn_NovoCliente_clicked();
    void on_Btn_SalvarOrcamento_clicked();
    // payment slots
    void on_CBox_FormaPagamento_activated(int index);
    void on_Ledit_Taxa_textChanged(const QString &arg1);
    void on_Ledit_Desconto_textChanged(const QString &arg1);
    void on_Ledit_Recebido_textChanged(const QString &arg1);
    void on_CheckPorcentagem_stateChanged(int arg1);
    void on_CBox_ModeloEmit_currentIndexChanged(int index);

private:
    QSqlQueryModel *modeloProdutos = new QSqlQueryModel;
    QStandardItemModel *modeloSelecionados = new QStandardItemModel;
    Ui::venda *ui;
    QAction *actionMenuDeletarProd;
    QStringList clientesComId;
    ConfigDTO configDTO;
    // payment
    Vendas_service vendaServ;
    NotaFiscal_service notaServ;
    FiscalEmitter_service fiscalServ;
    Financeiro_service finanServ;
    WaitDialog *waitDialog = nullptr;
    ClienteDTO CLIENTE;
    qlonglong idClienteAtual = -1;
    bool emitTodosNf = false;

    QString getIdProdSelected();
    void verProd();
    void irParaPagina(int pagina);
    void configurarPaginaPagamento();
    void configurarPaginaNF();
    float obterValorFinal(QString taxa, QString desconto);
    void descontoTaxa();
    void mostrarQtdeCatalogo(int total);
    void terminarPagamento();
    void salvarRascunho();
    void descartarRascunho();
    void carregarRascunho();
    void carregarOrcamento(qlonglong id);
    // preenche a tela com os dados de um rascunho ou orcamento
    void aplicarDados(const RascunhoVendaDTO &dados, const QList<ProdutoVendidoDTO> &produtos);
    RascunhoVendaSaveDTO construirSaveDTO();
    bool salvarOrcamento();
    void atualizarTitulo();
    Produto_Service prodServ;
    Cliente_service cliServ;
    QList<ProdutoVendidoDTO> obterProdutosSelecionados();
    QTimer *rascunhoTimer = nullptr;
    RascunhoVenda_service rascunhoServ;
    RascunhoVendaDTO rascunhoPendente;
    bool temRascunhoPendente = false;
    Orcamento_service orcServ;
    // orcamento aberto nesta janela (rascunho_venda, tipo = 1); -1 = venda/rascunho
    qlonglong idOrcamentoAtual = -1;
    // so a janela que escreveu o rascunho pode apaga-lo (pode haver outra janela aberta)
    bool escreveuRascunho = false;
    bool carregando = false;  // nao salva rascunho enquanto preenche a tela
    bool finalizado = false;  // venda concluida ou orcamento salvo e fechado
    QString tituloBase;

    VendasDTO construirVendasDTO();
signals:
    void vendaConcluida();
    void orcamentoSalvo();
    // a janela fechou (o rascunho pode ter mudado)
    void janelaFechada();
};

#endif // VENDA_H
