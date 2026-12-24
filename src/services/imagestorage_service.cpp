#include "imagestorage_service.h"
#include "../infra/apppath_service.h"
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QImageReader>
#include <QUuid>

ImageStorage_service::ImageStorage_service(QObject *parent)
    : QObject{parent}
{}


QString ImageStorage_service::imagesPath()
{
    QString path = AppPath_service::imagesPath();
    return path;
}

QString ImageStorage_service::generateUniqueName(const QString &basePath, const QFileInfo &info)
{
    QString novoCaminho = basePath + "/" + info.fileName();
    int contador = 1;

    while (QFile::exists(novoCaminho)) {
        novoCaminho = basePath + "/" +
                      info.baseName() + "_" +
                      QString::number(contador++) + "." +
                      info.completeSuffix();
    }

    return novoCaminho;
}

QString ImageStorage_service::saveLogoEmpresa(const QString &caminhoOriginal, QString &erro)
{
    if(caminhoOriginal.isEmpty()){
        erro = "Caminho inválido.";
        return "";
    }

    QFileInfo info(caminhoOriginal);
    QString basePath = imagesPath();
    QString novoCaminho = generateUniqueName(basePath, info);

    if(!QFile::copy(caminhoOriginal, novoCaminho)){
        erro = "Não foi possível copiar a imagem.";
        return "";
    }

    // caminho relativo
    return "imagens/" + QFileInfo(novoCaminho).fileName();
}

QString ImageStorage_service::productImagesPath()
{
    const QString path = AppPath_service::pastaArmazenamentoArquivos() + "/imagens_produtos";
    if (!QDir().mkpath(path))
        return QString();
    return path;
}

QString ImageStorage_service::saveProductImage(const QString &caminhoOriginal, QString &erro)
{
    if (caminhoOriginal.isEmpty()) {
        erro = "Selecione uma imagem para o produto.";
        return QString();
    }

    QImageReader reader(caminhoOriginal);
    if (!reader.canRead()) {
        erro = "O arquivo selecionado não é uma imagem válida ou não pode ser lido.";
        return QString();
    }

    QString destinoDir = productImagesPath();
    if (destinoDir.isEmpty()) {
        erro = "Não foi possível acessar a pasta compartilhada para imagens de produtos.";
        return QString();
    }

    QString extensao = QFileInfo(caminhoOriginal).suffix().toLower();
    if (extensao.isEmpty())
        extensao = QString::fromLatin1(reader.format()).toLower();
    if (extensao.isEmpty()) {
        erro = "Não foi possível identificar o formato da imagem.";
        return QString();
    }

    const QString nomeArquivo = QUuid::createUuid().toString(QUuid::WithoutBraces)
                                + "." + extensao;
    const QString destino = QDir(destinoDir).filePath(nomeArquivo);
    if (!QFile::copy(caminhoOriginal, destino)) {
        erro = "Não foi possível copiar a imagem para a pasta compartilhada.";
        return QString();
    }

    return "imagens_produtos/" + nomeArquivo;
}

QString ImageStorage_service::resolveProductImagePath(const QString &caminhoRelativo)
{
    if (caminhoRelativo.isEmpty() || QDir::isAbsolutePath(caminhoRelativo))
        return QString();

    const QString normalizado = QDir::cleanPath(caminhoRelativo);
    if (!normalizado.startsWith("imagens_produtos/") || normalizado.contains(".."))
        return QString();

    const QString arquivo = QDir(AppPath_service::pastaArmazenamentoArquivos())
                                .filePath(normalizado);
    return QFileInfo::exists(arquivo) ? arquivo : QString();
}

bool ImageStorage_service::removeProductImage(const QString &caminhoRelativo)
{
    const QString arquivo = resolveProductImagePath(caminhoRelativo);
    return arquivo.isEmpty() || QFile::remove(arquivo);
}
