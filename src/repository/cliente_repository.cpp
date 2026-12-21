#include "cliente_repository.h"
#include "../infra/databaseconnection_service.h"
#include <QSqlQuery>
#include <QSqlError>
#include "../util/datautil.h"

Cliente_repository::Cliente_repository(QObject *parent)
    : QObject{parent}
{
    db = DatabaseConnection_service::db();

}

qlonglong Cliente_repository::contarQuantosRegistrosPorCPFCNPJ(const QString &cpfcnpj){
    if(!DatabaseConnection_service::open()){
        qDebug() << "Erro ao abrir banco de dados contarQuantosRegistros";
        return -1;
    }

    QSqlQuery q(db);

    q.prepare("SELECT COUNT(*) FROM clientes WHERE cpf = :cpf");
    q.bindValue(":cpf", cpfcnpj);

    if (!q.exec()) {
        qDebug() << "Erro ao verificar cliente existente:" << q.lastError();
        return -1;
    }

    q.next();
    qlonglong total = q.value(0).toLongLong();
    return total;
}

bool Cliente_repository::inserir(ClienteDTO cliente){
    bool ehPf = false;
    int indiedest = 1;
    if(cliente.cpf.length() == 14){
        ehPf =false;
    }else{
        ehPf = true;
    }
    if(!cliente.ie.isEmpty()){
        indiedest = 1;
    }else{
        indiedest = 0;
    }

    QString dataFormatada = DataUtil::getDataAgoraUS();
    QSqlQuery query(db);
    if(!DatabaseConnection_service::open()){
        return false;
    }
    query.prepare("INSERT INTO clientes (nome, email, telefone, endereco, cpf, "
                  "data_nascimento, data_cadastro, eh_pf, numero_end, bairro, "
                  "xMun, cMun, uf, cep, indIEDest, ie, adicionado_em, atualizado_em, "
                  "observacao) VALUES (:nome, :email, :telefone, :endereco, :cpf, "
                  ":data_nascimento, :data_cadastro, :eh_pf, :numero_end, :bairro, "
                  ":xMun, :cMun, :uf, :cep, :indIEDest, :ie, :adicionadoem, "
                  ":atualizadoem, :observacao)");
    query.bindValue(":nome", cliente.nome);
    query.bindValue(":email", cliente.email);
    query.bindValue(":telefone", cliente.telefone);
    query.bindValue(":endereco", cliente.endereco);
    query.bindValue(":cpf", cliente.cpf);
    if(cliente.dataNasc.isEmpty() || cliente.dataNasc == "//"){
        query.bindValue(":data_nascimento", QVariant()); // Salva como null
    }else{
        query.bindValue(":data_nascimento", cliente.dataNasc);
    }
    query.bindValue(":data_cadastro", dataFormatada);
    query.bindValue(":eh_pf", cliente.ehPf);
    query.bindValue(":numero_end", cliente.numeroEnd);
    query.bindValue(":bairro", cliente.bairro);
    query.bindValue(":xMun", cliente.xMun);
    query.bindValue(":cMun", cliente.cMun);
    query.bindValue(":uf", cliente.uf);
    query.bindValue(":cep", cliente.cep);
    query.bindValue(":indIEDest", cliente.indIeDest);
    query.bindValue(":ie", cliente.ie);
    query.bindValue(":adicionadoem", dataFormatada);
    query.bindValue(":atualizadoem", dataFormatada);
    query.bindValue(":observacao", cliente.observacao);



    if(!query.exec()){
        qDebug() << "Query insert Cliente nao funcionou!";
        return false;
    }else{
        qDebug() << "cliente adicionado com sucesso!";

    }
    return true;
}

qlonglong Cliente_repository::getIdFromCPFCNPJ(const QString &cpfcnpj){
    if(!DatabaseConnection_service::open()){
        return -1;
    }

    QSqlQuery q(db);
    qlonglong idcliente;
    q.prepare("SELECT id FROM clientes WHERE cpf = :cnpjemit");
    q.bindValue(":cnpjemit", cpfcnpj);
    if(!q.exec()){
        qDebug() << "nao executou query para achar idcliente em atualizarNotaBanco()";
        return -1;

    }else{
        if (q.next()) {
            idcliente = q.value(0).toLongLong();
            return idcliente;
        }
    }
}

