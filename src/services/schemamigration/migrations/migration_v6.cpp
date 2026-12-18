#include "migration_v6.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

bool MigrationV6::aplicar(
    QSqlDatabase &db,
    QString *erro)
{
    QSqlQuery query(db);

    QStringList alterStatements;
    if(DatabaseConnection_service::isPostgres()){
        // Adicionar colunas à tabela produtos
        alterStatements = {
            "ALTER TABLE notas_fiscais ADD COLUMN cnpjemit TEXT",
            "ALTER TABLE notas_fiscais ADD COLUMN chnfe TEXT",
            "ALTER TABLE notas_fiscais ADD COLUMN nprot TEXT",
            "ALTER TABLE notas_fiscais ADD COLUMN cuf TEXT",
            "CREATE TABLE eventos_fiscais(id SERIAL NOT NULL PRIMARY KEY, tipo_evento TEXT,"
            "id_lote INTEGER, cstat TEXT, justificativa TEXT, codigo TEXT, xml_path TEXT,"
            "nprot TEXT, id_nf INTEGER, atualizado_em TIMESTAMP DEFAULT CURRENT_TIMESTAMP, FOREIGN KEY "
            "(id_nf) REFERENCES notas_fiscais(id))",
            "INSERT INTO config (key, value) VALUES ('usar_ibs', '0')",
            "ALTER TABLE notas_fiscais ADD COLUMN finalidade TEXT",
            "ALTER TABLE notas_fiscais ADD COLUMN saida BOOL",
            "ALTER TABLE notas_fiscais ADD COLUMN id_nf_ref INTEGER",
            "UPDATE notas_fiscais SET saida = true",
            "UPDATE notas_fiscais SET finalidade = 'NORMAL'"
        };

    }else{
        // Adicionar colunas à tabela produtos
        alterStatements = {
            "ALTER TABLE notas_fiscais ADD COLUMN cnpjemit TEXT",
            "ALTER TABLE notas_fiscais ADD COLUMN chnfe TEXT",
            "ALTER TABLE notas_fiscais ADD COLUMN nprot TEXT",
            "ALTER TABLE notas_fiscais ADD COLUMN cuf TEXT",
            "CREATE TABLE eventos_fiscais(id INTEGER NOT NULL UNIQUE PRIMARY KEY AUTOINCREMENT, tipo_evento TEXT,"
            "id_lote INTEGER, cstat TEXT, justificativa TEXT, codigo TEXT, xml_path TEXT,"
            "nprot TEXT, id_nf INTEGER, atualizado_em DATETIME DEFAULT CURRENT_TIMESTAMP, FOREIGN KEY "
            "(id_nf) REFERENCES notas_fiscais(id))",
            "INSERT INTO config (key, value) VALUES ('usar_ibs', '0')",
            "ALTER TABLE notas_fiscais ADD COLUMN finalidade TEXT",
            "ALTER TABLE notas_fiscais ADD COLUMN saida BOOL",
            "ALTER TABLE notas_fiscais ADD COLUMN id_nf_ref INTEGER",
            "UPDATE notas_fiscais SET saida = 1",
            "UPDATE notas_fiscais SET finalidade = 'NORMAL'"
        };
    }

    foreach (const QString &sql, alterStatements) {
        if (!query.exec(sql)) {
            if (erro)
                *erro = query.lastError().text();

            return false;
        }
    }

    return true;
}
