#ifndef SCHEMAMIGRATION_SERVICE_H
#define SCHEMAMIGRATION_SERVICE_H

#include <QObject>
#include <QSqlDatabase>
#include "../config_service.h"
#include "../services/schemamigration/migration_interface.h"

enum class SchemaErro {
    Nenhum,
    CampoVazio,
    FalhaConexao,
    ErroSQL,
    ErroMigracao,
    ProgramaDesatualizado
};

class SchemaMigration_service : public QObject
{
    Q_OBJECT

public:

    struct Resultado {
        bool ok;
        SchemaErro status;
        QString message;
        int lastVersion;
    };

    int dbSchemaLastVersion;

    int dbSchemaVersion;
    Config_service confServ;
    ConfigDTO configDTO;

    QSqlDatabase db;
    // void update();

    SchemaMigration_service::Resultado update();

    SchemaMigration_service::Resultado bancoComVersaoSuperior();

    bool executarArquivoSql(const QString &caminho);
    static SchemaMigration_service &instance(int dbversion);
signals:
    void dbVersaoAtualizada(int versao);
private slots:
private:
    int getSchemaVersion();
    bool setSchemaVersion(int version);
    QList<MigrationInterface *> migrations();
    explicit SchemaMigration_service(QObject *parent = nullptr, int dbLastVersion = 0);
};

#endif // SCHEMAMANAGER_H
