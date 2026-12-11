#include "recebimentocliente_repository.h"
#include "../infra/databaseconnection_service.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

RecebimentoCliente_repository::RecebimentoCliente_repository(QObject *parent)
    : QObject{parent}
{
    db = DatabaseConnection_service::db();
}

QDateTime RecebimentoCliente_repository::lerDataHora(const QVariant &valor)
{
    if (valor.metaType().id() == QMetaType::QDateTime)
        return valor.toDateTime();
    QString s = valor.toString().trimmed();
    if (s.isEmpty())
        return QDateTime();
    s.replace(' ', 'T');
    QDateTime dt = QDateTime::fromString(s, Qt::ISODateWithMs);
    if (!dt.isValid())
        dt = QDateTime::fromString(s, Qt::ISODate);
    return dt;
}

QList<VendaPrazoDTO> RecebimentoCliente_repository::listarVendasPrazo(qlonglong idCliente)
{
    QList<VendaPrazoDTO> lista;
    if (!DatabaseConnection_service::open()) {
        qDebug() << "Erro ao abrir banco (listarVendasPrazo)";
        return lista;
    }

    QSqlQuery query(db);
    query.prepare(
        "SELECT v.id, v.data_hora, v.valor_final, "
        "       COALESCE((SELECT SUM(ev.total) FROM entradas_vendas ev WHERE ev.id_venda = v.id), 0) AS pago "
        "FROM vendas2 v "
        "WHERE v.id_cliente = :id AND v.forma_pagamento = 'Prazo' "
        "ORDER BY v.data_hora, v.id");
    query.bindValue(":id", idCliente);
    if (!query.exec()) {
        qDebug() << "Erro listarVendasPrazo:" << query.lastError().text();
        return lista;
    }
    while (query.next()) {
        VendaPrazoDTO v;
        v.idVenda    = query.value("id").toLongLong();
        v.dataHora   = lerDataHora(query.value("data_hora"));
        v.valorFinal = query.value("valor_final").toDouble();
        v.pago       = query.value("pago").toDouble();
        lista.append(v);
    }
    return lista;
}

VendaPrazoDTO RecebimentoCliente_repository::getVendaPrazo(qlonglong idVenda)
{
    VendaPrazoDTO v;
    if (!DatabaseConnection_service::open())
        return v;
    QSqlQuery query(db);
    query.prepare(
        "SELECT v.id, v.data_hora, v.valor_final, "
        "       COALESCE((SELECT SUM(ev.total) FROM entradas_vendas ev WHERE ev.id_venda = v.id), 0) AS pago "
        "FROM vendas2 v WHERE v.id = :id");
    query.bindValue(":id", idVenda);
    if (query.exec() && query.next()) {
        v.idVenda    = query.value("id").toLongLong();
        v.dataHora   = lerDataHora(query.value("data_hora"));
        v.valorFinal = query.value("valor_final").toDouble();
        v.pago       = query.value("pago").toDouble();
    }
    return v;
}

EntradaVendaDTO RecebimentoCliente_repository::lerEntrada(const QSqlQuery &q)
{
    EntradaVendaDTO e;
    e.id                 = q.value("id").toLongLong();
    e.idVenda            = q.value("id_venda").toLongLong();
    e.idPagamentoCliente = q.value("id_pagamento_cliente").isNull()
                               ? -1 : q.value("id_pagamento_cliente").toLongLong();
    e.total              = q.value("total").toDouble();
    e.dataHora           = lerDataHora(q.value("data_hora")).toString("yyyy-MM-dd HH:mm:ss");
    e.formaPagamento     = q.value("forma_pagamento").toString();
    e.valorRecebido      = q.value("valor_recebido").toDouble();
    e.troco              = q.value("troco").toDouble();
    e.taxa               = q.value("taxa").toDouble();
    e.valorFinal         = q.value("valor_final").toDouble();
    e.desconto           = q.value("desconto").toDouble();
    return e;
}

QList<EntradaVendaDTO> RecebimentoCliente_repository::listarEntradasCliente(qlonglong idCliente)
{
    QList<EntradaVendaDTO> lista;
    if (!DatabaseConnection_service::open())
        return lista;
    QSqlQuery query(db);
    query.prepare(
        "SELECT ev.id, ev.id_venda, ev.id_pagamento_cliente, ev.total, ev.data_hora, "
        "       ev.forma_pagamento, ev.valor_recebido, ev.troco, ev.taxa, ev.valor_final, ev.desconto "
        "FROM entradas_vendas ev JOIN vendas2 v ON v.id = ev.id_venda "
        "WHERE v.id_cliente = :id AND v.forma_pagamento = 'Prazo' "
        "ORDER BY ev.data_hora, ev.id");
    query.bindValue(":id", idCliente);
    if (!query.exec()) {
        qDebug() << "Erro listarEntradasCliente:" << query.lastError().text();
        return lista;
    }
    while (query.next())
        lista.append(lerEntrada(query));
    return lista;
}

