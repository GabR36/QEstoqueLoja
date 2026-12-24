#include "migration_v8.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

bool MigrationV8::aplicar(
    QSqlDatabase &db,
    QString *erro)
{
    QSqlQuery query(db);

    auto execQuery = [&](const QString &sql) -> bool {
        if (!query.exec(sql)) {
            if (erro)
                *erro = query.lastError().text();

            return false;
        }
        return true;
    };

    bool ok = true;

    if(DatabaseConnection_service::isPostgres()){
        // clientes
        ok &= execQuery("ALTER TABLE clientes ADD COLUMN adicionado_em TIMESTAMP");
        ok &= execQuery("ALTER TABLE clientes ADD COLUMN atualizado_em TIMESTAMP");
        ok &= execQuery("UPDATE clientes SET adicionado_em = CURRENT_TIMESTAMP, atualizado_em = CURRENT_TIMESTAMP");

        // entradas_vendas
        ok &= execQuery("ALTER TABLE entradas_vendas ADD COLUMN adicionado_em TIMESTAMP");
        ok &= execQuery("ALTER TABLE entradas_vendas ADD COLUMN atualizado_em TIMESTAMP");
        ok &= execQuery("UPDATE entradas_vendas SET adicionado_em = CURRENT_TIMESTAMP, atualizado_em = CURRENT_TIMESTAMP");

        // eventos_fiscais
        ok &= execQuery("ALTER TABLE eventos_fiscais ADD COLUMN adicionado_em TIMESTAMP");
        ok &= execQuery("UPDATE eventos_fiscais SET adicionado_em = atualizado_em");

        // notas_fiscais
        ok &= execQuery("ALTER TABLE notas_fiscais ADD COLUMN adicionado_em TIMESTAMP");
        ok &= execQuery("UPDATE notas_fiscais SET adicionado_em = atualizado_em");

        // produtos
        ok &= execQuery("ALTER TABLE produtos ADD COLUMN adicionado_em TIMESTAMP");
        ok &= execQuery("ALTER TABLE produtos ADD COLUMN atualizado_em TIMESTAMP");
        ok &= execQuery("UPDATE produtos SET adicionado_em = CURRENT_TIMESTAMP, atualizado_em = CURRENT_TIMESTAMP");

        // produtos_nota
        ok &= execQuery("ALTER TABLE produtos_nota ADD COLUMN adicionado_em TIMESTAMP");
        ok &= execQuery("ALTER TABLE produtos_nota ADD COLUMN atualizado_em TIMESTAMP");
        ok &= execQuery("UPDATE produtos_nota SET adicionado_em = CURRENT_TIMESTAMP, atualizado_em = CURRENT_TIMESTAMP");

        // produtos_vendidos
        ok &= execQuery("ALTER TABLE produtos_vendidos ADD COLUMN adicionado_em TIMESTAMP");
        ok &= execQuery("ALTER TABLE produtos_vendidos ADD COLUMN atualizado_em TIMESTAMP");
        ok &= execQuery("ALTER TABLE produtos_vendidos ADD COLUMN emitido_nf INTEGER DEFAULT 0");
        ok &= execQuery("UPDATE produtos_vendidos SET adicionado_em = CURRENT_TIMESTAMP, atualizado_em = CURRENT_TIMESTAMP");

        // vendas2
        ok &= execQuery("ALTER TABLE vendas2 ADD COLUMN adicionado_em TIMESTAMP");
        ok &= execQuery("ALTER TABLE vendas2 ADD COLUMN atualizado_em TIMESTAMP");
        ok &= execQuery("UPDATE vendas2 SET adicionado_em = data_hora, atualizado_em = data_hora");
    }else{
        // clientes
        ok &= execQuery("ALTER TABLE clientes ADD COLUMN adicionado_em TIMESTAMP");
        ok &= execQuery("ALTER TABLE clientes ADD COLUMN atualizado_em TIMESTAMP");
        ok &= execQuery("UPDATE clientes SET adicionado_em = CURRENT_TIMESTAMP, atualizado_em = CURRENT_TIMESTAMP");

        // entradas_vendas
        ok &= execQuery("ALTER TABLE entradas_vendas ADD COLUMN adicionado_em TIMESTAMP");
        ok &= execQuery("ALTER TABLE entradas_vendas ADD COLUMN atualizado_em TIMESTAMP");
        ok &= execQuery("UPDATE entradas_vendas SET adicionado_em = CURRENT_TIMESTAMP, atualizado_em = CURRENT_TIMESTAMP");

        // eventos_fiscais
        ok &= execQuery("ALTER TABLE eventos_fiscais ADD COLUMN adicionado_em TIMESTAMP");
        ok &= execQuery("UPDATE eventos_fiscais SET adicionado_em = atualizado_em");

        // notas_fiscais
        ok &= execQuery("ALTER TABLE notas_fiscais ADD COLUMN adicionado_em TIMESTAMP");
        ok &= execQuery("UPDATE notas_fiscais SET adicionado_em = atualizado_em");

        // produtos
        ok &= execQuery("ALTER TABLE produtos ADD COLUMN adicionado_em TIMESTAMP");
        ok &= execQuery("ALTER TABLE produtos ADD COLUMN atualizado_em TIMESTAMP");
        ok &= execQuery("UPDATE produtos SET adicionado_em = CURRENT_TIMESTAMP, atualizado_em = CURRENT_TIMESTAMP");

        // produtos_nota
        ok &= execQuery("ALTER TABLE produtos_nota ADD COLUMN adicionado_em TIMESTAMP");
        ok &= execQuery("ALTER TABLE produtos_nota ADD COLUMN atualizado_em TIMESTAMP");
        ok &= execQuery("UPDATE produtos_nota SET adicionado_em = CURRENT_TIMESTAMP, atualizado_em = CURRENT_TIMESTAMP");

        // produtos_vendidos
        ok &= execQuery("ALTER TABLE produtos_vendidos ADD COLUMN adicionado_em TIMESTAMP");
        ok &= execQuery("ALTER TABLE produtos_vendidos ADD COLUMN atualizado_em TIMESTAMP");
        ok &= execQuery("ALTER TABLE produtos_vendidos ADD COLUMN emitido_nf INTEGER DEFAULT 0");
        ok &= execQuery("UPDATE produtos_vendidos SET adicionado_em = CURRENT_TIMESTAMP, atualizado_em = CURRENT_TIMESTAMP");

        // vendas2
        ok &= execQuery("ALTER TABLE vendas2 ADD COLUMN adicionado_em TIMESTAMP");
        ok &= execQuery("ALTER TABLE vendas2 ADD COLUMN atualizado_em TIMESTAMP");
        ok &= execQuery("UPDATE vendas2 SET adicionado_em = data_hora, atualizado_em = data_hora");
    }

    if (!ok) {
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    return true;
}
