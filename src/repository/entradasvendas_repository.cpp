#include "entradasvendas_repository.h"
#include "../infra/databaseconnection_service.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDateTime>

EntradasVendas_repository::EntradasVendas_repository(QObject *parent)
    : QObject{parent}
{
    db = DatabaseConnection_service::db();
}

QDateTime EntradasVendas_repository::getDataUltimoPagamentoFromCliente(qlonglong idCliente)
{
    if (!DatabaseConnection_service::open()) {
        qDebug() << "Erro ao abrir banco de dados.";
        return QDateTime(); // retorna inválido
    }

    QSqlQuery query(db);
    query.prepare(
        "SELECT ev.data_hora "
        "FROM entradas_vendas ev "
        "JOIN vendas2 v ON ev.id_venda = v.id "
        "WHERE v.id_cliente = :id "
        "ORDER BY ev.data_hora DESC "
        "LIMIT 1"
        );

    query.bindValue(":id", idCliente);

    if (!query.exec()) {
        qDebug() << "Erro na query:" << query.lastError().text();
        return QDateTime(); // inválido
    }

    if (query.next()) {
        return query.value(0).toDateTime();
    }

    return QDateTime(); // nenhum pagamento encontrado
}

double EntradasVendas_repository::getValorUltimoPagamentoFromCliente(qlonglong idcliente){
    if(!DatabaseConnection_service::open()){
        qDebug() << "erro ao abrir banco de dados. getValorUltimoPagamento";
        return 0;
    }
    QSqlQuery query(db);

    query.prepare("SELECT ev.valor_final "
                  "FROM entradas_vendas ev "
                  "JOIN vendas2 v ON ev.id_venda = v.id "
                  "WHERE v.id_cliente = :id "
                  "ORDER BY ev.data_hora DESC "
                  "LIMIT 1;");
    query.bindValue(":id", idcliente);

    if(!query.exec()) {
        qDebug() << "Erro na query:" << query.lastError().text();
        return 0;
    }
    double valor;
    if(query.next()) {
        valor = query.value(0).toDouble();
    } else {
        return 0;
    }

    return valor;
}

double EntradasVendas_repository::getValorTotalEntradasFromClientes(qlonglong idcliente){
    if(!DatabaseConnection_service::open()){
        qDebug() << "Banco nao abriu, getValorTotalEntradasFromClientes";
        return 0;
    }

    QSqlQuery queryEntradas(db);
    queryEntradas.prepare(
        // total = valor abatido da divida (valor_final inclui a taxa do cartao)
        "SELECT SUM(ev.total) FROM entradas_vendas ev "
        "JOIN vendas2 v ON ev.id_venda = v.id "
        "WHERE v.id_cliente = :id_cliente AND v.forma_pagamento = 'Prazo'"
        );
    queryEntradas.bindValue(":id_cliente", idcliente);

    double totalEntradas = 0.0;
    if (queryEntradas.exec() && queryEntradas.next()) {
        totalEntradas = queryEntradas.value(0).toDouble();
    } else {
        qDebug() << "Erro ao calcular total de entradas:" << queryEntradas.lastError().text();
        return 0.0;
    }

    return totalEntradas;
}

QList<EntradaVendaDTO> EntradasVendas_repository::getEntradasFromVenda(qlonglong idvenda){
    QList<EntradaVendaDTO>lista;

    if(!DatabaseConnection_service::open()){
        qDebug() << "banco de dados nao abriu getEntradaFromVenda()";
        return lista;
    }

    QSqlQuery query(db);
    query.prepare("SELECT total, data_hora, forma_pagamento, valor_recebido, troco, "
                  "taxa, valor_final, desconto, adicionado_em, atualizado_em FROM entradas_vendas WHERE "
                  "id_venda = :idvenda");
    query.bindValue(":idvenda", idvenda);

    if(!query.exec()){
        qDebug() << "Query não executou getEntradaFromVenda()";
        return lista;
    }

    while(query.next()){
        EntradaVendaDTO dto;
        dto.dataHora = query.value("data_hora").toString();
        dto.desconto = query.value("desconto").toDouble();
        dto.formaPagamento = query.value("forma_pagamento").toString();
        dto.taxa = query.value("taxa").toDouble();
        dto.total = query.value("total").toDouble();
        dto.troco = query.value("troco").toDouble();
        dto.valorFinal = query.value("valor_final").toDouble();
        dto.valorRecebido = query.value("valor_recebido").toDouble();
        dto.idVenda = idvenda;
        dto.adicionadoEm = query.value("adicionado_em").toString();
        dto.atualizadoEm = query.value("atualizado_em").toString();
        lista.append(dto);
    }
    return lista;

}

