#include "migration_v2.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include "../services/config_service.h"
#include "../services/Produto_service.h"

bool MigrationV2::aplicar(
    QSqlDatabase &db,
    QString *erro)
{
    QSqlQuery query(db);

    if(DatabaseConnection_service::isPostgres()){
        query.exec("CREATE TABLE config(id SERIAL PRIMARY KEY, "
                   "key TEXT NOT NULL UNIQUE, value TEXT)");
    }else{
        query.exec("CREATE TABLE config (id INTEGER PRIMARY KEY AUTOINCREMENT, "
                   "key TEXT NOT NULL UNIQUE, "
                   "value TEXT)");
    }

    query.exec("INSERT INTO config (key, value) VALUES ('nome_empresa', '')");
    query.exec("INSERT INTO config (key, value) VALUES ('endereco_empresa', '')");
    query.exec("INSERT INTO config (key, value) VALUES ('telefone_empresa', '')");
    query.exec("INSERT INTO config (key, value) VALUES ('cnpj_empresa', '')");
    query.exec("INSERT INTO config (key, value) VALUES ('email_empresa', '')");
    query.exec("INSERT INTO config (key, value) VALUES ('porcent_lucro', '40')");
    query.exec("INSERT INTO config (key, value) VALUES ('taxa_debito', '2')");
    query.exec("INSERT INTO config (key, value) VALUES ('taxa_credito', '3')");
    configDTO = confServ.carregarTudo();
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

    return true;
}
