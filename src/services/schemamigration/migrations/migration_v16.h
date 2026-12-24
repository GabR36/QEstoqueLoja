#ifndef MIGRATION_V16_H
#define MIGRATION_V16_H

#include "../migration_interface.h"

class MigrationV16 : public MigrationInterface
{
public:
    int versaoOrigem() const override { return 15; }

    bool aplicar(QSqlDatabase &db, QString *erro = nullptr) override;
};

#endif
