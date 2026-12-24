#include "migration_v3.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include "../services/Produto_service.h"

bool MigrationV3::aplicar(
    QSqlDatabase &db,
    QString *erro)
{
    QSqlQuery query(db);

    if(DatabaseConnection_service::isPostgres()){
        query.exec(
            "CREATE TABLE entradas_vendas ("
            "id SERIAL PRIMARY KEY, "
            "id_venda INTEGER, "
            "total DECIMAL(10,2), "
            "data_hora TIMESTAMP DEFAULT CURRENT_TIMESTAMP, "
            "forma_pagamento VARCHAR(20), "
            "valor_recebido DECIMAL(10,2), "
            "troco DECIMAL(10,2), "
            "taxa DECIMAL(10,2), "
            "valor_final DECIMAL(10,2), "
            "desconto DECIMAL(10,2), "
            "FOREIGN KEY (id_venda) REFERENCES vendas2(id)"
            ")"
            );
    }else{
        query.exec("CREATE TABLE entradas_vendas (id INTEGER PRIMARY KEY AUTOINCREMENT, "
                   "id_venda INTEGER, "
                   "total DECIMAL(10,2),"
                   "data_hora DATETIME DEFAULT CURRENT_TIMESTAMP,"
                   "forma_pagamento VARCHAR(20),"
                   "valor_recebido DECIMAL(10,2),"
                   "troco DECIMAL(10,2),"
                   "taxa DECIMAL(10,2),"
                   "valor_final DECIMAL(10,2),"
                   "desconto DECIMAL(10,2),"
                   "FOREIGN KEY (id_venda) REFERENCES vendas2(id))");
    }


    // normalizar dados existentes
    if (!query.exec("SELECT id, descricao FROM produtos")) {
        if (erro)
            *erro = query.lastError().text();

        return false;
    }
    // Iterar sobre os resultados da consulta
    while (query.next()) {
        int id = query.value(0).toInt();
        QString descricao = query.value(1).toString();

        // Normalizar a descrição
        QString descricaoNormalizada = Produto_Service::normalizeText(descricao);

        // Atualizar a tabela produtos com a descrição normalizada
        QSqlQuery updateQuery(db);
        updateQuery.prepare("UPDATE produtos SET descricao = :descricao WHERE id = :id");
        updateQuery.bindValue(":descricao", descricaoNormalizada);
        updateQuery.bindValue(":id", id);

        if (!updateQuery.exec()) {
            if (erro)
                *erro = query.lastError().text();

            return false;
        }
    }
    if(!query.exec("ALTER TABLE vendas2 ADD COLUMN esta_pago BOOLEAN DEFAULT true")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    if (!query.exec("SELECT id FROM vendas2")) {
        if (erro)
            *erro = query.lastError().text();

        return false;
    }
    // Iterar sobre os resultados da consulta
    while (query.next()) {
        int id = query.value(0).toInt();
        // bool esta_pago = query.value(1).toInt();

        QSqlQuery updateQuery(db);
        updateQuery.prepare("UPDATE vendas2 SET esta_pago = true WHERE id = :id");
        updateQuery.bindValue(":id", id);

        if (!updateQuery.exec()) {
            if (erro)
                *erro = query.lastError().text();

            return false;
        }
    }

    return true;
}
