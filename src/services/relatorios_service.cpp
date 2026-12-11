#include "relatorios_service.h"
#include <algorithm>
#include <utility>

Relatorios_service::Relatorios_service(QObject *parent)
    : QObject{parent}
{}

QMap<QString, int> Relatorios_service::buscarQuantVendasPeriodo(const QDate &inicio, const QDate &fim, Agrupamento agrup)
{
    return relatoriosRepo.buscarQuantVendasPeriodo(inicio, fim, agrup);
}

QMap<QString, QPair<double,double>> Relatorios_service::buscarValorVendasPeriodo(const QDate &inicio, const QDate &fim, Agrupamento agrup)
{
    return relatoriosRepo.buscarValorVendasPeriodo(inicio, fim, agrup);
}

QMap<QString, int> Relatorios_service::buscarTopProdutosVendidosPeriodo(const QDate &inicio, const QDate &fim)
{
    return relatoriosRepo.buscarTopProdutosVendidosPeriodo(inicio, fim);
}

QMap<QString, QMap<QString,int>> Relatorios_service::buscarFormasPagamentoPeriodo(const QDate &inicio, const QDate &fim, Agrupamento agrup)
{
    return relatoriosRepo.buscarFormasPagamentoPeriodo(inicio, fim, agrup);
}

QMap<QString, float> Relatorios_service::buscarValoresNfPeriodo(const QDate &inicio, const QDate &fim, Agrupamento agrup, int tpAmb)
{
    return relatoriosRepo.buscarValoresNfPeriodo(inicio, fim, agrup, tpAmb);
}

QMap<QString, float> Relatorios_service::produtosMaisLucrativosPeriodo(const QDate &inicio, const QDate &fim)
{
    return relatoriosRepo.produtosMaisLucrativosPeriodo(inicio, fim);
}

QMap<QString, double> Relatorios_service::buscarLucroPeriodo(const QDate &inicio, const QDate &fim, Agrupamento agrup)
{
    return financeiroServ.getLucroEstimadoPeriodo(inicio, fim, agrup);
}

bool Relatorios_service::existeProdutoVendido()
{
    return relatoriosRepo.existeProdutoVendido();
}

QList<QStringList> Relatorios_service::buscarTodosProdutosParaCsv()
{
    return relatoriosRepo.buscarTodosProdutosParaCsv();
}

QList<QStringList> Relatorios_service::buscarInventario(const QDate &inicio, const QDate &fim, bool somenteNf)
{
    return relatoriosRepo.buscarInventario(inicio, fim, somenteNf);
}

QList<QStringList> Relatorios_service::buscarClientesInadimplentes()
{
    return relatoriosRepo.buscarClientesInadimplentes();
}

QList<CategoriaVendasDTO> Relatorios_service::buscarCategoriasPeriodo(const QDate &inicio,
                                                                     const QDate &fim,
                                                                     OrdemCategoria ordem)
{
    QList<CategoriaVendasDTO> lista = relatoriosRepo.buscarCategoriasPeriodo(inicio, fim);

    // criterio principal; empate desempata pelo outro valor e depois pelo nome
    auto chave = [ordem](const CategoriaVendasDTO &c) {
        const bool porLucro = ordem == OrdemCategoria::MaisLucrativas
                              || ordem == OrdemCategoria::MenosLucrativas;
        return porLucro ? std::make_pair(c.lucro, c.quantidade)
                        : std::make_pair(c.quantidade, c.valor);
    };
    const bool decrescente = ordem == OrdemCategoria::MaisVendidas
                             || ordem == OrdemCategoria::MaisLucrativas;

    std::stable_sort(lista.begin(), lista.end(),
                     [&](const CategoriaVendasDTO &a, const CategoriaVendasDTO &b) {
        const auto ka = chave(a), kb = chave(b);
        if (ka != kb) return decrescente ? ka > kb : ka < kb;
        return a.nome < b.nome;
    });
    return lista;
}
