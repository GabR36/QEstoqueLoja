#include "migration_v1.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

MigrationV1::MigrationV1() {}

bool MigrationV1::aplicar(QSqlDatabase &db, QString *erro){
    QSqlQuery query(db);

    QStringList comandos = {
        "ALTER TABLE vendas2 ADD COLUMN forma_pagamento VARCHAR(20)",
        "ALTER TABLE vendas2 ADD COLUMN valor_recebido DECIMAL(10,2)",
        "ALTER TABLE vendas2 ADD COLUMN troco DECIMAL(10,2)",
        "ALTER TABLE vendas2 ADD COLUMN taxa DECIMAL(10,2)",
        "ALTER TABLE vendas2 ADD COLUMN valor_final DECIMAL(10,2)",
        "ALTER TABLE vendas2 ADD COLUMN desconto DECIMAL(10,2)"
    };

    for (const QString &sql : comandos) {
        if (!query.exec(sql)) {
            if (erro)
                *erro = query.lastError().text();

            return false;
        }
    }

    if(DatabaseConnection_service::isPostgres()){
        // query.exec(
        //     "UPDATE vendas2 "
        //     "SET data_hora = to_timestamp("
        //     "    substr(data_hora, 7, 4) || '-' || "
        //     "    substr(data_hora, 4, 2) || '-' || "
        //     "    substr(data_hora, 1, 2) || ' ' || "
        //     "    substr(data_hora, 12, 8), "
        //     "    'YYYY-MM-DD HH24:MI:SS'"
        //     ") "
        //     "WHERE substr(data_hora, 3, 1) = '-' "
        //     "AND substr(data_hora, 6, 1) = '-'"
        //     );
    }else{
        // converter as datas no formato dd-MM-yyyy para yyyy-MM-dd
        if(!query.exec("UPDATE vendas2 "
                   "SET data_hora = strftime('%Y-%m-%d %H:%M:%S', substr(data_hora, 7, 4) || '-' || substr(data_hora, 4, 2) || '-' || substr(data_hora, 1, 2) || ' ' || substr(data_hora, 12, 8)) "
                        "WHERE substr(data_hora, 3, 1) = '-' AND substr(data_hora, 6, 1) = '-'")){
            if (erro)
                *erro = query.lastError().text();

            return false;
        }
    }

    // colocar valores nas novas colunas
    if(!query.exec("UPDATE vendas2 SET forma_pagamento = 'Não Sei', "
               "valor_recebido = total, "
               "troco = 0, taxa = 0, "
               "valor_final = total,"
               "desconto = 0")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    return true;
}
