#ifndef MIGRATION_V4_H
#define MIGRATION_V4_H

#include "../migration_interface.h"

class MigrationV4 : public MigrationInterface
{
public:
    int versaoOrigem() const override {
        return 3;
    }

    bool aplicar(
        QSqlDatabase &db,
        QString *erro = nullptr
    ) override;
};

#endif
