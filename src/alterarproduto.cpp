#include "alterarproduto.h"
#include "ui_alterarproduto.h"
#include "mainwindow.h"
#include "QSqlQuery"
#include <QMessageBox>
#include <QDoubleValidator>
#include <QFileDialog>
#include <QPixmap>
#include "util/NfUtilidades.h"
#include "util/codigobarrasutil.h"

AlterarProduto::AlterarProduto(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::AlterarProduto)
{
    ui->setupUi(this);
    util->setParent(this);
    db = QSqlDatabase::database();

    ui->Lbl_AltCEST->setVisible(false);
    ui->Ledit_AltCEST->setVisible(false);

    ui->tabWidget->setCurrentIndex(0);
    // validadores para os campos
    QDoubleValidator *DoubleValidador = new QDoubleValidator(0.0, 9999.99, 2);
    QIntValidator *intValidador = new QIntValidator(1,999);

    ui->Ledit_AltPreco->setValidator(DoubleValidador);
    ui->Ledit_AltQuant->setValidator(DoubleValidador);
    ui->Ledit_AltPrecoFornecedor->setValidator(DoubleValidador);
    ui->Ledit_AltPercentualLucro->setValidator(DoubleValidador);
    QRegularExpression ncmRegex("^\\d{0,8}$");  // até 8 dígitos
    QRegularExpression cestRegex("^\\d{0,7}$"); // até 7 dígitos

    ui->Ledit_AltNCM->setValidator(new QRegularExpressionValidator(ncmRegex, this));
    ui->Ledit_AltCEST->setValidator(new QRegularExpressionValidator(cestRegex, this));
    ui->Ledit_AltCSOSN->setValidator(intValidador);
    ui->Ledit_AltPIS->setValidator(intValidador);

    ui->Btn_GerarCod->setIcon(QIcon(":/QEstoqueLOja/restart.svg"));

    ui->Ledit_AltDesc->setMaxLength(120);
    //add todas as unidades comerciais no combo box do header NFutilidades
    for (int i = 0; i < unidadesComerciaisCount; ++i) {
        ui->CBox_AltUCom->addItem(unidadesComerciais[i]);
    }
    //desativa campo cest
    ui->Ledit_AltCEST->setEnabled(false);
    produtoService = new Produto_Service();


}

AlterarProduto::~AlterarProduto()
{
    delete ui;
    delete util;
}

void AlterarProduto::TrazerInfo(const ProdutoDTO &produto)
{
    barrasAlt = produto.codigoBarras;

    ui->Ledit_AltDesc->setText(produto.descricao);
    ui->Ledit_AltQuant->setText(portugues.toString(produto.quantidade, 'f', 2));
    ui->Ledit_AltPreco->setText(portugues.toString(produto.preco, 'f', 2));
    ui->Ledit_AltBarras->setText(produto.codigoBarras);
    ui->Check_AltNf->setChecked(produto.nf);
    ui->Ledit_AltPrecoFornecedor->setText(produto.precoFornecedor != 0.0
                                              ? portugues.toString(produto.precoFornecedor, 'f', 2)
                                              : QString());
    ui->Ledit_AltPercentualLucro->setText(portugues.toString(produto.percentLucro, 'f', 2));
    ui->CBox_AltUCom->setCurrentText(produto.uCom);
    ui->Ledit_AltNCM->setText(produto.ncm);
    ui->Ledit_AltCEST->setText(produto.cest);
    ui->Ledit_AltAliquota->setText(portugues.toString(produto.aliquotaIcms, 'f', 2));
    ui->Ledit_AltCSOSN->setText(produto.csosn);
    ui->Ledit_AltPIS->setText(produto.pis);
    ui->AltCategorias->setSelecionadas(produtoService->categoriasDoProduto(produto.id));
    imagemAtualPath = produto.imagemPath;
    imagemSelecionada.clear();
    removerImagem = false;
    atualizarPreviaImagem(ImageStorage_service::resolveProductImagePath(imagemAtualPath));
    ui->Lbl_AltNCMDesc->setText(util->get_Descricao_NCM(produto.ncm));
}

 void AlterarProduto::on_Btn_AltAceitar_accepted()
 {
     ProdutoDTO p;

     // leitura da UI
     p.descricao = ui->Ledit_AltDesc->text();
     p.quantidade = portugues.toFloat(ui->Ledit_AltQuant->text());
     p.preco = portugues.toDouble(ui->Ledit_AltPreco->text());
     p.codigoBarras = ui->Ledit_AltBarras->text();
     p.nf = ui->Check_AltNf->isChecked();
     p.precoFornecedor = portugues.toDouble(ui->Ledit_AltPrecoFornecedor->text());
     p.percentLucro = portugues.toDouble(ui->Ledit_AltPercentualLucro->text());
     p.uCom = ui->CBox_AltUCom->currentText();
     p.ncm = ui->Ledit_AltNCM->text();
     p.cest = ui->Ledit_AltCEST->text();
     p.aliquotaIcms = portugues.toDouble(ui->Ledit_AltAliquota->text());
     p.csosn = ui->Ledit_AltCSOSN->text();
     p.pis = ui->Ledit_AltPIS->text();

     const QString imagemAnterior = imagemAtualPath;
     QString novaImagemSalva;
     if (removerImagem) {
         p.imagemPath.clear();
     } else if (!imagemSelecionada.isEmpty()) {
         QString erroImagem;
         novaImagemSalva = imageStorage.saveProductImage(imagemSelecionada, erroImagem);
         if (novaImagemSalva.isEmpty()) {
             QMessageBox::warning(this, "Imagem do produto", erroImagem);
             return;
         }
         p.imagemPath = novaImagemSalva;
     } else {
         p.imagemPath = imagemAtualPath;
     }

     auto res = produtoService->alterarVerificarCodigoBarras(p, barrasAlt, idAlt);

     if (!res.ok) {
         if (!novaImagemSalva.isEmpty())
             ImageStorage_service::removeProductImage(novaImagemSalva);
         QMessageBox::warning(this, "Erro", res.msg);
         return;
     }

     auto resCat = produtoService->definirCategoriasProduto(idAlt.toLongLong(),
                                                            ui->AltCategorias->selecionadas());
     if (!resCat.ok) {
         QMessageBox::warning(this, "Erro", resCat.msg);
         return;
     }

     if (imagemAnterior != p.imagemPath && !imagemAnterior.isEmpty())
         ImageStorage_service::removeProductImage(imagemAnterior);
     imagemAtualPath = p.imagemPath;
     emit produtoAlterado();
     accept();
 }



