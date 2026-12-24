#include "schemamigration_service.h"
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlQuery>
#include <QCoreApplication>
#include <QStandardPaths>
#include <QDir>
#include <QFileInfo>
#include <QSql>
#include <QSqlError>
#include <QSettings>
#include <QMap>
#include "../configuracao.h"
#include "../services/Produto_service.h"
#include "../infra/databaseconnection_service.h"
#include "../infra/apppath_service.h"
#include <QFile>
#include "../services/schemamigration/migrations/migration_v1.h"
#include "../services/schemamigration/migrations/migration_v15.h"
#include "../services/schemamigration/migrations/migration_v16.h"
#include "../services/schemamigration/migrations/migration_v14.h"
#include "../services/schemamigration/migrations/migration_v13.h"
#include "../services/schemamigration/migrations/migration_v12.h"
#include "../services/schemamigration/migrations/migration_v11.h"
#include "../services/schemamigration/migrations/migration_v10.h"
#include "../services/schemamigration/migrations/migration_v9.h"
#include "../services/schemamigration/migrations/migration_v8.h"
#include "../services/schemamigration/migrations/migration_v7.h"
#include "../services/schemamigration/migrations/migration_v6.h"
#include "../services/schemamigration/migrations/migration_v5.h"
#include "../services/schemamigration/migrations/migration_v4.h"
#include "../services/schemamigration/migrations/migration_v3.h"
#include "../services/schemamigration/migrations/migration_v2.h"

SchemaMigration_service::SchemaMigration_service(QObject *parent, int dbLastVersion)
    : QObject{parent}
{
    dbSchemaLastVersion = dbLastVersion;
    // Config_service *confServ = new Config_service(this);
    // configDTO = confServ->carregarTudo();

    if(!DatabaseConnection_service::init()){
        qDebug() << "Nao init banco de dados";
    }
    db = DatabaseConnection_service::db();
    qDebug() << "Schema usando dbname: " + db.connectionName();
    qDebug() << "Db schema esta iniciado: " + QString::number(db.isOpen());

    // Configura o nome do aplicativo (importante para definir a pasta no Linux)
    // QCoreApplication::setApplicationName("QEstoqueLoja");

    if(!DatabaseConnection_service::open()){
        qDebug() << "erro ao abrir banco de dados.";
    }
    // criar a versao 0 se o banco de dados estiver vazio
    QSqlQuery query(db);
    if (DatabaseConnection_service::isPostgres()){
        query.exec("CREATE TABLE produtos (id SERIAL PRIMARY KEY, quantidade INTEGER, descricao TEXT, preco DECIMAL(10,2), codigo_barras VARCHAR(20), nf BOOLEAN)");
        if (query.isActive()) {
            qDebug() << "Tabela produtos criada com sucesso!";
        } else {
            qDebug() << "Erro ao criar tabela produtos";
        }

        query.exec("CREATE TABLE vendas2 (id SERIAL PRIMARY KEY, cliente TEXT, "
                   "data_hora TIMESTAMP DEFAULT CURRENT_TIMESTAMP, total DECIMAL(10,2))");
        if (query.isActive()) {
            qDebug() << "Tabela de vendas2 criada com sucesso!";
        } else {
            qDebug() << "Erro ao criar tabela de vendas2: ";
        }

        query.exec("CREATE TABLE produtos_vendidos (id SERIAL PRIMARY KEY, id_produto INTEGER, "
                   "id_venda INTEGER, quantidade INTEGER, preco_vendido DECIMAL(10,2), "
                   "FOREIGN KEY (id_produto) REFERENCES produtos(id), "
                   "FOREIGN KEY (id_venda) REFERENCES vendas2(id))");
        if (query.isActive()) {
            qDebug() << "Tabela de produtos_vendidos criada com sucesso!";
        } else {
            qDebug() << "Erro ao criar tabela de produtos_vendidos: ";
        }

    }else{
        query.exec("CREATE TABLE produtos (id INTEGER PRIMARY KEY AUTOINCREMENT, quantidade INTEGER, descricao TEXT, preco DECIMAL(10,2), codigo_barras VARCHAR(20), nf BOOLEAN)");
        if (query.isActive()) {
            qDebug() << "Tabela produtos criada com sucesso!";
        } else {
            qDebug() << "Erro ao criar tabela produtos";
        }

        query.exec("CREATE TABLE vendas2 (id INTEGER PRIMARY KEY AUTOINCREMENT, cliente TEXT, data_hora DATETIME DEFAULT CURRENT_TIMESTAMP, total DECIMAL(10,2))");
        if (query.isActive()) {
            qDebug() << "Tabela de vendas2 criada com sucesso!";
        } else {
            qDebug() << "Erro ao criar tabela de vendas2: ";
        }

        query.exec("CREATE TABLE produtos_vendidos (id INTEGER PRIMARY KEY AUTOINCREMENT, id_produto INTEGER, id_venda INTEGER, quantidade INTEGER, preco_vendido DECIMAL(10,2), FOREIGN KEY (id_produto) REFERENCES produtos(id), FOREIGN KEY (id_venda) REFERENCES vendas2(id))");
        if (query.isActive()) {
            qDebug() << "Tabela de produtos_vendidos criada com sucesso!";
        } else {
            qDebug() << "Erro ao criar tabela de produtos_vendidos: ";
        }

        qDebug() << db.tables();

        db.close();
    }

}

