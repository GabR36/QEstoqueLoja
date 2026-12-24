#include "migration_v11.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include "../infra/apppath_service.h"
#include <QDir>

bool MigrationV11::aplicar(
    QSqlDatabase &db,
    QString *erro)
{
    QSqlQuery query(db);

    // Remover .ini da pasta antiga (appdata) — ja foram copiados para .config na versao 10
    QString oldDirPath = AppPath_service::appDataPath();
    QDir oldDir(oldDirPath);

    if (oldDir.exists()) {
        QFileInfoList files = oldDir.entryInfoList(QStringList() << "*.ini", QDir::Files);
        for (const QFileInfo &fileInfo : files) {
            if (!QFile::remove(fileInfo.absoluteFilePath())) {
                qDebug() << "Erro ao remover arquivo antigo:" << fileInfo.fileName();
            } else {
                qDebug() << "Removido da pasta antiga:" << fileInfo.fileName();
            }
        }
    } else {
        qDebug() << "Pasta antiga nao existe, nada a remover.";
    }

    bool ok;
    if(DatabaseConnection_service::isPostgres()){
        ok = query.exec(
            "CREATE TABLE IF NOT EXISTS rascunho_venda ("
            "  id                   SERIAL PRIMARY KEY,"
            "  id_cliente           INTEGER DEFAULT -1,"
            "  cpf_manual           TEXT    DEFAULT '',"
            "  data_hora            TEXT    DEFAULT '',"
            "  produtos_json        TEXT    DEFAULT '[]',"
            "  forma_pagamento      TEXT    DEFAULT '',"
            "  desconto             TEXT    DEFAULT '0',"
            "  taxa                 TEXT    DEFAULT '0',"
            "  recebido             TEXT    DEFAULT '0',"
            "  desconto_porcentagem INTEGER DEFAULT 0,"
            "  modelo_nf            INTEGER DEFAULT 0,"
            "  emitir_todos         INTEGER DEFAULT 0,"
            "  atualizado_em        TEXT    DEFAULT ''"
            ")"
            );
    }else{
        ok = query.exec(
            "CREATE TABLE IF NOT EXISTS rascunho_venda ("
            "  id                   INTEGER PRIMARY KEY,"
            "  id_cliente           INTEGER DEFAULT -1,"
            "  cpf_manual           TEXT    DEFAULT '',"
            "  data_hora            TEXT    DEFAULT '',"
            "  produtos_json        TEXT    DEFAULT '[]',"
            "  forma_pagamento      TEXT    DEFAULT '',"
            "  desconto             TEXT    DEFAULT '0',"
            "  taxa                 TEXT    DEFAULT '0',"
            "  recebido             TEXT    DEFAULT '0',"
            "  desconto_porcentagem INTEGER DEFAULT 0,"
            "  modelo_nf            INTEGER DEFAULT 0,"
            "  emitir_todos         INTEGER DEFAULT 0,"
            "  atualizado_em        TEXT    DEFAULT ''"
            ")"
            );
    }

    if (!ok) {
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    return true;
}
