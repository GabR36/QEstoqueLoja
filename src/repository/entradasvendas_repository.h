#ifndef ENTRADASVENDAS_REPOSITORY_H
#define ENTRADASVENDAS_REPOSITORY_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQueryModel>
#include "../dto/EntradaVenda_dto.h"
#include <QList>


class EntradasVendas_repository : public QObject
{
    Q_OBJECT
public:
    explicit EntradasVendas_repository(QObject *parent = nullptr);
    QDateTime getDataUltimoPagamentoFromCliente(qlonglong idcliente);
    double getValorUltimoPagamentoFromCliente(qlonglong idcliente);
    double getValorTotalEntradasFromClientes(qlonglong idcliente);
    QList<EntradaVendaDTO> getEntradasFromVenda(qlonglong idvenda);
    bool deletarPorIdVenda(qlonglong idvenda);
    void listarEntradasVenda(QSqlQueryModel *model, qlonglong idvenda);
    bool deletarEntradaPorId(qlonglong id);
    // devolve o id gerado ou -1. idPagamentoCliente <= 0 grava vazio
    qlonglong inserir(const EntradaVendaDTO &entrada);
    // id do pagamento do cliente de que a entrada faz parte, ou -1
    qlonglong getIdPagamentoCliente(qlonglong idEntrada);
private:
    QSqlDatabase db;

signals:
};

#endif // ENTRADASVENDAS_REPOSITORY_H
