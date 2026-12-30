#include <QBuffer>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QRawFont>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSslSocket>
#include <link.h>

#include <cstdio>
#include <string_view>

bool loadedFromPackage(const char* plugin)
{
    return dl_iterate_phdr([](dl_phdr_info* info, size_t, void* data) {
        const std::string_view path(info->dlpi_name);
        const auto name = static_cast<const char*>(data);
        if (path.rfind("/pkg/plugins/", 0) != 0 || path.find(name) == path.npos)
            return 0;
        std::printf("QPA provider %s\n", info->dlpi_name);
        return 1;
    }, const_cast<char*>(plugin)) != 0;
}

bool testGlyph()
{
    const auto font = QFontDatabase::systemFont(QFontDatabase::GeneralFont);
    if (QFontDatabase::families().empty() || !QRawFont::fromFont(font).supportsCharacter('F'))
        return false;
    QImage glyph(80, 40, QImage::Format_RGB32);
    glyph.fill(Qt::white);
    QPainter painter(&glyph);
    painter.setPen(Qt::black);
    painter.setFont(font);
    painter.drawText(3, 28, QStringLiteral("Forge"));
    painter.end();
    for (int y = 0; y < glyph.height(); ++y)
        for (int x = 0; x < glyph.width(); ++x)
            if (glyph.pixel(x, y) != qRgb(255, 255, 255))
                return true;
    return false;
}

bool testImage()
{
    QImage image(8, 6, QImage::Format_RGB32);
    image.fill(Qt::blue);
    for (const char* format : { "PNG", "JPEG" })
    {
        QBuffer encoded;
        if (!encoded.open(QIODevice::ReadWrite) || !image.save(&encoded, format) || !encoded.seek(0))
            return false;
        if (QImage::fromData(encoded.data(), format).size() != image.size())
            return false;
    }
    return true;
}

int main(int argc, char** argv)
{
    if (argc != 2)
        return 2;
    const QString platform = QString::fromLatin1(argv[1]);
    QGuiApplication app(argc, argv);
    const char* plugin = platform == "xcb" ? "/libqxcb.so"
        : platform == "wayland" ? "/libqwayland-generic.so" : "/libqoffscreen.so";
    if (app.platformName() != platform || !loadedFromPackage(plugin))
        return std::fprintf(stderr, "unexpected Qt platform %s\n", qPrintable(app.platformName())), 1;
    if (!testGlyph())
        return std::fprintf(stderr, "Qt font discovery or glyph rasterization failed\n"), 1;
    if (!testImage())
        return std::fprintf(stderr, "Qt PNG or JPEG round trip failed\n"), 1;

    auto database = QSqlDatabase::addDatabase("QSQLITE");
    database.setDatabaseName(":memory:");
    if (!database.open())
        return std::fprintf(stderr, "Qt SQLite driver unavailable\n"), 1;
    QSqlQuery query(database);
    if (!query.exec("select 41 + 1") || !query.next() || query.value(0).toInt() != 42)
        return std::fprintf(stderr, "Qt SQLite query failed\n"), 1;
    if (!QSslSocket::supportsSsl())
        return std::fprintf(stderr, "Qt TLS backend unavailable\n"), 1;
    std::printf("PASS Qt %s glyph rasterization, PNG/JPEG, SQLite and TLS backend %s (%s)\n",
        qPrintable(platform), qPrintable(QSslSocket::activeBackend()),
        qPrintable(QSslSocket::sslLibraryVersionString()));
}
