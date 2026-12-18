#ifndef MIGRATION_V9_H
#define MIGRATION_V9_H

#include "../migration_interface.h"

class MigrationV9 : public MigrationInterface
{
public:
    int versaoOrigem() const override {
        return 8;
    }

    bool aplicar(
        QSqlDatabase &db,
        QString *erro = nullptr
    ) override;
};

#endif
