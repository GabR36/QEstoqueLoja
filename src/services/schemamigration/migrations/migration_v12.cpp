#include "migration_v12.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include "../services/schemamigration/schemamigration_service.h"

bool MigrationV12::aplicar(
    QSqlDatabase &db,
    QString *erro)
{
    QSqlQuery query(db);

    auto& schemaservice = SchemaMigration_service::instance(12);

    if(DatabaseConnection_service::isPostgres()){
        if(!schemaservice.executarArquivoSql(":/sql-queries/migration12-postgre.sql")){
            if (erro)
                *erro = "executarArquivoSql erro";

            return false;
        }else{
            qDebug() << "executou arquivo .sql migração 12";
        }
    }else{
        if(!schemaservice.executarArquivoSql(":/sql-queries/migration12.sql")){
            if (erro)
                *erro = "executarArquivoSql erro2";

            return false;
        }else{
            qDebug() << "executou arquivo .sql migração 12";
        }
    }

    return true;
}
