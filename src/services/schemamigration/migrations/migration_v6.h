#ifndef MIGRATION_V6_H
#define MIGRATION_V6_H

#include "../migration_interface.h"

class MigrationV6 : public MigrationInterface
{
public:
    int versaoOrigem() const override {
        return 5;
    }

    bool aplicar(
        QSqlDatabase &db,
        QString *erro = nullptr
    ) override;
};

#endif
