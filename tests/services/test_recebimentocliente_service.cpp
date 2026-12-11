#include <QtTest>
#include "test_recebimentocliente_service.h"
#include "services/recebimentocliente_service.h"
#include "infra/databaseconnection_service.h"
#include <QSqlQuery>
#include <QSqlError>

namespace {

#define COMPARAR_DINHEIRO(atual, esperado) \
    QVERIFY2(qAbs((atual) - (esperado)) < 0.001, \
             qPrintable(QString("atual=%1 esperado=%2").arg(atual, 0, 'f', 4).arg(esperado, 0, 'f', 4)))

qlonglong lastId(QSqlQuery &q)
{
    if (DatabaseConnection_service::isPostgres())
        return q.next() ? q.value(0).toLongLong() : -1;
    return q.lastInsertId().toLongLong();
}

QString ret() { return DatabaseConnection_service::isPostgres() ? " RETURNING id" : ""; }

qlonglong vendaPrazo(QSqlDatabase &db, qlonglong idCliente, const QString &dataHora, double valorFinal)
{
    DatabaseConnection_service::open();
    QSqlQuery q(db);
    q.prepare("INSERT INTO vendas2 (cliente, total, data_hora, forma_pagamento, valor_recebido, "
              "troco, taxa, valor_final, desconto, id_cliente, esta_pago) "
              "VALUES ('Fiado', :t, :dh, 'Prazo', 0, 0, 0, :vf, 0, :c, :pago)" + ret());
    q.bindValue(":t", valorFinal);
    q.bindValue(":dh", dataHora);
    q.bindValue(":vf", valorFinal);
    q.bindValue(":c", idCliente);
    q.bindValue(":pago", false);
    if (!q.exec()) {
        qWarning() << "vendaPrazo:" << q.lastError().text();
        return -1;
    }
    return lastId(q);
}

void entradaAvulsa(QSqlDatabase &db, qlonglong idVenda, const QString &dataHora, double total)
{
    QSqlQuery q(db);
    q.prepare("INSERT INTO entradas_vendas (id_venda, total, data_hora, forma_pagamento, "
              "valor_recebido, troco, taxa, valor_final, desconto) "
              "VALUES (:v, :t, :dh, 'Dinheiro', :t2, 0, 0, :t3, 0)");
    q.bindValue(":v", idVenda);
    q.bindValue(":t", total);
    q.bindValue(":dh", dataHora);
    q.bindValue(":t2", total);
    q.bindValue(":t3", total);
    if (!q.exec())
        qWarning() << "entradaAvulsa:" << q.lastError().text();
}

bool estaPago(QSqlDatabase &db, qlonglong idVenda)
{
    QSqlQuery q(db);
    q.prepare("SELECT esta_pago FROM vendas2 WHERE id = :id");
    q.bindValue(":id", idVenda);
    q.exec();
    q.next();
    return q.value(0).toBool();
}

int contar(QSqlDatabase &db, const QString &sql)
{
    QSqlQuery q(db);
    q.exec(sql);
    q.next();
    return q.value(0).toInt();
}

RecebimentoCliente_service::DadosPagamento dados(qlonglong idCliente, double valor,
                                                 const QString &forma = "Dinheiro", double taxa = 0,
                                                 const QString &data = "2026-05-01 10:00:00")
{
    RecebimentoCliente_service::DadosPagamento d;
    d.idCliente = idCliente;
    d.valor = valor;
    d.formaPagamento = forma;
    d.taxa = taxa;
    d.dataHora = data;
    return d;
}

} // namespace

void TestRecebimentoClienteService::init()
{
    db = DatabaseConnection_service::db();
    DatabaseConnection_service::open();
    QSqlQuery q(db);
    q.prepare("INSERT INTO clientes (nome, eh_pf) VALUES ('Cliente FIFO', :pf)" + ret());
    q.bindValue(":pf", true);
    QVERIFY2(q.exec(), qPrintable(q.lastError().text()));
    idCliente = lastId(q);
    QVERIFY(idCliente > 0);
}

void TestRecebimentoClienteService::cleanup()
{
    if (!DatabaseConnection_service::open())
        return;
    QSqlQuery q(db);
    q.exec("DELETE FROM entradas_vendas");
    q.exec("DELETE FROM pagamentos_cliente");
    q.exec("DELETE FROM vendas2");
    q.prepare("DELETE FROM clientes WHERE id = :id");
    q.bindValue(":id", idCliente);
    q.exec();
}

