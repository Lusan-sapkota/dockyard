#include <QtTest>

#include "appinfo.h"

class TestAppInfo : public QObject
{
    Q_OBJECT
private slots:
    void versionIsSet() { QVERIFY(!dockyard::appVersion().isEmpty()); }
    void descriptionIsOneSentence()
    {
        const QString d = dockyard::appDescription();
        QVERIFY(d.endsWith('.') && d.count('.') == 1 && d.size() < 80);
    }
};

QTEST_APPLESS_MAIN(TestAppInfo)
#include "test_appinfo.moc"
