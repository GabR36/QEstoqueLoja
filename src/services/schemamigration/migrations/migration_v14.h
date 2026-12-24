#ifndef MIGRATION_V14_H
#define MIGRATION_V14_H

#include "../migration_interface.h"

class MigrationV14 : public MigrationInterface
{
public:
    int versaoOrigem() const override {
        return 13;
    }

    bool aplicar(
        QSqlDatabase &db,
        QString *erro = nullptr
    ) override;
};

#endif
