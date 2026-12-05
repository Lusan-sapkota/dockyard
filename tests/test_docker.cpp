#include <QLocalServer>
#include <QLocalSocket>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include "dockerclient.h"
#include "httpresponse.h"

using namespace dockyard;

static const char *kJson =
    R"([{"Id":"abcdef1234567890","Names":["/web"],"Image":"nginx","State":"running","Status":"Up 2 hours"}])";

class TestDocker : public QObject
{
    Q_OBJECT
private slots:
    void parsesContentLength()
    {
        const auto r = parseHttpResponse("HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\n[]");
        QVERIFY(r.valid);
        QCOMPARE(r.status, 200);
        QCOMPARE(r.body, QByteArray("[]"));
    }

    void parsesChunked()
    {
        const auto r = parseHttpResponse("HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n3\r\nabc\r\n2\r\nde\r\n0\r\n\r\n");
        QCOMPARE(r.body, QByteArray("abcde"));
    }

    void listsContainersFromMockDaemon()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("docker.sock");
        QLocalServer server;
        QVERIFY(server.listen(path));
        connect(&server, &QLocalServer::newConnection, &server, [&server] {
            QLocalSocket *client = server.nextPendingConnection();
            connect(client, &QLocalSocket::readyRead, client, [client] {
                QByteArray body(kJson);
                client->write("HTTP/1.1 200 OK\r\nContent-Length: " + QByteArray::number(body.size()) + "\r\n\r\n" + body);
                client->disconnectFromServer();
            });
        });

        DockerClient docker(path);
        QSignalSpy ready(&docker, &DockerClient::containersReady);
        docker.listContainers();
        QVERIFY(ready.wait(3000));
        const auto list = ready.first().first().value<QList<Container>>();
        QCOMPARE(list.size(), 1);
        QCOMPARE(list[0].id, QString("abcdef123456"));
        QCOMPARE(list[0].name, QString("web"));
        QCOMPARE(list[0].state, QString("running"));
    }

    void reportsMissingDaemon()
    {
        DockerClient docker("/nonexistent/docker.sock");
        QSignalSpy failed(&docker, &DockerClient::failed);
        docker.listContainers();
        QVERIFY(failed.count() == 1 || failed.wait(3000));
    }
};

QTEST_MAIN(TestDocker)
#include "test_docker.moc"
