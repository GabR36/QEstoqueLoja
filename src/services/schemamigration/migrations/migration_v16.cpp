#include "migration_v16.h"

#include <QSqlQuery>
#include <QSqlError>

bool MigrationV16::aplicar(QSqlDatabase &db, QString *erro)
{
    QSqlQuery query(db);
    if (query.exec("ALTER TABLE produtos ADD COLUMN imagem_path TEXT"))
        return true;

    if (erro)
        *erro = query.lastError().text();
    return false;
}
