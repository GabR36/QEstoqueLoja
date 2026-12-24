#include "migration_v15.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

bool MigrationV15::aplicar(
    QSqlDatabase &db,
    QString *erro)
{
    QSqlQuery query(db);

    qDebug() << "É Postgre?: " << DatabaseConnection_service::isPostgres();

    const bool postgres = DatabaseConnection_service::isPostgres();

    if(postgres){
        if(!query.exec("ALTER TABLE rascunho_venda ADD tipo INTEGER NOT NULL "
                        "DEFAULT 0")){
            if (erro)
                *erro = query.lastError().text();

            return false;
        }else{
            qDebug() << "executou query tipo migração 15";
        }
        if(!query.exec("ALTER TABLE rascunho_venda ADD total REAL DEFAULT 0")){
            if (erro)
                *erro = query.lastError().text();

            return false;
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
            if (erro)
                *erro = query.lastError().text();

            return false;
        }else{
            qDebug() << "executou query sequence migração 15";
        }
    }
    else {
        if (!query.exec("ALTER TABLE rascunho_venda ADD COLUMN tipo INTEGER NOT NULL DEFAULT 0")) {
            if (erro)
                *erro = query.lastError().text();

            return false;
        }

        if(!query.exec("ALTER TABLE rascunho_venda ADD total REAL DEFAULT 0")){
            if (erro)
                *erro = query.lastError().text();

            return false;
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
        if (erro)
            *erro = query.lastError().text();

        return false;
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
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    return true;
}
