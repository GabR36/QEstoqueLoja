#ifndef RECEBIMENTOCLIENTE_REPOSITORY_H
#define RECEBIMENTOCLIENTE_REPOSITORY_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QList>
#include "../dto/PagamentoCliente_dto.h"
#include "../dto/EntradaVenda_dto.h"

// Pagamentos do cliente (pagamentos_cliente) e as consultas de vendas a prazo
// usadas no pagamento FIFO e no extrato.
class RecebimentoCliente_repository : public QObject
{
    Q_OBJECT
public:
    explicit RecebimentoCliente_repository(QObject *parent = nullptr);

    // vendas a prazo do cliente com o total ja pago (entradas_vendas.total),
    // da mais antiga para a mais nova
    QList<VendaPrazoDTO> listarVendasPrazo(qlonglong idCliente);
    // todas as entradas das vendas a prazo do cliente (para o extrato)
    QList<EntradaVendaDTO> listarEntradasCliente(qlonglong idCliente);
    VendaPrazoDTO getVendaPrazo(qlonglong idVenda);

    qlonglong inserirPagamento(const PagamentoClienteDTO &pag);
    PagamentoClienteDTO getPagamento(qlonglong id);   // id = -1 se nao existe
    QList<PagamentoClienteDTO> listarPagamentosCliente(qlonglong idCliente);
    QList<EntradaVendaDTO> getEntradasDoPagamento(qlonglong idPagamento);
    bool deletarEntradasDoPagamento(qlonglong idPagamento);
    bool deletarPagamento(qlonglong idPagamento);
    QString nomeCliente(qlonglong idCliente);

    // converte o data_hora lido do banco (texto ou timestamp)
    static QDateTime lerDataHora(const QVariant &valor);

private:
    QSqlDatabase db;
    static PagamentoClienteDTO lerPagamento(const QSqlQuery &q);
    static EntradaVendaDTO lerEntrada(const QSqlQuery &q);
};

#endif // RECEBIMENTOCLIENTE_REPOSITORY_H
