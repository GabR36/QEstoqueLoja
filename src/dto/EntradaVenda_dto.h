#ifndef ENTRADAVENDA_DTO_H
#define ENTRADAVENDA_DTO_H
#include <QString>

struct EntradaVendaDTO {
    qlonglong id = -1;
    qlonglong idVenda;
    // pagamento do cliente (FIFO) de que esta entrada faz parte; -1 = pagamento
    // feito direto na venda
    qlonglong idPagamentoCliente = -1;
    double total;
    QString dataHora;
    QString formaPagamento;
    double valorRecebido;
    double troco;
    double taxa;
    double valorFinal;
    double desconto;
    QString adicionadoEm;
    QString atualizadoEm;
};

#endif // ENTRADAVENDA_DTO_H
