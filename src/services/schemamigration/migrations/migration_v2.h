#ifndef MIGRATION_V2_H
#define MIGRATION_V2_H

#include "../migration_interface.h"

class MigrationV2 : public MigrationInterface
{
public:
    int versaoOrigem() const override {
        return 1;
    }

    bool aplicar(
        QSqlDatabase &db,
        QString *erro = nullptr
    ) override;
};

#endif
