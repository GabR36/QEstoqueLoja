#include "nfxmlutil.h"
#include <QDebug>
#include <QFile>
#include <QDomDocument>
#include <QDomNode>
#include <QSqlError>
#include <QDomElement>
#include <QDateTime>
#include <QRegularExpression>
#include <QSet>
#include <cmath>

NfXmlUtil::NfXmlUtil(QObject *parent)
    : QObject{parent}
{}

double NfXmlUtil::getDouble(const QString &str) {
    return str.trimmed().replace(",", ".").toDouble();
}

// Busca tag ignorando namespace
QDomElement NfXmlUtil::findTag(QDomElement parent, const QString &tagName)
{
    for (QDomNode n = parent.firstChild(); !n.isNull(); n = n.nextSibling()) {
        QDomElement e = n.toElement();
        if (!e.isNull()) {
            if (e.tagName().endsWith(":" + tagName) || e.tagName() == tagName)
                return e;
        }
    }
    return QDomElement();
}

// Busca lista de tags ignorando namespace
QDomNodeList NfXmlUtil::findTags(QDomDocument &doc, const QString &tagName)
{
    QDomNodeList list = doc.elementsByTagName(tagName);
    if (!list.isEmpty()) return list;

    // Se não achou, faz busca completa
    QDomNodeList all = doc.elementsByTagName("*");
    QList<QDomNode> matched;

    for (int i = 0; i < all.size(); i++) {
        QDomElement e = all.at(i).toElement();
        if (e.tagName().endsWith(":" + tagName) || e.tagName() == tagName) {
            matched.append(all.at(i));
        }
    }

    QDomNodeList out;
    // construir uma lista nova (tecnicamente QDomNodeList não permite criar diretamente,
    // mas podemos retornar um QList<QDomNode> se preferir).
    return list; // fallback
}

CustoItem NfXmlUtil::calcularCustoItemSN(const QString &xmlPath, int nItem)
{
    CustoItem ci;

    QFile file(xmlPath);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Erro ao abrir XML";
        return ci;
    }

    QDomDocument doc;
    if (!doc.setContent(&file, true))
        return ci;
    file.close();

    QDomElement infNFe = doc.elementsByTagName("infNFe").at(0).toElement();

    // ================= TOTAL DA NOTA =================
    QDomElement total = infNFe.firstChildElement("total")
                            .firstChildElement("ICMSTot");

    double vFrete   = getDouble(total.firstChildElement("vFrete").text());
    double vSeg     = getDouble(total.firstChildElement("vSeg").text());
    double vOutros  = getDouble(total.firstChildElement("vOutro").text());
    double vDesc    = getDouble(total.firstChildElement("vDesc").text());
    double vProdTot = getDouble(total.firstChildElement("vProd").text());

    // ================= ITEM =================
    QDomNodeList itens = infNFe.elementsByTagName("det");
    QDomElement det;

    for (int i = 0; i < itens.count(); i++) {
        QDomElement e = itens.at(i).toElement();
        if (e.attribute("nItem").toInt() == nItem) {
            det = e;
            break;
        }
    }

    if (det.isNull()) {
        qWarning() << "Item não encontrado!";
        return ci;
    }

    // ================= PROD =================
    QDomElement prod = det.firstChildElement("prod");
    double vProd = getDouble(prod.firstChildElement("vProd").text());
    double qCom  = getDouble(prod.firstChildElement("qCom").text());

    ci.vProd = vProd;
    ci.precoUnitarioNota = (qCom > 0) ? vProd / qCom : 0;

    // ================= IMPOSTOS DO ITEM =================
    QDomElement imposto = det.firstChildElement("imposto");

    // ---- IPI ----
    double vIPI = 0;
    QDomElement ipi = imposto.firstChildElement("IPI");
    if (!ipi.isNull()) {
        QDomElement ipiTrib = ipi.firstChildElement("IPITrib");
        if (!ipiTrib.isNull())
            vIPI = getDouble(ipiTrib.firstChildElement("vIPI").text());
    }
    ci.vIPI = vIPI;

    // ---- ICMS-ST / FCP / DIFAL ----
    double vICMSST = 0;
    double vFCPST  = 0;
    double vDIFAL  = 0;

    QDomElement icms = imposto.firstChildElement("ICMS");
    if (!icms.isNull()) {
        QDomElement icmsDet = icms.firstChildElement();
        while (!icmsDet.isNull()) {
            vICMSST += getDouble(icmsDet.firstChildElement("vICMSST").text());
            vFCPST  += getDouble(icmsDet.firstChildElement("vFCPST").text());
            vDIFAL  += getDouble(icmsDet.firstChildElement("vICMSUFDest").text());
            icmsDet = icmsDet.nextSiblingElement();
        }
    }

    ci.vICMSST = vICMSST;

    // ================= RATEIO =================
    double proporcao = (vProdTot > 0) ? vProd / vProdTot : 0;

    double rateioTotal =
        proporcao * (vFrete + vSeg + vOutros - vDesc);

    // ================= CUSTO =================
    double custoTotalItem =
        vProd +
        vIPI +
        vICMSST +
        vFCPST +
        vDIFAL +
        rateioTotal;

    ci.custoTotal   = custoTotalItem;
    ci.custoUnitario = (qCom > 0) ? custoTotalItem / qCom : 0;

    return ci;
}


