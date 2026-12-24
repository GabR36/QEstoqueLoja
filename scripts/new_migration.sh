#!/bin/bash

set -e

# Diretórios
BASE_DIR="src/services/schemamigration"
MIGRATIONS_DIR="$BASE_DIR/migrations"
SERVICE_CPP="$BASE_DIR/schemamigration_service.cpp"
CMAKE_FILE="CMakeLists.txt"

# Validar argumento
if [ -z "$1" ]; then
    echo "Uso: $0 <numero_da_migration>"
    exit 1
fi

NUM="$1"
ORIGEM=$((NUM - 1))

CLASS="MigrationV${NUM}"
HEADER="$MIGRATIONS_DIR/migration_v${NUM}.h"
SOURCE="$MIGRATIONS_DIR/migration_v${NUM}.cpp"

# Verificar diretórios e arquivos
mkdir -p "$MIGRATIONS_DIR"

if [ -f "$HEADER" ] || [ -f "$SOURCE" ]; then
    echo "Migration V${NUM} já existe!"
    exit 1
fi

if [[ ! -f "$SERVICE_CPP" || ! -f "$CMAKE_FILE" ]]; then
    echo "Arquivo schemamigration_service.cpp ou CMakeLists.txt não encontrado!"
    exit 1
fi

# Gerar header
cat > "$HEADER" <<EOF
#ifndef MIGRATION_V${NUM}_H
#define MIGRATION_V${NUM}_H

#include "../migration_interface.h"

class ${CLASS} : public MigrationInterface
{
public:
    int versaoOrigem() const override {
        return ${ORIGEM};
    }

    bool aplicar(
        QSqlDatabase &db,
        QString *erro = nullptr
    ) override;
};

#endif
EOF

# Gerar source
cat > "$SOURCE" <<EOF
#include "migration_v${NUM}.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

bool ${CLASS}::aplicar(
    QSqlDatabase &db,
    QString *erro)
{
    QSqlQuery query(db);

    return true;
}
EOF

# Adicionar include ao service
sed -i "/#include.*migrationv[0-9]*\.h/a #include \"../services/schemamigration/migrations/migration_v${NUM}.h\"" "$SERVICE_CPP"

# Adicionar instância à lista de migrations, sem duplicar
if ! grep -qF "static ${CLASS} v${NUM};" "$SERVICE_CPP"; then
    awk -v nova="    static ${CLASS} v${NUM};" '
    /static MigrationV[0-9]+ v[0-9]+;/ {
        ultima = NR
    }
    { linhas[NR] = $0 }
    END {
        for (i = 1; i <= NR; i++) {
            print linhas[i]
            if (i == ultima)
                print nova
        }
    }' "$SERVICE_CPP" > "${SERVICE_CPP}.tmp"

    mv "${SERVICE_CPP}.tmp" "$SERVICE_CPP"
fi

# Adicionar ponteiro à lista, sem duplicar
if ! grep -qF "&v${NUM}," "$SERVICE_CPP"; then
    sed -i "/return {/a\\        \\&v${NUM}," "$SERVICE_CPP"
fi

# Adicionar arquivos ao CMakeLists.txt
# QESTOQUE_SOURCES
sed -i "/src\/services\/schemamigration\/schemamigration_service.cpp/a\\    ${SOURCE}" "$CMAKE_FILE"

# qt_add_executable
sed -i "/src\/services\/schemamigration\/migrations\/migrationv[0-9]*\.h/a\\        ${HEADER} ${SOURCE}" "$CMAKE_FILE"

echo "Migration V${NUM} criada com sucesso!"
echo "Arquivos:"
echo "  $HEADER"
echo "  $SOURCE"
