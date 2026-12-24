#ifndef MIGRATION_V13_H
#define MIGRATION_V13_H

#include "../migration_interface.h"

class MigrationV13 : public MigrationInterface
{
public:
    int versaoOrigem() const override {
        return 12;
    }

    bool aplicar(
        QSqlDatabase &db,
        QString *erro = nullptr
    ) override;
};

#endif
