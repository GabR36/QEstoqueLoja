#ifndef MIGRATION_V7_H
#define MIGRATION_V7_H

#include "../migration_interface.h"

class MigrationV7 : public MigrationInterface
{
public:
    int versaoOrigem() const override {
        return 6;
    }

    bool aplicar(
        QSqlDatabase &db,
        QString *erro = nullptr
    ) override;
};

#endif
