#include "entradasvendasprazo.h"
#include "ui_entradasvendasprazo.h"
#include <QDebug>
#include <QDateTime>
#include <QMessageBox>
#include "pagamentoaprazo.h"
#include "delegatehora.h"
#include "services/recebimentocliente_service.h"

EntradasVendasPrazo::EntradasVendasPrazo(QWidget *parent, QString id_venda)
    : QDialog(parent)
    , ui(new Ui::EntradasVendasPrazo)
{
    ui->setupUi(this);
    idVenda = id_venda;
    ui->label->setText(idVenda);

    // validador
    QDoubleValidator *validador = new QDoubleValidator(0.0, 9999.99, 2);
    ui->ledit_AddValor->setValidator(validador);

    VendasDTO venda = vendasServ.getVenda(idVenda.toLongLong());
    valor_Venda   = venda.valorFinal;
    valorVenda    = portugues.toString(valor_Venda, 'f', 2);
    dataHoraVenda = portugues.toString(
        QDateTime::fromString(venda.dataHora, Qt::ISODate), "dd/MM/yyyy");
    clienteVenda  = venda.clienteNome;

    atualizarTabelaPag();
    ui->tview_Entradas->setModel(modeloEntradas);
    modeloEntradas->setHeaderData(0, Qt::Horizontal, tr("Total"));
    modeloEntradas->setHeaderData(1, Qt::Horizontal, tr("Data e Hora"));
    modeloEntradas->setHeaderData(2, Qt::Horizontal, tr("Forma de Pagamento"));
    modeloEntradas->setHeaderData(3, Qt::Horizontal, tr("Valor Final"));
    modeloEntradas->setHeaderData(4, Qt::Horizontal, tr("Troco"));
    modeloEntradas->setHeaderData(5, Qt::Horizontal, tr("Taxa"));
    modeloEntradas->setHeaderData(6, Qt::Horizontal, tr("Valor Recebido"));
    modeloEntradas->setHeaderData(7, Qt::Horizontal, tr("Desconto"));
    ui->tview_Entradas->setColumnWidth(0,100);
    ui->tview_Entradas->setColumnWidth(1,150);
    ui->tview_Entradas->setColumnWidth(2,160);
    ui->tview_Entradas->setColumnHidden(11, true);   // id_pagamento_cliente

    DelegateHora *delegateHora = new DelegateHora(this);
    ui->tview_Entradas->setItemDelegateForColumn(1, delegateHora);

    ui->label_2->setText("Valor Inicial da Venda: " + valorVenda);
    ui->label_3->setText("Data Inicial da Venda: "+ dataHoraVenda);
    ui->label_4->setText("Cliente: "+clienteVenda);
    QModelIndex firstIndex = modeloEntradas->index(0, 0);
    ui->tview_Entradas->selectionModel()->select(firstIndex, QItemSelectionModel::Select);
    // --icons
    QIcon deletar(":/QEstoqueLOja/amarok-cart-remove.svg");
    ui->btn_DeletarEntrada->setIcon(deletar);
}

EntradasVendasPrazo::~EntradasVendasPrazo()
{
    delete ui;
}

void EntradasVendasPrazo::atualizarTabelaPag(){
    // em centavos, para 0,01 de arredondamento nao deixar a venda em aberto
    QList<EntradaVendaDTO> entradas = entradaServ.getEntradasFromVenda(idVenda.toLongLong());
    qint64 devidoCentavos = RecebimentoCliente_service::centavos(valor_Venda);
    for (const auto &e : entradas)
        devidoCentavos -= RecebimentoCliente_service::centavos(e.total);
    const double valorDevido = devidoCentavos / 100.0;

    entradaServ.listarEntradasVenda(modeloEntradas, idVenda.toLongLong());
    ui->tview_Entradas->setColumnHidden(11, true);

    RecebimentoCliente_service().atualizarEstaPago(idVenda.toLongLong());

    ui->label_5->setText("Devendo: R$" + portugues.toString(valorDevido, 'f', 2));
    if (valorDevido > 0) {
        ui->label_5->setStyleSheet("color: red");
    } else {
        ui->label_5->setStyleSheet("color: green");
    }
    valorDevidoGlobal = valorDevido;

    if(valorDevido <= 0) {
        ui->btn_AddValor->setEnabled(false);
    } else {
        ui->btn_AddValor->setEnabled(true);
    }
}

