#ifndef PRODUTO_REPOSITORY_H
#define PRODUTO_REPOSITORY_H

#include <QSqlDatabase>
#include <QSqlQueryModel>
#include <QVariantMap>
#include "../dto/Produto_dto.h"
#include "../dto/Categoria_dto.h"

class Produto_Repository : public QObject
{
    Q_OBJECT
public:
    explicit Produto_Repository(QObject *parent = nullptr);

    bool codigoBarrasExiste(const QString &codigo);
    bool inserir(const ProdutoDTO &p, QString &erroSQL, qlonglong *novoId = nullptr);
    QSqlQueryModel *getProdutoPeloCodigo(const QString &codigoBarras);
    bool deletar(const QString &id, QString &erroSQL);
    bool alterar(const ProdutoDTO &p, const QString &id, QString &erro);
    QStringList listarLocais();
    // categorias
    QList<CategoriaDTO> listarCategorias();
    qlonglong idCategoriaPeloNome(const QString &nome);
    bool inserirCategoria(const QString &nome, qlonglong &novoId, QString &erroSQL);
    bool deletarCategoria(qlonglong id, QString &erroSQL);
    int contarProdutosNaCategoria(qlonglong id);
    QList<qlonglong> categoriasDoProduto(qlonglong idProduto);
    bool definirCategoriasProduto(qlonglong idProduto, const QList<qlonglong> &idsCategorias,
                                  QString &erroSQL);
    bool atualizarLocal(int id, const QString &local, QString &erroSQL);
    bool updateAumentarQuantidadeProduto(qlonglong idprod, double quantia);
    ProdutoDTO getProduto(qlonglong id);
    // retornam o total de produtos que a consulta encontra (sem o LIMIT),
    // ou -1 em caso de erro
    // idCategoria: 0 = todas, FiltroSemCategoria = sem categoria, >0 = a categoria
    static constexpr qlonglong FiltroSemCategoria = -1;
    int listarProdutos(QSqlQueryModel *model, qlonglong idCategoria = 0);
    int pesquisar(const QStringList &palavras, const QString &textoNormalizado, QSqlQueryModel *model,
                  qlonglong idCategoria = 0);
    ProdutoDTO getProdutoPeloCodBarras(const QString &codigo);
    bool updateDiminuirQuantidadeProduto(qlonglong idprod, double quantia);
    QVariantMap getProdutoPorCodBarrasMap(const QString &codigo);
    bool atualizarCamposMap(qlonglong id, const QVariantMap &campos, bool marcarNf);
    QList<ProdutoDTO> getProdutosViaIdList(QList<int> ids);
private:
    QSqlDatabase db;
    QString dataAgoraUs;
};

#endif // PRODUTO_REPOSITORY_H