NotaFiscalDTO NfXmlUtil::lerNotaFiscalDoXML(const QString &xmlPath)
{
    NotaFiscalDTO nf{};
    nf.xmlPath = xmlPath;

    QFile file(xmlPath);

    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Erro ao abrir XML:" << xmlPath;
        return nf;
    }

    QDomDocument doc;
    if (!doc.setContent(&file, true)) {
        qWarning() << "Erro ao carregar XML:" << xmlPath;
        file.close();
        return nf;
    }
    file.close();

    auto getTag = [&](const QDomElement &parent, const QString &tag) {
        QDomNode n = parent.elementsByTagName(tag).item(0);
        return n.isNull() ? QString() : n.toElement().text().trimmed();
    };

    // Pegando nó nfeProc ou NFe
    QDomNodeList listaInfNFe = doc.elementsByTagName("infNFe");
    if (listaInfNFe.isEmpty()) {
        qWarning() << "XML sem <infNFe>";
        return nf;
    }

    QDomElement infNFe = listaInfNFe.at(0).toElement();

    // CHAVE DA NFE (atributo Id removendo "NFe")
    QString id = infNFe.attribute("Id");
    if (id.startsWith("NFe"))
        nf.chNfe = id.mid(3);

    // --- TAGS DIRETAS DO INFNFE ---
    QDomNodeList ideList = infNFe.elementsByTagName("ide");
    if (!ideList.isEmpty()) {
        QDomElement ide = ideList.at(0).toElement();
        nf.cuf   = getTag(ide, "cUF");
        nf.nnf   = getTag(ide, "nNF").toLongLong();
        nf.serie = getTag(ide, "serie").toInt();
        nf.modelo = getTag(ide, "mod");
        nf.tpAmb = (getTag(ide, "tpAmb") == "1");  // 1 = produção
        nf.dhEmi = getTag(ide, "dhEmi");
    }

    // --- VALOR TOTAL DA NOTA ---
    QDomNodeList totalList = infNFe.elementsByTagName("ICMSTot");
    if (!totalList.isEmpty()) {
        QDomElement tot = totalList.at(0).toElement();
        nf.valorTotal = getTag(tot, "vNF").toDouble();
    }

    // --- EMITENTE ---
    QDomNodeList emitList = infNFe.elementsByTagName("emit");
    if (!emitList.isEmpty()) {
        QDomElement emite = emitList.at(0).toElement();
        nf.cnpjEmit = getTag(emite, "CNPJ");
        if (nf.cnpjEmit.isEmpty())
            nf.cnpjEmit = getTag(emite, "CPF");
    }

    // --- <protNFe> (protocolo) ---
    QDomNodeList protList = doc.elementsByTagName("protNFe");
    if (!protList.isEmpty()) {
        QDomElement prot = protList.at(0).toElement();
        QDomElement infProt = prot.elementsByTagName("infProt").item(0).toElement();

        nf.cstat = getTag(infProt, "cStat");
        nf.nProt = getTag(infProt, "nProt");
    }

    return nf;
}


