#ifndef PAGAMENTOCLIENTE_DTO_H
#define PAGAMENTOCLIENTE_DTO_H

#include <QString>
#include <QDateTime>
#include <QList>

// Pagamento recebido do cliente e distribuido nas vendas a prazo em aberto
// (tabela pagamentos_cliente). Cada venda abatida ganha uma linha em
// entradas_vendas com id_pagamento_cliente apontando para ca.
struct PagamentoClienteDTO {
    qlonglong id            = -1;
    qlonglong idCliente     = -1;
    QString   dataHora;              // yyyy-MM-dd HH:mm:ss
    double    valor         = 0;     // abatido da divida (sem a taxa)
    QString   formaPagamento;
    double    taxa          = 0;     // % do cartao, nao abate a divida
    double    valorFinal    = 0;     // valor + taxa
    double    valorRecebido = 0;
    double    troco         = 0;
    QString   observacao;
};

// venda a prazo do cliente com o que ja foi pago nela
struct VendaPrazoDTO {
    qlonglong idVenda    = -1;
    QDateTime dataHora;
    double    valorFinal = 0;
    double    pago       = 0;   // soma de entradas_vendas.total
    double saldo() const { return valorFinal - pago; }
};

// quanto de um pagamento caiu em cada venda
struct AbatimentoDTO {
    qlonglong idVenda      = -1;
    QDateTime dataVenda;
    double    saldoAntes   = 0;
    double    valorAbatido = 0;
    double    saldoDepois  = 0;
    bool quitada() const { return saldoDepois < 0.005; }
};

// linha do extrato do cliente
struct MovimentoClienteDTO {
    QDateTime dataHora;
    QString   descricao;
    double    debito  = 0;   // venda a prazo
    double    credito = 0;   // pagamento
    double    saldo   = 0;   // saldo devedor depois deste movimento
};

#endif // PAGAMENTOCLIENTE_DTO_H
