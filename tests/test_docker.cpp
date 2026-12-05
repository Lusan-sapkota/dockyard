#include <QLocalServer>
#include <QLocalSocket>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QRandomGenerator>
#include <QtTest>

#include "appsettings.h"
#include "composefile.h"
#include "composeproject.h"
#include "details.h"
#include "dockerclient.h"
#include "dockercontext.h"
#include "eventstream.h"
#include "logdemuxer.h"
#include "filtermodel.h"
#include "linemodel.h"
#include "notifier.h"
#include <QStandardItemModel>
#include "projectregistry.h"
#include "prune.h"
#include "release.h"
#include "httpresponse.h"
#include "resource.h"
#include "stats.h"
#include "statsfeed.h"
#include "terminal.h"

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

    void parsesResponseWithoutHeaders()
    {
        const auto r = parseHttpResponse("HTTP/1.1 204 No Content\r\n\r\n");
        QVERIFY(r.valid);
        QCOMPARE(r.status, 204);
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

    void sendsContainerActions()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("docker.sock");
        QLocalServer server;
        QVERIFY(server.listen(path));
        QList<QByteArray> requests;
        connect(&server, &QLocalServer::newConnection, this, [&] {
            QLocalSocket *client = server.nextPendingConnection();
            connect(client, &QLocalSocket::readyRead, client, [&, client] {
                const QByteArray request = client->readAll();
                requests.append(request.left(request.indexOf("\r\n")));
                const bool missing = request.contains("/gone/");
                client->write(missing ? "HTTP/1.1 404 Not Found\r\nContent-Length: 27\r\n\r\n{\"message\":\"No such thing\"}"
                                      : "HTTP/1.1 204 No Content\r\n\r\n");
                client->disconnectFromServer();
            });
        });

        DockerClient docker(path);
        QSignalSpy acted(&docker, &DockerClient::acted);
        QSignalSpy failed(&docker, &DockerClient::failed);
        docker.act("abc", "stop");
        QVERIFY(acted.wait(3000));
        docker.act("abc", "remove");
        QVERIFY(acted.wait(3000));
        docker.act("gone", "start");
        QVERIFY(failed.wait(3000));
        QSignalSpy pruned(&docker, &DockerClient::pruned);
        docker.prune("volumes");
        QVERIFY(pruned.wait(3000));
        docker.prune("networks");
        QCOMPARE(requests[0], QByteArray("POST /containers/abc/stop HTTP/1.1"));
        QCOMPARE(requests[1], QByteArray("DELETE /containers/abc?force=1 HTTP/1.1"));
        QCOMPARE(requests[3], QByteArray("POST /volumes/prune HTTP/1.1"));
        QCOMPARE(requests.size(), 4);
        QCOMPARE(failed.first().first().toString(), QString("No such thing"));
    }

    void streamsEventsAndReconnects()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("docker.sock");
        QLocalServer server;
        QVERIFY(server.listen(path));
        QList<QLocalSocket *> clients;
        connect(&server, &QLocalServer::newConnection, this, [&] {
            QLocalSocket *client = server.nextPendingConnection();
            clients.append(client);
            connect(client, &QLocalSocket::readyRead, client, [client] {
                client->readAll();
                client->write("HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n");
                client->write("1d\r\n{\"Type\":\"container\",\"Action\":\r\n");
                client->flush();
                QTimer::singleShot(50, client, [client] {
                    client->write("9\r\n\"start\"}\n\r\n");
                    client->write("21\r\n{\"Type\":\"image\",\"Action\":\"pull\"}\n\r\n");
                    client->flush();
                });
            });
        });

        EventStream stream(path);
        QSignalSpy events(&stream, &EventStream::event);
        QSignalSpy connected(&stream, &EventStream::connected);
        QSignalSpy dropped(&stream, &EventStream::dropped);
        stream.start();
        QTRY_COMPARE_WITH_TIMEOUT(events.size(), 2, 3000);
        QCOMPARE(events[0].first().toJsonObject()["Action"].toString(), QString("start"));
        QCOMPARE(events[1].first().toJsonObject()["Type"].toString(), QString("image"));

        clients.first()->disconnectFromServer();
        QVERIFY(dropped.wait(3000));
        QTRY_COMPARE_WITH_TIMEOUT(connected.size(), 2, 3000);
    }

    void sumsProjectStatsAndPausesWhenHidden()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("docker.sock");
        QLocalServer server;
        QVERIFY(server.listen(path));
        int open = 0;
        connect(&server, &QLocalServer::newConnection, this, [&] {
            QLocalSocket *client = server.nextPendingConnection();
            ++open;
            connect(client, &QLocalSocket::disconnected, this, [&open] { --open; });
            connect(client, &QLocalSocket::readyRead, client, [client] {
                client->readAll();
                const QByteArray sample = "{\"memory_stats\":{\"usage\":1048576}}\n";
                client->write("HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n" + QByteArray::number(sample.size(), 16) + "\r\n" + sample + "\r\n");
                client->flush();
            });
        });

        StatsFeed feed(path);
        feed.setContainers({"a", "b"});
        QTRY_VERIFY_WITH_TIMEOUT(feed.ready(), 3000);
        QCOMPARE(open, 2);
        QCOMPARE(feed.memoryHistory().last().toDouble(), 2.0 * 1048576);
        QVERIFY(feed.memory().contains("2 containers"));

        feed.setWatching(false);
        QTRY_COMPARE_WITH_TIMEOUT(open, 0, 3000);
        feed.setContainers({"a"});
        QTest::qWait(100);
        QCOMPARE(open, 0);
        feed.setWatching(true);
        QTRY_COMPARE_WITH_TIMEOUT(open, 1, 3000);
        QCOMPARE(dockyard::runningContainerIds("[{\"Id\":\"x\",\"State\":\"running\"},{\"Id\":\"y\",\"State\":\"exited\"}]"), QStringList{"x"});
        feed.stop();
        QTRY_COMPARE_WITH_TIMEOUT(open, 0, 3000);
    }

    void parsesStatsSample()
    {
        const QJsonObject sample = QJsonDocument::fromJson(R"({
            "cpu_stats": {"cpu_usage": {"total_usage": 3000}, "system_cpu_usage": 20000, "online_cpus": 4},
            "precpu_stats": {"cpu_usage": {"total_usage": 1000}, "system_cpu_usage": 10000},
            "memory_stats": {"usage": 500, "limit": 4000, "stats": {"inactive_file": 100}}})").object();
        const ContainerStats stats = parseStats(sample);
        QCOMPARE(stats.cpuPercent, 80.0);
        QCOMPARE(stats.memoryUsed, 400);
        QCOMPARE(stats.memoryLimit, 4000);

        QJsonObject first = sample;
        first["precpu_stats"] = QJsonObject();
        QCOMPARE(parseStats(first).cpuPercent, 0.0);
    }

    void plansPruneFromDiskUsage()
    {
        const QByteArray df = R"({
            "Images": [{"Id": "sha256:aaaaaaaaaaaa1", "RepoTags": [], "Size": 300, "SharedSize": 100, "Containers": 0},
                       {"Id": "sha256:bbbbbbbbbbbb2", "RepoTags": ["<none>:<none>"], "Size": 50, "SharedSize": -1, "Containers": 1},
                       {"Id": "sha256:cccccccccccc3", "RepoTags": ["nginx:latest"], "Size": 900, "Containers": 0}],
            "Containers": [{"Names": ["/old"], "State": "exited", "SizeRw": 40},
                           {"Names": ["/web"], "State": "running", "SizeRw": 10},
                           {"Names": ["/new"], "State": "created"}],
            "Volumes": [{"Name": "named-data", "Labels": {}, "UsageData": {"RefCount": 0, "Size": 1000}},
                        {"Name": "0123456789abcdef", "Labels": {"com.docker.volume.anonymous": ""}, "UsageData": {"RefCount": 0, "Size": 70}},
                        {"Name": "fedcba9876543210", "Labels": {"com.docker.volume.anonymous": ""}, "UsageData": {"RefCount": 1, "Size": 5}}]})";
        const PrunePlan images = planPrune("images", df);
        QCOMPARE(images.count, 1);
        QCOMPARE(images.bytes, 200);
        QCOMPARE(images.names, QStringList{"aaaaaaaaaaaa"});
        const PrunePlan containers = planPrune("containers", df);
        QCOMPARE(containers.names, QStringList({"old", "new"}));
        QCOMPARE(containers.bytes, 40);
        const PrunePlan volumes = planPrune("volumes", df);
        QCOMPARE(volumes.names, QStringList{"0123456789ab"});
        QCOMPARE(volumes.bytes, 70);
        QVERIFY(!isPrunable("networks"));
    }

    void buildsTerminalCommands()
    {
        const QStringList exec = execShellCommand("abc");
        QCOMPARE(exec.mid(0, 4), QStringList({"docker", "exec", "-it", "abc"}));
        QCOMPARE(terminalCommand({"konsole"}, {"docker", "ps"}), QStringList({"konsole", "-e", "docker", "ps"}));
        QCOMPARE(terminalCommand({"/usr/bin/gnome-terminal"}, {"docker"}), QStringList({"/usr/bin/gnome-terminal", "--", "docker"}));
        QCOMPARE(terminalCommand({"alacritty", "--class", "x"}, {"docker"}), QStringList({"alacritty", "--class", "x", "-e", "docker"}));
        QCOMPARE(terminalCommand({}, {"docker"}), QStringList());
    }

    void demuxesRandomSplits()
    {
        QRandomGenerator random(42);
        const QStringList samples = {"plain", "ünïcödé ✓ 日本語", "", "tab\tand spaces  ", "crlf\r", QString(5000, 'x')};
        for (int round = 0; round < 200; ++round) {
            QStringList expected;
            QByteArray text;
            for (int i = 0; i < 20; ++i) {
                const QString line = QString::number(i) + samples[random.bounded(int(samples.size()))];
                expected.append(line.endsWith('\r') ? line.chopped(1) : line);
                text += line.toUtf8() + '\n';
            }
            QByteArray framed;
            for (int pos = 0; pos < text.size();) {
                const int size = 1 + random.bounded(300);
                const QByteArray part = text.mid(pos, size);
                const quint32 n = part.size();
                framed += QByteArray(1, char(1 + random.bounded(2))) + QByteArray(3, 0)
                    + char(n >> 24) + char(n >> 16) + char(n >> 8) + char(n) + part;
                pos += size;
            }
            LogDemuxer demux;
            QStringList lines;
            for (int pos = 0; pos < framed.size();) {
                const int size = 1 + random.bounded(64);
                lines += demux.feed(framed.mid(pos, size));
                pos += size;
            }
            lines += demux.flush();
            QCOMPARE(lines, expected);
        }
    }

    void streamsChunkedEventsInTinyWrites()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("docker.sock");
        QLocalServer server;
        QVERIFY(server.listen(path));
        QByteArray body = "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n";
        for (int i = 0; i < 300; ++i) {
            const QByteArray event = "{\"Type\":\"container\",\"Action\":\"start\",\"n\":" + QByteArray::number(i) + ",\"s\":\"ü\\r\\n\"}\n";
            body += QByteArray::number(event.size(), 16) + "\r\n" + event + "\r\n";
        }
        connect(&server, &QLocalServer::newConnection, this, [&] {
            QLocalSocket *client = server.nextPendingConnection();
            auto *timer = new QTimer(client);
            auto pos = std::make_shared<int>(0);
            auto random = std::make_shared<QRandomGenerator>(7);
            connect(timer, &QTimer::timeout, client, [client, timer, pos, random, body] {
                const int size = 1 + random->bounded(40);
                client->write(body.mid(*pos, size));
                client->flush();
                *pos += size;
                if (*pos >= body.size())
                    timer->stop();
            });
            connect(client, &QLocalSocket::readyRead, client, [client, timer] { client->readAll(); timer->start(0); });
        });

        EventStream stream(path);
        QList<int> seen;
        connect(&stream, &EventStream::event, this, [&](const QJsonObject &e) { seen.append(e["n"].toInt()); });
        stream.start();
        QTRY_COMPARE_WITH_TIMEOUT(seen.size(), 300, 10000);
        for (int i = 0; i < 300; ++i)
            QCOMPARE(seen[i], i);
    }

    void parsesReleasesAndPicksAssets()
    {
        const QByteArray json = "{\"tag_name\":\"v0.2.0\",\"html_url\":\"https://github.com/o/r/releases/tag/v0.2.0\",\"assets\":["
            "{\"name\":\"dockyard_0.2.0_amd64.deb\",\"browser_download_url\":\"https://github.com/o/r/releases/download/v0.2.0/dockyard_0.2.0_amd64.deb\"},"
            "{\"name\":\"dockyard-0.2.0-x86_64.AppImage\",\"browser_download_url\":\"https://github.com/o/r/releases/download/v0.2.0/dockyard-0.2.0-x86_64.AppImage\"},"
            "{\"name\":\"evil.rpm\",\"browser_download_url\":\"http://example.com/evil.rpm\"}]}";
        const dockyard::Release release = dockyard::parseRelease(QJsonDocument::fromJson(json).object());
        QCOMPARE(release.version, QString("0.2.0"));
        QCOMPARE(release.assets.size(), 2);
        QVERIFY(dockyard::isNewer("0.2.0", "0.1.0"));
        QVERIFY(dockyard::isNewer("0.10.0", "0.9.3-4-gabc-dirty"));
        QVERIFY(!dockyard::isNewer("0.2.0", "0.2.0-3-gabc"));
        QVERIFY(!dockyard::isNewer("", "0.1.0"));
        QCOMPARE(dockyard::assetFor(dockyard::InstallKind::Deb, release.assets.keys()), QString("dockyard_0.2.0_amd64.deb"));
        QCOMPARE(dockyard::assetFor(dockyard::InstallKind::AppImage, release.assets.keys()), QString("dockyard-0.2.0-x86_64.AppImage"));
        QVERIFY(dockyard::assetFor(dockyard::InstallKind::Rpm, release.assets.keys()).isEmpty());
        QVERIFY(dockyard::assetFor(dockyard::InstallKind::Other, release.assets.keys()).isEmpty());
    }

    void verifiesSignedChecksums()
    {
        const QByteArray key = "-----BEGIN PUBLIC KEY-----\nMCowBQYDK2VwAyEANnkv9j8l4njBefMK0n+udihDhAIGWOWXtUHwX74lYjI=\n-----END PUBLIC KEY-----\n";
        const QByteArray sums = "abc123  dockyard_0.2.0_amd64.deb\n";
        const QByteArray signature = QByteArray::fromBase64("SyDyVUoZfMfkUp9jubxFfq/De+RWpCnMoAH5KjM7xTlCtOQmOwadlX4U4flRed3tLelK9LefKCs5aB5j9WhtBA==");
        QVERIFY(dockyard::verifySignature(sums, signature, key));
        QVERIFY(!dockyard::verifySignature("abc124  dockyard_0.2.0_amd64.deb\n", signature, key));
        QVERIFY(!dockyard::verifySignature(sums, signature, "not a key"));
        QFile shipped(QFINDTESTDATA("../packaging/release-key.pem"));
        QVERIFY(shipped.open(QIODevice::ReadOnly));
        QVERIFY(!dockyard::verifySignature(sums, signature, shipped.readAll()));
        QCOMPARE(dockyard::checksumFor(sums, "dockyard_0.2.0_amd64.deb"), QByteArray("abc123"));
        QCOMPARE(dockyard::checksumFor("ABC *x.deb\n", "x.deb"), QByteArray("abc"));
        QVERIFY(dockyard::checksumFor(sums, "dockyard_0.2.0_amd64.de").isEmpty());
    }

    void filtersAndTrimsLines()
    {
        LineModel model;
        QSignalSpy removed(&model, &QAbstractItemModel::rowsRemoved);
        model.setLines({"info start", "ERROR one", "info two"});
        QCOMPARE(model.rowCount(), 3);
        model.setFilter("error");
        QCOMPARE(model.joined(), QString("ERROR one"));
        model.setFilter("Error");
        QCOMPARE(model.rowCount(), 0);
        model.setFilter("err(");
        QCOMPARE(model.rowCount(), 0);
        model.setFilter("error");
        model.append({"error three", "info four"}, 2);
        QCOMPARE(model.total(), 3);
        QCOMPARE(model.joined(), QString("error three"));
        QCOMPARE(removed.size(), 1);
        model.append({"ERROR five"}, 10);
        QCOMPARE(model.total(), 1);
        QCOMPARE(model.joined(), QString("ERROR five"));
        model.setFilter("");
        QCOMPARE(model.rowCount(), 1);
    }

    void linksVolumesToComposeProjects()
    {
        const auto volumes = parseRows(Resource::Volumes, R"({"Volumes":[{"Name":"web_data","Labels":{"com.docker.compose.project":"web"}},{"Name":"loose"}]})");
        QCOMPARE(volumes[0].project, QString("web"));
        QVERIFY(volumes[1].project.isEmpty());
        QCOMPARE(defaultComposeName("/home/me/My App.v2"), QString("myappv2"));
        const auto containers = parseContainers(R"([{"Id":"abc","Names":["/web-db-1"],"Labels":{"com.docker.compose.project":"web","com.docker.compose.project.working_dir":"/srv/web"}}])");
        QCOMPARE(containers[0].composeProject, QString("web"));
    }

    void notifiesOnlyUnexpectedExits()
    {
        Notifier notifier;
        QSignalSpy spy(&notifier, &Notifier::notify);
        notifier.handleEvent("container", "die", "a", {{"name", "web"}, {"exitCode", "0"}});
        notifier.handleEvent("container", "kill", "b", {{"signal", "15"}});
        notifier.handleEvent("container", "die", "b", {{"name", "db"}, {"exitCode", "137"}});
        QCOMPARE(spy.size(), 0);
        notifier.handleEvent("container", "die", "b", {{"name", "db"}, {"exitCode", "1"}});
        QCOMPARE(spy.size(), 1);
        QCOMPARE(spy[0][0].toString(), QString("db stopped"));
        QVERIFY(spy[0][2].toBool());
        notifier.composeFinished("shop", "up", true);
        QCOMPARE(spy[1][0].toString(), QString("docker compose up finished"));
        QVERIFY(!spy[1][2].toBool());
    }

    void switchesDockerContexts()
    {
        QTemporaryDir config;
        const QString sock = config.filePath("rootless.sock");
        const auto writeFile = [&](const QString &path, const QByteArray &text) {
            QDir().mkpath(QFileInfo(path).path());
            QFile file(path);
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write(text);
        };
        writeFile(config.filePath("contexts/meta/a/meta.json"), "{\"Name\":\"rootless\",\"Endpoints\":{\"docker\":{\"Host\":\"unix://" + sock.toUtf8() + "\"}}}");
        writeFile(config.filePath("contexts/meta/b/meta.json"), "{\"Name\":\"remote\",\"Endpoints\":{\"docker\":{\"Host\":\"tcp://10.0.0.2:2376\"}}}");
        writeFile(config.filePath("config.json"), R"({"currentContext":"rootless"})");

        const QList<DockerContext> contexts = listContexts(config.path());
        QCOMPARE(contexts.size(), 2);
        QCOMPARE(contexts[0].name, QString("default"));
        QCOMPARE(contexts[1].socketPath, sock);
        QCOMPARE(currentContext(config.path()), QString("rootless"));

        QLocalServer server;
        QVERIFY(server.listen(sock));
        connect(&server, &QLocalServer::newConnection, &server, [&server] {
            QLocalSocket *client = server.nextPendingConnection();
            connect(client, &QLocalSocket::readyRead, client, [client] {
                client->write("HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\n[]");
                client->disconnectFromServer();
            });
        });
        const QByteArray saved = qgetenv("DOCKER_HOST");
        DockerClient docker;
        useContext("rootless", config.path());
        QSignalSpy ready(&docker, &DockerClient::containersReady);
        docker.listContainers();
        QVERIFY(ready.wait(3000));
        useContext("default", config.path());
        QCOMPARE(DockerClient::defaultSocketPath(), contexts[0].socketPath);
        saved.isNull() ? qunsetenv("DOCKER_HOST") : qputenv("DOCKER_HOST", saved);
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
            QVERIFY(QFile(root.filePath(p)).open(QIODevice::WriteOnly));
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
            QVERIFY(settings.notifications());
            settings.setNotifications(false);
            QVERIFY(!settings.sidebarCollapsed());
            settings.setSidebarCollapsed(true);
        }
        AppSettings reloaded(file);
        QCOMPARE(reloaded.theme(), QString("dark"));
        QVERIFY(!reloaded.scanHome());
        QCOMPARE(reloaded.logLines(), 5000);
        QCOMPARE(reloaded.startPage(), QString("Compose"));
        QVERIFY(!reloaded.notifications());
        QVERIFY(reloaded.sidebarCollapsed());
        reloaded.setTheme("system");
    }

    void demuxesLogFramesAcrossReads()
    {
        QByteArray framed;
        for (const QByteArray &part : {QByteArray("out\npar"), QByteArray("tial\r\n"), QByteArray("last")})
            framed += QByteArray("\x01\0\0\0\0\0\0", 7) + char(part.size()) + part;
        LogDemuxer demux;
        QStringList lines;
        for (int pos = 0; pos < framed.size(); pos += 5)
            lines += demux.feed(framed.mid(pos, 5));
        QCOMPARE(lines, QStringList({"out", "partial"}));
        QCOMPARE(demux.flush(), QStringList{"last"});

        LogDemuxer tty;
        QCOMPARE(tty.feed("plain tty"), QStringList());
        QCOMPARE(tty.feed(" output\nnext\n"), QStringList({"plain tty output", "next"}));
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

    void summarizesCompose()
    {
        const QByteArray json = R"([{"Names":["/shop-web-1"],"State":"running","Labels":{"com.docker.compose.service":"web"}},
            {"Names":["/shop-db-1"],"State":"exited","Labels":{"com.docker.compose.service":"db"}}])";
        const QList<Fact> facts = composeFacts("/nowhere", json);
        QCOMPARE(facts[1].value, QString("Not found"));
        QCOMPARE(facts[2].value, QString("1 of 2 containers"));
        QCOMPARE(facts[3].value, QString("db  exited  (shop-db-1)\nweb  running  (shop-web-1)"));
    }

    void quickChecksComposeText()
    {
        QCOMPARE(quickComposeCheck("services:\n  web:\n    image: nginx\n"), QString());
        QCOMPARE(quickComposeCheck("include:\n  - a.yml\n"), QString());
        QVERIFY(quickComposeCheck("  \n").contains("empty"));
        QVERIFY(quickComposeCheck("services:\n\tweb: {}\n").contains("Line 2"));
        QVERIFY(quickComposeCheck("web:\n  image: nginx\n").contains("services"));
        QCOMPARE(quickComposeCheck("services:\n  web:\n    command: echo \"a\tb\"\n"), QString());
    }

    void refusesUnsafeComposeSaves()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("compose.yml");
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly) && file.write("services: {}\n") > 0);
        file.close();
        ComposeFileSaver saver;
        QSignalSpy done(&saver, &ComposeFileSaver::done);
        saver.save(path, "broken", QFileInfo(path).lastModified().addSecs(-60));
        saver.save(dir.filePath("missing.yml"), "x", {});
        QCOMPARE(done.count(), 2);
        QVERIFY(!done[0][0].toBool() && done[0][1].toString().contains("changed on disk"));
        QVERIFY(!done[1][0].toBool());
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), QByteArray("services: {}\n"));
    }

    void savesOnlyValidComposeFiles()
    {
        if (QStandardPaths::findExecutable("docker").isEmpty())
            QSKIP("docker is not installed");
        QTemporaryDir dir;
        const QString path = dir.filePath("compose.yml");
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly) && file.write("services: {}\n") > 0);
        file.close();
        ComposeFileSaver saver;
        QSignalSpy done(&saver, &ComposeFileSaver::done);
        QSignalSpy checked(&saver, &ComposeFileSaver::checked);
        saver.check(path, "services: [");
        QVERIFY(checked.wait(20000));
        QVERIFY(!checked.last()[0].toBool());
        QVERIFY(!checked.last()[1].toString().contains(".dockyard-"));
        saver.save(path, "services: [", QFileInfo(path).lastModified());
        QVERIFY(done.wait(20000));
        QVERIFY(!done.last()[0].toBool());
        const QString valid = "services:\n  web:\n    image: nginx\n";
        saver.save(path, valid, QFileInfo(path).lastModified());
        QVERIFY(done.wait(20000));
        QVERIFY2(done.last()[0].toBool(), qPrintable(done.last()[1].toString()));
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(QString::fromUtf8(file.readAll()), valid);
        QCOMPARE(QDir(dir.path()).entryList({".dockyard-*"}, QDir::Hidden | QDir::Files).size(), 0);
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
        QVERIFY(QFile(dir.filePath("docker-compose.yml")).open(QIODevice::WriteOnly));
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
