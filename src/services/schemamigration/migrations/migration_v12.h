#ifndef MIGRATION_V12_H
#define MIGRATION_V12_H

#include "../migration_interface.h"
#include "../services/schemamigration/schemamigration_service.h"

class MigrationV12 : public MigrationInterface
{
public:
    int versaoOrigem() const override {
        return 11;
    }

    bool aplicar(
        QSqlDatabase &db,
        QString *erro = nullptr
    ) override;

private:
};

#endif