void TestRecebimentoClienteService::simular_distribui_da_mais_antiga()
{
    // inseridas fora de ordem: a ordem vale pela data
    const qlonglong v2 = vendaPrazo(db, idCliente, "2026-02-10 10:00:00", 50);
    const qlonglong v1 = vendaPrazo(db, idCliente, "2026-01-10 10:00:00", 30);
    const qlonglong v3 = vendaPrazo(db, idCliente, "2026-03-10 10:00:00", 20);

    RecebimentoCliente_service s;
    const auto d = s.simular(idCliente, 60);
    QCOMPARE(d.vendas.size(), 3);
    QCOMPARE(d.vendas[0].idVenda, v1);
    QCOMPARE(d.vendas[1].idVenda, v2);
    QCOMPARE(d.vendas[2].idVenda, v3);
    COMPARAR_DINHEIRO(d.vendas[0].valorAbatido, 30.0);
    COMPARAR_DINHEIRO(d.vendas[1].valorAbatido, 30.0);
    COMPARAR_DINHEIRO(d.vendas[1].saldoDepois, 20.0);
    COMPARAR_DINHEIRO(d.vendas[2].valorAbatido, 0.0);
    COMPARAR_DINHEIRO(d.totalDevido, 100.0);
    COMPARAR_DINHEIRO(d.excedente, 0.0);

    // simular nao grava nada
    QCOMPARE(contar(db, "SELECT COUNT(*) FROM entradas_vendas"), 0);
}

void TestRecebimentoClienteService::receber_quita_vendas_e_marca_pagas()
{
    const qlonglong v1 = vendaPrazo(db, idCliente, "2026-01-10 10:00:00", 30);
    const qlonglong v2 = vendaPrazo(db, idCliente, "2026-02-10 10:00:00", 50);

    RecebimentoCliente_service s;
    const auto r = s.receber(dados(idCliente, 40));
    QVERIFY2(r.ok, qPrintable(r.msg));
    QVERIFY(r.idPagamento > 0);

    QVERIFY(estaPago(db, v1));
    QVERIFY(!estaPago(db, v2));
    COMPARAR_DINHEIRO(s.totalDevido(idCliente), 40.0);
    QCOMPARE(contar(db, QString("SELECT COUNT(*) FROM entradas_vendas WHERE id_pagamento_cliente = %1")
                            .arg(r.idPagamento)), 2);

    const auto c = s.comprovante(r.idPagamento);
    COMPARAR_DINHEIRO(c.pagamento.valor, 40.0);
    QCOMPARE(c.abatimentos.size(), 2);
    COMPARAR_DINHEIRO(c.saldoCliente, 40.0);
}

void TestRecebimentoClienteService::receber_acima_da_divida_da_troco_em_dinheiro()
{
    const qlonglong v1 = vendaPrazo(db, idCliente, "2026-01-10 10:00:00", 30);
    RecebimentoCliente_service s;
    const auto r = s.receber(dados(idCliente, 50));
    QVERIFY2(r.ok, qPrintable(r.msg));
    COMPARAR_DINHEIRO(r.troco, 20.0);
    QVERIFY(estaPago(db, v1));
    COMPARAR_DINHEIRO(s.totalDevido(idCliente), 0.0);

    const auto c = s.comprovante(r.idPagamento);
    COMPARAR_DINHEIRO(c.pagamento.valor, 30.0);
    COMPARAR_DINHEIRO(c.pagamento.valorRecebido, 50.0);
    COMPARAR_DINHEIRO(c.pagamento.troco, 20.0);
}

void TestRecebimentoClienteService::receber_acima_da_divida_no_cartao_recusa()
{
    vendaPrazo(db, idCliente, "2026-01-10 10:00:00", 30);
    RecebimentoCliente_service s;
    const auto r = s.receber(dados(idCliente, 50, "Crédito", 5));
    QVERIFY(!r.ok);
    QCOMPARE(contar(db, "SELECT COUNT(*) FROM pagamentos_cliente"), 0);
    QCOMPARE(contar(db, "SELECT COUNT(*) FROM entradas_vendas"), 0);
}

void TestRecebimentoClienteService::receber_parcial_com_troco_do_recebido()
{
    const qlonglong v1 = vendaPrazo(db, idCliente, "2026-01-10 10:00:00", 30);
    const qlonglong v2 = vendaPrazo(db, idCliente, "2026-02-10 10:00:00", 50);
    RecebimentoCliente_service s;
    auto d = dados(idCliente, 40);      // paga 40 de 80
    d.valorRecebido = 50;               // entrega uma nota de 50
    const auto r = s.receber(d);
    QVERIFY2(r.ok, qPrintable(r.msg));
    COMPARAR_DINHEIRO(r.troco, 10.0);
    QVERIFY(estaPago(db, v1));
    QVERIFY(!estaPago(db, v2));
    COMPARAR_DINHEIRO(s.totalDevido(idCliente), 40.0);

    const auto c = s.comprovante(r.idPagamento);
    COMPARAR_DINHEIRO(c.pagamento.valor, 40.0);
    COMPARAR_DINHEIRO(c.pagamento.valorRecebido, 50.0);
    COMPARAR_DINHEIRO(c.pagamento.troco, 10.0);
}

