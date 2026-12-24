#include "migration_v13.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

bool MigrationV13::aplicar(
    QSqlDatabase &db,
    QString *erro)
{
    QSqlQuery query(db);

    qDebug() << "É Postgre?: " << DatabaseConnection_service::isPostgres();

    if(DatabaseConnection_service::isPostgres()){

        if(!query.exec("UPDATE notas_fiscais SET xml_path = substring(xml_path FROM 'xmlNf/.*') "
                        "WHERE xml_path LIKE '%xmlNf/%'")){
            if (erro)
                *erro = query.lastError().text();

            return false;
        }else{
            qDebug() << "executou query notas_fiscais migração 13";
        }
        if(!query.exec("UPDATE eventos_fiscais SET xml_path = substring(xml_path FROM 'xmlNf/.*') "
                        "WHERE xml_path LIKE '%xmlNf/%'")){
            if (erro)
                *erro = query.lastError().text();

            return false;
        }else{
            qDebug() << "executou query eventos_fiscais migração 13";
        }

    }else{
        if(DatabaseConnection_service::open())
            if(!query.exec("UPDATE notas_fiscais SET xml_path = substr(xml_path, instr(xml_path, "
                            "'xmlNf/')) "
                            "WHERE xml_path LIKE '%xmlNf/%'")){
                if (erro)
                    *erro = query.lastError().text();

                return false;
            }else{
                qDebug() << "executou query notas_fiscais migração 13";
            }
        if(!query.exec("UPDATE eventos_fiscais SET xml_path = substr(xml_path, instr(xml_path, "
                        "'xmlNf/')) "
                        "WHERE xml_path LIKE '%xmlNf/%'")){
            if (erro)
                *erro = query.lastError().text();

            return false;
        }else{
            qDebug() << "executou query eventos_fiscais migração 13";
        }
    }

    return true;
}