QList<ProdutoNotaDTO> NfXmlUtil::carregarProdutosDaNFe(const QString &xml_path, qlonglong id_nf)
{
    QList<ProdutoNotaDTO> lista;

    QFile file(xml_path);
    if (!file.open(QIODevice::ReadOnly)) {
        qDebug() << "Erro ao abrir arquivo XML:" << xml_path;
        return lista;
    }

    QDomDocument doc;
    if (!doc.setContent(&file, true)) {
        qDebug() << "Erro ao ler conteúdo do XML";
        file.close();
        return lista;
    }
    file.close();

    QDomNodeList itens = doc.elementsByTagName("det");

    for (int i = 0; i < itens.count(); i++) {
        QDomElement det = itens.at(i).toElement();

        ProdutoNotaDTO p{};
        p.idNf = id_nf;

        p.nitem = det.attribute("nItem").toInt();

        QDomElement prod = det.firstChildElement("prod");

        p.descricao          = prod.firstChildElement("xProd").text();
        p.codigoBarras    = prod.firstChildElement("cEAN").text();
        p.uCom  = prod.firstChildElement("uCom").text();
        p.ncm           = prod.firstChildElement("NCM").text();
        p.cfop          = prod.firstChildElement("CFOP").text();
        p.quantidade         = prod.firstChildElement("qCom").text().replace(",", ".").toDouble();
        p.preco         = prod.firstChildElement("vUnCom").text().replace(",", ".").toDouble();

        // ======= IMPOSTOS =======
        QDomElement imposto = det.firstChildElement("imposto");

        // -------------------- CSOSN ou CST ICMS --------------------
        p.csosn = "";
        p.cstIcms = "";
        p.temSt = false;

        QDomElement icms = imposto.firstChildElement("ICMS");

        QStringList gruposICMS = {
            "ICMS00","ICMS10","ICMS20","ICMS30","ICMS40","ICMS51","ICMS60","ICMS70","ICMS90",
            "ICMSSN101","ICMSSN102","ICMSSN201","ICMSSN202","ICMSSN500","ICMSSN900"
        };

        for (const QString &g : gruposICMS) {
            QDomElement e = icms.firstChildElement(g);
            if (!e.isNull()) {

                // pega CST ou CSOSN
                QString CST = e.firstChildElement("CST").text();
                QString CSOSN = e.firstChildElement("CSOSN").text();

                if (!CSOSN.isEmpty())
                    p.csosn = CSOSN;

                if (!CST.isEmpty())
                    p.cstIcms = CST;

                // identifica ST
                if (g == "ICMS10" || g == "ICMS30" || g == "ICMS60" ||
                    g == "ICMS70" || g == "ICMSSN201" || g == "ICMSSN202") {
                    p.temSt = true;
                }

                // valida ST por valores
                if (!e.firstChildElement("vBCST").isNull() ||
                    !e.firstChildElement("vICMSST").isNull() ||
                    !e.firstChildElement("vBCSTRet").isNull() ||
                    !e.firstChildElement("vICMSSTRet").isNull())
                {
                    p.temSt = true;
                }

                break;
            }
        }

        // -------------------- PIS --------------------
        QDomNodeList listaPIS = imposto.elementsByTagName("PISOutr");
        if (listaPIS.isEmpty())
            listaPIS = imposto.elementsByTagName("PISNT");

        if (!listaPIS.isEmpty())
            p.pis = listaPIS.at(0).firstChildElement("CST").text();
        else
            p.pis = "";

        if (!listaPIS.isEmpty()) {
            QString aliquota = listaPIS.at(0).firstChildElement("pPIS").text();
            p.aliquotaIcms = aliquota.replace(",", ".").toDouble();
        }

        lista.append(p);
    }

    return lista;
}


ClienteDTO NfXmlUtil::getEmitenteFromXML(const QString &xmlPath) {
    ClienteDTO e{};
    QFile file(xmlPath);

    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Erro ao abrir XML:" << xmlPath;
        return e;
    }

    QDomDocument doc;
    if (!doc.setContent(&file, true)) {
        qWarning() << "Erro ao ler XML:" << xmlPath;
        return e;
    }

    file.close();

    auto getTag = [&](const QDomElement &parent, const QString &tag) {
        QDomNode n = parent.elementsByTagName(tag).item(0);
        return n.isNull() ? QString() : n.toElement().text().trimmed();
    };

    // Posiciona no nó <emit>
    QDomNodeList emits = doc.elementsByTagName("emit");
    if (emits.isEmpty()) {
        qWarning() << "XML sem <emit>";
        return e;
    }

    QDomElement emitEl = emits.at(0).toElement();

    // Dados diretos
    e.cpf = getTag(emitEl, "CNPJ");
    if (e.cpf.isEmpty())
        e.cpf = getTag(emitEl, "CPF");
    e.nome = getTag(emitEl, "xNome");
    e.ie   = getTag(emitEl, "IE");

    // Endereço
    QDomNode endNode = emitEl.elementsByTagName("enderEmit").item(0);
    if (!endNode.isNull()) {
        QDomElement end = endNode.toElement();
        e.endereco   = getTag(end, "xLgr");
        e.numeroEnd    = getTag(end, "nro").toLongLong();
        e.bairro = getTag(end, "xBairro");
        e.xMun   = getTag(end, "xMun");
        e.cMun   = getTag(end, "cMun");
        e.uf     = getTag(end, "UF");
        e.cep    = getTag(end, "CEP");
    }

    return e;
}

