#include "pagamentoaprazo.h"
#include "vendas.h"
#include "services/entradasvendas_service.h"
#include "services/recebimentocliente_service.h"

pagamentoAPrazo::pagamentoAPrazo(QString id_venda, QString total, QString cliente, QString data, QWidget *parent)
    : pagamento(total, cliente, data, parent)
{
    idVenda = id_venda;
    //deixar a forma de pagamento a prazo inacessivel
    ui->CBox_FormaPagamento->removeItem(5);
    ui->Ledit_Desconto->setVisible(false);
    ui->label_9->setVisible(false);
    ui->CheckPorcentagem->setVisible(false);
    ui->Ledit_CpfCnpjCliente->setEnabled(false);
    ui->RadioBtn_EmitNfApenas->setVisible(false);
    ui->RadioBtn_EmitNfTodos->setVisible(false);
    ui->CBox_ModeloEmit->setVisible(false);

}

pagamentoAPrazo::~pagamentoAPrazo()
{

}

void pagamentoAPrazo::terminarPagamento()
{
    QDateTime dataIngles = portugues.toDateTime(dataGlobal, "yyyy-MM-dd hh:mm:ss");
    // inserir a venda

    QString troco = ui->Lbl_Troco->text();
    QString recebido = ui->Ledit_Recebido->text();
    QString forma_pagamento = ui->CBox_FormaPagamento->currentText();
    QString taxa = ui->Ledit_Taxa->text();
    QString valor_final = ui->Lbl_TotalTaxa->text();
    QString descontoInicial = ui->Ledit_Desconto->text();
    QString desconto;
    if (ui->CheckPorcentagem->isChecked()){
        desconto = portugues.toString((portugues.toFloat(descontoInicial)/100)*portugues.toFloat(totalGlobal));
    }
    else{
        desconto = descontoInicial;
    }

    // validar line edits

    // desconto
    bool conversionOkDesconto;
    // tentar converter para float e ser menor ou igual ao valor final
    qDebug() << "validar valor desconto";
    qDebug() << desconto;
    bool menorQueTotal = portugues.toFloat(desconto, &conversionOkDesconto) <= portugues.toFloat(totalGlobal);
    qDebug() << conversionOkDesconto;
    if (!menorQueTotal){
        conversionOkDesconto = false;
    }
    qDebug() << conversionOkDesconto;
    if (!conversionOkDesconto){
        // algo deu errado na conversao, desconto nao validado
        // inserir mensagem de erro e impedir insersao de venda
        QMessageBox::warning(this, "Erro", "Por favor, insira um desconto válido.");
        return;
    }

    // recebido
    qDebug() << "validar valor recebido";
    qDebug() << recebido;
    bool conversionOkRecebido;
    // testar se o recebido consegue ser convertido em float e se é maior ou igual ao valor final
    bool maiorQueTotal = portugues.toFloat(recebido, &conversionOkRecebido) >= portugues.toFloat(valor_final);
    qDebug() << conversionOkRecebido;
    if (!maiorQueTotal){
        // caso não seja maior ou igual que o total avalie como erro.
        conversionOkRecebido = false;
    }
    qDebug() << conversionOkRecebido;
    if (!conversionOkRecebido){
        // algo deu errado na conversao, recebido nao validado
        // inserir mensagem de erro e impedir insersao de venda
        QMessageBox::warning(this, "Erro", "Por favor, insira um valor recebido válido.");
        return;
    }

    // taxa
    qDebug() << "validar taxa";
    qDebug() << recebido;
    bool conversionOkTaxa;
    // testar se a taxa consegue ser converido em float
    portugues.toFloat(taxa, &conversionOkTaxa);
    qDebug() << conversionOkTaxa;
    if (!conversionOkTaxa){
        // algo deu errado na conversao, troco nao validado
        // inserir mensagem de erro e impedir insersao de venda
        QMessageBox::warning(this, "Erro", "Por favor, insira uma taxa válida.");
        return;
    }

    EntradaVendaDTO entrada;
    entrada.idVenda        = idVenda.toLongLong();
    // total = valor abatido da divida; a taxa so entra no valor_final
    entrada.total          = portugues.toDouble(totalGlobal);
    entrada.dataHora       = dataIngles.toString("yyyy-MM-dd hh:mm:ss");
    entrada.formaPagamento = forma_pagamento;
    entrada.valorRecebido  = portugues.toDouble(recebido);
    entrada.troco          = portugues.toDouble(troco);
    entrada.taxa           = portugues.toDouble(taxa);
    entrada.valorFinal     = portugues.toDouble(valor_final);
    entrada.desconto       = portugues.toDouble(desconto);

    EntradasVendas_service entradaServ;
    if (entradaServ.inserir(entrada) <= 0) {
        QMessageBox::warning(this, "Erro", "Não foi possível registrar o pagamento.");
        return;
    }
    RecebimentoCliente_service().atualizarEstaPago(entrada.idVenda);

    // inserir os produtos da venda

    if(ui->CheckImprimirCNF->isChecked()){
        Vendas::imprimirReciboVenda(idVenda.toLongLong());


    }

    emit pagamentoPrazoConcluido(); //sinal para atualizar tabelas

    // fechar as janelas
    this->close();

    this->deleteLater();
}