qlonglong RecebimentoCliente_repository::inserirPagamento(const PagamentoClienteDTO &p)
{
    if (!DatabaseConnection_service::open())
        return -1;

    const bool postgres = DatabaseConnection_service::isPostgres();
    QString sql = "INSERT INTO pagamentos_cliente (id_cliente, data_hora, valor, forma_pagamento, "
                  "taxa, valor_final, valor_recebido, troco, observacao) "
                  "VALUES (:idCliente, :dataHora, :valor, :forma, :taxa, :valorFinal, "
                  ":recebido, :troco, :obs)";
    if (postgres)
        sql += " RETURNING id";

    QSqlQuery query(db);
    query.prepare(sql);
    query.bindValue(":idCliente", p.idCliente);
    query.bindValue(":dataHora", p.dataHora);
    query.bindValue(":valor", p.valor);
    query.bindValue(":forma", p.formaPagamento);
    query.bindValue(":taxa", p.taxa);
    query.bindValue(":valorFinal", p.valorFinal);
    query.bindValue(":recebido", p.valorRecebido);
    query.bindValue(":troco", p.troco);
    query.bindValue(":obs", p.observacao);
    if (!query.exec()) {
        qDebug() << "Erro inserirPagamento:" << query.lastError().text();
        return -1;
    }
    QVariant id;
    if (postgres) {
        if (query.next())
            id = query.value(0);
    } else {
        id = query.lastInsertId();
    }
    return id.isValid() ? id.toLongLong() : -1;
}

PagamentoClienteDTO RecebimentoCliente_repository::lerPagamento(const QSqlQuery &q)
{
    PagamentoClienteDTO p;
    p.id             = q.value("id").toLongLong();
    p.idCliente      = q.value("id_cliente").toLongLong();
    p.dataHora       = lerDataHora(q.value("data_hora")).toString("yyyy-MM-dd HH:mm:ss");
    p.valor          = q.value("valor").toDouble();
    p.formaPagamento = q.value("forma_pagamento").toString();
    p.taxa           = q.value("taxa").toDouble();
    p.valorFinal     = q.value("valor_final").toDouble();
    p.valorRecebido  = q.value("valor_recebido").toDouble();
    p.troco          = q.value("troco").toDouble();
    p.observacao     = q.value("observacao").toString();
    return p;
}

PagamentoClienteDTO RecebimentoCliente_repository::getPagamento(qlonglong id)
{
    PagamentoClienteDTO p;
    if (!DatabaseConnection_service::open())
        return p;
    QSqlQuery query(db);
    query.prepare("SELECT * FROM pagamentos_cliente WHERE id = :id");
    query.bindValue(":id", id);
    if (query.exec() && query.next())
        p = lerPagamento(query);
    return p;
}

QList<PagamentoClienteDTO> RecebimentoCliente_repository::listarPagamentosCliente(qlonglong idCliente)
{
    QList<PagamentoClienteDTO> lista;
    if (!DatabaseConnection_service::open())
        return lista;
    QSqlQuery query(db);
    query.prepare("SELECT * FROM pagamentos_cliente WHERE id_cliente = :id ORDER BY data_hora, id");
    query.bindValue(":id", idCliente);
    if (query.exec())
        while (query.next())
            lista.append(lerPagamento(query));
    return lista;
}

QList<EntradaVendaDTO> RecebimentoCliente_repository::getEntradasDoPagamento(qlonglong idPagamento)
{
    QList<EntradaVendaDTO> lista;
    if (!DatabaseConnection_service::open())
        return lista;
    QSqlQuery query(db);
    query.prepare(
        "SELECT id, id_venda, id_pagamento_cliente, total, data_hora, forma_pagamento, "
        "       valor_recebido, troco, taxa, valor_final, desconto "
        "FROM entradas_vendas WHERE id_pagamento_cliente = :id ORDER BY id");
    query.bindValue(":id", idPagamento);
    if (query.exec())
        while (query.next())
            lista.append(lerEntrada(query));
    return lista;
}

bool RecebimentoCliente_repository::deletarEntradasDoPagamento(qlonglong idPagamento)
{
    if (!DatabaseConnection_service::open())
        return false;
    QSqlQuery query(db);
    query.prepare("DELETE FROM entradas_vendas WHERE id_pagamento_cliente = :id");
    query.bindValue(":id", idPagamento);
    if (!query.exec()) {
        qDebug() << "Erro deletarEntradasDoPagamento:" << query.lastError().text();
        return false;
    }
    return true;
}

bool RecebimentoCliente_repository::deletarPagamento(qlonglong idPagamento)
{
    if (!DatabaseConnection_service::open())
        return false;
    QSqlQuery query(db);
    query.prepare("DELETE FROM pagamentos_cliente WHERE id = :id");
    query.bindValue(":id", idPagamento);
    if (!query.exec()) {
        qDebug() << "Erro deletarPagamento:" << query.lastError().text();
        return false;
    }
    return true;
}

QString RecebimentoCliente_repository::nomeCliente(qlonglong idCliente)
{
    if (!DatabaseConnection_service::open())
        return QString();
    QSqlQuery query(db);
    query.prepare("SELECT nome FROM clientes WHERE id = :id");
    query.bindValue(":id", idCliente);
    if (query.exec() && query.next())
        return query.value(0).toString();
    return QString();
}
