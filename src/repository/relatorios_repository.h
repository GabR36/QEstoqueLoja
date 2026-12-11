#ifndef RELATORIOS_REPOSITORY_H
#define RELATORIOS_REPOSITORY_H

#include <QObject>
#include <QSqlDatabase>
#include <QMap>
#include <QPair>
#include <QStringList>
#include <QDate>

enum class Agrupamento { Dia, Mes, Ano };

// totais de vendas de uma categoria no periodo
struct CategoriaVendasDTO {
    QString nome;
    double quantidade = 0; // unidades vendidas
    double valor = 0;      // R$ vendido (quantidade * preco_vendido)
    double lucro = 0;      // R$ de lucro (mesmo rateio de produtosMaisLucrativosPeriodo)
};

class Relatorios_repository : public QObject
{
    Q_OBJECT
public:
    explicit Relatorios_repository(QObject *parent = nullptr);

    QMap<QString, int>               buscarQuantVendasPeriodo(const QDate &inicio, const QDate &fim, Agrupamento agrup);
    QMap<QString, QPair<double,double>> buscarValorVendasPeriodo(const QDate &inicio, const QDate &fim, Agrupamento agrup);
    QMap<QString, int>               buscarTopProdutosVendidosPeriodo(const QDate &inicio, const QDate &fim);
    QMap<QString, QMap<QString,int>> buscarFormasPagamentoPeriodo(const QDate &inicio, const QDate &fim, Agrupamento agrup);
    QMap<QString, float>             buscarValoresNfPeriodo(const QDate &inicio, const QDate &fim, Agrupamento agrup, int tpAmb);
    QMap<QString, float>             produtosMaisLucrativosPeriodo(const QDate &inicio, const QDate &fim);
    QMap<QString, double>            buscarLucroPeriodo(const QDate &inicio, const QDate &fim, Agrupamento agrup);
    double                           buscarLucroVenda(qlonglong idVenda);
    bool                             existeProdutoVendido();
    QList<QStringList>               buscarTodosProdutosParaCsv();
    QList<QStringList>               buscarInventario(const QDate &inicio, const QDate &fim, bool somenteNf);
    QList<QStringList>               buscarClientesInadimplentes();
    QList<CategoriaVendasDTO>        buscarCategoriasPeriodo(const QDate &inicio, const QDate &fim);

private:
    QSqlDatabase db;
    static QString strftimeFormato(Agrupamento agrup);

    QString dateFormatSql(Agrupamento agrup);
    QString dateFormatSql(Agrupamento agrup, const QString &campo);
signals:
};

#endif // RELATORIOS_REPOSITORY_H
