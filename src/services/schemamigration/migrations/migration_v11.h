#ifndef MIGRATION_V11_H
#define MIGRATION_V11_H

#include "../migration_interface.h"

class MigrationV11 : public MigrationInterface
{
public:
    int versaoOrigem() const override {
        return 10;
    }

    bool aplicar(
        QSqlDatabase &db,
        QString *erro = nullptr
    ) override;
};

#endif
