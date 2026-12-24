#ifndef MIGRATION_V15_H
#define MIGRATION_V15_H

#include "../migration_interface.h"

class MigrationV15 : public MigrationInterface
{
public:
    int versaoOrigem() const override {
        return 14;
    }

    bool aplicar(
        QSqlDatabase &db,
        QString *erro = nullptr
    ) override;
};

#endif
