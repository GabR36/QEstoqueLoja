#ifndef ENTRADASVENDAS_SERVICE_H
#define ENTRADASVENDAS_SERVICE_H

#include <QObject>
#include "../repository/entradasvendas_repository.h"
#include <QLocale>
#include <QSqlQueryModel>
#include "../dto/EntradaVenda_dto.h"
#include <QList>

enum class EntradasVendasErro {
    Nenhum,
    CampoVazio,
    Banco,
    InsercaoInvalida,
    DeleteFalhou,
    QuebraDeRegra
};

class EntradasVendas_service : public QObject
{
    Q_OBJECT
public:
    struct Resultado {
        bool ok;
        EntradasVendasErro erro = EntradasVendasErro::Nenhum;
        QString msg;
    };
    explicit EntradasVendas_service(QObject *parent = nullptr);
    double getValorUltimoPagamentoFromCliente(qlonglong idcliente);
    double getValorTotalEntradasFromClientes(qlonglong idcliente);
    QDateTime getDataUltimoPagamentoFromCliente(qlonglong idcliente);
    QList<EntradaVendaDTO> getEntradasFromVenda(qlonglong idvenda);
    EntradasVendas_service::Resultado deletarPorIdVenda(qlonglong idvenda);
    void listarEntradasVenda(QSqlQueryModel *model, qlonglong idvenda);
    EntradasVendas_service::Resultado deletarEntradaPorId(qlonglong id);
    // grava o pagamento de uma venda; devolve o id ou -1
    qlonglong inserir(const EntradaVendaDTO &entrada);
    qlonglong getIdPagamentoCliente(qlonglong idEntrada);
private:
    EntradasVendas_repository entradaRepo;
    QLocale locale;

signals:
};

#endif // ENTRADASVENDAS_SERVICE_H
