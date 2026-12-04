#ifdef QT_QML_DEBUG
#include <QtQuick>
#endif

#include <sailfishapp.h>
#include <QGuiApplication>
#include <QQuickView>
#include <QQmlContext>
#include <QScopedPointer>
#include <QLocale>
#include <QTranslator>

#include "cloud/endurainaccount.h"
#include "controller/appcontroller.h"
#include "map/mapcanvas.h"

#include <QtQml>
#include <QNetworkAccessManager>
#include <QNetworkDiskCache>
#include <QQmlNetworkAccessManagerFactory>
#include <QStandardPaths>
#include <QDir>

namespace {

// The store's preview images come from two CDNs that serve them without
// authentication, so an `Image` in QML loads them directly - but the QML
// engine's own network stack has no cache, which would mean re-downloading
// a 74 KB watch-face render every time the store is opened. Both hosts ask
// to be cached (`cache-control: public, max-age=2592000`), so this honours
// that: a disk cache under QStandardPaths::CacheLocation, which is inside
// what Sailjail grants.
//
// The factory has to outlive the engine, so it is declared before the view
// in main() - destruction runs in reverse.
class CachingNetworkFactory : public QQmlNetworkAccessManagerFactory
{
public:
    QNetworkAccessManager *create(QObject *parent) override
    {
        QNetworkAccessManager *manager = new QNetworkAccessManager(parent);
        const QString directory =
                QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
                + QStringLiteral("/images");
        QDir().mkpath(directory);
        QNetworkDiskCache *cache = new QNetworkDiskCache(manager);
        cache->setCacheDirectory(directory);
        // Enough for the whole catalogue's thumbnails several times over,
        // and small enough not to matter on a phone.
        cache->setMaximumCacheSize(20 * 1024 * 1024);
        manager->setCache(cache);
        return manager;
    }
};

} // namespace

int main(int argc, char *argv[])
{
    QScopedPointer<QGuiApplication> app(SailfishApp::application(argc, argv));

    QTranslator translator;
    const QString translationsDir = SailfishApp::pathTo(QStringLiteral("translations")).toLocalFile();
    if (translator.load(QLocale(), QStringLiteral("harbour-suuntosync"), QStringLiteral("-"),
                         translationsDir)) {
        app->installTranslator(&translator);
    }

    // Sailjail whitelists (and persists) ~/.local/share/<OrganizationName>/
    // <ApplicationName> based on the .desktop file's [X-Sailjail] values -
    // QStandardPaths::AppDataLocation (used for the local SQLite caches) has
    // to be built from exactly those same values, or the app ends up
    // reading/writing a directory Sailjail never actually persists across
    // launches. Keep these two values in lockstep with
    // harbour-suuntosync.desktop's [X-Sailjail] section (see the equivalent
    // comment/lesson-learned in harbour-otpcove's main.cpp).
    app->setOrganizationName(QStringLiteral("io.github.jarnose"));
    app->setApplicationName(QStringLiteral("suuntosync"));

    // The base map's own item. Registered rather than built in QML because
    // the vector tiles under a track come to tens of thousands of points, and
    // a QML Canvas would mean a QVariantMap per point - see
    // src/map/mapcanvas.h and docs/base-map.md.
    qmlRegisterType<MapCanvas>("io.github.jarnose.suuntosync", 1, 0, "MapCanvas");

    CachingNetworkFactory networkFactory;

    QScopedPointer<QQuickView> view(SailfishApp::createView());
    view->engine()->setNetworkAccessManagerFactory(&networkFactory);

    AppController controller;
    view->rootContext()->setContextProperty(QStringLiteral("AppController"), &controller);
    // The Endurain account is its own object, not a block of AppController's
    // properties: it has a page of state of its own, and more accounts are
    // expected to follow it.
    view->rootContext()->setContextProperty(QStringLiteral("Endurain"),
                                            controller.endurainAccount());

    view->setSource(SailfishApp::pathToMainQml());
    view->show();

    return app->exec();
}