void Cliente_repository::listarClientes(QSqlQueryModel *model)
{
    if (!model) {
        qDebug() << "Model inválido em listarVendasDeAteFormaPagamento";
        return;
    }

    if (!DatabaseConnection_service::open()) {
        qDebug() << "Erro ao abrir banco";
        return;
    }

    model->setQuery("SELECT * FROM clientes", db);

}

bool Cliente_repository::deletarCliente(qlonglong id){
    if (!DatabaseConnection_service::open()) {
        qDebug() << "Erro ao abrir banco (listarClientes)";
        return false;
    }

    QSqlQuery q(db);

    q.prepare("DELETE FROM clientes WHERE id = :valor1");
    q.bindValue(":valor1", id);
    if(!q.exec()){
        qDebug() << "Não conseguiu deletar cliente";
        return false;
    }else{
        return true;
    }

}

void Cliente_repository::pesquisar(QSqlQueryModel *model, const QString &nome)
{
    if (!model) {
        qDebug() << "Model inválido em Cliente_repository::pesquisar";
        return;
    }

    if (!DatabaseConnection_service::open()) {
        qDebug() << "Erro ao abrir banco";
        return;
    }

    QSqlQuery query(db);
    query.prepare(
        "SELECT * FROM clientes "
        "WHERE LOWER(nome) LIKE LOWER(:nome) "
        "ORDER BY id DESC"
        );

    query.bindValue(":nome", "%" + nome + "%");

    if (!query.exec()) {
        qDebug() << "Erro ao executar consulta:" << query.lastError().text();
        return;
    }

    model->setQuery(query);

    if (model->lastError().isValid()) {
        qDebug() << "Erro no model:" << model->lastError().text();
        return;
    }
}

ClienteDTO Cliente_repository::getClienteByID(qlonglong id){
    ClienteDTO cli;

    if(!DatabaseConnection_service::open()){
        qDebug() << "Banco nao abriu em getclientebyid()";
        return cli;
    }

    QSqlQuery query(db);
    query.prepare("SELECT nome, email, telefone, endereco, cpf, data_nascimento, "
                  "eh_pf, numero_end, bairro, xMun, cMun, uf, cep, indIEDest, ie, "
                  "adicionado_em, atualizado_em, observacao "
                  "FROM clientes "
                  "WHERE id = :valor1");
    query.bindValue(":valor1", id);
    if(!query.exec()){
        qDebug() << "Query erro, getClienteByID cliente.";
        return cli;
    }

    query.next();
    cli.id = id;
    cli.nome = query.value(0).toString();
    cli.email = query.value(1).toString();
    cli.telefone = query.value(2).toString();
    cli.endereco = query.value(3).toString();
    cli.cpf = query.value(4).toString();
    cli.dataNasc = query.value(5).toString();
    cli.ehPf = query.value(6).toBool();
    cli.numeroEnd = query.value(7).toLongLong();
    cli.bairro = query.value(8).toString();
    cli.xMun = query.value(9).toString();
    cli.cMun = query.value(10).toString();
    cli.uf = query.value(11).toString();
    cli.cep = query.value(12).toString();
    cli.indIeDest = query.value(13).toInt();
    cli.ie = query.value(14).toString();
    cli.adicionadoEm = query.value(15).toString();
    cli.atualizadoEm = query.value(16).toString();
    cli.observacao = query.value(17).toString();

    return cli;

}

