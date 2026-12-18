#include "migration_v4.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

bool MigrationV4::aplicar(
    QSqlDatabase &db,
    QString *erro)
{
    QSqlQuery query(db);

    if(DatabaseConnection_service::isPostgres()){
        query.exec("CREATE TABLE clientes (id SERIAL PRIMARY KEY, "
                   "nome TEXT NOT NULL,"
                   "email TEXT,"
                   "telefone TEXT,"
                   "endereco TEXT,"
                   "cpf TEXT,"
                   "data_nascimento DATE,"
                   "data_cadastro TIMESTAMP DEFAULT CURRENT_TIMESTAMP,"
                   "eh_pf BOOLEAN )");
        query.exec("INSERT INTO clientes(nome, eh_pf) VALUES ('Consumidor', true)");

        if(!query.exec("CREATE TABLE vendas (  id SERIAL PRIMARY KEY,"
                        "cliente TEXT, "
                        "data_hora TIMESTAMP DEFAULT CURRENT_TIMESTAMP,"
                        "total DECIMAL(10,2), "
                        "forma_pagamento VARCHAR(20), "
                        "valor_recebido DECIMAL(10,2),"
                        "troco DECIMAL(10,2),"
                        "taxa DECIMAL(10,2),"
                        "valor_final DECIMAL(10,2),"
                        "desconto DECIMAL(10,2),"
                        "esta_pago BOOLEAN DEFAULT true,"
                        "id_cliente INTEGER,"
                        "FOREIGN KEY (id_cliente) REFERENCES clientes (id))")){
            if (erro)
                *erro = query.lastError().text();

            return false;
        }

        query.exec(
            "ALTER TABLE produtos_vendidos "
            "DROP CONSTRAINT IF EXISTS produtos_vendidos_id_venda_fkey"
            );

        query.exec(
            "ALTER TABLE entradas_vendas "
            "DROP CONSTRAINT IF EXISTS entradas_vendas_id_venda_fkey"
            );
    }else{
        query.exec("CREATE TABLE clientes (id INTEGER PRIMARY KEY AUTOINCREMENT, "
                   "nome TEXT NOT NULL,"
                   "email TEXT,"
                   "telefone TEXT,"
                   "endereco TEXT,"
                   "cpf TEXT,"
                   "data_nascimento DATE,"
                   "data_cadastro DATETIME DEFAULT CURRENT_TIMESTAMP,"
                   "eh_pf BOOLEAN )");
        query.exec("INSERT INTO clientes(nome, eh_pf) VALUES ('Consumidor', true)");

        if(!query.exec("CREATE TABLE vendas (  id INTEGER PRIMARY KEY AUTOINCREMENT,"
                        "cliente TEXT, "
                        "data_hora DATETIME DEFAULT CURRENT_TIMESTAMP,"
                        "total DECIMAL(10,2), "
                        "forma_pagamento VARCHAR(20), "
                        "valor_recebido DECIMAL(10,2),"
                        "troco DECIMAL(10,2),"
                        "taxa DECIMAL(10,2),"
                        "valor_final DECIMAL(10,2),"
                        "desconto DECIMAL(10,2),"
                        "esta_pago BOOLEAN DEFAULT 1,"
                        "id_cliente INTEGER,"
                        "FOREIGN KEY (id_cliente) REFERENCES clientes (id)) ")){
            if (erro)
                *erro = query.lastError().text();

            return false;
        }
    }


    if(!query.exec("INSERT INTO vendas (cliente, data_hora, total, forma_pagamento, "
                    "valor_recebido, troco, taxa, valor_final, desconto, esta_pago, id_cliente) "
                    "SELECT cliente, data_hora, total, forma_pagamento, "
                    "valor_recebido, troco, taxa, valor_final, desconto, esta_pago, NULL "
                    "FROM vendas2")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    if (!query.exec("DROP TABLE vendas2")) {
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    if(!query.exec("ALTER TABLE vendas RENAME TO vendas2")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }
    if(DatabaseConnection_service::isPostgres()){
        if(!query.exec("ALTER SEQUENCE vendas_id_seq RENAME TO vendas2_id_seq")){
            if (erro)
                *erro = query.lastError().text();

            return false;
        }
    }

    query.exec(
        "ALTER TABLE produtos_vendidos "
        "ADD CONSTRAINT produtos_vendidos_id_venda_fkey "
        "FOREIGN KEY (id_venda) REFERENCES vendas2(id)"
        );


    query.exec(
        "ALTER TABLE entradas_vendas "
        "ADD CONSTRAINT entradas_vendas_id_venda_fkey "
        "FOREIGN KEY (id_venda) REFERENCES vendas2(id)"
        );

    if(!query.exec("INSERT INTO config (key, value) VALUES ('cidade_empresa', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    if(!query.exec("INSERT INTO config (key, value) VALUES ('estado_empresa', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    if(!query.exec("INSERT INTO config (key, value) VALUES ('caminho_logo_empresa', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    return true;
}
