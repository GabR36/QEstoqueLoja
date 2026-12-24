#ifndef MIGRATION_V10_H
#define MIGRATION_V10_H

#include "../migration_interface.h"

class MigrationV10 : public MigrationInterface
{
public:
    int versaoOrigem() const override {
        return 9;
    }

    bool aplicar(
        QSqlDatabase &db,
        QString *erro = nullptr
    ) override;
};

#endif