void EntradasVendas_repository::listarEntradasVenda(QSqlQueryModel *model, qlonglong idvenda){
    if(!DatabaseConnection_service::open()){
        qDebug() << "banco de dados nao abriu listarEntradasVenda()";
        return;
    }
    QSqlQuery query(db);
    // id_pagamento_cliente (coluna 11) fica escondido na tela
    query.prepare("SELECT total, data_hora, forma_pagamento, valor_final, troco, taxa, valor_recebido, "
                  "desconto, id, adicionado_em, atualizado_em, id_pagamento_cliente "
                  "FROM entradas_vendas WHERE id_venda = :idvenda ORDER BY data_hora, id");
    query.bindValue(":idvenda", idvenda);
    query.exec();
    model->setQuery(std::move(query));
}

bool EntradasVendas_repository::deletarEntradaPorId(qlonglong id){
    if(!DatabaseConnection_service::open()){
        qDebug() << "banco de dados nao abriu deletarEntradaPorId()";
        return false;
    }

    QSqlQuery query(db);
    query.prepare("DELETE FROM entradas_vendas WHERE id = :id");
    query.bindValue(":id", id);

    if(!query.exec()){
        qDebug() << "query nao rodou deletarEntradaPorId:" << query.lastError().text();
        return false;
    }
    return true;
}

bool EntradasVendas_repository::deletarPorIdVenda(qlonglong idvenda){
    if(!DatabaseConnection_service::open()){
        qDebug() << "banco de dados nao abriu deletarPorIdVenda()";
        return false;
    }

    QSqlQuery query(db);
    query.prepare("DELETE FROM entradas_vendas WHERE id_venda = :idvenda");
    query.bindValue(":idvenda", idvenda);

    if(!query.exec()){
        qDebug() << "query nao rodou deletarPorIdVenda";
        return false;
    }else{
        return true;
    }
}

qlonglong EntradasVendas_repository::inserir(const EntradaVendaDTO &e)
{
    if (!DatabaseConnection_service::open()) {
        qDebug() << "banco de dados nao abriu inserir entrada";
        return -1;
    }

    const bool postgres = DatabaseConnection_service::isPostgres();
    QString sql = "INSERT INTO entradas_vendas (id_venda, total, data_hora, forma_pagamento, "
                  "valor_recebido, troco, taxa, valor_final, desconto, id_pagamento_cliente) "
                  "VALUES (:idVenda, :total, :dataHora, :forma, :recebido, :troco, :taxa, "
                  ":valorFinal, :desconto, :idPagamento)";
    if (postgres)
        sql += " RETURNING id";

    QSqlQuery query(db);
    query.prepare(sql);
    query.bindValue(":idVenda", e.idVenda);
    query.bindValue(":total", e.total);
    query.bindValue(":dataHora", e.dataHora);
    query.bindValue(":forma", e.formaPagamento);
    query.bindValue(":recebido", e.valorRecebido);
    query.bindValue(":troco", e.troco);
    query.bindValue(":taxa", e.taxa);
    query.bindValue(":valorFinal", e.valorFinal);
    query.bindValue(":desconto", e.desconto);
    query.bindValue(":idPagamento", e.idPagamentoCliente > 0 ? QVariant(e.idPagamentoCliente)
                                                             : QVariant(QMetaType(QMetaType::LongLong)));
    if (!query.exec()) {
        qDebug() << "Erro ao inserir entrada:" << query.lastError().text();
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

qlonglong EntradasVendas_repository::getIdPagamentoCliente(qlonglong idEntrada)
{
    if (!DatabaseConnection_service::open())
        return -1;
    QSqlQuery query(db);
    query.prepare("SELECT id_pagamento_cliente FROM entradas_vendas WHERE id = :id");
    query.bindValue(":id", idEntrada);
    if (!query.exec() || !query.next() || query.value(0).isNull())
        return -1;
    return query.value(0).toLongLong();
}
