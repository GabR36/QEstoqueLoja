// impressao do orcamento (QtRPT) separada do servico, para o servico poder
// ser usado nos testes sem depender do QtRPT
#include "orcamento_service.h"
#include "config_service.h"
#include "cliente_service.h"
#include <QDateTime>
#include <QStandardPaths>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QImage>
#include <QDebug>
#include <qtrpt.h>

void Orcamento_service::imprimir(qlonglong id)
{
    RascunhoVendaDTO orc = rascunhoRepo.carregarOrcamento(id);
    if (orc.id <= 0) {
        qDebug() << "Orcamento nao encontrado para imprimir:" << id;
        return;
    }
    const QList<ProdutoVendidoDTO> listaProdutos = produtos(orc);

    QLocale portugues(QLocale::Portuguese, QLocale::Brazil);
    Config_service confServ;
    ConfigDTO configDTO = confServ.carregarTudo();
    Cliente_service cliServ;
    ClienteDTO cliente;
    if (orc.idCliente > 0)
        cliente = cliServ.getClienteByID(orc.idCliente);

    QString data = portugues.toString(
        QDateTime::fromString(orc.dataHora, "yyyy-MM-dd HH:mm:ss"), "dd-MM-yyyy hh:mm:ss");

    // desconto/taxa nao tem campo proprio no relatorio, vao junto da observacao
    QString obs = orc.observacao;
    double desconto = descontoEmReais(orc);
    double taxa = portugues.toDouble(orc.taxa);
    if (desconto > 0.005 || taxa > 0.005) {
        QString linha = "Subtotal: R$ " + portugues.toString(orc.total, 'f', 2);
        if (desconto > 0.005)
            linha += " - Desconto: R$ " + portugues.toString(desconto, 'f', 2);
        if (taxa > 0.005)
            linha += " - Taxa: " + portugues.toString(taxa) + "%";
        obs = obs.isEmpty() ? linha : obs + "\n" + linha;
    }
    const double total = valorFinal(orc);

    QString reportPath;
    for (const QString &basePath : QStandardPaths::standardLocations(QStandardPaths::AppDataLocation)) {
        QString candidate = basePath + "/reports/orcamentoReport.xml";
        if (QFileInfo::exists(candidate)) {
            reportPath = candidate;
            break;
        }
    }

    QtRPT *report = new QtRPT(nullptr);
    report->loadReport(reportPath);

    connect(report, &QtRPT::setDSInfo, [&](DataSetInfo &dsinfo) {
        dsinfo.recordCount = listaProdutos.size();
    });

    connect(report, &QtRPT::setValue, [&](const int recno, const QString paramname,
                                          QVariant &paramvalue, const int reportpage) {
        Q_UNUSED(reportpage);

        if      (paramname == "nomeEmpresa")      paramvalue = configDTO.nomeEmpresa;
        else if (paramname == "endereco")         paramvalue = configDTO.enderecoEmpresa;
        else if (paramname == "cidade")           paramvalue = configDTO.cidadeEmpresa;
        else if (paramname == "estado")           paramvalue = configDTO.estadoEmpresa;
        else if (paramname == "email")            paramvalue = configDTO.emailEmpresa;
        else if (paramname == "cnpj")             paramvalue = configDTO.cnpjEmpresa;
        else if (paramname == "telefone")         paramvalue = configDTO.telefoneEmpresa;
        else if (paramname == "obs")              paramvalue = obs;
        else if (paramname == "total_geral")      paramvalue = portugues.toString(total, 'f', 2);
        else if (paramname == "nome_cliente")     paramvalue = cliente.nome;
        else if (paramname == "endereco_cliente") paramvalue = cliente.endereco;
        else if (paramname == "cpf_cliente")      paramvalue = orc.cpfManual.isEmpty() ? cliente.cpf : orc.cpfManual;
        else if (paramname == "email_cliente")    paramvalue = cliente.email;
        else if (paramname == "telefone_cliente") paramvalue = cliente.telefone;
        else if (paramname == "data")             paramvalue = data;

        if (recno >= 0 && recno < listaProdutos.size()) {
            const ProdutoVendidoDTO &p = listaProdutos.at(recno);
            if      (paramname == "id_produto")     paramvalue = p.idProduto;
            else if (paramname == "nome_produto")   paramvalue = p.descricao;
            else if (paramname == "quantidade")     paramvalue = portugues.toString(p.quantidade);
            else if (paramname == "preco_unitario") paramvalue = portugues.toString(p.precoVendido, 'f', 2);
            else if (paramname == "subtotal")       paramvalue = portugues.toString(p.quantidade * p.precoVendido, 'f', 2);
        }
    });

    connect(report, &QtRPT::setValueImage, [&](const int recno, const QString paramname,
                                               QImage &paramvalue, const int reportpage) {
        Q_UNUSED(reportpage);
        Q_UNUSED(recno);

        if (paramname == "imgLogo") {
            QString caminhoCompleto = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                                      + "/imagens/" + QFileInfo(configDTO.logoPathEmpresa).fileName();
            if (!QFile::exists(caminhoCompleto)) {
                qDebug() << "Erro: Arquivo não encontrado:" << caminhoCompleto;
                return;
            }
            QImage img(caminhoCompleto);
            if (img.isNull())
                qDebug() << "Erro ao carregar imagem:" << caminhoCompleto;
            else
                paramvalue = img;
        }
    });

    // printExec abre a pre-visualizacao de forma modal, entao as capturas por
    // referencia continuam validas ate aqui
    report->printExec();
    report->deleteLater();
}