int SchemaMigration_service::getSchemaVersion()
{
    QSqlDatabase db = DatabaseConnection_service::db();
    QSqlQuery query(db);

    if(db.driverName() == "QSQLITE")
    {
        if(query.exec("PRAGMA user_version") && query.next())
            return query.value(0).toInt();
    }
    else if(db.driverName() == "QPSQL")
    {
        if(query.exec(
                "SELECT version "
                "FROM schema_version "
                "LIMIT 1"
                ) && query.next())
        {
            return query.value(0).toInt();
        }
    }

    return 0;
}

bool SchemaMigration_service::setSchemaVersion(int version)
{
    QSqlDatabase db = DatabaseConnection_service::db();
    QSqlQuery query(db);

    if(db.driverName() == "QSQLITE")
    {
        return query.exec(
            QString("PRAGMA user_version=%1")
                .arg(version)
            );
    }
    else if(db.driverName() == "QPSQL")
    {
        query.exec(
            "CREATE TABLE IF NOT EXISTS schema_version ("
            "version INTEGER NOT NULL)"
            );

        query.exec("DELETE FROM schema_version");

        query.prepare(
            "INSERT INTO schema_version(version)"
            " VALUES(:version)"
            );

        query.bindValue(":version", version);

        return query.exec();
    }

    return false;
}

bool SchemaMigration_service::executarArquivoSql(const QString &caminho)
{
    QFile file(caminho);

    if(!file.open(QIODevice::ReadOnly | QIODevice::Text)){
        qDebug() << "Erro ao abrir arquivo SQL:" << caminho;
        return false;
    }


    QTextStream stream(&file);

    QString sqlCompleto = stream.readAll();

    file.close();


    QSqlQuery query(db);


    QStringList comandos = sqlCompleto.split(";");


    for(QString comando : comandos){

        comando = comando.trimmed();


        if(comando.isEmpty())
            continue;


        if(!query.exec(comando)){

            qDebug()
            << "Erro executando SQL:"
            << comando.left(100);

            qDebug()
                << query.lastError().text();


            return false;
        }
    }


    return true;
}
SchemaMigration_service::Resultado SchemaMigration_service::bancoComVersaoSuperior(){
    int versaoBanco = getSchemaVersion();
    if(dbSchemaLastVersion < versaoBanco){
        return {false, SchemaErro::ProgramaDesatualizado,
                "Versão do banco de dados superior. Você provavelmente "
                "vai precisar atualizar seu QEstoqueLoja ou usar outro "
                "banco de dados.", versaoBanco};
    }else {
        return {true, SchemaErro::Nenhum, "Banco de dados com versão inferior, "
                                          "ok.", versaoBanco};
    }
}

QList<MigrationInterface*> SchemaMigration_service::migrations()
{
    static MigrationV1 v1;
    static MigrationV2 v2;
    static MigrationV3 v3;
    static MigrationV4 v4;
    static MigrationV5 v5;
    static MigrationV6 v6;
    static MigrationV7 v7;
    static MigrationV8 v8;
    static MigrationV9 v9;
    static MigrationV10 v10;
    static MigrationV11 v11;
    static MigrationV12 v12;
    static MigrationV13 v13;
    static MigrationV14 v14;
    static MigrationV15 v15;
    static MigrationV16 v16;

    return {
        &v1,
        &v2,
        &v3,
        &v4,
        &v5,
        &v6,
        &v7,
        &v8,
        &v9,
        &v10,
        &v11,
        &v12,
        &v13,
        &v14,
        &v15,
        &v16
    };
}

SchemaMigration_service::Resultado SchemaMigration_service::update()
{
    if (!DatabaseConnection_service::open()) {
        return {
            false,
            SchemaErro::FalhaConexao,
            "Erro ao abrir banco de dados",
            0
        };
    }

    auto resultadoVersao = bancoComVersaoSuperior();

    if (!resultadoVersao.ok) {
        return resultadoVersao;
    }

    int versao = getSchemaVersion();

    for (MigrationInterface *migration : migrations()) {

        if (migration->versaoOrigem() != versao)
            continue;

        if (!db.transaction()) {
            return {
                false,
                SchemaErro::FalhaConexao,
                "Não foi possível iniciar a transação",
                versao
            };
        }

        QString erro;

        if (!migration->aplicar(db, &erro)) {
            db.rollback();

            return {
                false,
                SchemaErro::FalhaConexao,
                erro,
                versao
            };
        }

        if (!setSchemaVersion(versao + 1)) {
            db.rollback();

            return {
                false,
                SchemaErro::FalhaConexao,
                "Erro ao atualizar versão do schema",
                versao
            };
        }

        if (!db.commit()) {
            db.rollback();

            return {
                false,
                SchemaErro::FalhaConexao,
                "Erro ao confirmar transação",
                versao
            };
        }

        versao++;

        qDebug() << "Versão migrada com sucesso: " << versao;

        emit dbVersaoAtualizada(versao);
    }

    return {
        true,
        SchemaErro::Nenhum,
        "Schema atualizado com sucesso",
        versao
    };
}

SchemaMigration_service& SchemaMigration_service::instance(int dbversion){
    static SchemaMigration_service instancia(nullptr, dbversion);
    return instancia;
}
