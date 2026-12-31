#include "MacroIcon.h"

#include <QBitmap>
#include <QDir>
#include <QImageReader>
#include <QLoggingCategory>
#include <QPainter>
#include <QStandardPaths>
#include <QSvgRenderer>

#include <algorithm>

#include "TransferService.h"

Q_LOGGING_CATEGORY(lcMacroIcon, "macro.icon")

namespace {

constexpr int BoxIconSize = 24;

// Ảnh đã thêm được lưu lớn hơn trên box để hiện nét trong app
constexpr int StoredSize = 96;
constexpr int StoredMargin = 8;
constexpr int SvgSourceSize = 512;

const QString ImportedPrefix = "user/";

struct LibraryIcon {
    const char *name;    /* Tên file trong assets/icons, không có đuôi .svg */
    const char *label;   /* Tên dễ đọc */
    quint32 boxId;       /* Mã icon có sẵn trên box, 0: box chưa có */
};

constexpr LibraryIcon LibraryIcons[] = {
    {"macro_app", "Cửa sổ app", 1},
    {"macro_shortcut", "Bàn phím", 2},
    {"macro_text", "Chữ", 3},
    {"macro_terminal", "Dòng lệnh", 4},
    {"macro_folder", "Thư mục", 0},
    {"macro_browser", "Trình duyệt", 0},
    {"macro_build", "Búa", 0},
    {"macro_git", "Git", 0},
    {"macro_screenshot", "Máy ảnh", 5},
    {"macro_record", "Ghi hình", 7},
    {"macro_camera", "Máy quay", 0},
    {"macro_mic_off", "Tắt mic", 0},
    {"macro_chat", "Tin nhắn", 0},
    {"nav_notifications", "Chuông", 0},
    {"macro_play", "Phát", 0},
    {"nav_audio", "Nhạc", 0},
    {"macro_lock", "Khóa", 6},
    {"macro_sleep", "Ngủ", 8},
    {"nav_power", "Nguồn", 0},
    {"macro_leave", "Dấu nhân", 0},
    {"nav_home", "Nhà", 0},
    {"nav_overview", "Màn hình", 0},
    {"nav_settings", "Bánh răng", 0},
    {"download", "Tải xuống", 0},
};

const LibraryIcon *findLibraryIcon(const QString &name)
{
    for (const LibraryIcon &icon : LibraryIcons) {
        if (name == icon.name) return &icon;
    }
    return nullptr;
}

QDir importFolder()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/icons";
}

QImage createCanvas(const QSize &size)
{
    QImage image(size, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    return image;
}

QImage renderSvg(const QString &path, int size)
{
    QSvgRenderer renderer(path);
    if (!renderer.isValid()) return {};

    renderer.setAspectRatioMode(Qt::KeepAspectRatio);
    QImage image = createCanvas({size, size});
    QPainter painter(&image);
    renderer.render(&painter);
    return image;
}

QImage readImage(const QString &path)
{
    if (path.endsWith(".svg", Qt::CaseInsensitive)) return renderSvg(path, SvgSourceSize);
    return QImageReader(path).read().convertToFormat(QImage::Format_ARGB32_Premultiplied);
}

QRect visibleRect(const QImage &image)
{
    return QRegion(QBitmap::fromImage(image.createAlphaMask(Qt::ThresholdDither))).boundingRect();
}

bool hasTransparentPixel(const QImage &image)
{
    const QImage alpha = image.convertToFormat(QImage::Format_Alpha8);
    for (int y = 0; y < alpha.height(); ++y) {
        const uchar *line = alpha.constScanLine(y);
        if (std::any_of(line, line + alpha.width(), [](uchar a) { return a < 128; })) return true;
    }
    return false;
}

// Cắt phần trống quanh hình rồi đặt vào giữa ô vuông
QImage fitToSquare(const QImage &image, const QRect &visible)
{
    constexpr int ContentSize = StoredSize - 2 * StoredMargin;
    const QImage content = image.copy(visible).scaled(
        ContentSize,
        ContentSize,
        Qt::KeepAspectRatio,
        Qt::SmoothTransformation
    );

    QImage square = createCanvas({StoredSize, StoredSize});
    QRect target = content.rect();
    target.moveCenter(square.rect().center());
    QPainter(&square).drawImage(target, content);
    return square;
}

QByteArray alphaBytes(const QImage &image)
{
    const QImage alpha = image.convertToFormat(QImage::Format_Alpha8);
    QByteArray bytes;
    for (int y = 0; y < alpha.height(); ++y) {
        const auto *line = reinterpret_cast<const char *>(alpha.constScanLine(y));
        bytes.append(line, alpha.width());
    }
    return bytes;
}

QString importedName(const QByteArray &pixels)
{
    const quint32 id = TransferService::objectId(pixels);
    return ImportedPrefix + QString::number(id, 16).rightJustified(8, '0');
}

QByteArray boxPixels(const QImage &stored)
{
    return alphaBytes(stored.scaled(
        BoxIconSize,
        BoxIconSize,
        Qt::IgnoreAspectRatio,
        Qt::SmoothTransformation
    ));
}

} // namespace