void AlterarProduto::on_Btn_GerarCod_clicked()
{
    QString codigo = CodigoBarrasUtil::gerarNumeroCodigoBarrasNaoFiscal();
    ui->Ledit_AltBarras->setText(codigo);
}

void AlterarProduto::on_Ledit_AltNCM_editingFinished()
{
    QString texto = ui->Ledit_AltNCM->text();
    QString textoFormatado = portugues.toString(util->get_Aliquota_From_Csv(texto));
    ui->Ledit_AltAliquota->setText(textoFormatado);
    ui->Lbl_AltNCMDesc->setText(util->get_Descricao_NCM(texto));
}


void AlterarProduto::on_Ledit_AltPrecoFornecedor_textChanged(const QString &arg1)
{
    if (atualizando) return;

    double precoFornecedor = portugues.toDouble(arg1);
    float percentualLucro = portugues.toFloat(ui->Ledit_AltPercentualLucro->text());

    atualizando = true;
    double precoFinal = produtoService->calcularPrecoFinal(precoFornecedor, percentualLucro);
    ui->Ledit_AltPreco->setText(portugues.toString(precoFinal, 'f', 2));
    atualizando = false;
}

void AlterarProduto::on_Ledit_AltPercentualLucro_textChanged(const QString &arg1)
{
    if (atualizando) return;
    atualizando = true;

    bool ok1, ok2;
    double precoFornecedor = portugues.toDouble(ui->Ledit_AltPrecoFornecedor->text(), &ok1);
    double percentualLucro = portugues.toDouble(arg1, &ok2);

    if (ok1 && ok2) {
        double precoFinal = produtoService->calcularPrecoFinal(precoFornecedor, percentualLucro);
        ui->Ledit_AltPreco->setText(portugues.toString(precoFinal, 'f', 2));
    }

    atualizando = false;
}



void AlterarProduto::on_Ledit_AltPreco_textChanged(const QString &arg1)
{
    if (atualizando) return;
    atualizando = true;

    bool ok1, ok2;
    double precoFornecedor = portugues.toDouble(ui->Ledit_AltPrecoFornecedor->text(), &ok1);
    double precoFinal = portugues.toDouble(arg1, &ok2);

    if (ok1 && ok2 && precoFornecedor != 0.0) {
        double percentualLucro = produtoService->calcularPercentualLucro(precoFornecedor,
                                                                         precoFinal);
        ui->Ledit_AltPercentualLucro->setText(portugues.toString(percentualLucro, 'f', 2));
    }

    atualizando = false;
}


void AlterarProduto::atualizarPreviaImagem(const QString &caminho)
{
    QPixmap imagem(caminho);
    if (imagem.isNull()) {
        ui->Lbl_AltPreviaImagem->setPixmap(QPixmap());
        ui->Lbl_AltPreviaImagem->setText("Nenhuma imagem selecionada");
        return;
    }

    ui->Lbl_AltPreviaImagem->setText(QString());
    ui->Lbl_AltPreviaImagem->setPixmap(imagem.scaled(
        ui->Lbl_AltPreviaImagem->size() - QSize(16, 16),
        Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

void AlterarProduto::on_BtnAltSelecionarImagem_clicked()
{
    const QString caminho = QFileDialog::getOpenFileName(
        this, "Selecionar imagem do produto", QString(),
        "Imagens (*.png *.jpg *.jpeg *.bmp *.gif *.webp)");
    if (caminho.isEmpty())
        return;

    QPixmap imagem(caminho);
    if (imagem.isNull()) {
        QMessageBox::warning(this, "Imagem do produto", "Não foi possível abrir a imagem selecionada.");
        return;
    }
    imagemSelecionada = caminho;
    removerImagem = false;
    atualizarPreviaImagem(caminho);
}

void AlterarProduto::on_BtnAltRemoverImagem_clicked()
{
    imagemSelecionada.clear();
    removerImagem = true;
    atualizarPreviaImagem(QString());
}
