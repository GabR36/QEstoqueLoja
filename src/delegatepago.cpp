#include "delegatepago.h"
#include <QPainter>
#include "subclass/modelovendasrascunho.h"

DelegatePago::DelegatePago(QObject *parent)
    : QStyledItemDelegate{parent}
{}

void DelegatePago::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const{
    // linha do rascunho na listagem de vendas: sem SIM/NAO, desenho padrao
    if (index.data(ModeloVendasRascunho::RascunhoRole).toBool()) {
        QStyledItemDelegate::paint(painter, option, index);
        return;
    }
    int value = index.data().toInt();
    QString text = (value == 1) ? "SIM" : "NÃO";
    QColor color = (value == 1) ? Qt::green : Qt::red;

    painter->save();
    QFont fonte;
    fonte.setBold(true);
    painter->setFont(fonte);
    painter->setPen(color);
    painter->drawText(option.rect, Qt::AlignCenter, text);

    painter->restore();
}
