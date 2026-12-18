#ifndef MIGRATION_V1_H
#define MIGRATION_V1_H

#include "../migration_interface.h"

class MigrationV1 : public MigrationInterface
{
public:
    MigrationV1();

    int versaoOrigem() const override {
        return 0;
    }

    bool aplicar(
        QSqlDatabase &db,
        QString *erro = nullptr
    ) override;
};

#endif // MIGRATION_V1_H
