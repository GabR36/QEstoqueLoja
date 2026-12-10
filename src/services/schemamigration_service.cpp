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

SchemaMigration_service::Resultado SchemaMigration_service::update() {
    if(!DatabaseConnection_service::open()){
        qDebug() << "erro ao abrir banco de dados.";
        return {false, SchemaErro::FalhaConexao, "erro ao iniciar banco de dados", 0 };
    }
    //verifica se o banco de dados esta com versao superior indicando programa
    // desatualizado
    auto resultadoVersao = bancoComVersaoSuperior();
    if (!resultadoVersao.ok){
        return {false, resultadoVersao.status, resultadoVersao.message, 0};
    }

    QSqlQuery query(db);
    // obter a versao do esquema do banco de dados
    int versao = getSchemaVersion();
    if (versao >= 0) {
            dbSchemaVersion = versao;
    }

    query.finish();
    qDebug() << dbSchemaVersion;

    while (dbSchemaVersion < dbSchemaLastVersion){
        // selecionar a atualizacao conforme a versao atual do banco de dados
        switch (dbSchemaVersion) {
        case 0:
        {
            // atualizar da versao 0 para a versao 1 do schema
            qDebug() << "Atualizando de 0 para 1 schema";
            // comecar transacao
            if (!db.transaction()) {
                qDebug() << "Error: unable to start transaction";
            }
            // QSqlQuery query(db);

            auto exec = [&](QString sql){

                if(!query.exec(sql)){
                    qDebug()
                    << "ERRO SQL:"
                    << sql;

                    qDebug()
                        << query.lastError().text();

                    db.rollback();
                    return false;
                }

                return true;
            };


            bool ok = true;

            ok &= exec("ALTER TABLE vendas2 ADD COLUMN forma_pagamento VARCHAR(20)");
            ok &= exec("ALTER TABLE vendas2 ADD COLUMN valor_recebido DECIMAL(10,2)");
            ok &= exec("ALTER TABLE vendas2 ADD COLUMN troco DECIMAL(10,2)");
            ok &= exec("ALTER TABLE vendas2 ADD COLUMN taxa DECIMAL(10,2)");
            ok &= exec("ALTER TABLE vendas2 ADD COLUMN valor_final DECIMAL(10,2)");
            ok &= exec("ALTER TABLE vendas2 ADD COLUMN desconto DECIMAL(10,2)");

            if(!ok){
                db.rollback();
                break;
            }


            if(DatabaseConnection_service::isPostgres()){
                // query.exec(
                //     "UPDATE vendas2 "
                //     "SET data_hora = to_timestamp("
                //     "    substr(data_hora, 7, 4) || '-' || "
                //     "    substr(data_hora, 4, 2) || '-' || "
                //     "    substr(data_hora, 1, 2) || ' ' || "
                //     "    substr(data_hora, 12, 8), "
                //     "    'YYYY-MM-DD HH24:MI:SS'"
                //     ") "
                //     "WHERE substr(data_hora, 3, 1) = '-' "
                //     "AND substr(data_hora, 6, 1) = '-'"
                //     );
            }else{
                // converter as datas no formato dd-MM-yyyy para yyyy-MM-dd
                query.exec("UPDATE vendas2 "
                           "SET data_hora = strftime('%Y-%m-%d %H:%M:%S', substr(data_hora, 7, 4) || '-' || substr(data_hora, 4, 2) || '-' || substr(data_hora, 1, 2) || ' ' || substr(data_hora, 12, 8)) "
                           "WHERE substr(data_hora, 3, 1) = '-' AND substr(data_hora, 6, 1) = '-'");
            }

            // colocar valores nas novas colunas
            query.exec("UPDATE vendas2 SET forma_pagamento = 'Não Sei', "
                       "valor_recebido = total, "
                       "troco = 0, taxa = 0, "
                       "valor_final = total,"
                       "desconto = 0");

            // mudar a versao para 1
            setSchemaVersion(1);

            query.finish();

            // terminar transacao
            if (!db.commit()) {
                qDebug() << "Error: unable to commit transaction";
                db.rollback(); // Desfaz a transação
            }

            dbSchemaVersion = 1;

            break;
        }
        case 1:
        {
            // schema versao 1 atualizar para a versao 2

            // comecar transacao
            if (!db.transaction()) {
                qDebug() << "Error: unable to start transaction";
            }
            QSqlQuery query(db);

            if(DatabaseConnection_service::isPostgres()){
                query.exec("CREATE TABLE config(id SERIAL PRIMARY KEY, "
                           "key TEXT NOT NULL UNIQUE, value TEXT)");
            }else{
                query.exec("CREATE TABLE config (id INTEGER PRIMARY KEY AUTOINCREMENT, "
                           "key TEXT NOT NULL UNIQUE, "
                           "value TEXT)");
            }

            query.exec("INSERT INTO config (key, value) VALUES ('nome_empresa', '')");
            query.exec("INSERT INTO config (key, value) VALUES ('endereco_empresa', '')");
            query.exec("INSERT INTO config (key, value) VALUES ('telefone_empresa', '')");
            query.exec("INSERT INTO config (key, value) VALUES ('cnpj_empresa', '')");
            query.exec("INSERT INTO config (key, value) VALUES ('email_empresa', '')");
            query.exec("INSERT INTO config (key, value) VALUES ('porcent_lucro', '40')");
            query.exec("INSERT INTO config (key, value) VALUES ('taxa_debito', '2')");
            query.exec("INSERT INTO config (key, value) VALUES ('taxa_credito', '3')");
            configDTO = confServ.carregarTudo();
            // normalizar dados existentes
            if (!query.exec("SELECT id, descricao FROM produtos")) {
                qDebug() << "Erro ao executar a consulta SQL:" << query.lastError().text();
            }

            // Iterar sobre os resultados da consulta
            while (query.next()) {
                int id = query.value(0).toInt();
                QString descricao = query.value(1).toString();

                // Normalizar a descrição
                QString descricaoNormalizada = Produto_Service::normalizeText(descricao);

                // Atualizar a tabela produtos com a descrição normalizada
                QSqlQuery updateQuery(db);
                updateQuery.prepare("UPDATE produtos SET descricao = :descricao WHERE id = :id");
                updateQuery.bindValue(":descricao", descricaoNormalizada);
                updateQuery.bindValue(":id", id);

                if (!updateQuery.exec()) {
                    qDebug() << "Erro ao atualizar a descrição do produto:" << updateQuery.lastError().text();
                    db.rollback();
                }
            }

            // mudar a versao para 2
            setSchemaVersion(2);

            // terminar transacao
            if (!db.commit()) {
                qDebug() << "Error: unable to commit transaction";
                db.rollback(); // Desfaz a transação
            }

            dbSchemaVersion = 2;

            break;
        }
        case 2:
        {
            // schema versao 2 atualizar para a versao 3

            // comecar transacao
            if (!db.transaction()) {
                qDebug() << "Error: unable to start transaction";
            }
            QSqlQuery query(db);
            if(DatabaseConnection_service::isPostgres()){
                query.exec(
                    "CREATE TABLE entradas_vendas ("
                    "id SERIAL PRIMARY KEY, "
                    "id_venda INTEGER, "
                    "total DECIMAL(10,2), "
                    "data_hora TIMESTAMP DEFAULT CURRENT_TIMESTAMP, "
                    "forma_pagamento VARCHAR(20), "
                    "valor_recebido DECIMAL(10,2), "
                    "troco DECIMAL(10,2), "
                    "taxa DECIMAL(10,2), "
                    "valor_final DECIMAL(10,2), "
                    "desconto DECIMAL(10,2), "
                    "FOREIGN KEY (id_venda) REFERENCES vendas2(id)"
                    ")"
                    );
            }else{
                query.exec("CREATE TABLE entradas_vendas (id INTEGER PRIMARY KEY AUTOINCREMENT, "
                           "id_venda INTEGER, "
                           "total DECIMAL(10,2),"
                           "data_hora DATETIME DEFAULT CURRENT_TIMESTAMP,"
                           "forma_pagamento VARCHAR(20),"
                           "valor_recebido DECIMAL(10,2),"
                           "troco DECIMAL(10,2),"
                           "taxa DECIMAL(10,2),"
                           "valor_final DECIMAL(10,2),"
                           "desconto DECIMAL(10,2),"
                           "FOREIGN KEY (id_venda) REFERENCES vendas2(id))");
            }


            // normalizar dados existentes
            if (!query.exec("SELECT id, descricao FROM produtos")) {
                qDebug() << "Erro ao executar a consulta SQL:" << query.lastError().text();
            }
            // Iterar sobre os resultados da consulta
            while (query.next()) {
                int id = query.value(0).toInt();
                QString descricao = query.value(1).toString();

                // Normalizar a descrição
                QString descricaoNormalizada = Produto_Service::normalizeText(descricao);

                // Atualizar a tabela produtos com a descrição normalizada
                QSqlQuery updateQuery(db);
                updateQuery.prepare("UPDATE produtos SET descricao = :descricao WHERE id = :id");
                updateQuery.bindValue(":descricao", descricaoNormalizada);
                updateQuery.bindValue(":id", id);

                if (!updateQuery.exec()) {
                    qDebug() << "Erro ao atualizar a descrição do produto:" << updateQuery.lastError().text();
                    db.rollback();
                }
            }
            if(!query.exec("ALTER TABLE vendas2 ADD COLUMN esta_pago BOOLEAN DEFAULT true")){
                qDebug() << "erro ao adicionar coluna estapago";
            }

            if (!query.exec("SELECT id FROM vendas2")) {
                qDebug() << "Erro ao executar a consulta SQL:" << query.lastError().text();
            }
            // Iterar sobre os resultados da consulta
            while (query.next()) {
                int id = query.value(0).toInt();
                // bool esta_pago = query.value(1).toInt();

                QSqlQuery updateQuery(db);
                updateQuery.prepare("UPDATE vendas2 SET esta_pago = true WHERE id = :id");
                updateQuery.bindValue(":id", id);

                if (!updateQuery.exec()) {
                    qDebug() << "Erro ao atualizar estapago do venda:" << updateQuery.lastError().text();
                    db.rollback();
                }
            }

            // mudar a versao para 3
            setSchemaVersion(3);
            // terminar transacao
            if (!db.commit()) {
                qDebug() << "Error: unable to commit transaction";
                db.rollback(); // Desfaz a transação
            }

            dbSchemaVersion = 3;

            break;
        }
        case 3:
        {
            // schema versao 3 atualizar para a versao 4

            // comecar transacao
            if (!db.transaction()) {
                qDebug() << "Error: unable to start transaction";
            }

            QSqlQuery query(db);

            if(DatabaseConnection_service::isPostgres()){
                query.exec("CREATE TABLE clientes (id SERIAL PRIMARY KEY, "
                           "nome TEXT NOT NULL,"
                           "email TEXT,"
                           "telefone TEXT,"
                           "endereco TEXT,"
                           "cpf TEXT,"
                           "data_nascimento DATE,"
                           "data_cadastro TIMESTAMP DEFAULT CURRENT_TIMESTAMP,"
                           "eh_pf BOOLEAN )");
                query.exec("INSERT INTO clientes(nome, eh_pf) VALUES ('Consumidor', true)");

                if(!query.exec("CREATE TABLE vendas (  id SERIAL PRIMARY KEY,"
                                "cliente TEXT, "
                                "data_hora TIMESTAMP DEFAULT CURRENT_TIMESTAMP,"
                                "total DECIMAL(10,2), "
                                "forma_pagamento VARCHAR(20), "
                                "valor_recebido DECIMAL(10,2),"
                                "troco DECIMAL(10,2),"
                                "taxa DECIMAL(10,2),"
                                "valor_final DECIMAL(10,2),"
                                "desconto DECIMAL(10,2),"
                                "esta_pago BOOLEAN DEFAULT true,"
                                "id_cliente INTEGER,"
                                "FOREIGN KEY (id_cliente) REFERENCES clientes (id))")){
                    qDebug() << "Erro ao criar nova tabela vendas";
                }

                query.exec(
                    "ALTER TABLE produtos_vendidos "
                    "DROP CONSTRAINT IF EXISTS produtos_vendidos_id_venda_fkey"
                    );

                query.exec(
                    "ALTER TABLE entradas_vendas "
                    "DROP CONSTRAINT IF EXISTS entradas_vendas_id_venda_fkey"
                    );
            }else{
                query.exec("CREATE TABLE clientes (id INTEGER PRIMARY KEY AUTOINCREMENT, "
                           "nome TEXT NOT NULL,"
                           "email TEXT,"
                           "telefone TEXT,"
                           "endereco TEXT,"
                           "cpf TEXT,"
                           "data_nascimento DATE,"
                           "data_cadastro DATETIME DEFAULT CURRENT_TIMESTAMP,"
                           "eh_pf BOOLEAN )");
                query.exec("INSERT INTO clientes(nome, eh_pf) VALUES ('Consumidor', true)");

                if(!query.exec("CREATE TABLE vendas (  id INTEGER PRIMARY KEY AUTOINCREMENT,"
                                "cliente TEXT, "
                                "data_hora DATETIME DEFAULT CURRENT_TIMESTAMP,"
                                "total DECIMAL(10,2), "
                                "forma_pagamento VARCHAR(20), "
                                "valor_recebido DECIMAL(10,2),"
                                "troco DECIMAL(10,2),"
                                "taxa DECIMAL(10,2),"
                                "valor_final DECIMAL(10,2),"
                                "desconto DECIMAL(10,2),"
                                "esta_pago BOOLEAN DEFAULT 1,"
                                "id_cliente INTEGER,"
                                "FOREIGN KEY (id_cliente) REFERENCES clientes (id)) ")){
                    qDebug() << "Erro ao criar nova tabela vendas";
                }
            }


            if(!query.exec("INSERT INTO vendas (cliente, data_hora, total, forma_pagamento, "
                            "valor_recebido, troco, taxa, valor_final, desconto, esta_pago, id_cliente) "
                            "SELECT cliente, data_hora, total, forma_pagamento, "
                            "valor_recebido, troco, taxa, valor_final, desconto, esta_pago, NULL "
                            "FROM vendas2")){
                qDebug() << "nao copiou dados de vendas2 para vendas";
            }

            if (!query.exec("DROP TABLE vendas2")) {
                qDebug() << "Erro ao dropar tabela:" << query.lastError().text();
            }

            if(!query.exec("ALTER TABLE vendas RENAME TO vendas2")){
                qDebug() << "nao renomeou tabela vendas para vendas2";
            }
            if(DatabaseConnection_service::isPostgres()){
                if(!query.exec("ALTER SEQUENCE vendas_id_seq RENAME TO vendas2_id_seq")){
                    qDebug() << "nao renomeou tabela vendas para vendas2";
                }
            }

            query.exec(
                "ALTER TABLE produtos_vendidos "
                "ADD CONSTRAINT produtos_vendidos_id_venda_fkey "
                "FOREIGN KEY (id_venda) REFERENCES vendas2(id)"
                );


            query.exec(
                "ALTER TABLE entradas_vendas "
                "ADD CONSTRAINT entradas_vendas_id_venda_fkey "
                "FOREIGN KEY (id_venda) REFERENCES vendas2(id)"
                );

            if(!query.exec("INSERT INTO config (key, value) VALUES ('cidade_empresa', '')")){
                qDebug() << "nao inserir config cidade_empresa";
            }

            if(!query.exec("INSERT INTO config (key, value) VALUES ('estado_empresa', '')")){
                qDebug() << "nao inserir config estado_empresa";
            }

            if(!query.exec("INSERT INTO config (key, value) VALUES ('caminho_logo_empresa', '')")){
                qDebug() << "nao inserir config caminho_logo_empresa";
            }


            // mudar a versao para 4
            setSchemaVersion(4);

            // terminar transacao
            if (!db.commit()) {
                qDebug() << "Error: unable to commit transaction";
                db.rollback(); // Desfaz a transação
            }

            dbSchemaVersion = 4;

            break;
        }
        case 4:
        {

            // comecar transacao
            if (!db.transaction()) {
                qDebug() << "Error: unable to start transaction";
            }

            QSqlQuery query(db);
            if(!query.exec("INSERT INTO config (key, value) VALUES ('nfant_empresa', '')")){
                qDebug() << "nao inserir config nfant_empresa";
            }

            if(!query.exec("INSERT INTO config (key, value) VALUES ('numero_empresa', '')")){
                qDebug() << "nao inserir config numero_empresa";
            }

            if(!query.exec("INSERT INTO config (key, value) VALUES ('bairro_empresa', '')")){
                qDebug() << "nao inserir config bairro_empresa";
            }

            if(!query.exec("INSERT INTO config (key, value) VALUES ('cep_empresa', '')")){
                qDebug() << "nao inserir config cep_empresa";
            }


            if(!query.exec("INSERT INTO config (key, value) VALUES ('regime_trib', '')")){
                qDebug() << "nao inserir config regime_trib";
            }
            if(!query.exec("INSERT INTO config (key, value) VALUES ('tp_amb', '')")){
                qDebug() << "nao inserir config tp_amb";
            }

            if(!query.exec("INSERT INTO config (key, value) VALUES ('id_csc', '')")){
                qDebug() << "nao inserir config id_csc";
            }

            if(!query.exec("INSERT INTO config (key, value) VALUES ('csc', '')")){
                qDebug() << "nao inserir config csc";
            }

            if(!query.exec("INSERT INTO config (key, value) VALUES ('caminho_schema', '')")){
                qDebug() << "nao inserir config caminho_schema";
            }


            if(!query.exec("INSERT INTO config (key, value) VALUES ('caminho_certac', '')")){
                qDebug() << "nao inserir config caminho_certac";
            }

            if(!query.exec("INSERT INTO config (key, value) VALUES ('caminho_certificado', '')")){
                qDebug() << "nao inserir config caminho_certificado";
            }
            if(!query.exec("INSERT INTO config (key, value) VALUES ('senha_certificado', '')")){
                qDebug() << "nao inserir config senha_certificado";
            }

            if(!query.exec("INSERT INTO config (key, value) VALUES ('cuf', '')")){
                qDebug() << "nao inserir config cuf";
            }

            if(!query.exec("INSERT INTO config (key, value) VALUES ('cmun', '')")){
                qDebug() << "nao inserir config cmun";
            }

            if(!query.exec("INSERT INTO config (key, value) VALUES ('iest', '')")){
                qDebug() << "nao inserir config iest";
            }

            if(!query.exec("INSERT INTO config (key, value) VALUES ('cnpj_rt', '')")){
                qDebug() << "nao inserir config cnpj_rt";
            }

            if(!query.exec("INSERT INTO config (key, value) VALUES ('nome_rt', '')")){
                qDebug() << "nao inserir config nome_rt";
            }
            if(!query.exec("INSERT INTO config (key, value) VALUES ('email_rt', '')")){
                qDebug() << "nao inserir config email_rt";
            }
            if(!query.exec("INSERT INTO config (key, value) VALUES ('fone_rt', '')")){
                qDebug() << "nao inserir config fone_rt";
            }
            if(!query.exec("INSERT INTO config (key, value) VALUES ('id_csrt', '')")){
                qDebug() << "nao inserir config id_cst";
            }
            if(!query.exec("INSERT INTO config (key, value) VALUES ('hash_csrt', '')")){
                qDebug() << "nao inserir config hash_csrt";
            }
            if(!query.exec("INSERT INTO config (key, value) VALUES ('emit_nf', '0')")){
                qDebug() << "nao inserir config emitnf";
            }
            if(!query.exec("INSERT INTO config (key, value) VALUES ('nnf_homolog', '0')")){
                qDebug() << "nao inserir config nnfhomo";
            }
            if(!query.exec("INSERT INTO config (key, value) VALUES ('nnf_prod', '0')")){
                qDebug() << "nao inserir config nnfprod";
            }
            if(!query.exec("INSERT INTO config (key, value) VALUES ('nnf_homolog_nfe', '0')")){
                qDebug() << "nao inserir config nnfprod";
            }
            if(!query.exec("INSERT INTO config (key, value) VALUES ('nnf_prod_nfe', '0')")){
                qDebug() << "nao inserir config nnfprod";
            }
            if(!query.exec("INSERT INTO config (key, value) VALUES ('ncm_padrao', '00000000')")){
                qDebug() << "nao inserir config ncm_prod";
            }
            if(!query.exec("INSERT INTO config (key, value) VALUES ('csosn_padrao', '102')")){
                qDebug() << "nao inserir config csosn_padrao";
            }
            if(!query.exec("INSERT INTO config (key, value) VALUES ('pis_padrao', '49')")){
                qDebug() << "nao inserir config pis_padrao";
            }
            if(!query.exec("INSERT INTO config (key, value) VALUES ('cest_padrao', '')")){
                qDebug() << "nao inserir config cest_padrao";
            }

            if(DatabaseConnection_service::isPostgres()){
                if (!query.exec(
                        "CREATE TABLE IF NOT EXISTS notas_fiscais ("
                        "id SERIAL PRIMARY KEY, "
                        "cstat TEXT, "
                        "nnf INTEGER NOT NULL, "
                        "serie TEXT NOT NULL, "
                        "modelo TEXT NOT NULL DEFAULT '65',"
                        "tp_amb BOOLEAN, "
                        "xml_path TEXT, "
                        "valor_total DECIMAL(10,2), "
                        "atualizado_em TIMESTAMP DEFAULT CURRENT_TIMESTAMP, "
                        "id_venda INTEGER, "
                        "FOREIGN KEY (id_venda) REFERENCES vendas2(id)"
                        ")"
                        )) {
                    qDebug() << "Erro ao criar tabela notas_fiscais:" << query.lastError().text();
                }
            }else{
                if (!query.exec(
                        "CREATE TABLE IF NOT EXISTS notas_fiscais ("
                        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                        "cstat TEXT, "
                        "nnf INTEGER NOT NULL, "
                        "serie TEXT NOT NULL, "
                        "modelo TEXT NOT NULL DEFAULT '65',"
                        "tp_amb BOOLEAN, "
                        "xml_path TEXT, "
                        "valor_total DECIMAL(10,2), "
                        "atualizado_em DATETIME DEFAULT CURRENT_TIMESTAMP, "
                        "id_venda INTEGER, "
                        "FOREIGN KEY (id_venda) REFERENCES vendas2(id)"
                        ")"
                        )) {
                    qDebug() << "Erro ao criar tabela notas_fiscais:" << query.lastError().text();
                }
            }


            // Adicionar colunas à tabela produtos
            QStringList alterStatements = {
                "ALTER TABLE produtos ADD COLUMN un_comercial TEXT",
                "ALTER TABLE produtos ADD COLUMN preco_fornecedor DECIMAL(10,2) NULL",
                "ALTER TABLE produtos ADD COLUMN porcent_lucro REAL",
                "ALTER TABLE produtos ADD COLUMN ncm VARCHAR(8) DEFAULT '00000000'",
                "ALTER TABLE produtos ADD COLUMN cest TEXT NULL",
                "ALTER TABLE produtos ADD COLUMN aliquota_imposto REAL NULL",
                "ALTER TABLE produtos ADD COLUMN csosn VARCHAR(5)",
                "ALTER TABLE produtos ADD COLUMN pis VARCHAR(5)",
                "ALTER TABLE produtos ADD COLUMN local TEXT NULL",
                "ALTER TABLE clientes ADD COLUMN numero_end VARCHAR(10)",
                "ALTER TABLE clientes ADD COLUMN bairro TEXT",
                "ALTER TABLE clientes ADD COLUMN xMun TEXT",
                "ALTER TABLE clientes ADD COLUMN cMun TEXT",
                "ALTER TABLE clientes ADD COLUMN uf VARCHAR(3)",
                "ALTER TABLE clientes ADD COLUMN cep TEXT",
                "ALTER TABLE clientes ADD COLUMN indIEDest REAL",
                "ALTER TABLE clientes ADD COLUMN ie TEXT"
            };
            bool hasErrors = false;

            foreach (const QString &sql, alterStatements) {
                if (!query.exec(sql)) {
                    qDebug() << "Erro ao executar:" << sql << ":" << query.lastError().text();
                    hasErrors = true;
                }
            }

            // Só atualiza as colunas se todas foram criadas com sucesso

            if (!hasErrors) {

                query.prepare("UPDATE produtos SET porcent_lucro = :porcent");
                query.bindValue(":porcent", configDTO.porcentLucroFinanceiro);
                if (!query.exec()) {
                    qDebug() << "Erro ao atualizar porcent_lucro:" << query.lastError().text();
                    hasErrors = true;
                }

                if (!query.exec("UPDATE produtos SET un_comercial = 'UN'")) {
                    qDebug() << "Erro ao atualizar un_comercial:" << query.lastError().text();
                    hasErrors = true;
                }
                if (!query.exec("UPDATE produtos SET csosn = '102'")) {
                    qDebug() << "Erro ao atualizar csosn:" << query.lastError().text();
                    hasErrors = true;
                }
                if (!query.exec("UPDATE produtos SET pis = '49'")) {
                    qDebug() << "Erro ao atualizar pis:" << query.lastError().text();
                    hasErrors = true;
                }
            }

            // Atualizar versão do schema se tudo correu bem
            if (!hasErrors) {
                if (!setSchemaVersion(5)) {
                    qDebug() << "Erro ao atualizar user_version:" << query.lastError().text();
                    hasErrors = true;
                }
            }

            // Finalizar transação
            if (!hasErrors) {
                if (!db.commit()) {
                    qDebug() << "Error: unable to commit transaction";
                    db.rollback();
                } else {
                    dbSchemaVersion = 5;
                }
            } else {
                db.rollback();
                qDebug() << "Transação revertida devido a erros";
            }

            dbSchemaVersion = 5;

            break;
        }
        case 5:
        {
            // comecar transacao
            if (!db.transaction()) {
                qDebug() << "Error: unable to start transaction";
            }

            QSqlQuery query(db);
            QStringList alterStatements;
            if(DatabaseConnection_service::isPostgres()){
                // Adicionar colunas à tabela produtos
                 alterStatements = {
                    "ALTER TABLE notas_fiscais ADD COLUMN cnpjemit TEXT",
                    "ALTER TABLE notas_fiscais ADD COLUMN chnfe TEXT",
                    "ALTER TABLE notas_fiscais ADD COLUMN nprot TEXT",
                    "ALTER TABLE notas_fiscais ADD COLUMN cuf TEXT",
                    "CREATE TABLE eventos_fiscais(id SERIAL NOT NULL PRIMARY KEY, tipo_evento TEXT,"
                    "id_lote INTEGER, cstat TEXT, justificativa TEXT, codigo TEXT, xml_path TEXT,"
                    "nprot TEXT, id_nf INTEGER, atualizado_em TIMESTAMP DEFAULT CURRENT_TIMESTAMP, FOREIGN KEY "
                    "(id_nf) REFERENCES notas_fiscais(id))",
                    "INSERT INTO config (key, value) VALUES ('usar_ibs', '0')",
                    "ALTER TABLE notas_fiscais ADD COLUMN finalidade TEXT",
                    "ALTER TABLE notas_fiscais ADD COLUMN saida BOOL",
                    "ALTER TABLE notas_fiscais ADD COLUMN id_nf_ref INTEGER",
                    "UPDATE notas_fiscais SET saida = true",
                    "UPDATE notas_fiscais SET finalidade = 'NORMAL'"
                };

            }else{
                // Adicionar colunas à tabela produtos
                 alterStatements = {
                    "ALTER TABLE notas_fiscais ADD COLUMN cnpjemit TEXT",
                    "ALTER TABLE notas_fiscais ADD COLUMN chnfe TEXT",
                    "ALTER TABLE notas_fiscais ADD COLUMN nprot TEXT",
                    "ALTER TABLE notas_fiscais ADD COLUMN cuf TEXT",
                    "CREATE TABLE eventos_fiscais(id INTEGER NOT NULL UNIQUE PRIMARY KEY AUTOINCREMENT, tipo_evento TEXT,"
                    "id_lote INTEGER, cstat TEXT, justificativa TEXT, codigo TEXT, xml_path TEXT,"
                    "nprot TEXT, id_nf INTEGER, atualizado_em DATETIME DEFAULT CURRENT_TIMESTAMP, FOREIGN KEY "
                    "(id_nf) REFERENCES notas_fiscais(id))",
                    "INSERT INTO config (key, value) VALUES ('usar_ibs', '0')",
                    "ALTER TABLE notas_fiscais ADD COLUMN finalidade TEXT",
                    "ALTER TABLE notas_fiscais ADD COLUMN saida BOOL",
                    "ALTER TABLE notas_fiscais ADD COLUMN id_nf_ref INTEGER",
                    "UPDATE notas_fiscais SET saida = 1",
                    "UPDATE notas_fiscais SET finalidade = 'NORMAL'"
                };
            }

            foreach (const QString &sql, alterStatements) {
                if (!query.exec(sql)) {
                    qDebug() << "Erro ao executar:" << sql << ":" << query.lastError().text();
                }
            }

            // Atualizar versão do schema se tudo correu bem
            if (!setSchemaVersion(6)) {
                qDebug() << "Erro ao atualizar user_version:" << query.lastError().text();
            }

            // Finalizar transação
            if (!db.commit()) {
                qDebug() << "Error: unable to commit transaction";
                db.rollback();
            } else {
                dbSchemaVersion = 6;
                emit dbVersao6();

            }

            break;
        }
        case 6:
        {
            // comecar transacao
            if (!db.transaction()) {
                qDebug() << "Error: unable to start transaction";
            }
            qDebug() << "atualizou para versao 7";

            QStringList dataLocations = QStandardPaths::standardLocations(QStandardPaths::AppDataLocation);
            bool found = false;
            QString caminhoPastaSchemas;

            for (const QString &basePath : dataLocations) {
                QString candidate = basePath + "/recursos/NFeSchemas";
                qDebug() << "Verificando:" << candidate;

                QDir dir(candidate);
                if (dir.exists()) {
                    caminhoPastaSchemas = candidate;
                    found = true;
                    break;
                }
            }



            QDateTime dataIngles = QDateTime::currentDateTime();
            QString dataFormatada = dataIngles.toString("yyyy-MM-dd HH:mm:ss");
            QSqlQuery query(db);

            QStringList alterStatements;
            if(DatabaseConnection_service::isPostgres()){
                alterStatements = {
                    "ALTER TABLE notas_fiscais ADD COLUMN dhemi TEXT",
                    "ALTER TABLE notas_fiscais ADD COLUMN id_emissorcliente INTEGER",
                    "UPDATE notas_fiscais SET dhemi = atualizado_em::TEXT",
                    "CREATE TABLE IF NOT EXISTS dfe_info(id SERIAL PRIMARY KEY "
                    ", ult_nsu TEXT, data_modificado TEXT, identificacao TEXT) ",
                    "INSERT INTO dfe_info (ult_nsu, data_modificado, identificacao) VALUES "
                    "('0', '2025-12-01 00:01:00', 'consulta_xml')",
                    "INSERT INTO dfe_info (ult_nsu, data_modificado, identificacao) VALUES "
                    "('0', '2025-12-01 00:00:00', 'consulta_resumo')",
                    "CREATE TABLE produtos_nota (id	SERIAL PRIMARY KEY, quantidade REAL, "
                    "descricao	TEXT, preco	NUMERIC, codigo_barras	TEXT, un_comercial	TEXT, "
                    "ncm	TEXT, csosn	INTEGER, pis	INTEGER, cfop TEXT, "
                    "aliquota_imposto REAL, nitem INTEGER, id_nf INTEGER, status TEXT, "
                    "cst_icms TEXT, tem_st BOOLEAN, id_nfDevol INTEGER, adicionado BOOLEAN"
                    ")",
                    "INSERT INTO config (key, value) VALUES ('email_cliente', '')",
                    "INSERT INTO config (key, value) VALUES ('email_nome', '')",
                    "INSERT INTO config (key, value) VALUES ('email_smtp', '')",
                    "INSERT INTO config (key, value) VALUES ('email_conta', '')",
                    "INSERT INTO config (key, value) VALUES ('email_usuario', '')",
                    "INSERT INTO config (key, value) VALUES ('email_senha', '')",
                    "INSERT INTO config (key, value) VALUES ('email_porta', '')",
                    "INSERT INTO config (key, value) VALUES ('email_ssl', '0')",
                    "INSERT INTO config (key, value) VALUES ('email_tls', '0')",
                    "INSERT INTO config (key, value) VALUES ('contador_nome', '')",
                    "INSERT INTO config (key, value) VALUES ('contador_email', '')",

                };
            }else{
                alterStatements = {
                    "ALTER TABLE notas_fiscais ADD COLUMN dhemi TEXT",
                    "ALTER TABLE notas_fiscais ADD COLUMN id_emissorcliente INTEGER",
                    "UPDATE notas_fiscais SET dhemi = atualizado_em",
                    "CREATE TABLE IF NOT EXISTS dfe_info(id INTEGER NOT NULL UNIQUE PRIMARY KEY "
                    "AUTOINCREMENT, ult_nsu TEXT, data_modificado TEXT, identificacao TEXT) ",
                    "INSERT INTO dfe_info (ult_nsu, data_modificado, identificacao) VALUES "
                    "(0, '2025-12-01 00:01:00', 'consulta_xml')",
                    "INSERT INTO dfe_info (ult_nsu, data_modificado, identificacao) VALUES "
                    "(0, '2025-12-01 00:00:00', 'consulta_resumo')",
                    "CREATE TABLE produtos_nota (id	INTEGER NOT NULL UNIQUE, quantidade	REAL, "
                    "descricao	TEXT, preco	NUMERIC, codigo_barras	TEXT, un_comercial	TEXT, "
                    "ncm	TEXT, csosn	INTEGER, pis	INTEGER, cfop TEXT, "
                    "aliquota_imposto REAL, nitem INTEGER, id_nf INTEGER, status TEXT, "
                    "cst_icms TEXT, tem_st BOOLEAN, id_nfDevol INTEGER, adicionado BOOLEAN, "
                    "PRIMARY KEY(id AUTOINCREMENT))",
                    "INSERT INTO config (key, value) VALUES ('email_cliente', '')",
                    "INSERT INTO config (key, value) VALUES ('email_nome', '')",
                    "INSERT INTO config (key, value) VALUES ('email_smtp', '')",
                    "INSERT INTO config (key, value) VALUES ('email_conta', '')",
                    "INSERT INTO config (key, value) VALUES ('email_usuario', '')",
                    "INSERT INTO config (key, value) VALUES ('email_senha', '')",
                    "INSERT INTO config (key, value) VALUES ('email_porta', '')",
                    "INSERT INTO config (key, value) VALUES ('email_ssl', '0')",
                    "INSERT INTO config (key, value) VALUES ('email_tls', '0')",
                    "INSERT INTO config (key, value) VALUES ('contador_nome', '')",
                    "INSERT INTO config (key, value) VALUES ('contador_email', '')",

                };
            }

            foreach (const QString &sql, alterStatements) {
                if (!query.exec(sql)) {
                    qDebug() << "Erro ao executar:" << sql << ":" << query.lastError().text();
                }
            }

            //atualizar o caminho da pasta schema correto para cada OS
            query.prepare("UPDATE config SET value = :schemapath WHERE key = 'caminho_schema'");
            query.bindValue(":schemapath", caminhoPastaSchemas);
            if(!query.exec()){
                qDebug() << "query update config pasta schemas nao rodou";
            }

            // Atualizar versão do schema se tudo correu bem
            if (!setSchemaVersion(7)) {
                qDebug() << "Erro ao atualizar user_version:" << query.lastError().text();
            }

            // Finalizar transação
            if (!db.commit()) {
                qDebug() << "Error: unable to commit transaction";
                db.rollback();
            } else {
                dbSchemaVersion = 7;
                emit dbVersao7();
            }

            break;

        }
        case 7:
        {
            if (!db.transaction()) {
                qDebug() << "Error: unable to start transaction";
                break;
            }

            qDebug() << "Atualizando para versao 8";

            QSqlQuery query(db);

            auto execQuery = [&](const QString &sql) -> bool {
                if (!query.exec(sql)) {
                    qDebug() << "ERRO SQL:" << sql;
                    qDebug() << "Detalhes:" << query.lastError().text();
                    return false;
                }
                return true;
            };

            bool ok = true;

            if(DatabaseConnection_service::isPostgres()){
                // clientes
                ok &= execQuery("ALTER TABLE clientes ADD COLUMN adicionado_em TIMESTAMP");
                ok &= execQuery("ALTER TABLE clientes ADD COLUMN atualizado_em TIMESTAMP");
                ok &= execQuery("UPDATE clientes SET adicionado_em = CURRENT_TIMESTAMP, atualizado_em = CURRENT_TIMESTAMP");

                // entradas_vendas
                ok &= execQuery("ALTER TABLE entradas_vendas ADD COLUMN adicionado_em TIMESTAMP");
                ok &= execQuery("ALTER TABLE entradas_vendas ADD COLUMN atualizado_em TIMESTAMP");
                ok &= execQuery("UPDATE entradas_vendas SET adicionado_em = CURRENT_TIMESTAMP, atualizado_em = CURRENT_TIMESTAMP");

                // eventos_fiscais
                ok &= execQuery("ALTER TABLE eventos_fiscais ADD COLUMN adicionado_em TIMESTAMP");
                ok &= execQuery("UPDATE eventos_fiscais SET adicionado_em = atualizado_em");

                // notas_fiscais
                ok &= execQuery("ALTER TABLE notas_fiscais ADD COLUMN adicionado_em TIMESTAMP");
                ok &= execQuery("UPDATE notas_fiscais SET adicionado_em = atualizado_em");

                // produtos
                ok &= execQuery("ALTER TABLE produtos ADD COLUMN adicionado_em TIMESTAMP");
                ok &= execQuery("ALTER TABLE produtos ADD COLUMN atualizado_em TIMESTAMP");
                ok &= execQuery("UPDATE produtos SET adicionado_em = CURRENT_TIMESTAMP, atualizado_em = CURRENT_TIMESTAMP");

                // produtos_nota
                ok &= execQuery("ALTER TABLE produtos_nota ADD COLUMN adicionado_em TIMESTAMP");
                ok &= execQuery("ALTER TABLE produtos_nota ADD COLUMN atualizado_em TIMESTAMP");
                ok &= execQuery("UPDATE produtos_nota SET adicionado_em = CURRENT_TIMESTAMP, atualizado_em = CURRENT_TIMESTAMP");

                // produtos_vendidos
                ok &= execQuery("ALTER TABLE produtos_vendidos ADD COLUMN adicionado_em TIMESTAMP");
                ok &= execQuery("ALTER TABLE produtos_vendidos ADD COLUMN atualizado_em TIMESTAMP");
                ok &= execQuery("ALTER TABLE produtos_vendidos ADD COLUMN emitido_nf INTEGER DEFAULT 0");
                ok &= execQuery("UPDATE produtos_vendidos SET adicionado_em = CURRENT_TIMESTAMP, atualizado_em = CURRENT_TIMESTAMP");

                // vendas2
                ok &= execQuery("ALTER TABLE vendas2 ADD COLUMN adicionado_em TIMESTAMP");
                ok &= execQuery("ALTER TABLE vendas2 ADD COLUMN atualizado_em TIMESTAMP");
                ok &= execQuery("UPDATE vendas2 SET adicionado_em = data_hora, atualizado_em = data_hora");
            }else{
                // clientes
                ok &= execQuery("ALTER TABLE clientes ADD COLUMN adicionado_em TIMESTAMP");
                ok &= execQuery("ALTER TABLE clientes ADD COLUMN atualizado_em TIMESTAMP");
                ok &= execQuery("UPDATE clientes SET adicionado_em = CURRENT_TIMESTAMP, atualizado_em = CURRENT_TIMESTAMP");

                // entradas_vendas
                ok &= execQuery("ALTER TABLE entradas_vendas ADD COLUMN adicionado_em TIMESTAMP");
                ok &= execQuery("ALTER TABLE entradas_vendas ADD COLUMN atualizado_em TIMESTAMP");
                ok &= execQuery("UPDATE entradas_vendas SET adicionado_em = CURRENT_TIMESTAMP, atualizado_em = CURRENT_TIMESTAMP");

                // eventos_fiscais
                ok &= execQuery("ALTER TABLE eventos_fiscais ADD COLUMN adicionado_em TIMESTAMP");
                ok &= execQuery("UPDATE eventos_fiscais SET adicionado_em = atualizado_em");

                // notas_fiscais
                ok &= execQuery("ALTER TABLE notas_fiscais ADD COLUMN adicionado_em TIMESTAMP");
                ok &= execQuery("UPDATE notas_fiscais SET adicionado_em = atualizado_em");

                // produtos
                ok &= execQuery("ALTER TABLE produtos ADD COLUMN adicionado_em TIMESTAMP");
                ok &= execQuery("ALTER TABLE produtos ADD COLUMN atualizado_em TIMESTAMP");
                ok &= execQuery("UPDATE produtos SET adicionado_em = CURRENT_TIMESTAMP, atualizado_em = CURRENT_TIMESTAMP");

                // produtos_nota
                ok &= execQuery("ALTER TABLE produtos_nota ADD COLUMN adicionado_em TIMESTAMP");
                ok &= execQuery("ALTER TABLE produtos_nota ADD COLUMN atualizado_em TIMESTAMP");
                ok &= execQuery("UPDATE produtos_nota SET adicionado_em = CURRENT_TIMESTAMP, atualizado_em = CURRENT_TIMESTAMP");

                // produtos_vendidos
                ok &= execQuery("ALTER TABLE produtos_vendidos ADD COLUMN adicionado_em TIMESTAMP");
                ok &= execQuery("ALTER TABLE produtos_vendidos ADD COLUMN atualizado_em TIMESTAMP");
                ok &= execQuery("ALTER TABLE produtos_vendidos ADD COLUMN emitido_nf INTEGER DEFAULT 0");
                ok &= execQuery("UPDATE produtos_vendidos SET adicionado_em = CURRENT_TIMESTAMP, atualizado_em = CURRENT_TIMESTAMP");

                // vendas2
                ok &= execQuery("ALTER TABLE vendas2 ADD COLUMN adicionado_em TIMESTAMP");
                ok &= execQuery("ALTER TABLE vendas2 ADD COLUMN atualizado_em TIMESTAMP");
                ok &= execQuery("UPDATE vendas2 SET adicionado_em = data_hora, atualizado_em = data_hora");
            }


            if (ok) {
                ok &= setSchemaVersion(8);
            }

            if (!ok) {
                qDebug() << "Erro durante migracao. Fazendo rollback.";
                db.rollback();
            } else if (!db.commit()) {
                qDebug() << "Erro ao dar commit:" << db.lastError().text();
                db.rollback();
            } else {
                dbSchemaVersion = 8;
                qDebug() << "Migracao para versao 8 concluida com sucesso.";
            }

            break;
        }
        case 8:
        {
            // schema versao 8 atualizar para a versao 9
            // Migrar configurações da tabela config do banco de dados para o arquivo .ini

            if (!db.transaction()) {
                qDebug() << "Error: unable to start transaction";
                break;
            }

            qDebug() << "Atualizando para versao 9: migrando config para .ini";

            // Mapeamento de chave DB -> grupo/chave INI
            QMap<QString, QString> keyToIni = {
                // empresa
                {"nome_empresa",        "empresa/nome_empresa"},
                {"nfant_empresa",       "empresa/nfant_empresa"},
                {"endereco_empresa",    "empresa/endereco_empresa"},
                {"numero_empresa",      "empresa/numero_empresa"},
                {"bairro_empresa",      "empresa/bairro_empresa"},
                {"cep_empresa",         "empresa/cep_empresa"},
                {"cidade_empresa",      "empresa/cidade_empresa"},
                {"estado_empresa",      "empresa/estado_empresa"},
                {"email_empresa",       "empresa/email_empresa"},
                {"telefone_empresa",    "empresa/telefone_empresa"},
                {"cnpj_empresa",        "empresa/cnpj_empresa"},
                {"caminho_logo_empresa","empresa/caminho_logo_empresa"},
                // fiscal
                {"regime_trib",         "fiscal/regime_trib"},
                {"tp_amb",              "fiscal/tp_amb"},
                {"id_csc",              "fiscal/id_csc"},
                {"csc",                 "fiscal/csc"},
                {"caminho_schema",      "fiscal/caminho_schema"},
                {"caminho_certac",      "fiscal/caminho_certac"},
                {"caminho_certificado", "fiscal/caminho_certificado"},
                {"senha_certificado",   "fiscal/senha_certificado"},
                {"cuf",                 "fiscal/cuf"},
                {"cmun",                "fiscal/cmun"},
                {"iest",                "fiscal/iest"},
                {"cnpj_rt",             "fiscal/cnpj_rt"},
                {"nome_rt",             "fiscal/nome_rt"},
                {"email_rt",            "fiscal/email_rt"},
                {"fone_rt",             "fiscal/fone_rt"},
                {"id_csrt",             "fiscal/id_csrt"},
                {"hash_csrt",           "fiscal/hash_csrt"},
                {"emit_nf",             "fiscal/emit_nf"},
                {"usar_ibs",            "fiscal/usar_ibs"},
                {"nnf_homolog",         "fiscal/nnf_homolog"},
                {"nnf_prod",            "fiscal/nnf_prod"},
                {"nnf_homolog_nfe",     "fiscal/nnf_homolog_nfe"},
                {"nnf_prod_nfe",        "fiscal/nnf_prod_nfe"},
                // produto
                {"ncm_padrao",          "produto/ncm_padrao"},
                {"csosn_padrao",        "produto/csosn_padrao"},
                {"pis_padrao",          "produto/pis_padrao"},
                {"cest_padrao",         "produto/cest_padrao"},
                // financeiro
                {"porcent_lucro",       "financeiro/porcent_lucro"},
                {"taxa_debito",         "financeiro/taxa_debito"},
                {"taxa_credito",        "financeiro/taxa_credito"},
                // email
                {"email_nome",          "email/email_nome"},
                {"email_smtp",          "email/email_smtp"},
                {"email_conta",         "email/email_conta"},
                {"email_usuario",       "email/email_usuario"},
                {"email_senha",         "email/email_senha"},
                {"email_porta",         "email/email_porta"},
                {"email_ssl",           "email/email_ssl"},
                {"email_tls",           "email/email_tls"},
                // contador
                {"contador_nome",       "contador/contador_nome"},
                {"contador_email",      "contador/contador_email"},
            };

            QSqlQuery query(db);
            bool ok = true;

            if (!query.exec("SELECT key, value FROM config")) {
                qDebug() << "Erro ao ler tabela config:" << query.lastError().text();
                db.rollback();
                break;
            }

            QSettings s(AppPath_service::configPath(), QSettings::IniFormat);

            while (query.next()) {
                QString key   = query.value(0).toString();
                QString value = query.value(1).toString();

                if (keyToIni.contains(key)) {
                    s.setValue(keyToIni.value(key), value);
                } else {
                    qDebug() << "Chave config nao mapeada para .ini:" << key;
                }
            }

            s.sync();
            if (s.status() != QSettings::NoError) {
                qDebug() << "Erro ao gravar .ini durante migracao para versao 9";
                ok = false;
            }

            query.finish();

            if (ok && !query.exec("DROP TABLE config")) {
                qDebug() << "Erro ao dropar tabela config:" << query.lastError().text();
                ok = false;
            }

            if (ok && !setSchemaVersion(9)) {
                qDebug() << "Erro ao atualizar user_version para 9:" << query.lastError().text();
                ok = false;
            }

            if (!ok) {
                db.rollback();
                qDebug() << "Migracao para versao 9 revertida devido a erros.";
            } else if (!db.commit()) {
                qDebug() << "Erro ao dar commit na migracao 9:" << db.lastError().text();
                db.rollback();
            } else {
                dbSchemaVersion = 9;
                qDebug() << "Migracao para versao 9 concluida: config migrada para .ini.";
                emit dbVersao9();
            }

            break;
        }
        case 9:
        {
            // schema versao 8 atualizar para a versao 9
            // Migrar configurações da tabela config do banco de dados para o arquivo .ini

            if (!db.transaction()) {
                qDebug() << "Error: unable to start transaction";
                break;
            }
            qDebug() << "Atualizando para versao 10: migrando appdata config para .config";
            // Caminho antigo (exemplo manual)

            QString oldDirPath = AppPath_service::appDataPath();

            QString newDirPath = AppPath_service::generalConfigPath();

            QDir oldDir(oldDirPath);
            if (!oldDir.exists()) {
                qDebug() << "Pasta antiga não existe.";
                db.rollback();
                break;
            }

            QStringList filters;
            filters << "*.ini";

            QFileInfoList files = oldDir.entryInfoList(filters, QDir::Files);

            for (const QFileInfo &fileInfo : files) {
                QString oldFilePath = fileInfo.absoluteFilePath();

                QString fileName = fileInfo.fileName();

                if (fileName.compare("acbr_config.ini", Qt::CaseInsensitive) == 0) {
                    fileName = "acbrnfe_config.ini"; // (corrigi o typo "congfig")
                }

                QString newFilePath = newDirPath + "/" + fileName;

                if (QFile::exists(newFilePath)) {
                    qDebug() << "Arquivo já existe, ignorando:" << fileName;
                    continue;
                }

                if (QFile::copy(oldFilePath, newFilePath)) {
                    qDebug() << "Copiado:" << fileName;
                    QFile::remove(oldFilePath);
                } else {
                    qDebug() << "Erro ao copiar:" << fileName;
                }
            }
            QSqlQuery query(db);
            if (!setSchemaVersion(10)) {
                qDebug() << "Erro ao atualizar user_version para 10:" << query.lastError().text();
                db.rollback();
                break;
            }
            if (!db.commit()) {
                qDebug() << "Erro ao dar commit!";
            }


            dbSchemaVersion = 10;
            qDebug() << "Migracao para versao 9 concluida: config migrada para .ini.";
            emit dbVersao10();
        }
        case 10:
        {
            if (!db.transaction()) {
                qDebug() << "Error: unable to start transaction";
                break;
            }
            qDebug() << "Atualizando para versao 11: criando tabela rascunho_venda e removendo configs antigas";

            // Remover .ini da pasta antiga (appdata) — ja foram copiados para .config na versao 10
            QString oldDirPath = AppPath_service::appDataPath();
            QDir oldDir(oldDirPath);

            if (oldDir.exists()) {
                QFileInfoList files = oldDir.entryInfoList(QStringList() << "*.ini", QDir::Files);
                for (const QFileInfo &fileInfo : files) {
                    if (!QFile::remove(fileInfo.absoluteFilePath())) {
                        qDebug() << "Erro ao remover arquivo antigo:" << fileInfo.fileName();
                    } else {
                        qDebug() << "Removido da pasta antiga:" << fileInfo.fileName();
                    }
                }
            } else {
                qDebug() << "Pasta antiga nao existe, nada a remover.";
            }

            QSqlQuery query(db);

            bool ok;
            if(DatabaseConnection_service::isPostgres()){
                ok = query.exec(
                    "CREATE TABLE IF NOT EXISTS rascunho_venda ("
                    "  id                   SERIAL PRIMARY KEY,"
                    "  id_cliente           INTEGER DEFAULT -1,"
                    "  cpf_manual           TEXT    DEFAULT '',"
                    "  data_hora            TEXT    DEFAULT '',"
                    "  produtos_json        TEXT    DEFAULT '[]',"
                    "  forma_pagamento      TEXT    DEFAULT '',"
                    "  desconto             TEXT    DEFAULT '0',"
                    "  taxa                 TEXT    DEFAULT '0',"
                    "  recebido             TEXT    DEFAULT '0',"
                    "  desconto_porcentagem INTEGER DEFAULT 0,"
                    "  modelo_nf            INTEGER DEFAULT 0,"
                    "  emitir_todos         INTEGER DEFAULT 0,"
                    "  atualizado_em        TEXT    DEFAULT ''"
                    ")"
                    );
            }else{
                ok = query.exec(
                    "CREATE TABLE IF NOT EXISTS rascunho_venda ("
                    "  id                   INTEGER PRIMARY KEY,"
                    "  id_cliente           INTEGER DEFAULT -1,"
                    "  cpf_manual           TEXT    DEFAULT '',"
                    "  data_hora            TEXT    DEFAULT '',"
                    "  produtos_json        TEXT    DEFAULT '[]',"
                    "  forma_pagamento      TEXT    DEFAULT '',"
                    "  desconto             TEXT    DEFAULT '0',"
                    "  taxa                 TEXT    DEFAULT '0',"
                    "  recebido             TEXT    DEFAULT '0',"
                    "  desconto_porcentagem INTEGER DEFAULT 0,"
                    "  modelo_nf            INTEGER DEFAULT 0,"
                    "  emitir_todos         INTEGER DEFAULT 0,"
                    "  atualizado_em        TEXT    DEFAULT ''"
                    ")"
                    );
            }

            if (!ok) {
                qDebug() << "Erro ao criar rascunho_venda:" << query.lastError().text();
                db.rollback();
                break;
            }
            if (!setSchemaVersion(11)) {
                qDebug() << "Erro ao atualizar user_version para 11:" << query.lastError().text();
                db.rollback();
                break;
            }
            if (!db.commit()) {
                qDebug() << "Erro ao dar commit:" << db.lastError().text();
                db.rollback();
                break;
            }
            dbSchemaVersion = 11;
            qDebug() << "Migracao para versao 11 concluida.";
            emit dbVersao11();
            break;
        }
        case 11:
        {
            if (!db.transaction()) {
                qDebug() << "Error: unable to start transaction";
                break;
            }
            qDebug() << "Atualizando para versao 12: fazendo a correção e limpeza do banco de dados.";


            if(DatabaseConnection_service::isPostgres()){
                if(!executarArquivoSql(":/sql-queries/migration12-postgre.sql")){
                    qDebug() << "Não executou migração 12 por arquivo .sql";
                }else{
                    qDebug() << "executou arquivo .sql migração 12";
                }
            }else{
                if(!executarArquivoSql(":/sql-queries/migration12.sql")){
                    qDebug() << "Não executou migração 12 por arquivo .sql";
                }else{
                    qDebug() << "executou arquivo .sql migração 12";
                }
            }


            if (!setSchemaVersion(12)) {
                qDebug() << "Erro ao atualizar user_version para 12:" << query.lastError().text();
                db.rollback();
                break;
            }
            if (!db.commit()) {
                qDebug() << "Erro ao dar commit:" << db.lastError().text();
                db.rollback();
                break;
            }
            dbSchemaVersion = 12;
            qDebug() << "Migracao para versao 12 concluida.";
            // emit dbVersao11();
            break;
        }
        case 12:
        {
            if (!db.transaction()) {
                qDebug() << "Error: unable to start transaction";
                break;
            }
            qDebug() << "Atualizando para versao 13: corrigindo caminhos relativos de xmlpath.";
            QSqlQuery query(db);
            qDebug() << "É Postgre?: " << DatabaseConnection_service::isPostgres();

            if(DatabaseConnection_service::isPostgres()){

                if(!query.exec("UPDATE notas_fiscais SET xml_path = substring(xml_path FROM 'xmlNf/.*') "
                                "WHERE xml_path LIKE '%xmlNf/%'")){
                    qDebug() << "Não executou query postgre migração 13";
                }else{
                    qDebug() << "executou query notas_fiscais migração 13";
                }
                if(!query.exec("UPDATE eventos_fiscais SET xml_path = substring(xml_path FROM 'xmlNf/.*') "
                                "WHERE xml_path LIKE '%xmlNf/%'")){
                    qDebug() << "Não executou query postgre migração 13";
                }else{
                    qDebug() << "executou query eventos_fiscais migração 13";
                }

            }else{
                if(DatabaseConnection_service::open())
                if(!query.exec("UPDATE notas_fiscais SET xml_path = substr(xml_path, instr(xml_path, "
                                "'xmlNf/')) "
                                "WHERE xml_path LIKE '%xmlNf/%'")){
                    qDebug() << "Não executou query sqlite migração 13: " <<  query.lastError().text();
                }else{
                    qDebug() << "executou query notas_fiscais migração 13";
                }
                if(!query.exec("UPDATE eventos_fiscais SET xml_path = substr(xml_path, instr(xml_path, "
                                "'xmlNf/')) "
                                "WHERE xml_path LIKE '%xmlNf/%'")){
                    qDebug() << "Não executou query postgre migração 13" <<  query.lastError().text();
                }else{
                    qDebug() << "executou query eventos_fiscais migração 13";
                }
            }


            if (!setSchemaVersion(13)) {
                qDebug() << "Erro ao atualizar user_version para 13:" << query.lastError().text();
                db.rollback();
                break;
            }
            if (!db.commit()) {
                qDebug() << "Erro ao dar commit:" << db.lastError().text();
                db.rollback();
                break;
            }
            dbSchemaVersion = 13;
            qDebug() << "Migracao para versao 13 concluida.";
            emit dbVersao13();
            break;
        }
        case 13:
        {
            if (!db.transaction()) {
                qDebug() << "Error: unable to start transaction";
                break;
            }
            qDebug() << "Atualizando para versao 14: adicionando campos em nota_fiscal, "
                        "clientes e vendas.";
            QSqlQuery query(db);
            qDebug() << "É Postgre?: " << DatabaseConnection_service::isPostgres();

            if(DatabaseConnection_service::isPostgres()){

                //notas fiscais
                if(!query.exec("ALTER TABLE notas_fiscais ADD token_reserva TEXT")){
                    qDebug() << "Não executou query postgre migração 14";
                }else{
                    qDebug() << "executou query notas_fiscais migração 14";
                }
                if(!query.exec("ALTER TABLE notas_fiscais ADD processando_por TEXT")){
                    qDebug() << "Não executou query postgre migração 14";
                }else{
                    qDebug() << "executou query eventos_fiscais migração 14";
                }
                if(!query.exec("ALTER TABLE notas_fiscais ADD processando_ate TIMESTAMP")){
                    qDebug() << "Não executou query postgre migração 14";
                }else{
                    qDebug() << "executou query eventos_fiscais migração 14";
                }
                // clientes

                if(!query.exec("ALTER TABLE clientes ADD observacao TEXT")){
                    qDebug() << "Não executou query postgre migração 14";
                }else{
                    qDebug() << "executou query notas_fiscais migração 14";
                }
                //vendas2
                if(!query.exec("ALTER TABLE vendas2 ADD observacao TEXT")){
                    qDebug() << "Não executou query postgre migração 14";
                }else{
                    qDebug() << "executou query notas_fiscais migração 14";
                }
                if(!query.exec("ALTER TABLE vendas2 ADD lucro numeric(10,2)")){
                    qDebug() << "Não executou query postgre migração 14";
                }else{
                    qDebug() << "executou query vendas2-2 migração 14";
                }

                // rascunho
                if(!query.exec("ALTER TABLE rascunho_venda ADD observacao TEXT")){
                    qDebug() << "Não executou query sqlite migração 14";
                }else{
                    qDebug() << "executou query rascunho migração 14";
                }

            }else{
                //notas fiscais
                if(!query.exec("ALTER TABLE notas_fiscais ADD token_reserva TEXT")){
                    qDebug() << "Não executou query sqlite migração 14";
                }else{
                    qDebug() << "executou query notas_fiscais migração 14";
                }
                if(!query.exec("ALTER TABLE notas_fiscais ADD processando_por TEXT")){
                    qDebug() << "Não executou query sqlite migração 14";
                }else{
                    qDebug() << "executou query eventos_fiscais migração 14";
                }
                if(!query.exec("ALTER TABLE notas_fiscais ADD processando_ate TEXT")){
                    qDebug() << "Não executou query sqlite migração 14";
                }else{
                    qDebug() << "executou query eventos_fiscais migração 14";
                }
                // clientes

                if(!query.exec("ALTER TABLE clientes ADD observacao TEXT")){
                    qDebug() << "Não executou query sqlite migração 14";
                }else{
                    qDebug() << "executou query notas_fiscais migração 14";
                }
                //vendas2
                if(!query.exec("ALTER TABLE vendas2 ADD observacao TEXT")){
                    qDebug() << "Não executou query sqlite migração 14";
                }else{
                    qDebug() << "executou query vendas2 migração 14";
                }
                if(!query.exec("ALTER TABLE vendas2 ADD lucro DECIMAL(10,2)")){
                    qDebug() << "Não executou query sqlite migração 14";
                }else{
                    qDebug() << "executou query vendas2-2 migração 14";
                }

                // rascunho
                if(!query.exec("ALTER TABLE rascunho_venda ADD observacao TEXT")){
                    qDebug() << "Não executou query sqlite migração 14";
                }else{
                    qDebug() << "executou query rascunho migração 14";
                }


            }

            if(!query.exec(R"(
                UPDATE vendas2
                SET lucro =
                    COALESCE((
                        -- sem preco de fornecedor, o custo e estimado tirando a
                        -- porcentagem de lucro do preco de venda cadastrado
                        SELECT SUM(pv.quantidade * (
                                   pv.preco_vendido
                                   - CASE
                                         WHEN p.preco_fornecedor IS NOT NULL
                                              AND p.preco_fornecedor > 0
                                         THEN p.preco_fornecedor
                                         ELSE COALESCE(p.preco, 0)
                                              / (1.0 + COALESCE(p.porcent_lucro, 0) / 100.0)
                                     END))
                        FROM produtos_vendidos pv
                        JOIN produtos p ON p.id = pv.id_produto
                        WHERE pv.id_venda = vendas2.id
                    ), 0)
                    - COALESCE(desconto, 0)
                    - CASE
                          WHEN forma_pagamento IN ('Crédito', 'Débito')
                          THEN (COALESCE(total, 0) - COALESCE(desconto, 0))
                               * COALESCE(taxa, 0) / 100.0
                          ELSE 0
                      END
                WHERE lucro IS NULL
            )")){
                qDebug() << "Erro ao calcular lucro das vendas antigas migração 14:"
                         << query.lastError().text();
                db.rollback();
                break;
            }
            qDebug() << "lucro calculado para" << query.numRowsAffected()
                     << "vendas antigas migração 14";


            if (!setSchemaVersion(14)) {
                qDebug() << "Erro ao atualizar user_version para 14:" << query.lastError().text();
                db.rollback();
                break;
            }
            if (!db.commit()) {
                qDebug() << "Erro ao dar commit:" << db.lastError().text();
                db.rollback();
                break;
            }
            dbSchemaVersion = 14;
            qDebug() << "Migracao para versao 14 concluida.";
            emit dbVersao14();
            break;
        }

        case 14:
        {
            if (!db.transaction()) {
                qDebug() << "Error: unable to start transaction";
                break;
            }
            qDebug() << "Atualizando para versao 15";
            QSqlQuery query(db);
            qDebug() << "É Postgre?: " << DatabaseConnection_service::isPostgres();

            const bool postgres = DatabaseConnection_service::isPostgres();

            if(postgres){
                if(!query.exec("ALTER TABLE rascunho_venda ADD tipo INTEGER NOT NULL "
                                "DEFAULT 0")){
                    qDebug() << "Erro migracao 15:" << query.lastError().text();
                    db.rollback();
                    break;
                }else{
                    qDebug() << "executou query tipo migração 15";
                }
                if(!query.exec("ALTER TABLE rascunho_venda ADD total REAL DEFAULT 0")){
                    qDebug() << "Erro migracao 15:" << query.lastError().text();
                    db.rollback();
                    break;
                }else{
                    qDebug() << "executou query tipo migração 15";
                }
                // if(!query.exec("ALTER TABLE rascunho_venda ADD valor_final REAL DEFAULT 0")){
                //     qDebug() << "Não executou query postgre migração 15";
                // }else{
                //     qDebug() << "executou query tipo migração 15";
                // }
                // if(!query.exec("ALTER TABLE rascunho_venda ADD adicionado_em TEXT DEFAULT ''")){
                //     qDebug() << "Não executou query postgre migração 15";
                // }else{
                //     qDebug() << "executou query tipo migração 15";
                // }
                // CREATE UNIQUE INDEX IF NOT EXISTS idx_rascunho_unico ON rascunho_venda (tipo)
                //     WHERE tipo = 0;
                // CREATE INDEX IF NOT EXISTS idx_rascunho_tipo_data ON rascunho_venda (tipo,
                //                                                                     data_hora);

                // o rascunho antigo era gravado com id = 1 fixo, sem avancar a
                // sequencia; sem isto o primeiro orcamento (INSERT sem id)
                // receberia o id 1 e daria chave duplicada.
                // bancos convertidos do SQLite pelo pgloader: "id INTEGER PRIMARY KEY"
                // (sem AUTOINCREMENT) vira bigint sem sequence/default, e o INSERT
                // sem id de rascunho/orcamento falha com id NULL. Garante a sequence.
                // (se ja houver sequence, p.ex. SERIAL renomeado de rascunho_venda_nova,
                // so ressincroniza o valor dela)
                if(!query.exec(
                    "DO $$ "
                    "DECLARE seq text; "
                    "BEGIN "
                    "  seq := pg_get_serial_sequence('rascunho_venda', 'id'); "
                    "  IF seq IS NULL THEN "
                    "    CREATE SEQUENCE IF NOT EXISTS rascunho_venda_id_seq; "
                    "    ALTER SEQUENCE rascunho_venda_id_seq OWNED BY rascunho_venda.id; "
                    "    ALTER TABLE rascunho_venda ALTER COLUMN id "
                    "      SET DEFAULT nextval('rascunho_venda_id_seq'); "
                    "    seq := 'rascunho_venda_id_seq'; "
                    "  END IF; "
                    "  PERFORM setval(seq, COALESCE((SELECT MAX(id) FROM rascunho_venda), 0) + 1, false); "
                    "END $$")){
                    qDebug() << "Erro migracao 15:" << query.lastError().text();
                    db.rollback();
                    break;
                }else{
                    qDebug() << "executou query sequence migração 15";
                }
            }
            else {
                if (!query.exec("ALTER TABLE rascunho_venda ADD COLUMN tipo INTEGER NOT NULL DEFAULT 0")) {
                    qDebug() << "Erro migracao 15:" << query.lastError().text();

                    db.rollback();
                    break;
                }

                if(!query.exec("ALTER TABLE rascunho_venda ADD total REAL DEFAULT 0")){
                    qDebug() << "Erro migracao 15:" << query.lastError().text();
                    db.rollback();
                    break;
                }else{
                    qDebug() << "executou query total migração 15";
                }


            }

            const QString colunas =
                "  id_cliente      INTEGER NOT NULL,"
                "  data_hora       TEXT    NOT NULL,"
                "  valor           DECIMAL(10,2) NOT NULL DEFAULT 0," // abatido da divida
                "  forma_pagamento TEXT    DEFAULT '',"
                "  taxa            DECIMAL(10,2) DEFAULT 0,"          // % (cartao)
                "  valor_final     DECIMAL(10,2) DEFAULT 0,"          // valor com taxa
                "  valor_recebido  DECIMAL(10,2) DEFAULT 0,"
                "  troco           DECIMAL(10,2) DEFAULT 0,"
                "  observacao      TEXT    DEFAULT ''";

            bool ok = query.exec(postgres
                                     ? "CREATE TABLE IF NOT EXISTS pagamentos_cliente (id SERIAL PRIMARY KEY," + colunas + ")"
                                     : "CREATE TABLE IF NOT EXISTS pagamentos_cliente (id INTEGER PRIMARY KEY AUTOINCREMENT," + colunas + ")")
                      && query.exec("CREATE INDEX IF NOT EXISTS idx_pagamentos_cliente_cliente "
                                    "ON pagamentos_cliente (id_cliente)")
                      && query.exec("ALTER TABLE entradas_vendas ADD COLUMN id_pagamento_cliente INTEGER")
                      && query.exec("CREATE INDEX IF NOT EXISTS idx_entradas_vendas_pagamento "
                                    "ON entradas_vendas (id_pagamento_cliente)");
            if (!ok) {
                qDebug() << "Erro migracao 15:" << query.lastError().text();
                db.rollback();
                break;
            }

            // categorias de produto: poucas categorias, cada produto pode ter varias
            const QString pkCategoria = postgres ? "id SERIAL PRIMARY KEY"
                                                 : "id INTEGER PRIMARY KEY AUTOINCREMENT";
            ok = query.exec("CREATE TABLE IF NOT EXISTS categorias (" + pkCategoria + ", "
                            "nome TEXT NOT NULL UNIQUE)")
                 && query.exec("CREATE TABLE IF NOT EXISTS produto_categorias ("
                               "id_produto INTEGER NOT NULL, "
                               "id_categoria INTEGER NOT NULL, "
                               "PRIMARY KEY (id_produto, id_categoria))")
                 && query.exec("CREATE INDEX IF NOT EXISTS idx_produto_categorias_categoria "
                               "ON produto_categorias (id_categoria)");
            if (!ok) {
                qDebug() << "Erro migracao 15 (categorias):" << query.lastError().text();
                db.rollback();
                break;
            }

            if (!setSchemaVersion(15)) {
                qDebug() << "Erro ao atualizar user_version para 15:" << query.lastError().text();
                db.rollback();
                break;
            }
            if (!db.commit()) {
                qDebug() << "Erro ao dar commit:" << db.lastError().text();
                db.rollback();
                break;
            }
            dbSchemaVersion = 15;
            qDebug() << "Migracao para versao 15 concluida.";
            // emit dbVersao15();
            break;
        }

        }
    }
    qDebug() << "ultima versao schema " <<  dbSchemaLastVersion;

    qDebug() << "versao atual schema" << dbSchemaVersion;
    qDebug() << db.tables();

    db.close();
    return {true, SchemaErro::Nenhum, "erro ao iniciar banco de dados", dbSchemaVersion};

}

