#include <QLocalServer>
#include <QLocalSocket>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include "appsettings.h"
#include "composeproject.h"
#include "details.h"
#include "dockerclient.h"
#include "filtermodel.h"
#include <QStandardItemModel>
#include "projectregistry.h"
#include "httpresponse.h"
#include "resource.h"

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

    void parsesResourceRows()
    {
        const auto images = parseRows(Resource::Images, R"([{"Id":"sha256:abcdef1234567890","RepoTags":["nginx:latest"],"Size":1000}])");
        QCOMPARE(images[0].title, QString("nginx:latest"));
        QCOMPARE(images[0].subtitle, QString("abcdef123456"));
        const auto volumes = parseRows(Resource::Volumes, R"({"Volumes":[{"Name":"data","Driver":"local","Mountpoint":"/v/data"}]})");
        QCOMPARE(volumes[0].title, QString("data"));
        QCOMPARE(volumes[0].detail, QString("local"));
        const auto networks = parseRows(Resource::Networks, R"([{"Name":"bridge","Id":"1234567890abcdef","Driver":"bridge","Scope":"local"}])");
        QCOMPARE(networks[0].detail, QString("bridge / local"));
    }

    void buildsProjectsFromLabelsAndRegistry()
    {
        QList<Container> containers = {{"a", "web", "nginx", "running", "Up", "/srv/shop"},
                                       {"b", "db", "pg", "exited", "Exited", "/srv/shop"},
                                       {"c", "solo", "x", "exited", "Exited", ""}};
        const auto projects = buildProjects({"/srv/blog"}, {"/srv/old"}, {"/srv/old"}, containers);
        QCOMPARE(projects.size(), 3);
        QCOMPARE(projects[0].name, QString("shop"));
        QCOMPARE(projects[0].running, 1);
        QCOMPARE(projects[0].total, 2);
        QCOMPARE(projects[1].name, QString("blog"));
        QVERIFY(projects[1].registered && projects[1].total == 0);
        QCOMPARE(projects[2].name, QString("old"));
        QVERIFY(!projects[2].registered && projects[2].hidden && !projects[1].hidden);
    }

    void registryPersistsAndDedupes()
    {
        QTemporaryDir dir;
        const QString file = dir.filePath("cfg/projects.json");
        {
            ProjectRegistry registry(file);
            QVERIFY(registry.add("/srv/a"));
            QVERIFY(!registry.add("/srv/a"));
            QVERIFY(registry.add("/srv/b"));
            registry.remove("/srv/b");
            registry.setHidden("/srv/a", true);
        }
        QCOMPARE(ProjectRegistry(file).paths(), QStringList{"/srv/a"});
        QCOMPARE(ProjectRegistry(file).hiddenPaths(), QStringList{"/srv/a"});
    }

    void scansForComposeFilesAndSkipsNoise()
    {
        QTemporaryDir dir;
        QDir root(dir.path());
        root.mkpath("apps/jellyfin");
        root.mkpath("apps/node_modules/pkg");
        root.mkpath(".hidden/stack");
        for (const char *p : {"apps/jellyfin/compose.yaml", "apps/node_modules/pkg/compose.yaml", ".hidden/stack/compose.yaml"})
            QFile(root.filePath(p)).open(QIODevice::WriteOnly);
        QCOMPARE(scanForComposeProjects(dir.path(), 4), QStringList{root.filePath("apps/jellyfin")});
        QVERIFY(scanForComposeProjects(dir.path(), 1).isEmpty());
    }

    void namesProjectsByDistinctiveFolder()
    {
        QCOMPARE(projectName("/home/u/Documents/jellyfin"), QString("jellyfin"));
        QCOMPARE(projectName("/home/u/Documents/synaxis/deploy/dev"), QString("synaxis/deploy/dev"));
        QCOMPARE(projectName("/home/u/Documents/metis/localhost"), QString("metis/localhost"));
    }

    void settingsPersist()
    {
        QTemporaryDir dir;
        const QString file = dir.filePath("settings.ini");
        {
            AppSettings settings(file);
            QCOMPARE(settings.theme(), QString("system"));
            QVERIFY(settings.trayEnabled() && settings.scanHome());
            settings.setTheme("dark");
            QCOMPARE(settings.logLines(), 1000);
            QVERIFY(settings.confirmCompose() && !settings.closeToTray());
            settings.setScanHome(false);
            settings.setLogLines(5000);
            settings.setStartPage("Compose");
        }
        AppSettings reloaded(file);
        QCOMPARE(reloaded.theme(), QString("dark"));
        QVERIFY(!reloaded.scanHome());
        QCOMPARE(reloaded.logLines(), 5000);
        QCOMPARE(reloaded.startPage(), QString("Compose"));
        reloaded.setTheme("system");
    }

    void demuxesLogFrames()
    {
        QByteArray framed;
        for (const QByteArray &line : {QByteArray("out\n"), QByteArray("err\n")})
            framed += QByteArray("\x01\0\0\0\0\0\0", 7) + char(line.size()) + line;
        QCOMPARE(demuxLogs(framed), QString("out\nerr\n"));
        QCOMPARE(demuxLogs("plain tty output\n"), QString("plain tty output\n"));
    }

    void keepsLogTail()
    {
        QCOMPARE(keepTail("short", 10), QString("short"));
        const QString trimmed = keepTail("one\ntwo\nthree\n", 8);
        QVERIFY(trimmed.endsWith("\nthree\n"));
        QVERIFY(!trimmed.contains("two"));
    }

    void summarizesContainer()
    {
        const QByteArray json = R"({"State":{"Status":"running"},"Config":{"Image":"nginx","Labels":{}},
            "NetworkSettings":{"Ports":{"80/tcp":[{"HostIp":"0.0.0.0","HostPort":"8080"},{"HostIp":"::","HostPort":"8080"}],"443/tcp":null}}})";
        const QList<Fact> facts = summarize("container", json);
        QCOMPARE(facts.first().value, QString("running"));
        const auto ports = std::find_if(facts.begin(), facts.end(), [](const Fact &f) { return f.label == "Ports"; });
        QCOMPARE(ports->value, QString("443/tcp\n8080 -> 80/tcp"));
        QVERIFY(std::none_of(facts.begin(), facts.end(), [](const Fact &f) { return f.value.isEmpty(); }));
    }

    void buildsInspectPaths()
    {
        QCOMPARE(inspectPath("image", "sha256:ab"), QString("/images/sha256%3Aab/json"));
        QCOMPARE(inspectPath("volume", "data"), QString("/volumes/data"));
    }

    void findsComposeFile()
    {
        QTemporaryDir dir;
        QVERIFY(findComposeFile(dir.path()).isEmpty());
        QFile(dir.filePath("docker-compose.yml")).open(QIODevice::WriteOnly);
        QCOMPARE(findComposeFile(dir.path()), QString("docker-compose.yml"));
    }

    void filtersBySearchAndState()
    {
        QStandardItemModel source;
        source.setItemRoleNames({{Qt::UserRole + 1, "name"}, {Qt::UserRole + 2, "containerState"}});
        for (auto [name, state] : {std::pair{"web", "running"}, {"db", "exited"}, {"Webhook", "exited"}}) {
            auto *item = new QStandardItem;
            item->setData(name, Qt::UserRole + 1);
            item->setData(state, Qt::UserRole + 2);
            source.appendRow(item);
        }
        FilterModel filter;
        filter.setSourceModel(&source);
        filter.setStateRole("containerState");
        QCOMPARE(filter.rowCount(), 3);
        filter.setText("WEB");
        QCOMPARE(filter.rowCount(), 2);
        filter.setStates({"exited"});
        QCOMPARE(filter.rowCount(), 1);
        QCOMPARE(filter.sourceRow(0), 2);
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
