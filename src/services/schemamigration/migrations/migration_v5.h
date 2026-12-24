#ifndef MIGRATION_V5_H
#define MIGRATION_V5_H

#include "../migration_interface.h"

class MigrationV5 : public MigrationInterface
{
public:
    int versaoOrigem() const override {
        return 4;
    }

    bool aplicar(
        QSqlDatabase &db,
        QString *erro = nullptr
    ) override;
};

#endif
