#include <QtTest>
#include "test_orcamento_service.h"
#include "repository/rascunhovenda_repository.h"
#include "infra/databaseconnection_service.h"
#include <QSqlQuery>
#include <QtMath>
#include <QLocale>

void TestOrcamentoService::init()
{
    db = DatabaseConnection_service::db();
    QVERIFY(DatabaseConnection_service::open());
    QSqlQuery query(db);
    QVERIFY(query.exec("DELETE FROM rascunho_venda WHERE tipo = 1"));
}

void TestOrcamentoService::cleanup()
{
    if (!DatabaseConnection_service::open())
        return;
    QSqlQuery query(db);
    query.exec("DELETE FROM rascunho_venda WHERE tipo = 1");
    db.close();
}

void TestOrcamentoService::salvar_com_valores_monetarios_ptbr()
{
    RascunhoVenda_repository repository;
    RascunhoVendaDTO orcamento;
    orcamento.tipo = 1;
    orcamento.idCliente = 1;
    orcamento.dataHora = "2026-12-21 12:00:00";
    orcamento.produtosJson = "[]";
    orcamento.formaPagamento = "Crédito";
    orcamento.desconto = "1,25";
    orcamento.taxa = "2,50";
    orcamento.recebido = "52,60";
    orcamento.total = 50.0;
    orcamento.atualizadoEm = "2026-12-21 12:00:00";

    const qlonglong id = repository.inserirOrcamento(orcamento);
    QVERIFY(id > 0);

    auto verificarValores = [this](qlonglong orcamentoId,
                                   double desconto, double taxa, double recebido) {
        QVERIFY(DatabaseConnection_service::open());
        QSqlQuery query(db);
        query.prepare("SELECT desconto, taxa, recebido FROM rascunho_venda WHERE id = :id");
        query.bindValue(":id", orcamentoId);
        QVERIFY(query.exec());
        QVERIFY(query.next());
        QVERIFY(qAbs(query.value("desconto").toDouble() - desconto) < 0.001);
        QVERIFY(qAbs(query.value("taxa").toDouble() - taxa) < 0.001);
        QVERIFY(qAbs(query.value("recebido").toDouble() - recebido) < 0.001);
    };
    verificarValores(id, 1.25, 2.50, 52.60);

    const RascunhoVendaDTO carregado = repository.carregarOrcamento(id);
    QCOMPARE(carregado.recebido, QLocale().toString(52.60, 'f', 2));

    orcamento.id = id;
    orcamento.desconto = "0,00";
    orcamento.taxa = "1,75";
    orcamento.recebido = "60,80";
    QVERIFY(repository.atualizarOrcamento(orcamento));
    verificarValores(id, 0.0, 1.75, 60.80);
    const RascunhoVendaDTO carregadoAtualizado = repository.carregarOrcamento(id);
    QCOMPARE(carregadoAtualizado.recebido, QLocale().toString(60.80, 'f', 2));
}
