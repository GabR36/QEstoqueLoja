#include "migration_v5.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

bool MigrationV5::aplicar(
    QSqlDatabase &db,
    QString *erro)
{
    QSqlQuery query(db);

    if(!query.exec("INSERT INTO config (key, value) VALUES ('nfant_empresa', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    if(!query.exec("INSERT INTO config (key, value) VALUES ('numero_empresa', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    if(!query.exec("INSERT INTO config (key, value) VALUES ('bairro_empresa', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    if(!query.exec("INSERT INTO config (key, value) VALUES ('cep_empresa', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }


    if(!query.exec("INSERT INTO config (key, value) VALUES ('regime_trib', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }
    if(!query.exec("INSERT INTO config (key, value) VALUES ('tp_amb', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    if(!query.exec("INSERT INTO config (key, value) VALUES ('id_csc', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    if(!query.exec("INSERT INTO config (key, value) VALUES ('csc', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    if(!query.exec("INSERT INTO config (key, value) VALUES ('caminho_schema', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }


    if(!query.exec("INSERT INTO config (key, value) VALUES ('caminho_certac', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    if(!query.exec("INSERT INTO config (key, value) VALUES ('caminho_certificado', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }
    if(!query.exec("INSERT INTO config (key, value) VALUES ('senha_certificado', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    if(!query.exec("INSERT INTO config (key, value) VALUES ('cuf', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    if(!query.exec("INSERT INTO config (key, value) VALUES ('cmun', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    if(!query.exec("INSERT INTO config (key, value) VALUES ('iest', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    if(!query.exec("INSERT INTO config (key, value) VALUES ('cnpj_rt', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    if(!query.exec("INSERT INTO config (key, value) VALUES ('nome_rt', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }
    if(!query.exec("INSERT INTO config (key, value) VALUES ('email_rt', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }
    if(!query.exec("INSERT INTO config (key, value) VALUES ('fone_rt', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }
    if(!query.exec("INSERT INTO config (key, value) VALUES ('id_csrt', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }
    if(!query.exec("INSERT INTO config (key, value) VALUES ('hash_csrt', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }
    if(!query.exec("INSERT INTO config (key, value) VALUES ('emit_nf', '0')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }
    if(!query.exec("INSERT INTO config (key, value) VALUES ('nnf_homolog', '0')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }
    if(!query.exec("INSERT INTO config (key, value) VALUES ('nnf_prod', '0')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }
    if(!query.exec("INSERT INTO config (key, value) VALUES ('nnf_homolog_nfe', '0')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }
    if(!query.exec("INSERT INTO config (key, value) VALUES ('nnf_prod_nfe', '0')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }
    if(!query.exec("INSERT INTO config (key, value) VALUES ('ncm_padrao', '00000000')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }
    if(!query.exec("INSERT INTO config (key, value) VALUES ('csosn_padrao', '102')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }
    if(!query.exec("INSERT INTO config (key, value) VALUES ('pis_padrao', '49')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
    }
    if(!query.exec("INSERT INTO config (key, value) VALUES ('cest_padrao', '')")){
        if (erro)
            *erro = query.lastError().text();

        return false;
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
            if (erro)
                *erro = query.lastError().text();

            return false;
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
            if (erro)
                *erro = query.lastError().text();

            return false;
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

    foreach (const QString &sql, alterStatements) {
        if (!query.exec(sql)) {
            if (erro)
                *erro = query.lastError().text();

            return false;
        }
    }

    query.prepare("UPDATE produtos SET porcent_lucro = :porcent");
    query.bindValue(":porcent", configDTO.porcentLucroFinanceiro);
    if (!query.exec()) {
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    if (!query.exec("UPDATE produtos SET un_comercial = 'UN'")) {
        if (erro)
            *erro = query.lastError().text();

        return false;
    }
    if (!query.exec("UPDATE produtos SET csosn = '102'")) {
        if (erro)
            *erro = query.lastError().text();

        return false;
    }
    if (!query.exec("UPDATE produtos SET pis = '49'")) {
        if (erro)
            *erro = query.lastError().text();

        return false;
    }

    return true;
}