void TestRecebimentoClienteService::receber_recebido_menor_que_valor_recusa()
{
    vendaPrazo(db, idCliente, "2026-01-10 10:00:00", 30);
    RecebimentoCliente_service s;
    auto d = dados(idCliente, 30);
    d.valorRecebido = 20;
    const auto r = s.receber(d);
    QVERIFY(!r.ok);
    QCOMPARE(contar(db, "SELECT COUNT(*) FROM pagamentos_cliente"), 0);
}

void TestRecebimentoClienteService::receber_cartao_taxa_nao_abate_divida()
{
    const qlonglong v1 = vendaPrazo(db, idCliente, "2026-01-10 10:00:00", 100);
    RecebimentoCliente_service s;
    const auto r = s.receber(dados(idCliente, 100, "Crédito", 5));
    QVERIFY2(r.ok, qPrintable(r.msg));
    COMPARAR_DINHEIRO(r.valorFinal, 105.0);
    QVERIFY(estaPago(db, v1));
    COMPARAR_DINHEIRO(s.totalDevido(idCliente), 0.0);

    QSqlQuery q(db);
    q.exec("SELECT total, valor_final, taxa FROM entradas_vendas");
    QVERIFY(q.next());
    COMPARAR_DINHEIRO(q.value(0).toDouble(), 100.0);
    COMPARAR_DINHEIRO(q.value(1).toDouble(), 105.0);
    COMPARAR_DINHEIRO(q.value(2).toDouble(), 5.0);
}

void TestRecebimentoClienteService::receber_considera_pagamento_parcial_existente()
{
    const qlonglong v1 = vendaPrazo(db, idCliente, "2026-01-10 10:00:00", 30);
    const qlonglong v2 = vendaPrazo(db, idCliente, "2026-02-10 10:00:00", 50);
    entradaAvulsa(db, v1, "2026-01-20 10:00:00", 25);   // falta 5 na v1

    RecebimentoCliente_service s;
    const auto r = s.receber(dados(idCliente, 15));
    QVERIFY2(r.ok, qPrintable(r.msg));
    QVERIFY(estaPago(db, v1));
    QVERIFY(!estaPago(db, v2));
    COMPARAR_DINHEIRO(s.totalDevido(idCliente), 40.0);
}

void TestRecebimentoClienteService::centavos_sem_erro_de_arredondamento()
{
    // 0,1 + 0,2 em double nao e 0,3
    const qlonglong v1 = vendaPrazo(db, idCliente, "2026-01-10 10:00:00", 0.1);
    const qlonglong v2 = vendaPrazo(db, idCliente, "2026-01-11 10:00:00", 0.2);
    RecebimentoCliente_service s;
    const auto r = s.receber(dados(idCliente, 0.3));
    QVERIFY2(r.ok, qPrintable(r.msg));
    QVERIFY(estaPago(db, v1));
    QVERIFY(estaPago(db, v2));
    COMPARAR_DINHEIRO(r.troco, 0.0);
    COMPARAR_DINHEIRO(s.totalDevido(idCliente), 0.0);
}

void TestRecebimentoClienteService::desfazer_pagamento_reabre_vendas()
{
    const qlonglong v1 = vendaPrazo(db, idCliente, "2026-01-10 10:00:00", 30);
    const qlonglong v2 = vendaPrazo(db, idCliente, "2026-02-10 10:00:00", 50);
    RecebimentoCliente_service s;
    const auto r = s.receber(dados(idCliente, 80));
    QVERIFY(r.ok);
    QVERIFY(estaPago(db, v1) && estaPago(db, v2));

    const auto u = s.desfazerPagamento(r.idPagamento);
    QVERIFY2(u.ok, qPrintable(u.msg));
    QVERIFY(!estaPago(db, v1));
    QVERIFY(!estaPago(db, v2));
    COMPARAR_DINHEIRO(s.totalDevido(idCliente), 80.0);
    QCOMPARE(contar(db, "SELECT COUNT(*) FROM pagamentos_cliente"), 0);
    QCOMPARE(contar(db, "SELECT COUNT(*) FROM entradas_vendas"), 0);
}

