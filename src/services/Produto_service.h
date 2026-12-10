#ifndef PRODUTO_SERVICE_H
#define PRODUTO_SERVICE_H

#include <QSqlDatabase>
#include <QLocale>
#include <QVariantMap>
#include "../dto/Produto_dto.h"
#include "../dto/ProdutoVendido_dto.h"
#include "../util/ibptutil.h"
#include <QSqlQueryModel>
#include "../repository/Produto_repository.h"

enum class ProdutoErro {
    Nenhum,
    CampoVazio,
    CodigoBarrasExistente,
    NcmInvalido,
    NcmAviso,
    ConversaoPrecoInvalida,
    QuantidadeInvalida,
    ErroBanco,
    PrecoInvalido,
    CategoriaExistente,
    Update
};

class Produto_Service : QObject
{
    Q_OBJECT
public:
  struct Resultado {
    bool ok;
    ProdutoErro erro = ProdutoErro::Nenhum;
    QString msg;
  };
  explicit Produto_Service(QObject *parent = nullptr);

  Resultado validar(const ProdutoDTO &p);
  // salva tambem p.categorias; novoId recebe o id do produto criado
  Resultado inserir(const ProdutoDTO &p, qlonglong *novoId = nullptr);
  bool codigoBarrasExiste(const QString &codigo);

  double calcularPrecoFinal(double precoFornecedor, double percentualLucro);

  double calcularPercentualLucro(double precoFornecedor, double precoFinal);
  static double round2(double v);
  static float round2f(float v);
  // retornam o total de produtos encontrados (sem o LIMIT da tabela), -1 em erro
  // idCategoria: 0 = todas, Produto_Repository::FiltroSemCategoria = sem categoria
  int listarProdutos(QSqlQueryModel *model, qlonglong idCategoria = 0);
  QSqlQueryModel *getProdutoPeloCodigo(const QString &codigoBarras);
  Resultado deletar(const QString &id);
  static QString normalizeText(const QString &text);
  int pesquisar(const QString &texto, QSqlQueryModel *model, qlonglong idCategoria = 0);
  QSqlDatabase db;
  QLocale portugues;
  IbptUtil ibpt;
  ProdutoDTO converterDadosParaDB(const ProdutoDTO &p);
  Produto_Service::Resultado validarConversao(const ProdutoDTO &p);
  Produto_Repository repo;
  Resultado alterar(const ProdutoDTO &p, const QString &id);
  Resultado alterarVerificarCodigoBarras(const ProdutoDTO &p, const QString &codigo, const QString &id);
  QStringList obterSugestoesLocal();
  // categorias
  QList<CategoriaDTO> listarCategorias();
  Resultado criarCategoria(const QString &nome, qlonglong *novoId = nullptr);
  Resultado deletarCategoria(qlonglong id);
  int contarProdutosNaCategoria(qlonglong id);
  QList<qlonglong> categoriasDoProduto(qlonglong idProduto);
  Resultado definirCategoriasProduto(qlonglong idProduto, const QList<qlonglong> &ids);
  Resultado atualizarLocalProduto(qlonglong id, const QString &novoLocal);
  Produto_Service::Resultado updateAumentarQuantidadeProduto(qlonglong idprod, double quantia);
  ProdutoDTO getProduto(qlonglong id);
  ProdutoDTO getProdutoPeloCodBarras(const QString &codigo);
  QVariantMap getProdutoPorCodBarrasMap(const QString &codigo);
  Resultado atualizarCamposMap(qlonglong id, const QVariantMap &campos, bool marcarNf);
  Produto_Service::Resultado updateDiminuirQuantidadeProduto(qlonglong idprod, double quantia);
  QList<ProdutoDTO> getListaProdutosViaListaVendidos(QList<ProdutoVendidoDTO> produtosVendidos);
  private slots:
};

#endif
