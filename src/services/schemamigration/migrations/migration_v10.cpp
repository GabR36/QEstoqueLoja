#include "migration_v10.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include "../infra/apppath_service.h"
#include <QDir>

bool MigrationV10::aplicar(
    QSqlDatabase &db,
    QString *erro)
{
    QSqlQuery query(db);

    // Caminho antigo (exemplo manual)

    QString oldDirPath = AppPath_service::appDataPath();

    QString newDirPath = AppPath_service::generalConfigPath();

    QDir oldDir(oldDirPath);
    if (!oldDir.exists()) {
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    QStringList filters;
    filters << "*.ini";

    QFileInfoList files = oldDir.entryInfoList(filters, QDir::Files);

    for (const QFileInfo &fileInfo : files) {
        QString oldFilePath = fileInfo.absoluteFilePath();

        QString fileName = fileInfo.fileName();

        if (fileName.compare("acbr_config.ini", Qt::CaseInsensitive) == 0) {
            fileName = "acbrnfe_config.ini"; // (corrigi o typo "congfig")
        }

        QString newFilePath = newDirPath + "/" + fileName;

        if (QFile::exists(newFilePath)) {
            qDebug() << "Arquivo já existe, ignorando:" << fileName;
            continue;
        }

        if (QFile::copy(oldFilePath, newFilePath)) {
            qDebug() << "Copiado:" << fileName;
            QFile::remove(oldFilePath);
        } else {
            qDebug() << "Erro ao copiar:" << fileName;
        }
    }

    return true;
}
