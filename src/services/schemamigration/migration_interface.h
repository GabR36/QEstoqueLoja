#ifndef MIGRATION_INTERFACE_H
#define MIGRATION_INTERFACE_H

#include <QSqlDatabase>
#include <QString>
#include "../infra/databaseconnection_service.h"
#include "../services/config_service.h"

class MigrationInterface
{
public:
    virtual ~MigrationInterface() = default;

    virtual int versaoOrigem() const = 0;

    virtual bool aplicar(
        QSqlDatabase &db,
        QString *erro = nullptr
        ) = 0;
private:
protected:
    ConfigDTO configDTO;
    Config_service confServ;
};

#endif
