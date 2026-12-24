#include "vendas.h"
#include "ui_vendas.h"
#include <QSqlQueryModel>
#include "venda.h"
#include <QDate>
#include <QSignalBlocker>
#include <QtSql>
#include <QMessageBox>
#include <QMenu>
#include <QClipboard>
#include <QGuiApplication>
#include <QPrintDialog>
#include <QPrinter>
#include <QPainter>
#include "customdelegate.h"
#include "delegatehora.h"
#include "delegatepago.h"
#include "delegateprecof2.h"
#include "nota/DanfeUtil.h"
#include "nota/cancelnf.h"
#include "nota/nfeacbr.h"
#include "services/recibo_service.h"

Vendas::Vendas(QWidget *parent, int idCliente) :
    QWidget(parent),
    ui(new Ui::Vendas)
{
    ui->setupUi(this);
    // configuracao modelos e views tabelas vendas e produtosvendidos

    vendaServ.listarVendas(modeloVendas2);
    ui->Tview_Vendas2->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->Tview_Vendas2->setSelectionMode(QAbstractItemView::SingleSelection);

    modeloVendas2->setHeaderData(0, Qt::Horizontal, tr("ID"));
    modeloVendas2->setHeaderData(1, Qt::Horizontal, tr("Valor Final"));
    modeloVendas2->setHeaderData(2, Qt::Horizontal, tr("Forma Pag"));
    modeloVendas2->setHeaderData(3, Qt::Horizontal, tr("Data e Hora"));
    modeloVendas2->setHeaderData(4, Qt::Horizontal, tr("Cliente"));
    modeloVendas2->setHeaderData(5, Qt::Horizontal, tr("Pago?"));
    modeloVendas2->setHeaderData(6, Qt::Horizontal, tr("Total"));
    modeloVendas2->setHeaderData(7, Qt::Horizontal, tr("Desconto"));
    modeloVendas2->setHeaderData(8, Qt::Horizontal, tr("Taxa"));
    modeloVendas2->setHeaderData(9, Qt::Horizontal, tr("Recebido"));
    modeloVendas2->setHeaderData(10, Qt::Horizontal, tr("Troco"));
    // a view mostra o rascunho (venda em andamento) como primeira linha
    modeloView = new ModeloVendasRascunho(modeloVendas2, this);
    ui->Tview_Vendas2->setModel(modeloView);
    atualizarRascunhoView();

    prodVendaServ.listarProdutosVenda(modeloProdVendidos);

    ui->Tview_ProdutosVendidos->hideColumn(0);
    modeloProdVendidos->setHeaderData(0, Qt::Horizontal, tr("ID"));
    modeloProdVendidos->setHeaderData(1, Qt::Horizontal, tr("Descrição"));
    modeloProdVendidos->setHeaderData(2, Qt::Horizontal, tr("Quantidade"));
    modeloProdVendidos->setHeaderData(3, Qt::Horizontal, tr("Preço Vendido"));

    ui->Tview_ProdutosVendidos->setModel(modeloProdVendidos);

    // esconder id produto_vendido

    ui->Tview_Vendas2->horizontalHeader()->setStyleSheet("background-color: rgb(33, 105, 149)");
    ui->Tview_ProdutosVendidos->horizontalHeader()->setStyleSheet("background-color: rgb(33, 105, 149)");
    atualizarTabelas();

    // Selecionar a primeira linha das tabelas
    selecionarPrimeiraLinha();
  // QModelIndex firstIndex2 = modeloProdVendidos->index(0, 0);
    // Obter o modelo de seleção da tabela
    QItemSelectionModel *selectionModel = ui->Tview_Vendas2->selectionModel();
    // Conectar o sinal de seleção ao slot personalizado

    // -- delegates
    DelegatePago *delegatePago = new DelegatePago(this);
    delegatePagoCol = delegatePago;
 //   CustomDelegate *delegateContorno = new CustomDelegate(this);
    DelegateHora *delegateHora = new DelegateHora(this);
    DelegatePrecoF2 *delegatepreco = new DelegatePrecoF2(this);

    ui->Tview_Vendas2->setItemDelegateForColumn(1,delegatepreco);
    ui->Tview_Vendas2->setItemDelegateForColumn(5,delegatePago);
    ui->Tview_Vendas2->setItemDelegateForColumn(3,delegateHora);
    ui->Tview_ProdutosVendidos->setItemDelegateForColumn(2, delegatepreco);
    connect(selectionModel, &QItemSelectionModel::selectionChanged,this, &Vendas::handleSelectionChange);
    // ajustar tamanho colunas
    // coluna data
    ui->Tview_Vendas2->setColumnWidth(3, 150);
    ui->Tview_Vendas2->setColumnWidth(1, 90);

    // coluna cliente
      ui->Tview_Vendas2->setColumnWidth(2, 100);
    ui->Tview_Vendas2->setColumnWidth(4, 175);
    ui->Tview_Vendas2->setColumnWidth(5, 75);
    ui->Tview_Vendas2->setColumnWidth(7, 100);

    ui->Tview_Vendas2->setColumnWidth(8, 80);
    ui->Tview_Vendas2->setColumnWidth(9, 100);
    ui->Tview_ProdutosVendidos->setColumnWidth(1, 400);
    // coluna quantidade
    ui->Tview_ProdutosVendidos->setColumnWidth(2, 85);

    QPair<QDate, QDate> dateRange = vendaServ.getMinMaxData();
    qDebug() << dateRange;

    ui->DateEdt_De->setDate(dateRange.first);
    ui->DateEdt_Ate->setDate(dateRange.second);

    {
        // datas iniciais cobrem todo o periodo
        QSignalBlocker bloqueio(ui->CBox_Periodo);
        ui->CBox_Periodo->setCurrentIndex(TodoPeriodo);
    }

    IDCLIENTE = idCliente;
    mostrarVendasCliente(IDCLIENTE);

    selecionarPrimeiraLinha();

    connect(ui->Tview_Vendas2, &QTableView::doubleClicked, this, [this](const QModelIndex &idx) {
        if (modoOrcamentos())
            abrirOrcamento(idSelecionado());
        else if (modeloView->ehRascunho(idx.row()))
            restaurarRascunho();
    });

    configurarModo();
}