// Validação estrutural para importação de compras; não consulta a SEFAZ.
bool NfXmlUtil::validarXmlCompra(const QString &xmlPath, QString &erro, QString &destinatario)
{
    erro.clear();
    destinatario.clear();
    auto falhar = [&](const QString &msg) { erro = msg; return false; };
    QFile file(xmlPath);
    if (!file.open(QIODevice::ReadOnly))
        return falhar("Não foi possível abrir o XML: " + file.errorString());

    QDomDocument doc;
    QString mensagem;
    int linha = 0, coluna = 0;
    if (!doc.setContent(&file, true, &mensagem, &linha, &coluna))
        return falhar(QString("XML inválido na linha %1, coluna %2: %3")
                          .arg(linha).arg(coluna).arg(mensagem));
    if (!doc.doctype().name().isEmpty())
        return falhar("O XML da nota não deve conter uma declaração DOCTYPE.");

    const auto root = doc.documentElement();
    if (root.tagName() != "nfeProc" && root.tagName() != "NFe")
        return falhar("Selecione o XML completo de uma NF-e, não um resumo ou evento.");
    if (doc.elementsByTagName("infNFe").count() != 1)
        return falhar("O arquivo deve conter exatamente uma NF-e.");
    const auto inf = doc.elementsByTagName("infNFe").at(0).toElement();
    const auto ide = inf.firstChildElement("ide");
    auto texto = [](const QDomElement &pai, const QString &tag) {
        return pai.firstChildElement(tag).text().trimmed();
    };
    if (texto(ide, "mod") != "55")
        return falhar("Somente NF-e de modelo 55 pode ser importada em Compras.");
    const QString chave = inf.attribute("Id").mid(3);
    if (!inf.attribute("Id").startsWith("NFe") ||
        !QRegularExpression("^[0-9]{44}$").match(chave).hasMatch())
        return falhar("A chave de acesso da NF-e está ausente ou inválida.");
    const auto prot = doc.elementsByTagName("infProt").at(0).toElement();
    const QString cstat = texto(prot, "cStat");
    if ((cstat != "100" && cstat != "150") || texto(prot, "nProt").isEmpty())
        return falhar("O XML deve conter protocolo de autorização da NF-e (cStat 100 ou 150).");
    if (texto(prot, "chNFe") != chave)
        return falhar("A chave do protocolo é diferente da chave da NF-e.");
    const QString ambiente = texto(ide, "tpAmb");
    if ((ambiente != "1" && ambiente != "2") ||
        (!texto(prot, "tpAmb").isEmpty() && texto(prot, "tpAmb") != ambiente))
        return falhar("O ambiente da NF-e está ausente ou é diferente do protocolo.");
    if (!QDateTime::fromString(texto(ide, "dhEmi"), Qt::ISODate).isValid() ||
        texto(ide, "nNF").toLongLong() <= 0)
        return falhar("A data de emissão ou o número da NF-e está inválido.");
    const auto emitente = inf.firstChildElement("emit");
    QString documento = texto(emitente, "CNPJ");
    if (documento.isEmpty()) documento = texto(emitente, "CPF");
    if (!QRegularExpression("^(?:[0-9]{11}|[0-9]{14})$").match(documento).hasMatch() ||
        texto(emitente, "xNome").isEmpty())
        return falhar("O nome ou CPF/CNPJ do emitente está ausente ou inválido.");
    const auto dest = inf.firstChildElement("dest");
    destinatario = texto(dest, "CNPJ");
    if (destinatario.isEmpty()) destinatario = texto(dest, "CPF");
    bool valorOk = false;
    double valor = inf.firstChildElement("total").firstChildElement("ICMSTot")
                       .firstChildElement("vNF").text().toDouble(&valorOk);
    if (!valorOk || !std::isfinite(valor) || valor < 0)
        return falhar("O valor total da NF-e está ausente ou inválido.");

    QSet<int> numeros;
    for (auto det = inf.firstChildElement("det"); !det.isNull(); det = det.nextSiblingElement("det")) {
        const int nitem = det.attribute("nItem").toInt();
        const auto prod = det.firstChildElement("prod");
        bool quantOk = false, precoOk = false;
        double quant = texto(prod, "qCom").replace(',', '.').toDouble(&quantOk);
        double preco = texto(prod, "vUnCom").replace(',', '.').toDouble(&precoOk);
        if (nitem <= 0 || numeros.contains(nitem) || texto(prod, "xProd").isEmpty() ||
            texto(prod, "uCom").isEmpty() || !quantOk || !std::isfinite(quant) || quant <= 0 ||
            !precoOk || !std::isfinite(preco) || preco < 0)
            return falhar(QString("Dados inválidos no item %1 da NF-e.").arg(nitem));
        numeros.insert(nitem);
    }
    if (numeros.isEmpty())
        return falhar("A NF-e não contém produtos para importar.");
    return true;
}