bool Cliente_repository::updateCliente(qlonglong id, ClienteDTO cliente){
    if(!DatabaseConnection_service::open()){
        qDebug() << "Banco nao abriu em getclientebyid()";
        return false;
    }
    QString dataFormatada = DataUtil::getDataAgoraUS();

    QSqlQuery query(db);
    query.prepare("UPDATE clientes SET nome = :valor1, email = :valor2, "
                  "telefone = :valor3, endereco = :valor4, cpf = :valor5, "
                  "data_nascimento = :valor6, eh_pf = :valor7, numero_end = :numero, "
                  "bairro = :bairro, xMun = :xmun, cMun = :cmun, uf = :uf, cep = :cep, "
                  "indIEDest = :indiedest, ie = :ie, atualizado_em = :atualizadoem, "
                  "observacao = :obs "
                  "WHERE id = :valor8");
    query.bindValue(":valor1", cliente.nome);
    query.bindValue(":valor2", cliente.email);
    query.bindValue(":valor3", cliente.telefone);
    query.bindValue(":valor4", cliente.endereco);
    query.bindValue(":valor5", cliente.cpf);
    if(cliente.dataNasc.isEmpty() || cliente.dataNasc == "//"){
        query.bindValue(":valor6", QVariant()); // Salva como null
    }else{
        query.bindValue(":valor6", cliente.dataNasc);
    }
    query.bindValue(":valor7", cliente.ehPf);
    query.bindValue(":valor8", id);
    query.bindValue(":numero", cliente.numeroEnd);
    query.bindValue(":bairro", cliente.bairro);
    query.bindValue(":xmun", cliente.xMun);
    query.bindValue(":cmun", cliente.cMun);
    query.bindValue(":uf", cliente.uf);
    query.bindValue(":cep", cliente.cep);
    query.bindValue(":indiedest", cliente.indIeDest);
    query.bindValue(":ie", cliente.ie);
    query.bindValue(":atualizadoem", dataFormatada);
    query.bindValue(":obs", cliente.observacao);

    if(!query.exec()){
        qDebug() << "erro query, update clientes: " << query.lastError();
        return false;
    }else{
        return true;
    }
}

QList<ClienteDTO> Cliente_repository::getListAllClientes(){

    QList<ClienteDTO> lista;
    if(!DatabaseConnection_service::open()){
        qDebug() << "Banco nao abriu em getclientebyid()";
        return lista;
    }

    QSqlQuery query(db);
    if(!query.exec("SELECT * FROM clientes")){
        qDebug() << "Não executou query getListAllClientes";
        return lista;
    }

    while(query.next()){
        ClienteDTO cli;
        cli.id = query.value("id").toLongLong();
        cli.nome = query.value("nome").toString();
        cli.email = query.value("email").toString();
        cli.telefone = query.value("telefone").toString();
        cli.endereco = query.value("telefone").toString();
        cli.cpf = query.value("cpf").toString();
        cli.dataNasc = query.value("data_nascimento").toString();
        cli.dataCadastro = query.value("data_cadastro").toString();
        cli.ehPf = query.value("eh_pf").toBool();
        cli.numeroEnd = query.value("numero_end").toLongLong();
        cli.bairro = query.value("bairro").toString();
        cli.xMun = query.value("xMun").toString();
        cli.cMun = query.value("cMun").toString();
        cli.uf = query.value("uf").toString();
        cli.cep = query.value("cep").toString();
        cli.indIeDest = query.value("indIEDest").toInt();
        cli.ie = query.value("ie").toString();
        cli.adicionadoEm = query.value("adicionado_em").toString();
        cli.atualizadoEm = query.value("atualizado_em").toString();

        lista.append(cli);
    }
    return lista;
}


bool Cliente_repository::verificarNomeId(const QString &nome, qlonglong id)
{
    if(!DatabaseConnection_service::open())
        return false;

    QSqlQuery query(db);

    query.prepare(
        "SELECT COUNT(*) "
        "FROM clientes "
        "WHERE id = :id AND nome = :nome"
        );

    query.bindValue(":id", id);
    query.bindValue(":nome", nome);

    if(!query.exec()){
        return false;
    }

    query.next();
    bool existe = query.value(0).toInt() > 0;

    return existe;
}

ClienteDTO Cliente_repository::buscarClientePorNomeAproximado(const QString &nome)
{
    ClienteDTO cli;

    if(!DatabaseConnection_service::open()){
        qDebug() << "Erro ao abrir banco buscarClientePorNomeAproximado";
        return cli;
    }

    QSqlQuery query(db);

    query.prepare(
        "SELECT id, nome "
        "FROM clientes "
        "WHERE LOWER(nome) LIKE LOWER(:nome) "
        "ORDER BY LENGTH(nome) ASC "
        "LIMIT 1"
        );

    query.bindValue(":nome", "%" + nome + "%");

    if(query.exec() && query.next()){
        cli.id = query.value("id").toLongLong();
        cli.nome = query.value("nome").toString();
    }

    return cli;
}