// seleciona a venda mais recente (ou o primeiro orcamento), pulando a linha
// do rascunho; se so houver o rascunho, nao seleciona nada
void Vendas::selecionarPrimeiraLinha()
{
    const int linha = modeloView->temRascunho() ? 1 : 0;
    QModelIndex idx = modeloView->index(linha, 0);
    if (!idx.isValid()) {
        ui->Tview_Vendas2->selectionModel()->clearSelection();
        return;
    }
    ui->Tview_Vendas2->selectionModel()->setCurrentIndex(
        idx, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    ui->Tview_Vendas2->scrollToTop();  // mantem a linha do rascunho visivel
}

// ─── Vendas x Orçamentos ─────────────────────────────────────────────────────

bool Vendas::modoOrcamentos() const
{
    return ui->CBox_Tipo->currentIndex() == ListarOrcamentos;
}

void Vendas::configurarModo()
{
    bool orc = modoOrcamentos();

    ui->Lbl_Header->setText(orc ? "Orçamentos" : "Vendas");
    ui->label_3->setText(orc ? "Orçamentos:" : "Vendas:");
    ui->label_4->setText(orc ? "Produtos do orçamento:" : "Produtos vendidos:");
    ui->label_2->setText(orc ? "Valor Orçado (R$):" : "Valor Total (R$):");
    ui->label_5->setText(orc ? "Quantidade Orçamentos: " : "Quantidade Vendas: ");
    ui->Btn_DeletarVenda->setText(orc ? "Deletar orçamento" : "Deletar venda");

    ui->cb_BuscaVendasPrazo->setEnabled(!orc);
    ui->Btn_AbrirPag->setVisible(!orc);
    ui->Btn_RefazerVenda->setVisible(!orc);
    ui->Btn_RefazerVenda->setEnabled(!orc && idSelecionado() > 0);
    ui->Btn_AbrirOrcamento->setVisible(orc);
    ui->Btn_ImprimirOrcamento->setVisible(orc);

    // coluna 5: "Pago?" nas vendas, desconto nos orcamentos
    ui->Tview_Vendas2->setItemDelegateForColumn(5, orc ? nullptr : delegatePagoCol);
    // orcamentos: coluna 1 e o valor final calculado (total, desconto e taxa);
    // id_cliente e desconto_porcentagem (8 e 9) so servem para o calculo
    if (orc)
        modeloView->setCalculoColuna(1, [](const QSqlRecord &linha) {
            return QVariant(Orcamento_service::valorFinal(linha));
        });
    else
        modeloView->setCalculoColuna(1, nullptr);
    ui->Tview_Vendas2->setColumnHidden(8, orc);
    ui->Tview_Vendas2->setColumnHidden(9, orc);
    configurarCabecalhos();
}

void Vendas::configurarCabecalhos()
{
    if (modoOrcamentos()) {
        modeloVendas2->setHeaderData(0, Qt::Horizontal, tr("ID"));
        modeloVendas2->setHeaderData(1, Qt::Horizontal, tr("Valor Final"));
        modeloVendas2->setHeaderData(2, Qt::Horizontal, tr("Forma Pag"));
        modeloVendas2->setHeaderData(3, Qt::Horizontal, tr("Data e Hora"));
        modeloVendas2->setHeaderData(4, Qt::Horizontal, tr("Cliente"));
        modeloVendas2->setHeaderData(5, Qt::Horizontal, tr("Desconto"));
        modeloVendas2->setHeaderData(6, Qt::Horizontal, tr("Taxa"));
        modeloVendas2->setHeaderData(7, Qt::Horizontal, tr("Observação"));
        ui->Tview_Vendas2->setColumnWidth(5, 90);
        ui->Tview_Vendas2->setColumnWidth(7, 250);
    } else {
        modeloVendas2->setHeaderData(0, Qt::Horizontal, tr("ID"));
        modeloVendas2->setHeaderData(1, Qt::Horizontal, tr("Valor Final"));
        modeloVendas2->setHeaderData(2, Qt::Horizontal, tr("Forma Pag"));
        modeloVendas2->setHeaderData(3, Qt::Horizontal, tr("Data e Hora"));
        modeloVendas2->setHeaderData(4, Qt::Horizontal, tr("Cliente"));
        modeloVendas2->setHeaderData(5, Qt::Horizontal, tr("Pago?"));
        modeloVendas2->setHeaderData(6, Qt::Horizontal, tr("Total"));
        modeloVendas2->setHeaderData(7, Qt::Horizontal, tr("Desconto"));
        modeloVendas2->setHeaderData(8, Qt::Horizontal, tr("Taxa"));
        modeloVendas2->setHeaderData(9, Qt::Horizontal, tr("Recebido"));
        modeloVendas2->setHeaderData(10, Qt::Horizontal, tr("Troco"));
        ui->Tview_Vendas2->setColumnWidth(5, 75);
    }
}

QPair<QDate, QDate> Vendas::getMinMaxDataModo()
{
    QPair<QDate, QDate> range = modoOrcamentos() ? orcServ.getMinMaxData()
                                                 : vendaServ.getMinMaxData();
    // sem registros: usa hoje para nao gerar um filtro vazio
    if (!range.first.isValid())  range.first  = QDate::currentDate();
    if (!range.second.isValid()) range.second = QDate::currentDate();
    return range;
}

void Vendas::on_CBox_Tipo_currentIndexChanged(int)
{
    configurarModo();
    idVendaSelec.clear();
    prodVendaServ.listarProdutosVendidosFromVenda(-1, modeloProdVendidos); // limpa mantendo os cabecalhos

    if (ui->CBox_Periodo->currentIndex() == TodoPeriodo)
        on_CBox_Periodo_currentIndexChanged(TodoPeriodo); // min/max muda conforme o tipo
    else
        filtrarData(de, ate);
}

qlonglong Vendas::idSelecionado()
{
    QModelIndexList linhas = ui->Tview_Vendas2->selectionModel()->selectedRows();
    QModelIndex idx = linhas.isEmpty() ? ui->Tview_Vendas2->currentIndex() : linhas.first();
    if (!idx.isValid())
        return -1;
    if (modeloView->ehRascunho(idx.row()))
        return -1;
    return modeloView->data(modeloView->index(idx.row(), 0)).toLongLong();
}

venda *Vendas::criarJanelaVenda(qlonglong idOrcamento, bool restaurarRascunho)
{
    venda *janela = new venda(nullptr, idOrcamento, restaurarRascunho);
    connect(janela, &venda::vendaConcluida, this, &Vendas::vendaConcluidaVendas);
    connect(janela, &venda::vendaConcluida, this, &Vendas::atualizarTabelas);
    connect(janela, &venda::orcamentoSalvo, this, &Vendas::atualizarTabelas);
    connect(janela, &venda::janelaFechada, this, &Vendas::atualizarTabelas);
    return janela;
}

void Vendas::abrirOrcamento(qlonglong id)
{
    if (id <= 0) {
        QMessageBox::warning(this, "Orçamento", "Selecione um orçamento.");
        return;
    }
    criarJanelaVenda(id)->show();
}

void Vendas::refazerVenda(qlonglong id)
{
    if (modoOrcamentos() || id <= 0) {
        QMessageBox::warning(this, "Refazer venda", "Selecione uma venda realizada.");
        return;
    }

    VendasDTO vendaAnterior = vendaServ.getVenda(id);
    QList<ProdutoVendidoDTO> produtos = prodVendaServ.getProdutosVendidos(id);
    if (produtos.isEmpty()) {
        QMessageBox::warning(this, "Refazer venda",
                             QString("A venda nº %1 não possui produtos disponíveis para copiar.").arg(id));
        return;
    }

    venda *janela = criarJanelaVenda(-1);
    if (!janela->carregarVendaAnterior(vendaAnterior, produtos)) {
        janela->close();
        return;
    }
    janela->setWindowTitle(QString("Nova venda — cópia da venda nº %1").arg(id));
    janela->show();
}

void Vendas::imprimirOrcamento(qlonglong id)
{
    if (id <= 0) {
        QMessageBox::warning(this, "Orçamento", "Selecione um orçamento.");
        return;
    }
    orcServ.imprimir(id);
}

// rascunho (rascunho_venda) como primeira linha da listagem de vendas
void Vendas::atualizarRascunhoView()
{
    ModeloVendasRascunho::LinhaRascunho linha;

    if (!modoOrcamentos() && rascunhoServ.existe()) {
        RascunhoVendaDTO rascunho = rascunhoServ.carregar();
        const QList<ProdutoVendidoDTO> produtos = rascunhoServ.carregarProdutos(rascunho.produtosJson);
        // na tela de vendas de um cliente so mostra se o rascunho e dele
        bool doCliente = (IDCLIENTE == 0 || rascunho.idCliente == IDCLIENTE);
        if (!produtos.isEmpty() && doCliente) {
            rascunho.total = 0;
            for (const ProdutoVendidoDTO &p : produtos)
                rascunho.total += p.quantidade * p.precoVendido;

            linha.existe         = true;
            linha.total          = rascunho.total;
            linha.valorFinal     = Orcamento_service::valorFinal(rascunho);
            linha.formaPagamento = rascunho.formaPagamento;
            linha.dataHora       = QDateTime::fromString(rascunho.dataHora, "yyyy-MM-dd HH:mm:ss");
            if (rascunho.idCliente > 0)
                linha.cliente = cliServ.getClienteByID(rascunho.idCliente).nome;
        }
    }
    modeloView->setRascunho(linha);
}

// produtos do rascunho ou de um orcamento (guardados em json) na tabela de produtos
void Vendas::mostrarProdutosLista(const QList<ProdutoVendidoDTO> &produtos)
{
    // mesmas colunas de listarProdutosVendidosFromVenda: id, descricao, quantidade, preco
    QStringList partes;
    for (int i = 0; i < produtos.size(); ++i)
        partes << QString("SELECT 0 AS id, CAST(:d%1 AS TEXT) AS descricao, "
                          "CAST(:q%1 AS REAL) AS quantidade, CAST(:p%1 AS REAL) AS preco_vendido").arg(i);
    if (partes.isEmpty())
        partes << "SELECT 0 AS id, CAST('' AS TEXT) AS descricao, CAST(0 AS REAL) AS quantidade, "
                  "CAST(0 AS REAL) AS preco_vendido WHERE 1 = 0";

    QSqlQuery query(db);
    query.prepare(partes.join(" UNION ALL "));
    for (int i = 0; i < produtos.size(); ++i) {
        query.bindValue(QString(":d%1").arg(i), produtos[i].descricao);
        query.bindValue(QString(":q%1").arg(i), produtos[i].quantidade);
        query.bindValue(QString(":p%1").arg(i), produtos[i].precoVendido);
    }
    if (!query.exec()) {
        qDebug() << "Erro ao listar produtos do rascunho:" << query.lastError().text();
        return;
    }
    modeloProdVendidos->setQuery(std::move(query));
}

void Vendas::restaurarRascunho()
{
    if (!rascunhoServ.existe()) {
        QMessageBox::information(this, "Rascunho", "Não há venda em andamento para restaurar.");
        atualizarTabelas();
        return;
    }
    criarJanelaVenda(-1, true)->show();
}

void Vendas::descartarRascunho()
{
    auto resp = QMessageBox::question(this, "Rascunho",
        "Descartar a venda em andamento (rascunho)?\nOs produtos não foram vendidos.",
        QMessageBox::Yes | QMessageBox::No);
    if (resp != QMessageBox::Yes)
        return;
    rascunhoServ.descartar();
    atualizarTabelas();
}

void Vendas::mostrarOrcamentos()
{
    ui->CBox_Tipo->setCurrentIndex(ListarOrcamentos);
}

void Vendas::copiarOrcamentoWhatsapp(qlonglong id)
{
    QString texto = orcServ.textoWhatsapp(id);
    if (texto.isEmpty()) {
        QMessageBox::warning(this, "Orçamento", "Orçamento não encontrado.");
        return;
    }
    QGuiApplication::clipboard()->setText(texto);
    QMessageBox::information(this, "Orçamento",
        "Texto do orçamento copiado.\nÉ só colar (Ctrl+V) na conversa do WhatsApp com o cliente.");
}

void Vendas::on_Btn_AbrirOrcamento_clicked()
{
    abrirOrcamento(idSelecionado());
}

void Vendas::on_Btn_ImprimirOrcamento_clicked()
{
    imprimirOrcamento(idSelecionado());
}

void Vendas::deletarOrcamento()
{
    qlonglong id = idSelecionado();
    if (id <= 0) {
        QMessageBox::warning(this, "Erro", "Selecione um orçamento antes de tentar deletar!");
        return;
    }

    auto resposta = QMessageBox::question(this, "Confirmação",
        QString("Tem certeza que deseja excluir o orçamento #%1?\n"
                "Isso não altera vendas já realizadas.").arg(id),
        QMessageBox::Yes | QMessageBox::No);
    if (resposta != QMessageBox::Yes)
        return;

    auto r = orcServ.descartar(id);
    if (!r.ok) {
        QMessageBox::warning(this, "Erro", r.msg);
        return;
    }
    atualizarTabelas();
}

Vendas::~Vendas()
{
    delete ui;
}

void Vendas::on_Btn_InserirVenda_clicked()
{
    criarJanelaVenda(-1)->show();
}

void Vendas::atualizarTabelas(){
    if(modoOrcamentos()){
        if (ui->CBox_Periodo->currentIndex() == TodoPeriodo)
            on_CBox_Periodo_currentIndexChanged(TodoPeriodo); // inclui orcamentos novos
        else
            filtrarData(de, ate);
        if (!idVendaSelec.isEmpty())
            mostrarProdutosLista(orcServ.produtos(orcServ.carregar(idVendaSelec.toLongLong())));
        return;
    }
    if(IDCLIENTE != 0){
        mostrarVendasCliente(IDCLIENTE);
    }else{
        vendaServ.listarVendas(modeloVendas2);
        // ui->Tview_Vendas2->setModel(modeloVendas2);

        prodVendaServ.listarProdutosVendidosFromVenda(idVendaSelec.toLongLong(), modeloProdVendidos);
        // ui->Tview_ProdutosVendidos->setModel(modeloProdVendidos);

        atualizarRascunhoView();
        selecionarPrimeiraLinha();
        qDebug() << "tabelas vendas atualizadas;";
    }

}

void Vendas::handleSelectionChange(const QItemSelection &selected, const QItemSelection &deselected) {
    // Este slot é chamado sempre que a seleção na tabela muda
    Q_UNUSED(deselected);

    if (selected.indexes().isEmpty())
        return;
    QModelIndex selectedIndex = selected.indexes().first();

    if (modoOrcamentos()) {
        qlonglong idOrc = modeloView->data(modeloView->index(selectedIndex.row(), 0)).toLongLong();
        idVendaSelec = QString::number(idOrc);
        mostrarProdutosLista(orcServ.produtos(orcServ.carregar(idOrc)));
        ui->Btn_AbrirPag->setEnabled(false);
        return;
    }

    if (modeloView->ehRascunho(selectedIndex.row())) {
        // produtos da venda em andamento
        idVendaSelec.clear();
        mostrarProdutosLista(rascunhoServ.carregarProdutos(rascunhoServ.carregar().produtosJson));
        ui->Btn_AbrirPag->setEnabled(false);
        ui->Btn_RefazerVenda->setEnabled(false);
        return;
    }

    QVariant idVariant = ui->Tview_Vendas2->model()->data(ui->Tview_Vendas2->model()->index(selectedIndex.row(), 0));
    qlonglong productId = idVariant.toLongLong();

    prodVendaServ.listarProdutosVendidosFromVenda(productId, modeloProdVendidos);
    ui->Tview_ProdutosVendidos->setModel(modeloProdVendidos);
    // ui->Tview_ProdutosVendidos->setModel(modeloProdVendidos);
    QVariant idVariant2 = ui->Tview_Vendas2->model()->data(ui->Tview_Vendas2->model()->index(selectedIndex.row(), 2));
    idVendaSelec = idVariant.toString();

    QString FormaPagSelec = idVariant2.toString();

    qDebug() << "Registro(s) selecionado(s):" << productId;
    if(FormaPagSelec == "Prazo"){
        ui->Btn_AbrirPag->setEnabled(true);
    }else{
        ui->Btn_AbrirPag->setEnabled(false);
    }
    ui->Btn_RefazerVenda->setEnabled(productId > 0);
}

void Vendas::LabelLucro(QString de, QString ate){
    if (modoOrcamentos()) {
        auto resumoOrc = orcServ.calcularResumo(de, ate, IDCLIENTE);
        ui->Lbl_Total->setText(portugues.toString(resumoOrc.total, 'f', 2));
        ui->Lbl_Quantidade->setText(QString::number(resumoOrc.quantidade));
        return;
    }
    auto resumo = vendaServ.calcularResumo(de,ate,
        ui->cb_BuscaVendasPrazo->isChecked(),
        IDCLIENTE
        );

    ui->Lbl_Total->setText(portugues.toString(resumo.total, 'f', 2));
    ui->Lbl_Quantidade->setText(QString::number(resumo.quantidade));
}

void Vendas::deletarVenda(bool cancelarNf){
    if(!ui->Tview_Vendas2->currentIndex().isValid()){
        QMessageBox::warning(this,"Erro","Selecione uma venda antes de tentar deletar!");
        return;
    }

    QItemSelectionModel *selectionModel = ui->Tview_Vendas2->selectionModel();
    if (selectionModel->selectedIndexes().isEmpty())
        return;
    QModelIndex selectedIndex = selectionModel->selectedIndexes().first();

    if (modeloView->ehRascunho(selectedIndex.row())) {
        descartarRascunho();
        return;
    }

    QString idVenda = ui->Tview_Vendas2->model()->data(
                                                    ui->Tview_Vendas2->model()->index(selectedIndex.row(),
                                                                                      0)).toString();

    float valorVendaFloat = ui->Tview_Vendas2->model()->data(
                                                          ui->Tview_Vendas2->model()->index(selectedIndex.row(), 1)).toFloat();
    QString valorVenda = portugues.toString(valorVendaFloat, 'f', 2);

    // confirmação
    QMessageBox::StandardButton resposta = QMessageBox::question(
        nullptr,
        "Confirmação",
        "Tem certeza que deseja excluir a venda:\n\n"
        "ID: " + idVenda + "\n"
                        "Valor total: " + valorVenda,
        QMessageBox::Yes | QMessageBox::No
        );

    if (resposta != QMessageBox::Yes){
        return;
    }
    // Cancelamento da NF

    if(vendaServ.vendaPossuiNota(idVenda.toLongLong()) && cancelarNf == true){
        auto respostaNf = QMessageBox::question(
            nullptr,
            "Confirmação",
            "Deseja cancelar a Nota Fiscal referente a essa venda?",
            QMessageBox::Yes | QMessageBox::No
            );

        cancelarNf = (respostaNf == QMessageBox::Yes);
    }

    auto result = vendaServ.deletarVendaRegraNegocio(idVenda.toLongLong(), cancelarNf);

    if(!result.ok){
        QMessageBox::warning(this, "Erro", result.msg);
        return;
    }

    emit vendaDeletada();
    atualizarTabelas();

}

void Vendas::on_Btn_DeletarVenda_clicked()
{
    if (modoOrcamentos()) {
        deletarOrcamento();
        return;
    }
    deletarVenda(true);

}

void Vendas::on_DateEdt_De_dateChanged(const QDate &date)
{
    // precisa adicionar um dia para ele contar o dia todo
     ate = ui->DateEdt_Ate->date().addDays(1).toString("yyyy-MM-dd");
     de = date.toString("yyyy-MM-dd");
    selecionarPersonalizado();
    qDebug() << de;
    qDebug() << ate;
    filtrarData(de, ate);
}

void Vendas::on_DateEdt_Ate_dateChanged(const QDate &date)
{
     de = ui->DateEdt_De->date().toString("yyyy-MM-dd");
    // precisa adicionar um dia para ele contar o dia todo
     ate = date.addDays(1).toString("yyyy-MM-dd");
    selecionarPersonalizado();
    qDebug() << de;
    qDebug() << ate;
    filtrarData(de, ate);
}

void Vendas::selecionarPersonalizado()
{
    // usuario alterou as datas manualmente
    QSignalBlocker bloqueio(ui->CBox_Periodo);
    ui->CBox_Periodo->setCurrentIndex(Personalizado);
}

void Vendas::on_CBox_Periodo_currentIndexChanged(int index)
{
    QDate hoje = QDate::currentDate();
    QDate dataDe, dataAte = hoje;

    switch (index) {
    case TodoPeriodo: {
        QPair<QDate, QDate> dateRange = getMinMaxDataModo();
        dataDe = dateRange.first;
        dataAte = dateRange.second;
        break;
    }
    case Hoje:
        dataDe = hoje;
        break;
    case Ontem:
        dataDe = hoje.addDays(-1);
        dataAte = hoje.addDays(-1);
        break;
    case Ultimos7Dias:
        dataDe = hoje.addDays(-6);
        break;
    case Ultimos30Dias:
        dataDe = hoje.addDays(-29);
        break;
    case EsteMes:
        dataDe = QDate(hoje.year(), hoje.month(), 1);
        break;
    case MesPassado:
        dataDe = QDate(hoje.year(), hoje.month(), 1).addMonths(-1);
        dataAte = QDate(hoje.year(), hoje.month(), 1).addDays(-1);
        break;
    case EsteAno:
        dataDe = QDate(hoje.year(), 1, 1);
        break;
    case UltimoAno:
        dataDe = hoje.addYears(-1);
        break;
    default:
        // personalizado: mantem as datas escolhidas
        return;
    }

    {
        // evita filtrar duas vezes e voltar o combo pra personalizado
        QSignalBlocker bloqueioDe(ui->DateEdt_De);
        QSignalBlocker bloqueioAte(ui->DateEdt_Ate);
        ui->DateEdt_De->setDate(dataDe);
        ui->DateEdt_Ate->setDate(dataAte);
    }

    de = dataDe.toString("yyyy-MM-dd");
    // precisa adicionar um dia para ele contar o dia todo
    ate = dataAte.addDays(1).toString("yyyy-MM-dd");
    filtrarData(de, ate);
}

void Vendas::filtrarData(QString de1, QString ate1){
    LabelLucro(de1, ate1);

    if (modoOrcamentos()) {
        atualizarRascunhoView(); // no modo orcamento remove a linha do rascunho
        orcServ.listar(modeloVendas2, de1, ate1, IDCLIENTE);
        configurarCabecalhos();
        selecionarPrimeiraLinha();
        return;
    }

    VendasUtil::VendasFormaPagamento formaPag = VendasUtil::VendasFormaPagamento::Nenhuma;
    if(ui->cb_BuscaVendasPrazo->isChecked()){
        formaPag = VendasUtil::VendasFormaPagamento::Prazo;
    }
    vendaServ.listarVendasDeAteFormaPag(modeloVendas2, de1, ate1, formaPag, IDCLIENTE);
    atualizarRascunhoView();
    selecionarPrimeiraLinha();

}

void Vendas::devolverProdutoVenda(QString id_venda, QString id_prod_vend)
{
    // devolver produto vendido, retornando valor e recalculando valores da venda
    bool produtoUnico = prodVendaServ.temApenasUmProduto(id_venda.toLongLong());
    qDebug() << "produtoUnico: " + QString::number(produtoUnico);

    if (produtoUnico){
        deletarVenda(false);
    }
    else{
        auto result = vendaServ.devolverProdutoRegraNegocio(id_prod_vend.toLongLong(), id_venda.toLongLong());
        if(!result.ok){
            QMessageBox::warning(this, "Erro", result.msg);
        }
    }
}

void Vendas::AtualizarTabelasSinal(){
    qDebug() << "Teste Atualizar Tabelas deletar, add valor emitido";
    filtrarData(de,ate);
}

void Vendas::actionAbrirPagamentosVenda(QString id_venda){
    EntradasVendasPrazo *pagamentosVenda = new EntradasVendasPrazo(this, id_venda);
    pagamentosVenda->setWindowModality(Qt::ApplicationModal);
    connect(pagamentosVenda, &EntradasVendasPrazo::entradaConcluida,
            this, &Vendas::AtualizarTabelasSinal);
    connect(pagamentosVenda, &EntradasVendasPrazo::entradaConcluida,
            this, &Vendas::pagamentosConcluidos);
    pagamentosVenda->show();
}

void Vendas::on_Tview_Vendas2_customContextMenuRequested(const QPoint &pos)
{
    if(!ui->Tview_Vendas2->currentIndex().isValid())
        return;

    if (modoOrcamentos()) {
        qlonglong idOrc = idSelecionado();
        QMenu menuOrc(this);
        QAction *actAbrir = menuOrc.addAction("Abrir / Transformar em venda");
        QAction *actImprimir = menuOrc.addAction("Imprimir Orçamento");
        QAction *actWhatsapp = menuOrc.addAction("Copiar texto para WhatsApp");
        menuOrc.addSeparator();
        QAction *actDeletar = menuOrc.addAction("Deletar Orçamento");
        QAction *escolhida = menuOrc.exec(ui->Tview_Vendas2->viewport()->mapToGlobal(pos));
        if (escolhida == actAbrir)          abrirOrcamento(idOrc);
        else if (escolhida == actImprimir)  imprimirOrcamento(idOrc);
        else if (escolhida == actWhatsapp)  copiarOrcamentoWhatsapp(idOrc);
        else if (escolhida == actDeletar)   deletarOrcamento();
        return;
    }

    if (modeloView->ehRascunho(ui->Tview_Vendas2->currentIndex().row())) {
        QMenu menuRasc(this);
        QAction *actContinuar = menuRasc.addAction("Continuar venda (restaurar rascunho)");
        QAction *actDescartar = menuRasc.addAction("Descartar rascunho");
        QAction *escolhida = menuRasc.exec(ui->Tview_Vendas2->viewport()->mapToGlobal(pos));
        if (escolhida == actContinuar)       restaurarRascunho();
        else if (escolhida == actDescartar)  descartarRascunho();
        return;
    }

    QModelIndexList selectedRows = ui->Tview_Vendas2->selectionModel()->selectedRows();
    QString cellValue, formaPag;
    if (!selectedRows.isEmpty()) {
        // Pega o primeiro índice selecionado (caso múltiplas linhas possam ser selecionadas)
        QModelIndex selectedIndex = selectedRows.first();

        // Obtém o índice da célula na coluna 0 da linha selecionada
        QModelIndex columnIndex = ui->Tview_Vendas2->model()->index(selectedIndex.row(), 0);
        QModelIndex columnIndex2 = ui->Tview_Vendas2->model()->index(selectedIndex.row(), 2);

        // Obtém o valor da célula como uma QString
        cellValue = ui->Tview_Vendas2->model()->data(columnIndex).toString();
        formaPag = ui->Tview_Vendas2->model()->data(columnIndex2).toString();

    } else {
        QMessageBox::warning(this, "Aviso", "Nenhuma linha selecionada.");
    }

    QMenu menu(this);

    actionMenuDeletarVenda = new QAction();
    actionMenuDeletarVenda->setText("Deletar Venda");
    connect(actionMenuDeletarVenda,SIGNAL(triggered(bool)),this,SLOT(on_Btn_DeletarVenda_clicked()));

    actionImprimirRecibo = new QAction();
    actionImprimirRecibo->setText("Imprimir Recibo da Venda");
    //actionImprimirRecibo->setIcon(janelaPrincipal->iconImpressora);
    QObject::connect(actionImprimirRecibo, &QAction::triggered, [&]() {
        imprimirReciboVenda(cellValue.toLongLong());
    });

    actionAbrirPagamentos = new QAction;
    actionAbrirPagamentos->setText("Abrir Pagamentos");
    QObject::connect(actionAbrirPagamentos, &QAction::triggered, [&]() {
        actionAbrirPagamentosVenda(cellValue);
    });
    if(formaPag == "Prazo"){
        actionAbrirPagamentos->setEnabled(true);
    }else{
        actionAbrirPagamentos->setEnabled(false);
    }
    actionMenuAbrirDanfe = new QAction;
    actionMenuAbrirDanfe->setText("Abrir DANFE");
    connect(actionMenuAbrirDanfe, &QAction::triggered, [&]() {
        abrirDanfeXml(cellValue);
    });

    menu.addAction(actionMenuDeletarVenda);

    QAction *actionRefazerVenda = menu.addAction("Refazer venda em nova janela do PDV");
    connect(actionRefazerVenda, &QAction::triggered, this, [this, cellValue]() {
        refazerVenda(cellValue.toLongLong());
    });
    menu.addSeparator();
    menu.addAction(actionImprimirRecibo);
    menu.addAction(actionAbrirPagamentos);
    menu.addAction(actionMenuAbrirDanfe);

    menu.exec(ui->Tview_Vendas2->viewport()->mapToGlobal(pos));
}

bool Vendas::imprimirReciboVenda(qlonglong idvenda){
    Recibo_service reciboServ;
    reciboServ.imprimirReciboVenda(idvenda);
    return true;
}
void Vendas::imprimirReciboVendaSelec(QString id){
    imprimirReciboVenda(id.toLongLong());
}

void Vendas::on_cb_BuscaVendasPrazo_stateChanged(int arg1)

{
    filtrarData(de, ate);
}

void Vendas::on_Btn_AbrirPag_clicked()
{
    actionAbrirPagamentosVenda(idVendaSelec);
}

void Vendas::on_Btn_RefazerVenda_clicked()
{
    refazerVenda(idSelecionado());
}

void Vendas::on_Tview_ProdutosVendidos_customContextMenuRequested(const QPoint &pos)
{
    // orcamento/rascunho nao tem devolucao; para alterar abre-se na tela de venda
    if (modoOrcamentos() || idVendaSelec.isEmpty())
        return;

    QModelIndexList selectedRows = ui->Tview_ProdutosVendidos->selectionModel()->selectedRows();

    if (selectedRows.isEmpty()) {
        QMessageBox::warning(this, "Aviso", "Nenhuma linha selecionada.");
        return;
    }

    QMenu menu(this);
    actionMenuDevolverProd = new QAction("Devolver Produto(s)", this);

    QObject::connect(actionMenuDevolverProd, &QAction::triggered, [=]() {

        QMessageBox::StandardButton resposta = QMessageBox::question(
            this,
            "Confirmação",
            QString("Tem certeza que deseja devolver %1 produto(s) selecionado(s)?")
                .arg(selectedRows.size()),
            QMessageBox::Yes | QMessageBox::No
            );

        if (resposta == QMessageBox::Yes) {

            QList<ProdutoVendidoDTO> listaProdsVendidos;
            QList<QString> listaIdProdsVendidos;

            for (const QModelIndex &index : selectedRows) {

                QModelIndex idRegistroVendaIndex = ui->Tview_ProdutosVendidos->model()->index(index.row(), 0);
                qlonglong idRegistroVenda = ui->Tview_ProdutosVendidos->model()->data(idRegistroVendaIndex).toLongLong();

                ProdutoVendidoDTO prodVend = prodVendaServ.getProdutoVendido(idRegistroVenda);
                listaProdsVendidos.append(prodVend);
                listaIdProdsVendidos.append(QString::number(idRegistroVenda));
            }

            bool temNota = false;
            temNota = notaServ.temNotaNormal(idVendaSelec.toLongLong());
            qDebug() << "tem nota?: " << temNota;
            qDebug() << "Qtd produtos devolução:" << listaProdsVendidos.size();
            qDebug() << "preco vendido ultimo produto vendido selec" << listaProdsVendidos.last().precoVendido;


            if (temNota) {
                auto result = fiscalServ.enviarNfeDevolucaoPadrao(idVendaSelec.toLongLong(),
                                                                  listaProdsVendidos);
                QMessageBox::information(this, "Aviso", result.msg);
                if(!result.ok){
                    qDebug() << result.msg;
                    return;
                }
            }

            // devolução normal do produto
            for (int i = 0; i < listaProdsVendidos.size(); i++) {

                devolverProdutoVenda(idVendaSelec, listaIdProdsVendidos[i]);
            }

            atualizarTabelas();
        }
    });

    menu.addAction(actionMenuDevolverProd);
    menu.exec(ui->Tview_ProdutosVendidos->viewport()->mapToGlobal(pos));
}

void Vendas::mostrarVendasCliente(qlonglong idCliente) {
    if (idCliente == 0) {
        qDebug() << "ID do cliente inválido.";
        return;
    }

    ClienteDTO cliente = cliServ.getClienteByID(idCliente);
    QString nomeCliente = cliente.nome;

    vendaServ.listarVendasCliente(modeloVendas2, idCliente);
    atualizarRascunhoView();

    ui->Btn_InserirVenda->setDisabled(true);
    ui->Btn_InserirVenda->setVisible(false);
    ui->Lbl_ClienteHeader->setText(nomeCliente);

    // filtrarData(de,ate);
}

void Vendas::abrirDanfeXml(QString id_Venda){
    QSharedPointer<DanfeUtil> danfe(new DanfeUtil(this));
    if(danfe->abrirDanfe(id_Venda.toLongLong())){
        qDebug() << "abrindo danfe IDVenda:" << id_Venda;
    }else{
        QMessageBox::warning(this, "Aviso", "Não foi possivel gerar DANFE com essa venda");

    }
}

void Vendas::on_cb_BuscaVendasPrazo_checkStateChanged(const Qt::CheckState &arg1)
{

}