void EntradasVendasPrazo::on_btn_AddValor_clicked()
{
    bool ok = false;
    double valorInserido = portugues.toDouble(ui->ledit_AddValor->text(), &ok);
    if (!ok)
        valorInserido = ui->ledit_AddValor->text().toDouble(&ok);
    const qint64 inserido = RecebimentoCliente_service::centavos(valorInserido);
    const qint64 devido = RecebimentoCliente_service::centavos(valorDevidoGlobal);
    if (!ok || inserido <= 0) {
        QMessageBox::warning(this, "Erro", "Informe um valor válido.");
        return;
    }
    if (inserido > devido) {
        QMessageBox::warning(this, "Erro",
            "O valor passa do que falta pagar nesta compra (R$ " + portugues.toString(valorDevidoGlobal, 'f', 2) +
            ").\nPara pagar várias compras de uma vez use \"Receber pagamento\" na tela de clientes.");
        return;
    }
    if (devido > 0) {

        pagamentoAPrazo *pgmntPrazo= new pagamentoAPrazo(idVenda, portugues.toString(valorInserido, 'f', 2), clienteVenda,
                                                          portugues.toString(QDateTime::currentDateTime(), "yyyy-MM-dd hh:mm:ss"));
        connect(pgmntPrazo, &pagamentoAPrazo::pagamentoPrazoConcluido, this,
                &EntradasVendasPrazo::entradaConcluida);

       connect(pgmntPrazo, &QObject::destroyed, this, &EntradasVendasPrazo::onPgmntFechado);

        pgmntPrazo->show();
    }
}

void EntradasVendasPrazo::onPgmntFechado(){
    qDebug() << "atualizarTAbelaPag?";
    atualizarTabelaPag();
    ui->ledit_AddValor->clear();
}

void EntradasVendasPrazo::on_btn_DeletarEntrada_clicked()
{
    if(ui->tview_Entradas->currentIndex().isValid()){
        // obter id selecionado
        QItemSelectionModel *selectionModel = ui->tview_Entradas->selectionModel();
        QModelIndex selectedIndex = selectionModel->selectedIndexes().first();
        QVariant idVariant = ui->tview_Entradas->model()->data(ui->tview_Entradas->model()->index(selectedIndex.row(), 8));
        QVariant valorVariant = ui->tview_Entradas->model()->data(ui->tview_Entradas->model()->index(selectedIndex.row(), 0));

        idEntradaSelec = idVariant.toString();
        QString valorEntradaSelec = valorVariant.toString();

        // Cria uma mensagem de confirmação
        QMessageBox::StandardButton resposta;
        resposta = QMessageBox::question(
            nullptr,
            "Confirmação",
            "Tem certeza que deseja excluir a entrada:\n\n"
            "id: " + idEntradaSelec + "\n"
            "Valor total: " + valorEntradaSelec,
            QMessageBox::Yes | QMessageBox::No
            );
        // Verifica a resposta do usuário
        if (resposta == QMessageBox::Yes) {
            RecebimentoCliente_service recebServ;
            const qlonglong idPag = entradaServ.getIdPagamentoCliente(idEntradaSelec.toLongLong());
            bool desfazerTudo = false;
            if (idPag > 0) {
                // entrada feita pelo "Receber pagamento" do cliente, que pode
                // ter abatido outras compras tambem
                QMessageBox caixa(QMessageBox::Question, "Pagamento agrupado",
                                  QString("Esta entrada faz parte do pagamento nº %1, que pode ter "
                                          "abatido outras compras do cliente.\n\n"
                                          "Desfazer o pagamento inteiro ou apagar só esta parte?").arg(idPag),
                                  QMessageBox::NoButton, this);
                QPushButton *btnTudo  = caixa.addButton("Desfazer pagamento inteiro", QMessageBox::AcceptRole);
                QPushButton *btnParte = caixa.addButton("Só esta parte", QMessageBox::ActionRole);
                caixa.addButton("Cancelar", QMessageBox::RejectRole);
                caixa.exec();
                if (caixa.clickedButton() == btnTudo)
                    desfazerTudo = true;
                else if (caixa.clickedButton() != btnParte)
                    return;
            }
            auto res = desfazerTudo ? recebServ.desfazerPagamento(idPag)
                                    : recebServ.apagarEntrada(idEntradaSelec.toLongLong());
            if (!res.ok)
                QMessageBox::warning(this, "Erro", res.msg);
            atualizarTabelaPag();
            emit entradaConcluida();
        } else {
            // O usuário escolheu não deletar o produto
            qDebug() << "A exclusão da entrada foi cancelada.";
        }
    } else {
        QMessageBox::warning(this,"Erro","Selecione uma entrada antes de tentar deletar!");
    }
}
