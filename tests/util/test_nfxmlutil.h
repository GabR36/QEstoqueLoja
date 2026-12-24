#ifndef TEST_NFXMLUTIL_H
#define TEST_NFXMLUTIL_H

#include <QObject>

class TestNfXmlUtil : public QObject
{
    Q_OBJECT
private slots:
    void importarXmlAutorizado();
    void rejeitarXmlQueNaoEhNfeCompleta();
    void rejeitarNotaSemAutorizacao();
};

#endif // TEST_NFXMLUTIL_H
