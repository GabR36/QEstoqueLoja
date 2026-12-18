#ifndef MIGRATION_V8_H
#define MIGRATION_V8_H

#include "../migration_interface.h"

class MigrationV8 : public MigrationInterface
{
public:
    int versaoOrigem() const override {
        return 7;
    }

    bool aplicar(
        QSqlDatabase &db,
        QString *erro = nullptr
    ) override;
};

#endif