void TestRecebimentoClienteService::apagar_parte_mantem_resto_do_pagamento()
{
    const qlonglong v1 = vendaPrazo(db, idCliente, "2026-01-10 10:00:00", 30);
    const qlonglong v2 = vendaPrazo(db, idCliente, "2026-02-10 10:00:00", 50);
    RecebimentoCliente_service s;
    const auto r = s.receber(dados(idCliente, 80));
    QVERIFY(r.ok);

    QSqlQuery q(db);
    q.prepare("SELECT id FROM entradas_vendas WHERE id_venda = :v");
    q.bindValue(":v", v1);
    QVERIFY(q.exec() && q.next());
    const qlonglong idEntradaV1 = q.value(0).toLongLong();

    QVERIFY(s.apagarEntrada(idEntradaV1).ok);
    QVERIFY(!estaPago(db, v1));
    QVERIFY(estaPago(db, v2));
    QCOMPARE(contar(db, "SELECT COUNT(*) FROM pagamentos_cliente"), 1);

    // ultima parte apagada: o pagamento some
    q.prepare("SELECT id FROM entradas_vendas WHERE id_venda = :v");
    q.bindValue(":v", v2);
    QVERIFY(q.exec() && q.next());
    QVERIFY(s.apagarEntrada(q.value(0).toLongLong()).ok);
    QCOMPARE(contar(db, "SELECT COUNT(*) FROM pagamentos_cliente"), 0);
}

void TestRecebimentoClienteService::total_devido_ignora_venda_paga_a_mais()
{
    // venda que ficou paga a mais (ex.: devolucao depois do pagamento) nao
    // reduz o que o cliente deve nas outras
    const qlonglong v1 = vendaPrazo(db, idCliente, "2026-01-10 10:00:00", 20);
    vendaPrazo(db, idCliente, "2026-02-10 10:00:00", 50);
    entradaAvulsa(db, v1, "2026-01-20 10:00:00", 30);

    RecebimentoCliente_service s;
    COMPARAR_DINHEIRO(s.totalDevido(idCliente), 50.0);
    QCOMPARE(s.vendasEmAberto(idCliente).size(), 1);
}

void TestRecebimentoClienteService::extrato_comeca_na_ultima_quitacao()
{
    const qlonglong v1 = vendaPrazo(db, idCliente, "2026-01-10 10:00:00", 30);
    entradaAvulsa(db, v1, "2026-01-20 10:00:00", 30);              // zerou
    vendaPrazo(db, idCliente, "2026-02-10 10:00:00", 50);
    vendaPrazo(db, idCliente, "2026-03-10 10:00:00", 20);

    RecebimentoCliente_service s;
    const auto r = s.receber(dados(idCliente, 10, "Pix", 0, "2026-03-15 10:00:00"));
    QVERIFY(r.ok);

    const auto ex = s.extrato(idCliente, RecebimentoCliente_service::InicioExtrato::UltimaQuitacao);
    COMPARAR_DINHEIRO(ex.saldoAnterior, 0.0);
    QCOMPARE(ex.movimentos.size(), 3);   // 2 compras + 1 pagamento
    COMPARAR_DINHEIRO(ex.movimentos.first().debito, 50.0);
    COMPARAR_DINHEIRO(ex.movimentos.last().credito, 10.0);
    COMPARAR_DINHEIRO(ex.saldoFinal, 60.0);
    COMPARAR_DINHEIRO(ex.totalDevido, 60.0);
    QCOMPARE(ex.emAberto.size(), 2);

    const auto tudo = s.extrato(idCliente, RecebimentoCliente_service::InicioExtrato::Tudo);
    QCOMPARE(tudo.movimentos.size(), 5);
}

void TestRecebimentoClienteService::extrato_periodo_tem_saldo_anterior()
{
    vendaPrazo(db, idCliente, "2026-01-10 10:00:00", 30);
    vendaPrazo(db, idCliente, "2026-02-10 10:00:00", 50);
    vendaPrazo(db, idCliente, "2026-03-10 10:00:00", 20);

    RecebimentoCliente_service s;
    const auto ex = s.extrato(idCliente, RecebimentoCliente_service::InicioExtrato::Periodo,
                              QDate(2026, 2, 1), QDate(2026, 2, 28));
    COMPARAR_DINHEIRO(ex.saldoAnterior, 30.0);
    QCOMPARE(ex.movimentos.size(), 1);
    COMPARAR_DINHEIRO(ex.saldoFinal, 80.0);
    COMPARAR_DINHEIRO(ex.totalDevido, 100.0);

    // html gera nos dois formatos
    ConfigDTO config;
    QVERIFY(RecebimentoCliente_service::htmlExtrato(ex, config, true).contains("Saldo anterior"));
    QVERIFY(RecebimentoCliente_service::htmlExtrato(ex, config, false).contains("Saldo anterior"));
}