MacroIcon::MacroIcon() : m_name(LibraryIcons[0].name)
{
}

MacroIcon::MacroIcon(const QString &name) : m_name(name)
{
}

MacroIcon MacroIcon::forAction(MacroAction::Type type)
{
    switch (type) {
    case MacroAction::Type::OpenApp:  return MacroIcon("macro_app");
    case MacroAction::Type::Shortcut: return MacroIcon("macro_shortcut");
    case MacroAction::Type::Text:     return MacroIcon("macro_text");
    case MacroAction::Type::Command:  return MacroIcon("macro_terminal");
    }
    Q_UNREACHABLE_RETURN({});
}

QList<MacroIcon> MacroIcon::library()
{
    QList<MacroIcon> icons;
    for (const LibraryIcon &icon : LibraryIcons)
        icons.append(MacroIcon(icon.name));
    return icons;
}

QList<MacroIcon> MacroIcon::imported()
{
    QList<MacroIcon> icons;
    const QFileInfoList files = importFolder().entryInfoList({"*.png"}, QDir::Files, QDir::Time);
    for (const QFileInfo &file : files)
        icons.append(MacroIcon(ImportedPrefix + file.completeBaseName()));
    return icons;
}

std::optional<MacroIcon> MacroIcon::importFile(const QString &path, QString *error)
{
    const QImage image = readImage(path);
    if (image.isNull()) {
        *error = "Không đọc được ảnh này.";
        return std::nullopt;
    }

    const QRect visible = visibleRect(image);
    if (visible.isEmpty()) {
        *error = "Ảnh này không có hình nào.";
        return std::nullopt;
    }
    if (!hasTransparentPixel(image)) {
        *error = "Ảnh cần có nền trong suốt.";
        return std::nullopt;
    }

    const QImage stored = fitToSquare(image, visible);
    const MacroIcon icon(importedName(boxPixels(stored)));
    const bool isSaved = QDir().mkpath(importFolder().path()) && stored.save(icon.source(), "PNG");
    if (!isSaved) {
        qCWarning(lcMacroIcon) << "Cannot write" << icon.name();
        *error = "Không lưu được ảnh vào thư mục của app.";
        return std::nullopt;
    }
    return icon;
}

std::optional<MacroIcon> MacroIcon::fromName(const QString &name)
{
    const MacroIcon icon(name);
    const bool exists = icon.isImported() ? QFile::exists(icon.source())
                                          : findLibraryIcon(name) != nullptr;
    if (exists) return icon;

    // Bản app trước lưu mã icon có sẵn trên box
    const quint32 boxId = name.toUInt();
    for (const LibraryIcon &libraryIcon : LibraryIcons) {
        if (boxId != 0 && libraryIcon.boxId == boxId) return MacroIcon(libraryIcon.name);
    }
    return std::nullopt;
}

QString MacroIcon::name() const
{
    return m_name;
}

QString MacroIcon::label() const
{
    const LibraryIcon *icon = findLibraryIcon(m_name);
    return icon ? QString(icon->label) : "Ảnh của bạn";
}

QString MacroIcon::source() const
{
    if (!isImported()) return m_name;
    return importFolder().filePath(m_name.mid(ImportedPrefix.size()) + ".png");
}

quint32 MacroIcon::id() const
{
    const LibraryIcon *icon = findLibraryIcon(m_name);
    return icon && icon->boxId != 0 ? icon->boxId : TransferService::objectId(pixels());
}

QByteArray MacroIcon::pixels() const
{
    if (!isImported()) return alphaBytes(renderSvg(":/icons/" + m_name + ".svg", BoxIconSize));

    const QImage stored(source());
    return stored.isNull() ? QByteArray(BoxIconSize * BoxIconSize, 0) : boxPixels(stored);
}

bool MacroIcon::isImported() const
{
    return m_name.startsWith(ImportedPrefix);
}
