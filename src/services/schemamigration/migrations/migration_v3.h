#ifndef MIGRATION_V3_H
#define MIGRATION_V3_H

#include "../migration_interface.h"

class MigrationV3 : public MigrationInterface
{
public:
    int versaoOrigem() const override {
        return 2;
    }

    bool aplicar(
        QSqlDatabase &db,
        QString *erro = nullptr
    ) override;
};

#endif
