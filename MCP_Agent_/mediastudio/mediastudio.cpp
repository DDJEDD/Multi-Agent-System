#include "mediastudio.h"
#include "liquidglass.h"

#include <QApplication>
#include <QAudioOutput>
#include <QBuffer>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QKeySequence>
#include <QTransform>
#include <QDirIterator>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QImageReader>
#include <QLayout>
#include <QLayoutItem>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMediaPlayer>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QProcess>
#include <QRegularExpression>
#include <QSettings>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSplitter>
#include <QInputDialog>
#include <QSizePolicy>
#include <QTabWidget>
#include <QSlider>
#include <QStandardPaths>
#include <QStyle>
#include <QStyleFactory>
#include <QTextEdit>
#include <QTimer>
#include <QUrl>
#include <QUuid>
#include <QVBoxLayout>
#include <QVideoFrame>
#include <QVideoSink>
#include <QtMath>
#include <algorithm>
#include <cmath>
#include <functional>

namespace {

enum class Kind { Image, Video, Audio };

struct Grade {
    qreal exposure = 0;
    qreal contrast = 0;
    qreal highlights = 0;
    qreal shadows = 0;
    qreal saturation = 0;
    qreal vibrance = 0;
    qreal warmth = 0;
    qreal tint = 0;
    qreal fade = 0;
    qreal vignette = 0;
    qreal blur = 0;
    qreal sharpen = 0;
};

struct Crop {
    qreal x = 0, y = 0, w = 1, h = 1;
    int rotate = 0;
    bool flipH = false;
    bool flipV = false;
};

struct TextLayer {
    QString id;
    QString text;
    qreal x = 0.5;
    qreal y = 0.82;
    int size = 64;
    QString color = QStringLiteral("#FFFFFF");
    bool bold = true;
};

struct Clip {
    QString id;
    Kind kind = Kind::Image;
    QString path;
    QString name;
    qreal sourceDuration = 3.0;
    qreal inPoint = 0;
    qreal outPoint = 3.0;
    qreal speed = 1.0;
    qreal volume = 1.0;
    bool muted = false;
    qreal opacity = 1.0;
    QString fit = QStringLiteral("cover");
    QString transition = QStringLiteral("fade");
    qreal transitionDur = 0.35;
    QString prompt;
    QString generatedAs;
    Grade grade;
    Crop crop;
    QVector<TextLayer> texts;
    QSize nativeSize;
};

struct AudioBed {
    QString id;
    QString path;
    QString name;
    qreal start = 0;
    qreal inPoint = 0;
    qreal outPoint = 0;
    qreal sourceDuration = 0;
    qreal volume = 0.8;
    qreal fadeIn = 0.15;
    qreal fadeOut = 0.35;
    bool muted = false;
};

struct Asset {
    QString path;
    QString name;
    Kind kind = Kind::Image;
    qreal duration = 0;
    QSize size;
    QImage thumb;
};

struct Project {
    QString name = QStringLiteral("Новый проект");
    int canvasW = 1080;
    int canvasH = 1920;
    int fps = 30;
    QString canvasPreset = QStringLiteral("9:16");
    QVector<Clip> clips;
    QVector<AudioBed> audio;
    QString musicPath;
    qreal musicVolume = 0.22;
    bool duckMusic = true;
    bool safeArea = false;
};

QString kindName(Kind kind)
{
    if (kind == Kind::Video) return QStringLiteral("видео");
    if (kind == Kind::Audio) return QStringLiteral("звук");
    return QStringLiteral("фото");
}

Kind kindFromPath(const QString &path)
{
    const QString ext = QFileInfo(path).suffix().toLower();
    static const QStringList images{QStringLiteral("png"), QStringLiteral("jpg"), QStringLiteral("jpeg"),
                                    QStringLiteral("webp"), QStringLiteral("bmp"), QStringLiteral("tif"),
                                    QStringLiteral("tiff"), QStringLiteral("gif")};
    static const QStringList videos{QStringLiteral("mp4"), QStringLiteral("mov"), QStringLiteral("webm"),
                                    QStringLiteral("mkv"), QStringLiteral("m4v"), QStringLiteral("avi")};
    static const QStringList audios{QStringLiteral("mp3"), QStringLiteral("wav"), QStringLiteral("m4a"),
                                    QStringLiteral("aac"), QStringLiteral("ogg"), QStringLiteral("flac"),
                                    QStringLiteral("opus")};
    if (images.contains(ext)) return Kind::Image;
    if (videos.contains(ext)) return Kind::Video;
    if (audios.contains(ext)) return Kind::Audio;
    return Kind::Image;
}

bool isMediaPath(const QString &path)
{
    const QString ext = QFileInfo(path).suffix().toLower();
    return kindFromPath(path) != Kind::Image || QStringList{QStringLiteral("png"), QStringLiteral("jpg"),
            QStringLiteral("jpeg"), QStringLiteral("webp"), QStringLiteral("bmp"), QStringLiteral("tif"),
            QStringLiteral("tiff"), QStringLiteral("gif")}.contains(ext);
}

QString mediaRoot()
{
    const QString root = QCoreApplication::applicationDirPath() + QStringLiteral("/Media");
    QDir().mkpath(root + QStringLiteral("/export"));
    QDir().mkpath(root + QStringLiteral("/cache"));
    return root;
}

QString findBinary(const QString &name)
{
    const QStringList candidates{
        QStringLiteral("/opt/homebrew/bin/") + name,
        QStringLiteral("/usr/local/bin/") + name,
        QCoreApplication::applicationDirPath() + QLatin1Char('/') + name,
        name
    };
    for (const QString &candidate : candidates) {
        if (candidate == name) {
            const QString found = QStandardPaths::findExecutable(name);
            if (!found.isEmpty())
                return found;
        } else if (QFileInfo::exists(candidate)) {
            return candidate;
        }
    }
    return {};
}

QString ffmpegBin()
{
    static const QString path = findBinary(QStringLiteral("ffmpeg"));
    return path;
}

QString ffprobeBin()
{
    static const QString path = findBinary(QStringLiteral("ffprobe"));
    return path;
}

QString runCapture(const QString &program, const QStringList &args, int timeoutMs, QByteArray *raw = nullptr)
{
    if (program.isEmpty())
        return {};
    QProcess process;
    process.start(program, args);
    if (!process.waitForFinished(timeoutMs)) {
        process.kill();
        process.waitForFinished(1000);
        return {};
    }
    const QByteArray out = process.readAllStandardOutput();
    if (raw)
        *raw = out;
    if (process.exitCode() != 0 && out.isEmpty())
        return QString::fromUtf8(process.readAllStandardError());
    return QString::fromUtf8(out);
}

QJsonObject probeFile(const QString &path)
{
    QJsonObject info;
    info.insert(QStringLiteral("path"), path);
    const Kind kind = kindFromPath(path);
    info.insert(QStringLiteral("kind"), kind == Kind::Video ? QStringLiteral("video")
                                  : kind == Kind::Audio ? QStringLiteral("audio")
                                                        : QStringLiteral("image"));
    if (kind == Kind::Image) {
        QImageReader reader(path);
        reader.setAutoTransform(true);
        const QSize size = reader.size();
        info.insert(QStringLiteral("width"), size.width());
        info.insert(QStringLiteral("height"), size.height());
        info.insert(QStringLiteral("duration"), 3.0);
        return info;
    }
    const QString probe = ffprobeBin();
    if (probe.isEmpty())
        return info;
    const QString json = runCapture(probe, {
        QStringLiteral("-v"), QStringLiteral("error"),
        QStringLiteral("-print_format"), QStringLiteral("json"),
        QStringLiteral("-show_entries"), QStringLiteral("format=duration:stream=codec_type,width,height"),
        path
    }, 8000);
    const QJsonObject root = QJsonDocument::fromJson(json.toUtf8()).object();
    info.insert(QStringLiteral("duration"), root.value(QStringLiteral("format")).toObject()
                                               .value(QStringLiteral("duration")).toString().toDouble());
    for (const QJsonValue &stream : root.value(QStringLiteral("streams")).toArray()) {
        const QJsonObject s = stream.toObject();
        if (s.value(QStringLiteral("codec_type")).toString() == QLatin1String("video")) {
            info.insert(QStringLiteral("width"), s.value(QStringLiteral("width")).toInt());
            info.insert(QStringLiteral("height"), s.value(QStringLiteral("height")).toInt());
        }
    }
    return info;
}

QImage grabVideoFrame(const QString &path, qreal seconds)
{
    const QString ffmpeg = ffmpegBin();
    if (ffmpeg.isEmpty())
        return {};
    QByteArray raw;
    runCapture(ffmpeg, {
        QStringLiteral("-hide_banner"), QStringLiteral("-loglevel"), QStringLiteral("error"),
        QStringLiteral("-ss"), QString::number(qMax(0.0, seconds), 'f', 3),
        QStringLiteral("-i"), path,
        QStringLiteral("-frames:v"), QStringLiteral("1"),
        QStringLiteral("-f"), QStringLiteral("image2pipe"),
        QStringLiteral("-vcodec"), QStringLiteral("png"),
        QStringLiteral("-")
    }, 8000, &raw);
    QImage image;
    image.loadFromData(raw, "PNG");
    return image;
}

QImage loadStill(const QString &path)
{
    QImageReader reader(path);
    reader.setAutoTransform(true);
    QImage image = reader.read();
    if (image.isNull())
        image.load(path);
    return image;
}

qreal clipLength(const Clip &clip)
{
    const qreal span = qMax(0.05, clip.outPoint - clip.inPoint);
    return span / qBound(0.25, clip.speed, 4.0);
}

qreal transitionOverlap(const Clip &clip, int index)
{
    if (index <= 0)
        return 0;
    if (clip.transition == QLatin1String("cut") || clip.transitionDur <= 0.01)
        return 0;
    return qMin(clip.transitionDur, clipLength(clip) * 0.45);
}

qreal audioBedLength(const AudioBed &bed)
{
    const qreal end = bed.outPoint > bed.inPoint ? bed.outPoint : bed.sourceDuration;
    return qMax(0.05, end - bed.inPoint);
}

qreal projectDuration(const Project &project)
{
    qreal total = 0;
    for (int i = 0; i < project.clips.size(); ++i) {
        total += clipLength(project.clips.at(i));
        total -= transitionOverlap(project.clips.at(i), i);
    }
    for (const AudioBed &bed : project.audio)
        total = qMax(total, bed.start + audioBedLength(bed));
    return qMax(0.0, total);
}

qreal clipStartTime(const Project &project, int index)
{
    qreal t = 0;
    for (int i = 0; i < index && i < project.clips.size(); ++i) {
        t += clipLength(project.clips.at(i));
        if (i + 1 < project.clips.size())
            t -= transitionOverlap(project.clips.at(i + 1), i + 1);
    }
    return t;
}

int clipIndexAt(const Project &project, qreal time, qreal *local = nullptr)
{
    if (project.clips.isEmpty())
        return -1;
    for (int i = 0; i < project.clips.size(); ++i) {
        const qreal start = clipStartTime(project, i);
        const qreal end = start + clipLength(project.clips.at(i));
        if (time < end - 0.0001 || i == project.clips.size() - 1) {
            if (local)
                *local = qBound(0.0, time - start, clipLength(project.clips.at(i)));
            return i;
        }
    }
    return project.clips.size() - 1;
}

QJsonObject gradeToJson(const Grade &g)
{
    return {
        {QStringLiteral("exposure"), g.exposure},
        {QStringLiteral("contrast"), g.contrast},
        {QStringLiteral("highlights"), g.highlights},
        {QStringLiteral("shadows"), g.shadows},
        {QStringLiteral("saturation"), g.saturation},
        {QStringLiteral("vibrance"), g.vibrance},
        {QStringLiteral("warmth"), g.warmth},
        {QStringLiteral("tint"), g.tint},
        {QStringLiteral("fade"), g.fade},
        {QStringLiteral("vignette"), g.vignette},
        {QStringLiteral("blur"), g.blur},
        {QStringLiteral("sharpen"), g.sharpen}
    };
}

Grade gradeFromJson(const QJsonObject &o)
{
    Grade g;
    g.exposure = o.value(QStringLiteral("exposure")).toDouble();
    g.contrast = o.value(QStringLiteral("contrast")).toDouble();
    g.highlights = o.value(QStringLiteral("highlights")).toDouble();
    g.shadows = o.value(QStringLiteral("shadows")).toDouble();
    g.saturation = o.value(QStringLiteral("saturation")).toDouble();
    g.vibrance = o.value(QStringLiteral("vibrance")).toDouble();
    g.warmth = o.value(QStringLiteral("warmth")).toDouble();
    g.tint = o.value(QStringLiteral("tint")).toDouble();
    g.fade = o.value(QStringLiteral("fade")).toDouble();
    g.vignette = o.value(QStringLiteral("vignette")).toDouble();
    g.blur = o.value(QStringLiteral("blur")).toDouble();
    g.sharpen = o.value(QStringLiteral("sharpen")).toDouble();
    return g;
}

QJsonObject projectToJson(const Project &project)
{
    QJsonArray clips;
    for (const Clip &clip : project.clips) {
        QJsonArray texts;
        for (const TextLayer &text : clip.texts) {
            texts.append(QJsonObject{
                {QStringLiteral("id"), text.id},
                {QStringLiteral("text"), text.text},
                {QStringLiteral("x"), text.x},
                {QStringLiteral("y"), text.y},
                {QStringLiteral("size"), text.size},
                {QStringLiteral("color"), text.color},
                {QStringLiteral("bold"), text.bold}
            });
        }
        clips.append(QJsonObject{
            {QStringLiteral("id"), clip.id},
            {QStringLiteral("kind"), clip.kind == Kind::Video ? QStringLiteral("video")
                                   : clip.kind == Kind::Audio ? QStringLiteral("audio")
                                                              : QStringLiteral("image")},
            {QStringLiteral("path"), clip.path},
            {QStringLiteral("name"), clip.name},
            {QStringLiteral("sourceDuration"), clip.sourceDuration},
            {QStringLiteral("inPoint"), clip.inPoint},
            {QStringLiteral("outPoint"), clip.outPoint},
            {QStringLiteral("speed"), clip.speed},
            {QStringLiteral("volume"), clip.volume},
            {QStringLiteral("muted"), clip.muted},
            {QStringLiteral("opacity"), clip.opacity},
            {QStringLiteral("fit"), clip.fit},
            {QStringLiteral("transition"), clip.transition},
            {QStringLiteral("transitionDur"), clip.transitionDur},
            {QStringLiteral("prompt"), clip.prompt},
            {QStringLiteral("generatedAs"), clip.generatedAs},
            {QStringLiteral("grade"), gradeToJson(clip.grade)},
            {QStringLiteral("crop"), QJsonObject{
                 {QStringLiteral("x"), clip.crop.x}, {QStringLiteral("y"), clip.crop.y},
                 {QStringLiteral("w"), clip.crop.w}, {QStringLiteral("h"), clip.crop.h},
                 {QStringLiteral("rotate"), clip.crop.rotate},
                 {QStringLiteral("flipH"), clip.crop.flipH},
                 {QStringLiteral("flipV"), clip.crop.flipV}}},
            {QStringLiteral("texts"), texts},
            {QStringLiteral("nativeW"), clip.nativeSize.width()},
            {QStringLiteral("nativeH"), clip.nativeSize.height()}
        });
    }
    QJsonArray audio;
    for (const AudioBed &bed : project.audio) {
        audio.append(QJsonObject{
            {QStringLiteral("id"), bed.id},
            {QStringLiteral("path"), bed.path},
            {QStringLiteral("name"), bed.name},
            {QStringLiteral("start"), bed.start},
            {QStringLiteral("inPoint"), bed.inPoint},
            {QStringLiteral("outPoint"), bed.outPoint},
            {QStringLiteral("sourceDuration"), bed.sourceDuration},
            {QStringLiteral("volume"), bed.volume},
            {QStringLiteral("fadeIn"), bed.fadeIn},
            {QStringLiteral("fadeOut"), bed.fadeOut},
            {QStringLiteral("muted"), bed.muted}
        });
    }
    return {
        {QStringLiteral("name"), project.name},
        {QStringLiteral("canvasW"), project.canvasW},
        {QStringLiteral("canvasH"), project.canvasH},
        {QStringLiteral("fps"), project.fps},
        {QStringLiteral("canvasPreset"), project.canvasPreset},
        {QStringLiteral("clips"), clips},
        {QStringLiteral("audio"), audio},
        {QStringLiteral("musicPath"), project.musicPath},
        {QStringLiteral("musicVolume"), project.musicVolume},
        {QStringLiteral("duckMusic"), project.duckMusic},
        {QStringLiteral("safeArea"), project.safeArea}
    };
}

Project projectFromJson(const QJsonObject &root)
{
    Project project;
    project.name = root.value(QStringLiteral("name")).toString(project.name);
    project.canvasW = root.value(QStringLiteral("canvasW")).toInt(1080);
    project.canvasH = root.value(QStringLiteral("canvasH")).toInt(1920);
    project.fps = root.value(QStringLiteral("fps")).toInt(30);
    project.canvasPreset = root.value(QStringLiteral("canvasPreset")).toString(QStringLiteral("9:16"));
    project.musicPath = root.value(QStringLiteral("musicPath")).toString();
    project.musicVolume = root.value(QStringLiteral("musicVolume")).toDouble(0.22);
    project.duckMusic = root.value(QStringLiteral("duckMusic")).toBool(true);
    project.safeArea = root.value(QStringLiteral("safeArea")).toBool(false);
    for (const QJsonValue &value : root.value(QStringLiteral("audio")).toArray()) {
        const QJsonObject o = value.toObject();
        AudioBed bed;
        bed.id = o.value(QStringLiteral("id")).toString(QUuid::createUuid().toString(QUuid::WithoutBraces));
        bed.path = o.value(QStringLiteral("path")).toString();
        bed.name = o.value(QStringLiteral("name")).toString(QFileInfo(bed.path).fileName());
        bed.start = o.value(QStringLiteral("start")).toDouble();
        bed.inPoint = o.value(QStringLiteral("inPoint")).toDouble();
        bed.outPoint = o.value(QStringLiteral("outPoint")).toDouble();
        bed.sourceDuration = o.value(QStringLiteral("sourceDuration")).toDouble();
        bed.volume = o.value(QStringLiteral("volume")).toDouble(0.8);
        bed.fadeIn = o.value(QStringLiteral("fadeIn")).toDouble(0.15);
        bed.fadeOut = o.value(QStringLiteral("fadeOut")).toDouble(0.35);
        bed.muted = o.value(QStringLiteral("muted")).toBool();
        if (!QFileInfo::exists(bed.path))
            continue;
        if (bed.sourceDuration <= 0.05)
            bed.sourceDuration = probeFile(bed.path).value(QStringLiteral("duration")).toDouble();
        if (bed.outPoint <= bed.inPoint)
            bed.outPoint = bed.sourceDuration > 0.05 ? bed.sourceDuration : bed.inPoint + 30.0;
        project.audio.append(bed);
    }
    if (project.audio.isEmpty() && QFileInfo::exists(project.musicPath)) {
        AudioBed bed;
        bed.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        bed.path = project.musicPath;
        bed.name = QFileInfo(bed.path).fileName();
        bed.volume = project.musicVolume;
        bed.sourceDuration = probeFile(bed.path).value(QStringLiteral("duration")).toDouble();
        bed.outPoint = bed.sourceDuration > 0.05 ? bed.sourceDuration : 30.0;
        project.audio.append(bed);
    }
    for (const QJsonValue &value : root.value(QStringLiteral("clips")).toArray()) {
        const QJsonObject o = value.toObject();
        Clip clip;
        clip.id = o.value(QStringLiteral("id")).toString(QUuid::createUuid().toString(QUuid::WithoutBraces));
        const QString kind = o.value(QStringLiteral("kind")).toString();
        clip.kind = kind == QLatin1String("video") ? Kind::Video : kind == QLatin1String("audio") ? Kind::Audio : Kind::Image;
        clip.path = o.value(QStringLiteral("path")).toString();
        clip.name = o.value(QStringLiteral("name")).toString(QFileInfo(clip.path).fileName());
        clip.sourceDuration = o.value(QStringLiteral("sourceDuration")).toDouble(3);
        clip.inPoint = o.value(QStringLiteral("inPoint")).toDouble();
        clip.outPoint = o.value(QStringLiteral("outPoint")).toDouble(clip.sourceDuration);
        clip.speed = o.value(QStringLiteral("speed")).toDouble(1);
        clip.volume = o.value(QStringLiteral("volume")).toDouble(1);
        clip.muted = o.value(QStringLiteral("muted")).toBool();
        clip.opacity = o.value(QStringLiteral("opacity")).toDouble(1);
        clip.fit = o.value(QStringLiteral("fit")).toString(QStringLiteral("cover"));
        clip.transition = o.value(QStringLiteral("transition")).toString(QStringLiteral("fade"));
        clip.transitionDur = o.value(QStringLiteral("transitionDur")).toDouble(0.35);
        clip.prompt = o.value(QStringLiteral("prompt")).toString();
        clip.generatedAs = o.value(QStringLiteral("generatedAs")).toString();
        clip.grade = gradeFromJson(o.value(QStringLiteral("grade")).toObject());
        const QJsonObject crop = o.value(QStringLiteral("crop")).toObject();
        clip.crop.x = crop.value(QStringLiteral("x")).toDouble();
        clip.crop.y = crop.value(QStringLiteral("y")).toDouble();
        clip.crop.w = crop.value(QStringLiteral("w")).toDouble(1);
        clip.crop.h = crop.value(QStringLiteral("h")).toDouble(1);
        clip.crop.rotate = crop.value(QStringLiteral("rotate")).toInt();
        clip.crop.flipH = crop.value(QStringLiteral("flipH")).toBool();
        clip.crop.flipV = crop.value(QStringLiteral("flipV")).toBool();
        clip.nativeSize = QSize(o.value(QStringLiteral("nativeW")).toInt(), o.value(QStringLiteral("nativeH")).toInt());
        for (const QJsonValue &tv : o.value(QStringLiteral("texts")).toArray()) {
            const QJsonObject t = tv.toObject();
            TextLayer text;
            text.id = t.value(QStringLiteral("id")).toString(QUuid::createUuid().toString(QUuid::WithoutBraces));
            text.text = t.value(QStringLiteral("text")).toString();
            text.x = t.value(QStringLiteral("x")).toDouble(0.5);
            text.y = t.value(QStringLiteral("y")).toDouble(0.82);
            text.size = t.value(QStringLiteral("size")).toInt(64);
            text.color = t.value(QStringLiteral("color")).toString(QStringLiteral("#FFFFFF"));
            text.bold = t.value(QStringLiteral("bold")).toBool(true);
            clip.texts.append(text);
        }
        if (QFileInfo::exists(clip.path))
            project.clips.append(clip);
    }
    return project;
}

QImage boxBlur(const QImage &source, int radius)
{
    if (radius <= 0 || source.isNull())
        return source;
    QImage src = source.convertToFormat(QImage::Format_ARGB32);
    QImage tmp(src.size(), QImage::Format_ARGB32);
    QImage dst(src.size(), QImage::Format_ARGB32);
    const int w = src.width();
    const int h = src.height();
    const int diam = radius * 2 + 1;
    for (int y = 0; y < h; ++y) {
        const QRgb *line = reinterpret_cast<const QRgb *>(src.constScanLine(y));
        QRgb *out = reinterpret_cast<QRgb *>(tmp.scanLine(y));
        int r = 0, g = 0, b = 0, a = 0;
        for (int x = -radius; x <= radius; ++x) {
            const QRgb px = line[qBound(0, x, w - 1)];
            r += qRed(px); g += qGreen(px); b += qBlue(px); a += qAlpha(px);
        }
        for (int x = 0; x < w; ++x) {
            out[x] = qRgba(r / diam, g / diam, b / diam, a / diam);
            const QRgb remove = line[qBound(0, x - radius, w - 1)];
            const QRgb add = line[qBound(0, x + radius + 1, w - 1)];
            r += qRed(add) - qRed(remove);
            g += qGreen(add) - qGreen(remove);
            b += qBlue(add) - qBlue(remove);
            a += qAlpha(add) - qAlpha(remove);
        }
    }
    for (int x = 0; x < w; ++x) {
        int r = 0, g = 0, b = 0, a = 0;
        for (int y = -radius; y <= radius; ++y) {
            const QRgb px = reinterpret_cast<const QRgb *>(tmp.constScanLine(qBound(0, y, h - 1)))[x];
            r += qRed(px); g += qGreen(px); b += qBlue(px); a += qAlpha(px);
        }
        for (int y = 0; y < h; ++y) {
            reinterpret_cast<QRgb *>(dst.scanLine(y))[x] = qRgba(r / diam, g / diam, b / diam, a / diam);
            const QRgb remove = reinterpret_cast<const QRgb *>(tmp.constScanLine(qBound(0, y - radius, h - 1)))[x];
            const QRgb add = reinterpret_cast<const QRgb *>(tmp.constScanLine(qBound(0, y + radius + 1, h - 1)))[x];
            r += qRed(add) - qRed(remove);
            g += qGreen(add) - qGreen(remove);
            b += qBlue(add) - qBlue(remove);
            a += qAlpha(add) - qAlpha(remove);
        }
    }
    return dst;
}

QImage applyGrade(QImage image, const Grade &grade)
{
    if (image.isNull())
        return image;
    image = image.convertToFormat(QImage::Format_ARGB32);
    const qreal exposure = std::pow(2.0, grade.exposure);
    const qreal contrast = 1.0 + grade.contrast / 100.0;
    const qreal sat = 1.0 + grade.saturation / 100.0;
    const qreal vibrance = grade.vibrance / 100.0;
    const qreal warmth = grade.warmth / 100.0;
    const qreal tint = grade.tint / 100.0;
    const qreal fade = qBound(0.0, grade.fade / 100.0, 0.85);
    const qreal shadows = grade.shadows / 100.0;
    const qreal highlights = grade.highlights / 100.0;

    for (int y = 0; y < image.height(); ++y) {
        QRgb *line = reinterpret_cast<QRgb *>(image.scanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            qreal r = qRed(line[x]) / 255.0;
            qreal g = qGreen(line[x]) / 255.0;
            qreal b = qBlue(line[x]) / 255.0;
            const int alpha = qAlpha(line[x]);
            r = qBound(0.0, r * exposure, 1.4);
            g = qBound(0.0, g * exposure, 1.4);
            b = qBound(0.0, b * exposure, 1.4);
            r = (r - 0.5) * contrast + 0.5;
            g = (g - 0.5) * contrast + 0.5;
            b = (b - 0.5) * contrast + 0.5;
            const qreal luma = 0.2126 * r + 0.7152 * g + 0.0722 * b;
            if (shadows != 0 && luma < 0.5)
                {
                    const qreal lift = shadows * (0.5 - luma) * 0.9;
                    r += lift; g += lift; b += lift;
                }
            if (highlights != 0 && luma > 0.5) {
                const qreal pull = highlights * (luma - 0.5) * 0.9;
                r += pull; g += pull; b += pull;
            }
            r += warmth * 0.12;
            b -= warmth * 0.12;
            g += tint * 0.08;
            r -= tint * 0.04;
            b -= tint * 0.04;
            const qreal gray = 0.2126 * r + 0.7152 * g + 0.0722 * b;
            const qreal maxc = qMax(r, qMax(g, b));
            const qreal minc = qMin(r, qMin(g, b));
            const qreal satNow = maxc <= 0.0001 ? 0 : (maxc - minc) / maxc;
            const qreal vib = sat + vibrance * (1.0 - satNow);
            r = gray + (r - gray) * vib;
            g = gray + (g - gray) * vib;
            b = gray + (b - gray) * vib;
            if (fade > 0) {
                r = r * (1.0 - fade) + 0.5 * fade;
                g = g * (1.0 - fade) + 0.5 * fade;
                b = b * (1.0 - fade) + 0.5 * fade;
            }
            line[x] = qRgba(qBound(0, int(r * 255.0 + 0.5), 255),
                            qBound(0, int(g * 255.0 + 0.5), 255),
                            qBound(0, int(b * 255.0 + 0.5), 255),
                            alpha);
        }
    }

    if (grade.blur > 0.4)
        image = boxBlur(image, qBound(1, int(grade.blur / 8.0), 8));

    if (grade.sharpen > 0.4) {
        const QImage blurred = boxBlur(image, 1);
        const qreal amount = grade.sharpen / 80.0;
        for (int y = 0; y < image.height(); ++y) {
            QRgb *dst = reinterpret_cast<QRgb *>(image.scanLine(y));
            const QRgb *src = reinterpret_cast<const QRgb *>(blurred.constScanLine(y));
            for (int x = 0; x < image.width(); ++x) {
                dst[x] = qRgba(
                    qBound(0, int(qRed(dst[x]) + (qRed(dst[x]) - qRed(src[x])) * amount), 255),
                    qBound(0, int(qGreen(dst[x]) + (qGreen(dst[x]) - qGreen(src[x])) * amount), 255),
                    qBound(0, int(qBlue(dst[x]) + (qBlue(dst[x]) - qBlue(src[x])) * amount), 255),
                    qAlpha(dst[x]));
            }
        }
    }

    if (grade.vignette > 0.4) {
        const qreal strength = qBound(0.0, grade.vignette / 100.0, 1.0);
        const qreal cx = image.width() / 2.0;
        const qreal cy = image.height() / 2.0;
        const qreal maxd = std::hypot(cx, cy);
        for (int y = 0; y < image.height(); ++y) {
            QRgb *line = reinterpret_cast<QRgb *>(image.scanLine(y));
            for (int x = 0; x < image.width(); ++x) {
                const qreal d = std::hypot(x - cx, y - cy) / maxd;
                const qreal factor = 1.0 - strength * std::pow(qBound(0.0, (d - 0.35) / 0.65, 1.0), 1.6);
                line[x] = qRgba(int(qRed(line[x]) * factor), int(qGreen(line[x]) * factor),
                                int(qBlue(line[x]) * factor), qAlpha(line[x]));
            }
        }
    }
    return image;
}

QImage applyCrop(QImage image, const Crop &crop)
{
    if (image.isNull())
        return image;
    if (crop.flipH || crop.flipV)
        image = image.flipped(crop.flipH && crop.flipV ? Qt::Orientations(Qt::Horizontal | Qt::Vertical)
                              : crop.flipH ? Qt::Horizontal
                                           : Qt::Vertical);
    if (crop.rotate % 360 != 0) {
        QTransform transform;
        transform.rotate(crop.rotate);
        image = image.transformed(transform, Qt::SmoothTransformation);
    }
    const int x = qBound(0, int(crop.x * image.width()), image.width() - 1);
    const int y = qBound(0, int(crop.y * image.height()), image.height() - 1);
    const int w = qBound(1, int(crop.w * image.width()), image.width() - x);
    const int h = qBound(1, int(crop.h * image.height()), image.height() - y);
    if (x == 0 && y == 0 && w == image.width() && h == image.height())
        return image;
    return image.copy(x, y, w, h);
}

QImage fitToCanvas(const QImage &source, const QSize &canvas, const QString &fit)
{
    QImage out(canvas, QImage::Format_ARGB32);
    out.fill(QColor(8, 9, 14));
    if (source.isNull() || canvas.isEmpty())
        return out;
    QPainter painter(&out);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    const QSize scaled = source.size().scaled(canvas, fit == QLatin1String("contain") ? Qt::KeepAspectRatio
                                                                                     : Qt::KeepAspectRatioByExpanding);
    const QRect target((canvas.width() - scaled.width()) / 2, (canvas.height() - scaled.height()) / 2,
                       scaled.width(), scaled.height());
    painter.drawImage(target, source);
    return out;
}

void paintTexts(QImage &canvas, const QVector<TextLayer> &texts)
{
    if (texts.isEmpty())
        return;
    QPainter painter(&canvas);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::TextAntialiasing);
    for (const TextLayer &layer : texts) {
        if (layer.text.trimmed().isEmpty())
            continue;
        QFont font(QStringLiteral("Arial"));
        font.setPixelSize(qMax(12, int(layer.size * canvas.height() / 1920.0)));
        font.setBold(layer.bold);
        painter.setFont(font);
        const QRectF box(canvas.width() * 0.06, layer.y * canvas.height() - font.pixelSize(),
                         canvas.width() * 0.88, font.pixelSize() * 2.4);
        painter.setPen(QColor(0, 0, 0, 160));
        painter.drawText(box.translated(0, 2), Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, layer.text);
        painter.setPen(QColor(layer.color));
        painter.drawText(box, Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, layer.text);
        Q_UNUSED(layer.x);
    }
}

QString formatTime(qreal seconds)
{
    seconds = qMax(0.0, seconds);
    const int total = int(seconds);
    const int m = total / 60;
    const int s = total % 60;
    const int f = int((seconds - total) * 10);
    return QStringLiteral("%1:%2.%3").arg(m, 2, 10, QLatin1Char('0')).arg(s, 2, 10, QLatin1Char('0')).arg(f);
}

QString buttonCss(const WorkflowPalette &pal, bool accent = false)
{
    const auto &glass = Glass::tokens();
    const QColor bg = accent ? QColor(pal.accent.red(), pal.accent.green(), pal.accent.blue(), glass.dark ? 78 : 42)
                             : (glass.dark ? QColor(255, 255, 255, 22) : QColor(20, 22, 34, 14));
    const QColor border = accent ? QColor(pal.accent.red(), pal.accent.green(), pal.accent.blue(), 170)
                                 : glass.stroke;
    const QColor hover = accent ? QColor(pal.accent.red(), pal.accent.green(), pal.accent.blue(), glass.dark ? 110 : 64)
                                : (glass.dark ? QColor(255, 255, 255, 36) : QColor(20, 22, 34, 24));
    return QStringLiteral(
               "QPushButton { color: %1; background: %2; border: 1px solid %3; border-radius: 10px;"
               " padding: 0px 14px; font-size: 12px; font-weight: 600; }"
               "QPushButton:hover { background: %4; border-color: %3; }"
               "QPushButton:pressed { background: %4; }"
               "QPushButton:disabled { color: %5; background: %6; }")
        .arg(pal.text.name(), Glass::css(bg), Glass::css(border), Glass::css(hover),
             pal.textMuted.name(),
             Glass::css(glass.dark ? QColor(255, 255, 255, 10) : QColor(20, 22, 34, 8)));
}

class FlowLayout : public QLayout
{
public:
    explicit FlowLayout(QWidget *parent = nullptr, int margin = 0, int hSpacing = 8, int vSpacing = 6)
        : QLayout(parent), hSpace(hSpacing), vSpace(vSpacing)
    {
        setContentsMargins(margin, margin, margin, margin);
    }

    ~FlowLayout() override
    {
        while (QLayoutItem *item = takeAt(0))
            delete item;
    }

    void addItem(QLayoutItem *item) override { items.append(item); }
    int count() const override { return items.size(); }
    QLayoutItem *itemAt(int index) const override { return items.value(index); }
    QLayoutItem *takeAt(int index) override
    {
        return index >= 0 && index < items.size() ? items.takeAt(index) : nullptr;
    }
    Qt::Orientations expandingDirections() const override { return {}; }
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int width) const override { return doLayout(QRect(0, 0, width, 0), true); }

    void setGeometry(const QRect &rect) override
    {
        QLayout::setGeometry(rect);
        doLayout(rect, false);
    }

    QSize sizeHint() const override { return minimumSize(); }

    QSize minimumSize() const override
    {
        QSize size;
        for (QLayoutItem *item : items)
            size = size.expandedTo(item->minimumSize());
        const QMargins margins = contentsMargins();
        size += QSize(margins.left() + margins.right(), margins.top() + margins.bottom());
        return size;
    }

private:
    int doLayout(const QRect &rect, bool testOnly) const
    {
        const QMargins margins = contentsMargins();
        const QRect area = rect.adjusted(margins.left(), margins.top(), -margins.right(), -margins.bottom());
        int x = area.x();
        int y = area.y();
        int lineHeight = 0;
        for (QLayoutItem *item : items) {
            const QSize hint = item->sizeHint().expandedTo(item->minimumSize());
            int nextX = x + hint.width() + hSpace;
            if (nextX - hSpace > area.right() + 1 && lineHeight > 0) {
                x = area.x();
                y = y + lineHeight + vSpace;
                nextX = x + hint.width() + hSpace;
                lineHeight = 0;
            }
            if (!testOnly)
                item->setGeometry(QRect(QPoint(x, y), hint));
            x = nextX;
            lineHeight = qMax(lineHeight, hint.height());
        }
        return y + lineHeight - rect.y() + margins.bottom();
    }

    QList<QLayoutItem *> items;
    int hSpace = 8;
    int vSpace = 6;
};

QString fieldCss(const WorkflowPalette &pal)
{
    const auto &glass = Glass::tokens();
    return QStringLiteral(
               "QLineEdit, QComboBox, QTextEdit, QDoubleSpinBox { color: %1; background: %2; border: 1px solid %3; border-radius: 9px;"
               " padding: 5px 8px; font-size: 12px; }"
               "QComboBox QAbstractItemView { color: %1; background: %4; selection-background-color: %5; }")
        .arg(pal.text.name(),
             Glass::css(glass.dark ? QColor(12, 14, 22, 180) : QColor(255, 255, 255, 210)),
             Glass::css(glass.stroke),
             glass.dark ? QStringLiteral("#161822") : QStringLiteral("#ffffff"),
             pal.accent.name());
}

class PreviewStage : public QWidget
{
public:
    explicit PreviewStage(QWidget *parent = nullptr) : QWidget(parent)
    {
        setMinimumSize(280, 280);
        setMouseTracking(true);
        setAcceptDrops(false);
    }

    QImage frame;
    bool compare = false;
    QImage original;
    bool safeArea = false;
    bool cropMode = false;
    Crop cropDraft;
    QString emptyHint = QStringLiteral("Перетащите фото или видео\nили нажмите «Импорт»");
    std::function<void(const Crop &)> onCropChanged;
    WorkflowPalette palette;

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.fillRect(rect(), QColor(0, 0, 0, 40));

        const QImage &shown = compare && !original.isNull() ? original : frame;
        if (shown.isNull()) {
            painter.setPen(palette.textMuted);
            QFont font = this->font();
            font.setPixelSize(15);
            painter.setFont(font);
            painter.drawText(rect(), Qt::AlignCenter, emptyHint);
            return;
        }

        const QSize fitted = shown.size().scaled(size() - QSize(16, 16), Qt::KeepAspectRatio);
        viewRect = QRect(QPoint((width() - fitted.width()) / 2, (height() - fitted.height()) / 2), fitted);
        painter.drawImage(viewRect, shown);

        if (safeArea) {
            painter.setPen(QPen(QColor(255, 255, 255, 90), 1, Qt::DashLine));
            painter.drawRect(viewRect.adjusted(int(viewRect.width() * 0.06), int(viewRect.height() * 0.08),
                                               -int(viewRect.width() * 0.06), -int(viewRect.height() * 0.12)));
        }

        if (cropMode) {
            const QRect cropRect(
                viewRect.x() + int(cropDraft.x * viewRect.width()),
                viewRect.y() + int(cropDraft.y * viewRect.height()),
                int(cropDraft.w * viewRect.width()),
                int(cropDraft.h * viewRect.height()));
            QPainterPath dim;
            dim.addRect(viewRect);
            QPainterPath hole;
            hole.addRect(cropRect);
            painter.fillPath(dim.subtracted(hole), QColor(0, 0, 0, 120));
            painter.setPen(QPen(palette.accent, 2));
            painter.setBrush(Qt::NoBrush);
            painter.drawRect(cropRect);
        }

        if (compare) {
            painter.setPen(palette.text);
            painter.drawText(viewRect.adjusted(10, 8, -10, -8), Qt::AlignLeft | Qt::AlignTop, QStringLiteral("Оригинал"));
        }
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        if (!cropMode || viewRect.isEmpty())
            return;
        dragStart = event->position();
        dragging = true;
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (!dragging || !cropMode || viewRect.width() < 4)
            return;
        const QPointF a = dragStart;
        const QPointF b = event->position();
        const qreal x1 = qBound(0.0, (qMin(a.x(), b.x()) - viewRect.x()) / viewRect.width(), 1.0);
        const qreal y1 = qBound(0.0, (qMin(a.y(), b.y()) - viewRect.y()) / viewRect.height(), 1.0);
        const qreal x2 = qBound(0.0, (qMax(a.x(), b.x()) - viewRect.x()) / viewRect.width(), 1.0);
        const qreal y2 = qBound(0.0, (qMax(a.y(), b.y()) - viewRect.y()) / viewRect.height(), 1.0);
        cropDraft.x = x1;
        cropDraft.y = y1;
        cropDraft.w = qMax(0.05, x2 - x1);
        cropDraft.h = qMax(0.05, y2 - y1);
        if (onCropChanged)
            onCropChanged(cropDraft);
        update();
    }

    void mouseReleaseEvent(QMouseEvent *) override { dragging = false; }

private:
    QRect viewRect;
    QPointF dragStart;
    bool dragging = false;
};

class TimelineView : public QWidget
{
public:
    explicit TimelineView(QWidget *parent = nullptr) : QWidget(parent)
    {
        setMinimumHeight(176);
        setMaximumHeight(196);
        setMouseTracking(true);
        setFocusPolicy(Qt::ClickFocus);
    }

    Project *project = nullptr;
    qreal playhead = 0;
    int selected = -1;
    int selectedAudio = -1;
    WorkflowPalette palette;
    QHash<QString, QImage> thumbs;
    std::function<void(qreal)> onSeek;
    std::function<void(int)> onSelect;
    std::function<void(int)> onSelectAudio;
    std::function<void(int, qreal, qreal)> onTrim;
    std::function<void()> onAudioChanged;
    std::function<void()> onEditBegin;

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const auto &glass = Glass::tokens();
        painter.setPen(QPen(glass.stroke, 1));
        painter.setBrush(glass.tint);
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 14, 14);

        if (!project || (project->clips.isEmpty() && project->audio.isEmpty())) {
            painter.setPen(palette.textMuted);
            painter.drawText(rect(), Qt::AlignCenter,
                             QStringLiteral("Таймлайн пуст — добавьте фото, видео или звук"));
            return;
        }

        const qreal duration = qMax(0.1, projectDuration(*project));
        const QRectF videoLane = videoLaneRect();
        const QRectF audioLane = audioLaneRect();
        painter.setPen(palette.textMuted);
        QFont font = this->font();
        font.setPixelSize(11);
        painter.setFont(font);
        painter.drawText(QRectF(12, 6, width() - 24, 16), Qt::AlignLeft | Qt::AlignVCenter,
                         QStringLiteral("%1   ·   %2 клип.   ·   звук %3")
                             .arg(formatTime(duration))
                             .arg(project->clips.size())
                             .arg(project->audio.size()));

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(255, 255, 255, 10));
        painter.drawRoundedRect(videoLane, 8, 8);
        painter.drawRoundedRect(audioLane, 8, 8);
        painter.setPen(palette.textMuted);
        painter.drawText(videoLane.adjusted(8, 0, -8, 0), Qt::AlignLeft | Qt::AlignVCenter,
                         project->clips.isEmpty() ? QStringLiteral("Видео") : QString());
        if (project->audio.isEmpty())
            painter.drawText(audioLane.adjusted(8, 0, -8, 0), Qt::AlignLeft | Qt::AlignVCenter,
                             QStringLiteral("Аудиодорожка — добавьте звук"));

        for (int i = 0; i < project->clips.size(); ++i) {
            const Clip &clip = project->clips.at(i);
            const QRectF block = clipBlock(i, duration, videoLane);
            const QColor fill = clip.kind == Kind::Video ? QColor(palette.accent.red(), palette.accent.green(), palette.accent.blue(), 78)
                                                         : QColor(palette.accent2.red(), palette.accent2.green(), palette.accent2.blue(), 78);
            painter.setPen(QPen(i == selected && selectedAudio < 0 ? palette.accent : glass.stroke, i == selected && selectedAudio < 0 ? 2 : 1));
            painter.setBrush(fill);
            painter.drawRoundedRect(block, 8, 8);
            const QImage thumb = thumbs.value(clip.path);
            if (!thumb.isNull() && block.width() > 28) {
                painter.save();
                QPainterPath clipPath;
                clipPath.addRoundedRect(block.adjusted(3, 3, -3, -3), 6, 6);
                painter.setClipPath(clipPath);
                painter.drawImage(block.adjusted(3, 3, -3, -3), thumb);
                painter.restore();
            }
            painter.setPen(palette.text);
            painter.drawText(block.adjusted(8, 0, -6, -4), Qt::AlignLeft | Qt::AlignBottom, clip.name);
        }

        for (int i = 0; i < project->audio.size(); ++i) {
            const AudioBed &bed = project->audio.at(i);
            const QRectF block = audioBlock(i, duration, audioLane);
            const QColor fill = bed.muted ? QColor(120, 124, 140, 70)
                                          : QColor(86, 196, 164, 88);
            painter.setPen(QPen(i == selectedAudio ? QColor(86, 196, 164) : glass.stroke, i == selectedAudio ? 2 : 1));
            painter.setBrush(fill);
            painter.drawRoundedRect(block, 7, 7);
            painter.setPen(palette.text);
            const QString label = bed.muted ? bed.name + QStringLiteral("  ·  выкл") : bed.name;
            painter.drawText(block.adjusted(8, 0, -6, 0), Qt::AlignLeft | Qt::AlignVCenter, label);
        }

        const qreal x = videoLane.x() + qBound(0.0, playhead / duration, 1.0) * videoLane.width();
        painter.setPen(QPen(palette.accent, 2));
        painter.drawLine(QPointF(x, 22), QPointF(x, height() - 10));
        painter.setBrush(palette.accent);
        painter.drawEllipse(QPointF(x, 22), 5, 5);
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        if (!project || (project->clips.isEmpty() && project->audio.isEmpty()))
            return;
        dragX = event->position().x();
        dragAudio = false;
        trimEdge = 0;
        const int audioHit = hitAudio(event->position(), &trimEdge);
        if (audioHit >= 0) {
            dragAudio = true;
            selectedAudio = audioHit;
            if (onSelectAudio)
                onSelectAudio(audioHit);
            if (trimEdge != 0 && onEditBegin)
                onEditBegin();
            else if (onEditBegin)
                onEditBegin();
            dragging = true;
            update();
            return;
        }
        const int hit = hitClip(event->position(), &trimEdge);
        if (hit >= 0) {
            selectedAudio = -1;
            if (onSelect)
                onSelect(hit);
        }
        if (trimEdge != 0 && onEditBegin)
            onEditBegin();
        seekAt(event->position().x());
        dragging = true;
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (!dragging || !project)
            return;
        const qreal duration = qMax(0.1, projectDuration(*project));
        const qreal laneW = qMax(1.0, width() - 24.0);
        if (dragAudio && selectedAudio >= 0 && selectedAudio < project->audio.size()) {
            AudioBed &bed = project->audio[selectedAudio];
            const qreal dt = (event->position().x() - dragX) / laneW * duration;
            dragX = event->position().x();
            const qreal sourceEnd = bed.sourceDuration > 0.05 ? bed.sourceDuration : qMax(bed.outPoint, bed.inPoint + 0.2);
            if (trimEdge < 0) {
                const qreal nextIn = qBound(0.0, bed.inPoint + dt, bed.outPoint - 0.08);
                const qreal applied = nextIn - bed.inPoint;
                bed.inPoint = nextIn;
                bed.start = qMax(0.0, bed.start + applied);
            } else if (trimEdge > 0) {
                bed.outPoint = qBound(bed.inPoint + 0.08, bed.outPoint + dt, sourceEnd);
            } else {
                bed.start = qMax(0.0, bed.start + dt);
            }
            if (onAudioChanged)
                onAudioChanged();
            update();
            return;
        }
        if (trimEdge != 0 && selected >= 0 && selected < project->clips.size()) {
            Clip &clip = project->clips[selected];
            const qreal dt = (event->position().x() - dragX) / laneW * duration * clip.speed;
            dragX = event->position().x();
            if (trimEdge < 0)
                clip.inPoint = qBound(0.0, clip.inPoint + dt, clip.outPoint - 0.08);
            else
                clip.outPoint = qBound(clip.inPoint + 0.08, clip.outPoint + dt,
                                       clip.kind == Kind::Image ? 30.0 : clip.sourceDuration);
            if (onTrim)
                onTrim(selected, clip.inPoint, clip.outPoint);
            update();
            return;
        }
        seekAt(event->position().x());
    }

    void mouseReleaseEvent(QMouseEvent *) override
    {
        dragging = false;
        dragAudio = false;
        trimEdge = 0;
    }

private:
    QRectF videoLaneRect() const { return QRectF(12, 26, width() - 24, 72); }
    QRectF audioLaneRect() const { return QRectF(12, 106, width() - 24, 56); }

    QRectF clipBlock(int index, qreal duration, const QRectF &lane) const
    {
        const qreal start = clipStartTime(*project, index);
        const qreal len = clipLength(project->clips.at(index));
        return QRectF(lane.x() + start / duration * lane.width(), lane.y() + 4,
                      qMax(8.0, len / duration * lane.width() - 3), lane.height() - 8);
    }

    QRectF audioBlock(int index, qreal duration, const QRectF &lane) const
    {
        const AudioBed &bed = project->audio.at(index);
        return QRectF(lane.x() + bed.start / duration * lane.width(), lane.y() + 6,
                      qMax(10.0, audioBedLength(bed) / duration * lane.width() - 3), lane.height() - 12);
    }

    void seekAt(qreal x)
    {
        if (!project)
            return;
        const qreal duration = qMax(0.1, projectDuration(*project));
        const qreal t = qBound(0.0, (x - 12) / qMax(1.0, width() - 24.0), 1.0) * duration;
        playhead = t;
        if (onSeek)
            onSeek(t);
        update();
    }

    int hitClip(const QPointF &pos, int *edge)
    {
        *edge = 0;
        if (!project || project->clips.isEmpty())
            return -1;
        const qreal duration = qMax(0.1, projectDuration(*project));
        const QRectF lane = videoLaneRect();
        for (int i = 0; i < project->clips.size(); ++i) {
            const QRectF block = clipBlock(i, duration, lane);
            if (!block.adjusted(-2, -4, 2, 4).contains(pos))
                continue;
            if (pos.x() - block.left() < 8)
                *edge = -1;
            else if (block.right() - pos.x() < 8)
                *edge = 1;
            return i;
        }
        return -1;
    }

    int hitAudio(const QPointF &pos, int *edge)
    {
        *edge = 0;
        if (!project || project->audio.isEmpty())
            return -1;
        const qreal duration = qMax(0.1, projectDuration(*project));
        const QRectF lane = audioLaneRect();
        if (!lane.adjusted(0, -4, 0, 4).contains(pos))
            return -1;
        for (int i = project->audio.size() - 1; i >= 0; --i) {
            const QRectF block = audioBlock(i, duration, lane);
            if (!block.adjusted(-2, -4, 2, 4).contains(pos))
                continue;
            if (pos.x() - block.left() < 8)
                *edge = -1;
            else if (block.right() - pos.x() < 8)
                *edge = 1;
            return i;
        }
        return -1;
    }

    bool dragging = false;
    bool dragAudio = false;
    int trimEdge = 0;
    qreal dragX = 0;
};

class HistogramView : public QWidget
{
public:
    explicit HistogramView(QWidget *parent = nullptr) : QWidget(parent) { setFixedHeight(54); }
    QImage source;
    WorkflowPalette palette;

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.fillRect(rect(), QColor(0, 0, 0, 40));
        if (source.isNull())
            return;
        int bins[32] = {};
        const QImage image = source.scaled(96, 96, Qt::IgnoreAspectRatio, Qt::FastTransformation)
                                 .convertToFormat(QImage::Format_ARGB32);
        for (int y = 0; y < image.height(); ++y) {
            const QRgb *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
            for (int x = 0; x < image.width(); ++x) {
                const int luma = qGray(line[x]);
                bins[qBound(0, luma * 32 / 256, 31)]++;
            }
        }
        const int peak = *std::max_element(bins, bins + 32);
        if (peak <= 0)
            return;
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(palette.accent.red(), palette.accent.green(), palette.accent.blue(), 180));
        const qreal bw = width() / 32.0;
        for (int i = 0; i < 32; ++i) {
            const qreal h = (height() - 6) * bins[i] / qreal(peak);
            painter.drawRect(QRectF(i * bw + 1, height() - 3 - h, bw - 2, h));
        }
    }
};

} // namespace

class MediaStudio::Impl
{
public:
    explicit Impl(MediaStudio *owner, const WorkflowPalette &palette)
        : owner(owner), palette(palette)
    {
        player = new QMediaPlayer(owner);
        audio = new QAudioOutput(owner);
        sink = new QVideoSink(owner);
        player->setAudioOutput(audio);
        player->setVideoSink(sink);
        QObject::connect(sink, &QVideoSink::videoFrameChanged, owner, [this](const QVideoFrame &frame) {
            if (!playing)
                return;
            liveFrame = frame.toImage();
            refreshPreview(false);
        });
        QObject::connect(player, &QMediaPlayer::playbackStateChanged, owner, [this](QMediaPlayer::PlaybackState state) {
            if (state == QMediaPlayer::StoppedState && playing && currentKind() == Kind::Video)
                advanceOrStop();
        });

        playTimer = new QTimer(owner);
        playTimer->setInterval(33);
        QObject::connect(playTimer, &QTimer::timeout, owner, [this]() { tickPlayback(); });

        scrubTimer = new QTimer(owner);
        scrubTimer->setSingleShot(true);
        scrubTimer->setInterval(40);
        QObject::connect(scrubTimer, &QTimer::timeout, owner, [this]() { refreshPreview(true); });

        buildUi();
        loadLibrary();
        loadSession();
        rebuildLibraryUi();
        rebuildInspector();
        refreshPreview(true);
        refreshTransport();
    }

    ~Impl()
    {
        if (genProcess) {
            genProcess->disconnect();
            genProcess->kill();
            genProcess->waitForFinished(1000);
        }
        stopBedPlayers();
        saveSession();
        saveLibrary();
    }

    MediaStudio *owner = nullptr;
    WorkflowPalette palette;
    Project project;
    QVector<Asset> library;
    QVector<QByteArray> undoStack;
    QVector<QByteArray> redoStack;
    int selected = -1;
    int selectedAudio = -1;
    qreal playhead = 0;
    bool playing = false;
    bool generating = false;
    bool genTimedOut = false;
    bool compare = false;
    bool cropMode = false;
    bool sliderGuard = false;
    QImage liveFrame;
    QImage cachedSource;
    QString cachedKey;
    QString statusText;

    QMediaPlayer *player = nullptr;
    QAudioOutput *audio = nullptr;
    QVideoSink *sink = nullptr;
    QTimer *playTimer = nullptr;
    QTimer *scrubTimer = nullptr;
    QVector<QMediaPlayer *> bedPlayers;
    QVector<QAudioOutput *> bedOutputs;
    QProcess *genProcess = nullptr;
    QTimer *genTimer = nullptr;
    QString pendingPrompt;
    QString pendingKind;
    bool pendingRegen = false;
    int pendingClip = -1;

    QLabel *titleLabel = nullptr;
    QLabel *statusLabel = nullptr;
    QLabel *timeLabel = nullptr;
    QLabel *libraryCountLabel = nullptr;
    QWidget *libraryHost = nullptr;
    QVBoxLayout *libraryLayout = nullptr;
    QString libraryFilter = QStringLiteral("all");
    QLineEdit *librarySearch = nullptr;
    PreviewStage *preview = nullptr;
    TimelineView *timeline = nullptr;
    HistogramView *histogram = nullptr;
    QWidget *inspectorHost = nullptr;
    QVBoxLayout *inspectorLayout = nullptr;
    QPushButton *playButton = nullptr;
    QPushButton *compareButton = nullptr;
    QPushButton *genButton = nullptr;
    QPushButton *regenButton = nullptr;
    QLineEdit *nameEdit = nullptr;

    Kind currentKind() const
    {
        if (selected < 0 || selected >= project.clips.size())
            return Kind::Image;
        return project.clips.at(selected).kind;
    }

    Clip *currentClip()
    {
        if (selected < 0 || selected >= project.clips.size())
            return nullptr;
        return &project.clips[selected];
    }

    void setStatus(const QString &text)
    {
        statusText = text;
        if (statusLabel) {
            statusLabel->setText(text);
            statusLabel->setToolTip(text);
        }
    }

    void pushUndo()
    {
        undoStack.append(QJsonDocument(projectToJson(project)).toJson(QJsonDocument::Compact));
        if (undoStack.size() > 40)
            undoStack.removeFirst();
        redoStack.clear();
    }

    void restoreSnapshot(const QByteArray &blob)
    {
        project = projectFromJson(QJsonDocument::fromJson(blob).object());
        selected = project.clips.isEmpty() ? -1 : qBound(0, selected, project.clips.size() - 1);
        selectedAudio = project.audio.isEmpty() ? -1 : qBound(-1, selectedAudio, project.audio.size() - 1);
        if (timeline)
            timeline->selectedAudio = selectedAudio;
        playhead = qMin(playhead, projectDuration(project));
        rebuildInspector();
        refreshPreview(true);
        refreshTransport();
        if (timeline)
            timeline->update();
    }

    void undo()
    {
        if (undoStack.isEmpty())
            return;
        redoStack.append(QJsonDocument(projectToJson(project)).toJson(QJsonDocument::Compact));
        restoreSnapshot(undoStack.takeLast());
        setStatus(QStringLiteral("Отменено"));
    }

    void redo()
    {
        if (redoStack.isEmpty())
            return;
        undoStack.append(QJsonDocument(projectToJson(project)).toJson(QJsonDocument::Compact));
        restoreSnapshot(redoStack.takeLast());
        setStatus(QStringLiteral("Повтор"));
    }

    void saveSession()
    {
        QFile file(mediaRoot() + QStringLiteral("/session.json"));
        if (!file.open(QIODevice::WriteOnly))
            return;
        file.write(QJsonDocument(projectToJson(project)).toJson(QJsonDocument::Indented));
    }

    void loadSession()
    {
        QFile file(mediaRoot() + QStringLiteral("/session.json"));
        if (!file.open(QIODevice::ReadOnly))
            return;
        project = projectFromJson(QJsonDocument::fromJson(file.readAll()).object());
        selected = project.clips.isEmpty() ? -1 : 0;
        if (nameEdit)
            nameEdit->setText(project.name);
        for (const Clip &clip : project.clips)
            importPath(clip.path, false);
        for (const AudioBed &bed : project.audio)
            importPath(bed.path, false);
        if (timeline) {
            for (const Asset &asset : library)
                timeline->thumbs.insert(asset.path, asset.thumb);
            timeline->selected = selected;
            timeline->selectedAudio = selectedAudio;
        }
    }

    QPushButton *makeButton(const QString &text, bool accent = false)
    {
        auto *button = new QPushButton(text, owner);
        button->setCursor(Qt::PointingHandCursor);
        button->setProperty("accent", accent);
        button->setProperty("lockWidth", true);
        QFont font = button->font();
        font.setPixelSize(12);
        font.setWeight(QFont::DemiBold);
        button->setFont(font);
        button->setStyleSheet(buttonCss(palette, accent));
        button->setFixedHeight(34);
        button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        const int textWidth = button->fontMetrics().horizontalAdvance(text);
        button->setMinimumWidth(qMax(76, textWidth + 32));
        button->setFixedWidth(qMax(76, textWidth + 32));
        return button;
    }

    void restyle()
    {
        const auto buttons = owner->findChildren<QPushButton *>();
        for (QPushButton *button : buttons) {
            button->setStyleSheet(buttonCss(palette, button->property("accent").toBool()));
            if (button->property("lockWidth").toBool()) {
                const int textWidth = button->fontMetrics().horizontalAdvance(button->text());
                const int width = qMax(76, textWidth + 32);
                button->setMinimumWidth(width);
                button->setFixedWidth(width);
            }
        }
        if (nameEdit)
            nameEdit->setStyleSheet(fieldCss(palette));
        if (librarySearch)
            librarySearch->setStyleSheet(fieldCss(palette));
        if (preview) {
            preview->palette = palette;
            preview->update();
        }
        if (timeline) {
            timeline->palette = palette;
            timeline->update();
        }
        if (histogram) {
            histogram->palette = palette;
            histogram->update();
        }
        if (titleLabel)
            titleLabel->setStyleSheet(QStringLiteral("color:%1; font-size:16px; font-weight:700; background:transparent;")
                                          .arg(palette.text.name()));
        if (statusLabel)
            statusLabel->setStyleSheet(QStringLiteral("color:%1; font-size:12px; background:transparent;")
                                           .arg(palette.textMuted.name()));
        if (timeLabel)
            timeLabel->setStyleSheet(QStringLiteral("color:%1; font-size:12px; background:transparent;")
                                         .arg(palette.textSubtle.name()));
        rebuildLibraryUi();
        rebuildInspector();
    }

    void buildUi()
    {
        owner->setAcceptDrops(true);
        owner->setFocusPolicy(Qt::StrongFocus);
        auto *root = new QVBoxLayout(owner);
        root->setContentsMargins(8, 4, 8, 8);
        root->setSpacing(8);

        auto *top = new QHBoxLayout();
        titleLabel = new QLabel(QStringLiteral("Студия"), owner);
        titleLabel->setStyleSheet(QStringLiteral("color:%1; font-size:16px; font-weight:700; background:transparent;")
                                      .arg(palette.text.name()));
        nameEdit = new QLineEdit(project.name, owner);
        nameEdit->setPlaceholderText(QStringLiteral("Название проекта"));
        nameEdit->setStyleSheet(fieldCss(palette));
        nameEdit->setFixedWidth(220);
        QObject::connect(nameEdit, &QLineEdit::editingFinished, owner, [this]() {
            project.name = nameEdit->text().trimmed().isEmpty() ? QStringLiteral("Новый проект") : nameEdit->text().trimmed();
            saveSession();
        });

        auto *importBtn = makeButton(QStringLiteral("Импорт"), true);
        importBtn->setProperty("accent", true);
        auto *pluginBtn = makeButton(QStringLiteral("Из плагинов"));
        auto *undoBtn = makeButton(QStringLiteral("Отмена"));
        auto *redoBtn = makeButton(QStringLiteral("Повтор"));
        auto *exportBtn = makeButton(QStringLiteral("Экспорт"), true);
        exportBtn->setProperty("accent", true);
        QObject::connect(importBtn, &QPushButton::clicked, owner, [this]() { importDialog(); });
        QObject::connect(pluginBtn, &QPushButton::clicked, owner, [this]() { importFromPlugins(); });
        QObject::connect(undoBtn, &QPushButton::clicked, owner, [this]() { undo(); });
        QObject::connect(redoBtn, &QPushButton::clicked, owner, [this]() { redo(); });
        QObject::connect(exportBtn, &QPushButton::clicked, owner, [this]() { exportProject(); });

        auto *newBtn = makeButton(QStringLiteral("Новый ролик"), true);
        newBtn->setProperty("accent", true);
        auto *folderBtn = makeButton(QStringLiteral("Папка"));
        QObject::connect(newBtn, &QPushButton::clicked, owner, [this]() { createVideoProject(); });
        QObject::connect(folderBtn, &QPushButton::clicked, owner, [this]() { importFolder(); });

        statusLabel = new QLabel(ffmpegBin().isEmpty()
                                     ? QStringLiteral("Фото готовы. Для видео нужен ffmpeg.")
                                     : QStringLiteral("Медиатека отдельно от таймлайна: импортируйте файлы и соберите ролик"),
                                 owner);
        statusLabel->setWordWrap(true);
        statusLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        statusLabel->setStyleSheet(QStringLiteral("color:%1; font-size:12px; background:transparent;")
                                       .arg(palette.textMuted.name()));

        nameEdit->setMinimumWidth(160);
        nameEdit->setMaximumWidth(280);
        nameEdit->setFixedHeight(34);
        nameEdit->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

        top->setSpacing(8);
        top->addWidget(titleLabel);
        top->addWidget(nameEdit);
        top->addStretch(1);
        top->addWidget(exportBtn);
        root->addLayout(top);

        auto *actionHost = new QWidget(owner);
        auto *actions = new FlowLayout(actionHost, 0, 8, 6);
        actions->addWidget(newBtn);
        actions->addWidget(importBtn);
        actions->addWidget(folderBtn);
        actions->addWidget(pluginBtn);
        actions->addWidget(undoBtn);
        actions->addWidget(redoBtn);
        actionHost->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
        root->addWidget(actionHost);
        root->addWidget(statusLabel);

        auto *splitter = new QSplitter(Qt::Horizontal, owner);
        splitter->setChildrenCollapsible(false);
        splitter->setHandleWidth(8);
        splitter->setStyleSheet(QStringLiteral("QSplitter::handle { background: transparent; }"));

        auto *libraryCard = new QFrame(splitter);
        libraryCard->setMinimumWidth(236);
        libraryCard->setMaximumWidth(320);
        libraryCard->setStyleSheet(QStringLiteral("QFrame { background: transparent; border: none; }"));
        auto *libraryOuter = new QVBoxLayout(libraryCard);
        libraryOuter->setContentsMargins(0, 0, 4, 0);
        libraryOuter->setSpacing(6);
        auto *libraryTitle = new QLabel(QStringLiteral("Медиатека"), libraryCard);
        libraryTitle->setStyleSheet(QStringLiteral("color:%1; font-size:12px; font-weight:700; background:transparent;")
                                        .arg(palette.textSubtle.name()));
        libraryCountLabel = new QLabel(QStringLiteral("0 файлов"), libraryCard);
        libraryCountLabel->setStyleSheet(QStringLiteral("color:%1; font-size:11px; background:transparent;")
                                             .arg(palette.textMuted.name()));
        libraryOuter->addWidget(libraryTitle);
        libraryOuter->addWidget(libraryCountLabel);
        librarySearch = new QLineEdit(libraryCard);
        librarySearch->setPlaceholderText(QStringLiteral("Поиск в медиатеке"));
        librarySearch->setStyleSheet(fieldCss(palette));
        librarySearch->setMinimumWidth(0);
        QObject::connect(librarySearch, &QLineEdit::textChanged, owner, [this]() { rebuildLibraryUi(); });
        libraryOuter->addWidget(librarySearch);

        auto *filterHost = new QWidget(libraryCard);
        auto *filterRow = new FlowLayout(filterHost, 0, 6, 6);
        const QList<QPair<QString, QString>> filters{
            {QStringLiteral("all"), QStringLiteral("Все")},
            {QStringLiteral("image"), QStringLiteral("Фото")},
            {QStringLiteral("video"), QStringLiteral("Видео")},
            {QStringLiteral("audio"), QStringLiteral("Звук")}
        };
        for (const auto &filter : filters) {
            auto *chip = makeButton(filter.second);
            chip->setParent(filterHost);
            QObject::connect(chip, &QPushButton::clicked, owner, [this, filter]() {
                libraryFilter = filter.first;
                rebuildLibraryUi();
            });
            filterRow->addWidget(chip);
        }
        filterHost->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
        libraryOuter->addWidget(filterHost);

        auto *addFilesBtn = makeButton(QStringLiteral("Добавить файлы"), true);
        addFilesBtn->setParent(libraryCard);
        addFilesBtn->setProperty("accent", true);
        QObject::connect(addFilesBtn, &QPushButton::clicked, owner, [this]() { importDialog(); });
        libraryOuter->addWidget(addFilesBtn);

        auto *scroll = new QScrollArea(libraryCard);
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        scroll->setStyleSheet(QStringLiteral("QScrollArea { background: transparent; border: none; }"));
        libraryHost = new QWidget(scroll);
        libraryLayout = new QVBoxLayout(libraryHost);
        libraryLayout->setContentsMargins(0, 0, 0, 0);
        libraryLayout->setSpacing(6);
        libraryLayout->addStretch(1);
        scroll->setWidget(libraryHost);
        libraryOuter->addWidget(scroll, 1);
        splitter->addWidget(libraryCard);

        auto *centerHost = new QWidget(splitter);
        auto *center = new QVBoxLayout(centerHost);
        center->setContentsMargins(4, 0, 4, 0);
        center->setSpacing(8);
        preview = new PreviewStage(centerHost);
        preview->palette = palette;
        preview->onCropChanged = [this](const Crop &crop) {
            if (Clip *clip = currentClip())
                clip->crop = crop;
        };
        center->addWidget(preview, 1);

        playButton = makeButton(QStringLiteral("Смотреть"));
        auto *backBtn = makeButton(QStringLiteral("−1 кадр"));
        auto *fwdBtn = makeButton(QStringLiteral("+1 кадр"));
        auto *splitBtn = makeButton(QStringLiteral("Разрезать"));
        auto *stillBtn = makeButton(QStringLiteral("Кадр"));
        auto *slideBtn = makeButton(QStringLiteral("Слайдшоу"));
        compareButton = makeButton(QStringLiteral("До / после"));
        auto *audioBtn = makeButton(QStringLiteral("Аудио"));
        auto *genBtn = makeButton(QStringLiteral("Сгенерировать"), true);
        genBtn->setProperty("accent", true);
        auto *regenBtn = makeButton(QStringLiteral("Перегенерировать"));
        QObject::connect(playButton, &QPushButton::clicked, owner, [this]() { togglePlay(); });
        QObject::connect(backBtn, &QPushButton::clicked, owner, [this]() { nudge(-1.0 / qMax(1, project.fps)); });
        QObject::connect(fwdBtn, &QPushButton::clicked, owner, [this]() { nudge(1.0 / qMax(1, project.fps)); });
        QObject::connect(splitBtn, &QPushButton::clicked, owner, [this]() { splitAtPlayhead(); });
        QObject::connect(stillBtn, &QPushButton::clicked, owner, [this]() { exportStill(); });
        QObject::connect(slideBtn, &QPushButton::clicked, owner, [this]() { makeSlideshow(); });
        QObject::connect(compareButton, &QPushButton::pressed, owner, [this]() {
            compare = true;
            refreshPreview(false);
        });
        QObject::connect(compareButton, &QPushButton::released, owner, [this]() {
            compare = false;
            refreshPreview(false);
        });
        QObject::connect(audioBtn, &QPushButton::clicked, owner, [this]() { pickMusic(); });
        QObject::connect(genBtn, &QPushButton::clicked, owner, [this]() { openGenerator(false); });
        QObject::connect(regenBtn, &QPushButton::clicked, owner, [this]() { openGenerator(true); });
        timeLabel = new QLabel(QStringLiteral("00:00.0 / 00:00.0"), centerHost);
        timeLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        timeLabel->setMinimumWidth(120);
        timeLabel->setStyleSheet(QStringLiteral("color:%1; font-size:12px; background:transparent;")
                                     .arg(palette.textSubtle.name()));

        timeLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        center->addWidget(timeLabel);

        auto *transportHost = new QWidget(centerHost);
        auto *transport = new FlowLayout(transportHost, 0, 8, 6);
        transport->addWidget(playButton);
        transport->addWidget(backBtn);
        transport->addWidget(fwdBtn);
        transport->addWidget(splitBtn);
        transport->addWidget(stillBtn);
        transport->addWidget(slideBtn);
        transport->addWidget(compareButton);
        transport->addWidget(audioBtn);
        transport->addWidget(genBtn);
        transport->addWidget(regenBtn);
        transportHost->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
        genButton = genBtn;
        regenButton = regenBtn;
        center->addWidget(transportHost);

        timeline = new TimelineView(owner);
        timeline->project = &project;
        timeline->palette = palette;
        timeline->onSeek = [this](qreal t) { seek(t, false); };
        timeline->onSelect = [this](int index) { selectClip(index); };
        timeline->onSelectAudio = [this](int index) { selectAudio(index); };
        timeline->onEditBegin = [this]() { pushUndo(); };
        timeline->onTrim = [this](int, qreal, qreal) {
            refreshPreview(true);
            refreshTransport();
            saveSession();
        };
        timeline->onAudioChanged = [this]() {
            refreshTransport();
            if (playing)
                syncBedPlayback();
            saveSession();
        };
        center->addWidget(timeline);
        splitter->addWidget(centerHost);

        auto *inspectorCard = new QFrame(splitter);
        inspectorCard->setMinimumWidth(240);
        inspectorCard->setMaximumWidth(340);
        auto *inspectorOuter = new QVBoxLayout(inspectorCard);
        inspectorOuter->setContentsMargins(4, 0, 0, 0);
        auto *inspectorTitle = new QLabel(QStringLiteral("Инспектор"), inspectorCard);
        inspectorTitle->setStyleSheet(QStringLiteral("color:%1; font-size:12px; font-weight:700; background:transparent;")
                                          .arg(palette.textSubtle.name()));
        inspectorOuter->addWidget(inspectorTitle);
        auto *inspectorScroll = new QScrollArea(inspectorCard);
        inspectorScroll->setWidgetResizable(true);
        inspectorScroll->setFrameShape(QFrame::NoFrame);
        inspectorScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        inspectorScroll->setStyleSheet(QStringLiteral("QScrollArea { background: transparent; border: none; }"));
        inspectorHost = new QWidget(inspectorScroll);
        inspectorLayout = new QVBoxLayout(inspectorHost);
        inspectorLayout->setContentsMargins(0, 0, 4, 0);
        inspectorLayout->setSpacing(6);
        inspectorScroll->setWidget(inspectorHost);
        inspectorHost->setMinimumWidth(0);
        inspectorScroll->setWidgetResizable(true);
        inspectorOuter->addWidget(inspectorScroll, 1);
        splitter->addWidget(inspectorCard);
        splitter->setStretchFactor(0, 0);
        splitter->setStretchFactor(1, 1);
        splitter->setStretchFactor(2, 0);
        splitter->setSizes({240, 640, 280});

        root->addWidget(splitter, 1);
    }

    QLabel *sectionLabel(const QString &text)
    {
        auto *label = new QLabel(text, inspectorHost);
        label->setStyleSheet(QStringLiteral("color:%1; font-size:11px; font-weight:700; background:transparent; margin-top:6px;")
                                 .arg(palette.textMuted.name()));
        return label;
    }

    void addSlider(const QString &title, qreal min, qreal max, qreal value, const std::function<void(qreal)> &apply)
    {
        auto *row = new QWidget(inspectorHost);
        auto *layout = new QVBoxLayout(row);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(2);
        auto *label = new QLabel(QStringLiteral("%1  %2").arg(title).arg(value, 0, 'f', 1), row);
        label->setStyleSheet(QStringLiteral("color:%1; font-size:11px; background:transparent;").arg(palette.textSubtle.name()));
        auto *slider = new QSlider(Qt::Horizontal, row);
        slider->setRange(int(min * 10), int(max * 10));
        slider->setValue(int(value * 10));
        if (QStyle *fusion = QStyleFactory::create(QStringLiteral("Fusion")))
            slider->setStyle(fusion);
        QObject::connect(slider, &QSlider::sliderPressed, owner, [this]() { pushUndo(); });
        QObject::connect(slider, &QSlider::valueChanged, owner, [this, label, title, apply](int raw) {
            const qreal value = raw / 10.0;
            label->setText(QStringLiteral("%1  %2").arg(title).arg(value, 0, 'f', 1));
            apply(value);
            refreshPreview(false);
            saveSession();
        });
        layout->addWidget(label);
        layout->addWidget(slider);
        inspectorLayout->addWidget(row);
    }

    void rebuildLibraryUi()
    {
        if (!libraryLayout)
            return;
        while (QLayoutItem *item = libraryLayout->takeAt(0)) {
            if (item->widget())
                item->widget()->deleteLater();
            delete item;
        }
        const QString query = librarySearch ? librarySearch->text().trimmed() : QString();
        int visible = 0;
        for (int i = 0; i < library.size(); ++i) {
            const Asset &asset = library.at(i);
            if (libraryFilter == QLatin1String("image") && asset.kind != Kind::Image)
                continue;
            if (libraryFilter == QLatin1String("video") && asset.kind != Kind::Video)
                continue;
            if (libraryFilter == QLatin1String("audio") && asset.kind != Kind::Audio)
                continue;
            if (!query.isEmpty() && !asset.name.contains(query, Qt::CaseInsensitive))
                continue;
            ++visible;
            auto *card = new QFrame(libraryHost);
            card->setStyleSheet(QStringLiteral("QFrame { background: transparent; border: none; }"));
            auto *cardLayout = new QVBoxLayout(card);
            cardLayout->setContentsMargins(0, 0, 0, 0);
            cardLayout->setSpacing(4);
            auto *pick = new QPushButton(card);
            pick->setCursor(Qt::PointingHandCursor);
            pick->setMinimumHeight(58);
            pick->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            pick->setStyleSheet(buttonCss(palette));
            pick->setText(asset.name + QStringLiteral("\n") + kindName(asset.kind));
            pick->setToolTip(asset.path);
            if (!asset.thumb.isNull())
                pick->setIcon(QPixmap::fromImage(asset.thumb.scaled(42, 42, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation)));
            pick->setIconSize(QSize(42, 42));
            QObject::connect(pick, &QPushButton::clicked, owner, [this, i]() { addAssetToTimeline(i); });
            auto *toTimeline = makeButton(QStringLiteral("На таймлайн"), true);
            auto *remove = makeButton(QStringLiteral("Убрать"));
            toTimeline->setParent(card);
            remove->setParent(card);
            toTimeline->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            toTimeline->setMinimumWidth(0);
            toTimeline->setMaximumWidth(QWIDGETSIZE_MAX);
            remove->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            remove->setMinimumWidth(0);
            remove->setMaximumWidth(QWIDGETSIZE_MAX);
            toTimeline->setProperty("lockWidth", false);
            remove->setProperty("lockWidth", false);
            QObject::connect(toTimeline, &QPushButton::clicked, owner, [this, i]() { addAssetToTimeline(i); });
            QObject::connect(remove, &QPushButton::clicked, owner, [this, i]() { removeFromLibrary(i); });
            cardLayout->addWidget(pick);
            cardLayout->addWidget(toTimeline);
            cardLayout->addWidget(remove);
            libraryLayout->addWidget(card);
        }
        if (libraryCountLabel)
            libraryCountLabel->setText(QStringLiteral("%1 из %2").arg(visible).arg(library.size()));
        if (visible == 0) {
            auto *empty = new QLabel(library.isEmpty()
                                         ? QStringLiteral("Медиатека пуста.\nДобавьте файлы или папку.")
                                         : QStringLiteral("Ничего не найдено"),
                                     libraryHost);
            empty->setWordWrap(true);
            empty->setStyleSheet(QStringLiteral("color:%1; font-size:12px; background:transparent;").arg(palette.textMuted.name()));
            libraryLayout->addWidget(empty);
        }
        libraryLayout->addStretch(1);
    }

    void rebuildInspector()
    {
        if (!inspectorLayout)
            return;
        sliderGuard = true;
        while (QLayoutItem *item = inspectorLayout->takeAt(0)) {
            if (item->widget())
                item->widget()->deleteLater();
            delete item;
        }

        inspectorLayout->addWidget(sectionLabel(QStringLiteral("ХОЛСТ")));
        auto *preset = new QComboBox(inspectorHost);
        preset->setStyleSheet(fieldCss(palette));
        preset->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        preset->setMinimumWidth(0);
        preset->addItems({QStringLiteral("9:16"), QStringLiteral("1:1"), QStringLiteral("4:5"),
                          QStringLiteral("16:9"), QStringLiteral("как исходник")});
        preset->setCurrentText(project.canvasPreset);
        QObject::connect(preset, &QComboBox::currentTextChanged, owner, [this](const QString &text) {
            pushUndo();
            applyCanvasPreset(text);
            refreshPreview(true);
            saveSession();
        });
        inspectorLayout->addWidget(preset);

        auto *safe = makeButton(project.safeArea ? QStringLiteral("Поля кадра: вкл") : QStringLiteral("Поля кадра: выкл"));
        QObject::connect(safe, &QPushButton::clicked, owner, [this]() {
            project.safeArea = !project.safeArea;
            preview->safeArea = project.safeArea;
            preview->update();
            rebuildInspector();
        });
        inspectorLayout->addWidget(safe);

        histogram = new HistogramView(inspectorHost);
        histogram->palette = palette;
        inspectorLayout->addWidget(histogram);

        addAudioInspector();

        Clip *clip = currentClip();
        if (!clip || selectedAudio >= 0) {
            if (!clip) {
                auto *hint = new QLabel(QStringLiteral("Выберите клип или аудиодорожку на таймлайне."), inspectorHost);
                hint->setWordWrap(true);
                hint->setStyleSheet(QStringLiteral("color:%1; font-size:12px; background:transparent;").arg(palette.textMuted.name()));
                inspectorLayout->addWidget(hint);
            }
            inspectorLayout->addStretch(1);
            sliderGuard = false;
            return;
        }

        inspectorLayout->addWidget(sectionLabel(clip->kind == Kind::Image ? QStringLiteral("ФОТО") : QStringLiteral("КЛИП")));
        auto *meta = new QLabel(clip->name + QStringLiteral(" · ") + kindName(clip->kind), inspectorHost);
        meta->setWordWrap(true);
        meta->setStyleSheet(QStringLiteral("color:%1; font-size:12px; background:transparent;").arg(palette.text.name()));
        inspectorLayout->addWidget(meta);

        inspectorLayout->addWidget(sectionLabel(QStringLiteral("ОБРАЗ")));
        const QList<QPair<QString, Grade>> looks = lookPresets();
        auto *lookRow = new QWidget(inspectorHost);
        auto *lookLayout = new QVBoxLayout(lookRow);
        lookLayout->setContentsMargins(0, 0, 0, 0);
        lookLayout->setSpacing(4);
        for (const auto &look : looks) {
            auto *button = makeButton(look.first);
            QObject::connect(button, &QPushButton::clicked, owner, [this, look]() {
                if (Clip *current = currentClip()) {
                    pushUndo();
                    current->grade = look.second;
                    rebuildInspector();
                    refreshPreview(true);
                    saveSession();
                }
            });
            lookLayout->addWidget(button);
        }
        inspectorLayout->addWidget(lookRow);

        auto *autoBtn = makeButton(QStringLiteral("Автоулучшение"), true);
        autoBtn->setProperty("accent", true);
        QObject::connect(autoBtn, &QPushButton::clicked, owner, [this]() { autoEnhance(); });
        inspectorLayout->addWidget(autoBtn);
        auto *resetBtn = makeButton(QStringLiteral("Сбросить коррекцию"));
        QObject::connect(resetBtn, &QPushButton::clicked, owner, [this]() {
            if (Clip *current = currentClip()) {
                pushUndo();
                current->grade = Grade{};
                rebuildInspector();
                refreshPreview(true);
            }
        });
        inspectorLayout->addWidget(resetBtn);

        addSlider(QStringLiteral("Экспозиция"), -2, 2, clip->grade.exposure, [this](qreal v) { if (auto *c = currentClip()) c->grade.exposure = v; });
        addSlider(QStringLiteral("Контраст"), -60, 60, clip->grade.contrast, [this](qreal v) { if (auto *c = currentClip()) c->grade.contrast = v; });
        addSlider(QStringLiteral("Света"), -50, 50, clip->grade.highlights, [this](qreal v) { if (auto *c = currentClip()) c->grade.highlights = v; });
        addSlider(QStringLiteral("Тени"), -50, 50, clip->grade.shadows, [this](qreal v) { if (auto *c = currentClip()) c->grade.shadows = v; });
        addSlider(QStringLiteral("Насыщенность"), -80, 80, clip->grade.saturation, [this](qreal v) { if (auto *c = currentClip()) c->grade.saturation = v; });
        addSlider(QStringLiteral("Сочность"), -50, 50, clip->grade.vibrance, [this](qreal v) { if (auto *c = currentClip()) c->grade.vibrance = v; });
        addSlider(QStringLiteral("Тепло"), -50, 50, clip->grade.warmth, [this](qreal v) { if (auto *c = currentClip()) c->grade.warmth = v; });
        addSlider(QStringLiteral("Оттенок"), -40, 40, clip->grade.tint, [this](qreal v) { if (auto *c = currentClip()) c->grade.tint = v; });
        addSlider(QStringLiteral("Выцветание"), 0, 60, clip->grade.fade, [this](qreal v) { if (auto *c = currentClip()) c->grade.fade = v; });
        addSlider(QStringLiteral("Виньетка"), 0, 80, clip->grade.vignette, [this](qreal v) { if (auto *c = currentClip()) c->grade.vignette = v; });
        addSlider(QStringLiteral("Резкость"), 0, 60, clip->grade.sharpen, [this](qreal v) { if (auto *c = currentClip()) c->grade.sharpen = v; });
        addSlider(QStringLiteral("Размытие"), 0, 40, clip->grade.blur, [this](qreal v) { if (auto *c = currentClip()) c->grade.blur = v; });

        inspectorLayout->addWidget(sectionLabel(QStringLiteral("КАДР")));
        auto *fit = new QComboBox(inspectorHost);
        fit->setStyleSheet(fieldCss(palette));
        fit->addItem(QStringLiteral("Заполнить кадр"), QStringLiteral("cover"));
        fit->addItem(QStringLiteral("Вписать целиком"), QStringLiteral("contain"));
        fit->setCurrentIndex(clip->fit == QLatin1String("contain") ? 1 : 0);
        QObject::connect(fit, &QComboBox::currentIndexChanged, owner, [this, fit](int) {
            if (Clip *current = currentClip()) {
                pushUndo();
                current->fit = fit->currentData().toString();
                refreshPreview(true);
            }
        });
        inspectorLayout->addWidget(fit);

        auto *rotateRow = new QHBoxLayout();
        auto *rotL = makeButton(QStringLiteral("↺"));
        auto *rotR = makeButton(QStringLiteral("↻"));
        auto *flipH = makeButton(QStringLiteral("Зеркало"));
        QObject::connect(rotL, &QPushButton::clicked, owner, [this]() { rotateClip(-90); });
        QObject::connect(rotR, &QPushButton::clicked, owner, [this]() { rotateClip(90); });
        QObject::connect(flipH, &QPushButton::clicked, owner, [this]() {
            if (Clip *current = currentClip()) {
                pushUndo();
                current->crop.flipH = !current->crop.flipH;
                refreshPreview(true);
            }
        });
        auto *rotateHost = new QWidget(inspectorHost);
        rotateRow->setContentsMargins(0, 0, 0, 0);
        rotateRow->addWidget(rotL);
        rotateRow->addWidget(rotR);
        rotateRow->addWidget(flipH);
        rotateHost->setLayout(rotateRow);
        inspectorLayout->addWidget(rotateHost);

        auto *cropBtn = makeButton(cropMode ? QStringLiteral("Применить обрезку") : QStringLiteral("Обрезать рамкой"));
        QObject::connect(cropBtn, &QPushButton::clicked, owner, [this]() { toggleCrop(); });
        inspectorLayout->addWidget(cropBtn);
        auto *cropReset = makeButton(QStringLiteral("Сбросить кадр"));
        QObject::connect(cropReset, &QPushButton::clicked, owner, [this]() {
            if (Clip *current = currentClip()) {
                pushUndo();
                current->crop = Crop{};
                cropMode = false;
                preview->cropMode = false;
                refreshPreview(true);
                rebuildInspector();
            }
        });
        inspectorLayout->addWidget(cropReset);

        inspectorLayout->addWidget(sectionLabel(QStringLiteral("ТЕКСТ")));
        auto *textEdit = new QLineEdit(inspectorHost);
        textEdit->setPlaceholderText(QStringLiteral("Надпись на кадре"));
        textEdit->setStyleSheet(fieldCss(palette));
        if (!clip->texts.isEmpty())
            textEdit->setText(clip->texts.first().text);
        QObject::connect(textEdit, &QLineEdit::editingFinished, owner, [this, textEdit]() {
            Clip *current = currentClip();
            if (!current)
                return;
            pushUndo();
            if (textEdit->text().trimmed().isEmpty()) {
                current->texts.clear();
            } else if (current->texts.isEmpty()) {
                TextLayer layer;
                layer.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
                layer.text = textEdit->text();
                current->texts.append(layer);
            } else {
                current->texts[0].text = textEdit->text();
            }
            refreshPreview(false);
            saveSession();
        });
        inspectorLayout->addWidget(textEdit);
        if (!clip->texts.isEmpty()) {
            addSlider(QStringLiteral("Кегль"), 28, 120, clip->texts.first().size, [this](qreal v) {
                if (Clip *current = currentClip(); current && !current->texts.isEmpty())
                    current->texts[0].size = int(v);
            });
            addSlider(QStringLiteral("Высота текста"), 0.1, 0.95, clip->texts.first().y, [this](qreal v) {
                if (Clip *current = currentClip(); current && !current->texts.isEmpty())
                    current->texts[0].y = v;
            });
        }

        inspectorLayout->addWidget(sectionLabel(QStringLiteral("МОНТАЖ")));
        addSlider(QStringLiteral("Скорость"), 0.25, 3.0, clip->speed, [this](qreal v) {
            if (Clip *current = currentClip())
                current->speed = v;
            refreshTransport();
            timeline->update();
        });
        addSlider(QStringLiteral("Длина, с"), 0.2, clip->kind == Kind::Image ? 15.0 : qMax(0.4, clip->sourceDuration),
                  clipLength(*clip), [this](qreal v) {
                      if (Clip *current = currentClip()) {
                          current->outPoint = current->inPoint + v * current->speed;
                          if (current->kind != Kind::Image)
                              current->outPoint = qMin(current->outPoint, current->sourceDuration);
                      }
                      refreshTransport();
                      timeline->update();
                  });
        if (clip->kind == Kind::Video) {
            addSlider(QStringLiteral("Громкость клипа"), 0, 1.5, clip->volume, [this](qreal v) {
                if (Clip *current = currentClip())
                    current->volume = v;
            });
        }
        auto *transition = new QComboBox(inspectorHost);
        transition->setStyleSheet(fieldCss(palette));
        transition->addItems({QStringLiteral("cut"), QStringLiteral("fade"), QStringLiteral("dissolve"),
                              QStringLiteral("slideleft"), QStringLiteral("slideright"), QStringLiteral("wipeleft"),
                              QStringLiteral("circleopen"), QStringLiteral("fadeblack")});
        transition->setCurrentText(clip->transition);
        QObject::connect(transition, &QComboBox::currentTextChanged, owner, [this](const QString &text) {
            if (Clip *current = currentClip()) {
                pushUndo();
                current->transition = text;
                timeline->update();
                refreshTransport();
            }
        });
        inspectorLayout->addWidget(transition);

        inspectorLayout->addWidget(sectionLabel(QStringLiteral("ГЕНЕРАЦИЯ")));
        auto *promptEdit = new QTextEdit(inspectorHost);
        promptEdit->setPlaceholderText(QStringLiteral("Описание кадра или сцены"));
        promptEdit->setFixedHeight(72);
        promptEdit->setStyleSheet(fieldCss(palette));
        promptEdit->setPlainText(clip->prompt);
        QObject::connect(promptEdit, &QTextEdit::textChanged, owner, [this, promptEdit]() {
            if (Clip *current = currentClip())
                current->prompt = promptEdit->toPlainText();
        });
        inspectorLayout->addWidget(promptEdit);
        auto *genClip = makeButton(QStringLiteral("Сгенерировать"), true);
        auto *regenClip = makeButton(QStringLiteral("Перегенерировать"));
        genClip->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        regenClip->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        genClip->setProperty("lockWidth", false);
        regenClip->setProperty("lockWidth", false);
        genClip->setMinimumWidth(0);
        regenClip->setMinimumWidth(0);
        genClip->setMaximumWidth(QWIDGETSIZE_MAX);
        regenClip->setMaximumWidth(QWIDGETSIZE_MAX);
        QObject::connect(genClip, &QPushButton::clicked, owner, [this]() { openGenerator(false); });
        QObject::connect(regenClip, &QPushButton::clicked, owner, [this]() { openGenerator(true); });
        inspectorLayout->addWidget(genClip);
        inspectorLayout->addWidget(regenClip);

        auto *dup = makeButton(QStringLiteral("Дублировать клип"));
        auto *remove = makeButton(QStringLiteral("Удалить клип"));
        QObject::connect(dup, &QPushButton::clicked, owner, [this]() { duplicateClip(); });
        QObject::connect(remove, &QPushButton::clicked, owner, [this]() { removeClip(); });
        inspectorLayout->addWidget(dup);
        inspectorLayout->addWidget(remove);
        inspectorLayout->addStretch(1);
        sliderGuard = false;
        Q_UNUSED(sliderGuard);
    }

    void addAudioInspector()
    {
        inspectorLayout->addWidget(sectionLabel(QStringLiteral("АУДИОДОРОЖКА")));
        auto *addAudio = makeButton(QStringLiteral("Добавить звук"), true);
        addAudio->setProperty("lockWidth", false);
        addAudio->setMinimumWidth(0);
        addAudio->setMaximumWidth(QWIDGETSIZE_MAX);
        addAudio->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        QObject::connect(addAudio, &QPushButton::clicked, owner, [this]() { pickMusic(); });
        inspectorLayout->addWidget(addAudio);

        auto *duck = new QCheckBox(QStringLiteral("Приглушать звук под клипы"), inspectorHost);
        duck->setChecked(project.duckMusic);
        duck->setStyleSheet(QStringLiteral("QCheckBox { color:%1; font-size:12px; background:transparent; }")
                                .arg(palette.text.name()));
        QObject::connect(duck, &QCheckBox::toggled, owner, [this](bool on) {
            project.duckMusic = on;
            saveSession();
        });
        inspectorLayout->addWidget(duck);

        if (project.audio.isEmpty()) {
            auto *hint = new QLabel(QStringLiteral("Звук появится отдельной дорожкой. Его можно сдвигать, обрезать и микшировать."), inspectorHost);
            hint->setWordWrap(true);
            hint->setStyleSheet(QStringLiteral("color:%1; font-size:12px; background:transparent;").arg(palette.textMuted.name()));
            inspectorLayout->addWidget(hint);
            return;
        }

        for (int i = 0; i < project.audio.size(); ++i) {
            auto *pick = makeButton(project.audio.at(i).name);
            pick->setProperty("lockWidth", false);
            pick->setMinimumWidth(0);
            pick->setMaximumWidth(QWIDGETSIZE_MAX);
            pick->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            if (i == selectedAudio)
                pick->setProperty("accent", true);
            pick->setStyleSheet(buttonCss(palette, i == selectedAudio));
            QObject::connect(pick, &QPushButton::clicked, owner, [this, i]() { selectAudio(i); });
            inspectorLayout->addWidget(pick);
        }

        if (selectedAudio < 0 || selectedAudio >= project.audio.size())
            return;

        AudioBed &bed = project.audio[selectedAudio];
        auto *mute = makeButton(bed.muted ? QStringLiteral("Включить дорожку") : QStringLiteral("Выключить дорожку"));
        mute->setProperty("lockWidth", false);
        mute->setMinimumWidth(0);
        mute->setMaximumWidth(QWIDGETSIZE_MAX);
        mute->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        QObject::connect(mute, &QPushButton::clicked, owner, [this]() {
            if (selectedAudio < 0 || selectedAudio >= project.audio.size())
                return;
            pushUndo();
            project.audio[selectedAudio].muted = !project.audio[selectedAudio].muted;
            rebuildInspector();
            if (timeline)
                timeline->update();
            saveSession();
        });
        inspectorLayout->addWidget(mute);

        addSlider(QStringLiteral("Громкость"), 0, 1.5, bed.volume, [this](qreal v) {
            if (selectedAudio >= 0 && selectedAudio < project.audio.size())
                project.audio[selectedAudio].volume = v;
            if (playing)
                syncBedPlayback();
        });
        addSlider(QStringLiteral("Старт, с"), 0, qMax(30.0, projectDuration(project) + 5.0), bed.start, [this](qreal v) {
            if (selectedAudio >= 0 && selectedAudio < project.audio.size())
                project.audio[selectedAudio].start = qMax(0.0, v);
            if (timeline)
                timeline->update();
            refreshTransport();
        });
        addSlider(QStringLiteral("Вход, с"), 0, qMax(0.2, bed.sourceDuration), bed.inPoint, [this](qreal v) {
            if (selectedAudio < 0 || selectedAudio >= project.audio.size())
                return;
            AudioBed &current = project.audio[selectedAudio];
            current.inPoint = qBound(0.0, v, current.outPoint - 0.08);
            if (timeline)
                timeline->update();
            refreshTransport();
        });
        addSlider(QStringLiteral("Выход, с"), 0.1, qMax(0.2, bed.sourceDuration > 0.05 ? bed.sourceDuration : bed.outPoint),
                  bed.outPoint, [this](qreal v) {
                      if (selectedAudio < 0 || selectedAudio >= project.audio.size())
                          return;
                      AudioBed &current = project.audio[selectedAudio];
                      const qreal end = current.sourceDuration > 0.05 ? current.sourceDuration : qMax(v, current.outPoint);
                      current.outPoint = qBound(current.inPoint + 0.08, v, end);
                      if (timeline)
                          timeline->update();
                      refreshTransport();
                  });
        addSlider(QStringLiteral("Нарастание, с"), 0, 3, bed.fadeIn, [this](qreal v) {
            if (selectedAudio >= 0 && selectedAudio < project.audio.size())
                project.audio[selectedAudio].fadeIn = qMax(0.0, v);
        });
        addSlider(QStringLiteral("Затухание, с"), 0, 3, bed.fadeOut, [this](qreal v) {
            if (selectedAudio >= 0 && selectedAudio < project.audio.size())
                project.audio[selectedAudio].fadeOut = qMax(0.0, v);
        });

        auto *removeBed = makeButton(QStringLiteral("Убрать звук"));
        removeBed->setProperty("lockWidth", false);
        removeBed->setMinimumWidth(0);
        removeBed->setMaximumWidth(QWIDGETSIZE_MAX);
        removeBed->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        QObject::connect(removeBed, &QPushButton::clicked, owner, [this]() { removeSelectedAudio(); });
        inspectorLayout->addWidget(removeBed);
    }

    QList<QPair<QString, Grade>> lookPresets() const
    {
        QList<QPair<QString, Grade>> looks;
        looks.append({QStringLiteral("Натуральный"), Grade{}});
        Grade cinematic; cinematic.contrast = 14; cinematic.saturation = -8; cinematic.warmth = 10; cinematic.vignette = 24; cinematic.fade = 8; cinematic.shadows = -6;
        looks.append({QStringLiteral("Кино"), cinematic});
        Grade noir; noir.saturation = -80; noir.contrast = 20; noir.vignette = 32; noir.sharpen = 10;
        looks.append({QStringLiteral("Нуар"), noir});
        Grade warm; warm.warmth = 28; warm.saturation = 8; warm.highlights = 6;
        looks.append({QStringLiteral("Тёплый"), warm});
        Grade cool; cool.warmth = -24; cool.tint = -6; cool.contrast = 6;
        looks.append({QStringLiteral("Холодный"), cool});
        Grade vivid; vivid.saturation = 22; vivid.vibrance = 18; vivid.contrast = 10; vivid.sharpen = 12;
        looks.append({QStringLiteral("Яркий"), vivid});
        Grade fade; fade.fade = 30; fade.contrast = -8; fade.saturation = -12; fade.highlights = 8;
        looks.append({QStringLiteral("Плёнка"), fade});
        return looks;
    }

    void applyCanvasPreset(const QString &preset)
    {
        project.canvasPreset = preset;
        if (preset == QLatin1String("9:16")) { project.canvasW = 1080; project.canvasH = 1920; }
        else if (preset == QLatin1String("1:1")) { project.canvasW = 1080; project.canvasH = 1080; }
        else if (preset == QLatin1String("4:5")) { project.canvasW = 1080; project.canvasH = 1350; }
        else if (preset == QLatin1String("16:9")) { project.canvasW = 1920; project.canvasH = 1080; }
        else if (Clip *clip = currentClip(); clip && clip->nativeSize.isValid()) {
            project.canvasW = clip->nativeSize.width();
            project.canvasH = clip->nativeSize.height();
        }
    }

    void importDialog()
    {
        const QStringList paths = QFileDialog::getOpenFileNames(
            owner, QStringLiteral("Импорт медиа"), QString(),
            QStringLiteral("Медиа (*.png *.jpg *.jpeg *.webp *.bmp *.gif *.mp4 *.mov *.webm *.mkv *.m4v *.mp3 *.wav *.m4a *.aac)"));
        int added = 0;
        for (const QString &path : paths) {
            if (importPath(path, false))
                ++added;
        }
        if (project.clips.isEmpty()) {
            for (int i = 0; i < library.size(); ++i) {
                if (library.at(i).kind != Kind::Audio) {
                    addAssetToTimeline(i);
                    break;
                }
            }
        }
        if (added)
            setStatus(QStringLiteral("В медиатеку добавлено файлов: %1").arg(added));
    }

    void importFolder()
    {
        const QString dir = QFileDialog::getExistingDirectory(owner, QStringLiteral("Папка с медиа"));
        if (dir.isEmpty())
            return;
        int added = 0;
        QDirIterator it(dir, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            it.next();
            if (isMediaPath(it.filePath()) && importPath(it.filePath(), false))
                ++added;
        }
        setStatus(added ? QStringLiteral("Из папки добавлено: %1").arg(added)
                        : QStringLiteral("В папке нет подходящих файлов"));
    }

    void createVideoProject()
    {
        bool ok = false;
        const QString name = QInputDialog::getText(owner, QStringLiteral("Новый ролик"),
                                                   QStringLiteral("Название ролика"),
                                                   QLineEdit::Normal,
                                                   QStringLiteral("Новый ролик"), &ok).trimmed();
        if (!ok)
            return;
        pushUndo();
        project.clips.clear();
        project.audio.clear();
        project.name = name.isEmpty() ? QStringLiteral("Новый ролик") : name;
        project.musicPath.clear();
        selectedAudio = -1;
        applyCanvasPreset(QStringLiteral("9:16"));
        selected = -1;
        playhead = 0;
        if (nameEdit)
            nameEdit->setText(project.name);
        rebuildInspector();
        refreshPreview(true);
        refreshTransport();
        if (timeline)
            timeline->update();
        saveSession();
        setStatus(QStringLiteral("Ролик «%1» создан. Добавьте файлы из медиатеки на таймлайн.").arg(project.name));
    }

    void removeFromLibrary(int index)
    {
        if (index < 0 || index >= library.size())
            return;
        library.removeAt(index);
        rebuildLibraryUi();
        saveLibrary();
        setStatus(QStringLiteral("Файл убран из медиатеки"));
    }

    void saveLibrary()
    {
        QJsonArray items;
        for (const Asset &asset : library)
            items.append(asset.path);
        QFile file(mediaRoot() + QStringLiteral("/library.json"));
        if (!file.open(QIODevice::WriteOnly))
            return;
        file.write(QJsonDocument(QJsonObject{{QStringLiteral("items"), items}}).toJson(QJsonDocument::Indented));
    }

    void loadLibrary()
    {
        QFile file(mediaRoot() + QStringLiteral("/library.json"));
        if (!file.open(QIODevice::ReadOnly))
            return;
        const QJsonArray items = QJsonDocument::fromJson(file.readAll()).object().value(QStringLiteral("items")).toArray();
        for (const QJsonValue &value : items)
            importPath(value.toString(), false);
    }

    int openFromChat(const QStringList &paths, const QString &sourceLabel)
    {
        int added = 0;
        for (const QString &path : paths) {
            if (!QFileInfo::exists(path) || !isMediaPath(path))
                continue;
            importPath(path, true);
            ++added;
        }
        if (added)
            setStatus(sourceLabel.isEmpty()
                          ? QStringLiteral("Из чата принято файлов: %1").arg(added)
                          : QStringLiteral("Из чата «%1» принято файлов: %2").arg(sourceLabel).arg(added));
        return added;
    }

    void importFromPlugins()
    {
        const QString root = QCoreApplication::applicationDirPath() + QStringLiteral("/PluginData");
        int added = 0;
        QDirIterator it(root, QDir::Files, QDirIterator::Subdirectories);
        QList<QFileInfo> files;
        while (it.hasNext()) {
            it.next();
            if (isMediaPath(it.filePath()))
                files.append(it.fileInfo());
        }
        std::sort(files.begin(), files.end(), [](const QFileInfo &a, const QFileInfo &b) {
            return a.lastModified() > b.lastModified();
        });
        for (int i = 0; i < files.size() && added < 40; ++i) {
            if (importPath(files.at(i).absoluteFilePath(), false))
                ++added;
        }
        setStatus(added ? QStringLiteral("Добавлено из плагинов: %1").arg(added)
                        : QStringLiteral("В PluginData пока нет готовых файлов"));
    }

    bool importPath(const QString &path, bool toTimeline)
    {
        if (!QFileInfo::exists(path) || !isMediaPath(path))
            return false;
        for (int i = 0; i < library.size(); ++i) {
            if (library.at(i).path == path) {
                if (toTimeline)
                    addAssetToTimeline(i);
                return false;
            }
        }
        const QJsonObject info = probeFile(path);
        Asset asset;
        asset.path = path;
        asset.name = QFileInfo(path).fileName();
        asset.kind = kindFromPath(path);
        asset.duration = info.value(QStringLiteral("duration")).toDouble(asset.kind == Kind::Image ? 3.0 : 0);
        asset.size = QSize(info.value(QStringLiteral("width")).toInt(), info.value(QStringLiteral("height")).toInt());
        if (asset.kind == Kind::Image)
            asset.thumb = loadStill(path);
        else if (asset.kind == Kind::Video)
            asset.thumb = grabVideoFrame(path, qMin(0.2, qMax(0.0, asset.duration * 0.1)));
        if (!asset.thumb.isNull())
            asset.thumb = asset.thumb.scaled(160, 160, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        library.append(asset);
        rebuildLibraryUi();
        saveLibrary();
        if (toTimeline)
            addAssetToTimeline(library.size() - 1);
        return true;
    }

    void addAssetToTimeline(int index)
    {
        if (index < 0 || index >= library.size())
            return;
        const Asset &asset = library.at(index);
        if (asset.kind == Kind::Audio) {
            addAudioBed(asset.path, asset.name, asset.duration);
            return;
        }
        pushUndo();
        Clip clip;
        clip.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        clip.kind = asset.kind;
        clip.path = asset.path;
        clip.name = asset.name;
        clip.sourceDuration = asset.kind == Kind::Image ? 3.0 : qMax(0.2, asset.duration);
        clip.inPoint = 0;
        clip.outPoint = clip.sourceDuration;
        clip.nativeSize = asset.size;
        if (project.clips.isEmpty() && asset.size.isValid() && project.canvasPreset == QLatin1String("как исходник")) {
            project.canvasW = asset.size.width();
            project.canvasH = asset.size.height();
        }
        project.clips.append(clip);
        selected = project.clips.size() - 1;
        playhead = clipStartTime(project, selected);
        if (timeline) {
            timeline->thumbs.insert(clip.path, asset.thumb);
            timeline->selected = selected;
            timeline->playhead = playhead;
            timeline->update();
        }
        rebuildInspector();
        refreshPreview(true);
        refreshTransport();
        saveSession();
        setStatus(QStringLiteral("На таймлайне: ") + clip.name);
    }

    QImage sourceFrame(const Clip &clip, qreal localTime, bool fresh)
    {
        const qreal sourceTime = clip.inPoint + localTime * clip.speed;
        const QString key = clip.path + QLatin1Char('@') + QString::number(sourceTime, 'f', 2);
        if (!fresh && key == cachedKey && !cachedSource.isNull())
            return cachedSource;
        QImage image;
        if (clip.kind == Kind::Image)
            image = loadStill(clip.path);
        else if (playing && !liveFrame.isNull() && clip.kind == Kind::Video)
            image = liveFrame;
        else
            image = grabVideoFrame(clip.path, sourceTime);
        cachedSource = image;
        cachedKey = key;
        return image;
    }

    QImage composeClip(const Clip &clip, const QImage &source, bool graded, const QSize &canvas)
    {
        QImage image = source;
        if (graded)
            image = applyCrop(image, clip.crop);
        else
            image = applyCrop(image, Crop{0, 0, 1, 1, clip.crop.rotate, clip.crop.flipH, clip.crop.flipV});
        if (graded)
            image = applyGrade(image, clip.grade);
        QImage fitted = fitToCanvas(image, canvas, clip.fit);
        if (graded)
            paintTexts(fitted, clip.texts);
        if (clip.opacity < 0.999) {
            QImage faded(fitted.size(), QImage::Format_ARGB32);
            faded.fill(Qt::transparent);
            QPainter painter(&faded);
            painter.setOpacity(clip.opacity);
            painter.drawImage(0, 0, fitted);
            fitted = faded;
        }
        return fitted;
    }

    void refreshPreview(bool fresh)
    {
        if (!preview)
            return;
        preview->compare = compare;
        preview->safeArea = project.safeArea;
        preview->cropMode = cropMode;
        if (Clip *clip = currentClip())
            preview->cropDraft = clip->crop;

        if (project.clips.isEmpty()) {
            preview->frame = {};
            preview->original = {};
            preview->update();
            if (histogram) {
                histogram->source = {};
                histogram->update();
            }
            return;
        }

        qreal local = 0;
        const int index = clipIndexAt(project, playhead, &local);
        if (index < 0)
            return;
        Clip clip = project.clips.at(index);
        if (cropMode && index == selected) {
            clip.crop.x = 0;
            clip.crop.y = 0;
            clip.crop.w = 1;
            clip.crop.h = 1;
        }
        const QSize canvas(qMax(2, project.canvasW / 2), qMax(2, project.canvasH / 2));
        const QImage source = sourceFrame(clip, local, fresh);
        QImage composed = composeClip(clip, source, true, canvas);
        QImage original = composeClip(clip, source, false, canvas);

        const qreal start = clipStartTime(project, index);
        const qreal overlap = transitionOverlap(clip, index);
        if (index > 0 && overlap > 0.01 && playhead < start + overlap && clip.transition != QLatin1String("cut")) {
            const Clip &prev = project.clips.at(index - 1);
            const qreal prevLocal = clipLength(prev) - (start + overlap - playhead);
            const QImage prevFrame = composeClip(prev, sourceFrame(prev, qMax(0.0, prevLocal), fresh), true, canvas);
            const qreal t = qBound(0.0, (playhead - start) / overlap, 1.0);
            QImage mixed = prevFrame;
            QPainter painter(&mixed);
            painter.setOpacity(t);
            painter.drawImage(0, 0, composed);
            composed = mixed;
        }

        preview->frame = composed;
        preview->original = original;
        preview->update();
        if (histogram) {
            histogram->source = composed;
            histogram->update();
        }
        if (timeline) {
            timeline->playhead = playhead;
            timeline->selected = selected;
            timeline->update();
        }
    }

    void refreshTransport()
    {
        if (timeLabel)
            timeLabel->setText(formatTime(playhead) + QStringLiteral(" / ") + formatTime(projectDuration(project)));
        if (playButton) {
            const QString text = playing ? QStringLiteral("Пауза") : QStringLiteral("Смотреть");
            playButton->setText(text);
            const int width = qMax(playButton->width(), playButton->fontMetrics().horizontalAdvance(QStringLiteral("Смотреть")) + 32);
            playButton->setFixedWidth(qMax(76, width));
        }
        if (genButton)
            genButton->setEnabled(!generating);
        if (regenButton)
            regenButton->setEnabled(!generating);
    }

    void selectClip(int index)
    {
        if (index < 0 || index >= project.clips.size())
            return;
        selected = index;
        selectedAudio = -1;
        if (timeline)
            timeline->selectedAudio = -1;
        rebuildInspector();
        refreshPreview(true);
    }

    void seek(qreal time, bool fromPlayback)
    {
        playhead = qBound(0.0, time, projectDuration(project));
        qreal local = 0;
        const int index = clipIndexAt(project, playhead, &local);
        if (index >= 0)
            selected = index;
        if (!fromPlayback && playing) {
            startPlaybackForCurrent();
            syncBedPlayback();
        }
        if (!playing)
            refreshPreview(true);
        refreshTransport();
    }

    void nudge(qreal delta) { seek(playhead + delta, false); }

    void togglePlay()
    {
        if (project.clips.isEmpty() && project.audio.isEmpty())
            return;
        if (playing) {
            pause();
            return;
        }
        if (playhead >= projectDuration(project) - 0.02)
            playhead = 0;
        playing = true;
        playClock.restart();
        playAnchor = playhead;
        startPlaybackForCurrent();
        syncBedPlayback();
        playTimer->start();
        refreshTransport();
    }

    void pause()
    {
        playing = false;
        playTimer->stop();
        player->pause();
        stopBedPlayers();
        liveFrame = {};
        refreshPreview(true);
        refreshTransport();
    }

    void startPlaybackForCurrent()
    {
        qreal local = 0;
        const int index = clipIndexAt(project, playhead, &local);
        if (index < 0)
            return;
        selected = index;
        const Clip &clip = project.clips.at(index);
        if (clip.kind == Kind::Video && !ffmpegBin().isEmpty()) {
            player->setSource(QUrl::fromLocalFile(clip.path));
            player->setPlaybackRate(clip.speed);
            audio->setVolume(clip.muted ? 0.0 : clip.volume);
            audio->setMuted(clip.muted);
            player->setPosition(qint64((clip.inPoint + local * clip.speed) * 1000.0));
            player->play();
        } else {
            player->stop();
        }
    }

    void tickPlayback()
    {
        if (!playing)
            return;
        playhead = playAnchor + playClock.elapsed() / 1000.0;
        const qreal duration = projectDuration(project);
        if (playhead >= duration) {
            playhead = duration;
            pause();
            return;
        }
        qreal local = 0;
        const int index = clipIndexAt(project, playhead, &local);
        if (index != selected) {
            selected = index;
            startPlaybackForCurrent();
            rebuildInspector();
        }
        syncBedPlayback();
        if (project.clips.isEmpty() || currentKind() != Kind::Video)
            refreshPreview(false);
        else if (liveFrame.isNull())
            refreshPreview(true);
        else
            refreshPreview(false);
        refreshTransport();
    }

    void advanceOrStop()
    {
        if (!playing)
            return;
        const qreal end = clipStartTime(project, selected) + clipLength(project.clips.value(selected));
        if (playhead + 0.05 < end)
            return;
        if (selected + 1 >= project.clips.size()) {
            if (playhead + 0.05 < projectDuration(project))
                return;
            pause();
            return;
        }
        selected += 1;
        playhead = clipStartTime(project, selected);
        playAnchor = playhead;
        playClock.restart();
        startPlaybackForCurrent();
    }

    void splitAtPlayhead()
    {
        qreal local = 0;
        const int index = clipIndexAt(project, playhead, &local);
        if (index < 0)
            return;
        Clip &clip = project.clips[index];
        const qreal cut = clip.inPoint + local * clip.speed;
        if (cut <= clip.inPoint + 0.08 || cut >= clip.outPoint - 0.08)
            return;
        pushUndo();
        Clip right = clip;
        right.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        right.inPoint = cut;
        clip.outPoint = cut;
        project.clips.insert(index + 1, right);
        selected = index + 1;
        rebuildInspector();
        refreshPreview(true);
        refreshTransport();
        saveSession();
        setStatus(QStringLiteral("Клип разрезан"));
    }

    void rotateClip(int delta)
    {
        if (Clip *clip = currentClip()) {
            pushUndo();
            clip->crop.rotate = (clip->crop.rotate + delta) % 360;
            if (clip->crop.rotate < 0)
                clip->crop.rotate += 360;
            refreshPreview(true);
            saveSession();
        }
    }

    void toggleCrop()
    {
        Clip *clip = currentClip();
        if (!clip)
            return;
        if (!cropMode) {
            cropMode = true;
            preview->cropMode = true;
            preview->cropDraft = clip->crop;
            preview->update();
            setStatus(QStringLiteral("Протяните рамку по кадру и нажмите ещё раз"));
            rebuildInspector();
            return;
        }
        pushUndo();
        clip->crop = preview->cropDraft;
        cropMode = false;
        preview->cropMode = false;
        refreshPreview(true);
        rebuildInspector();
        saveSession();
        setStatus(QStringLiteral("Кадр обрезан"));
    }

    void autoEnhance()
    {
        Clip *clip = currentClip();
        if (!clip)
            return;
        pushUndo();
        clip->grade.contrast = 8;
        clip->grade.vibrance = 12;
        clip->grade.shadows = 10;
        clip->grade.highlights = -6;
        clip->grade.sharpen = 10;
        rebuildInspector();
        refreshPreview(true);
        saveSession();
        setStatus(QStringLiteral("Автоулучшение применено"));
    }

    void makeSlideshow()
    {
        if (project.clips.isEmpty())
            return;
        pushUndo();
        for (Clip &clip : project.clips) {
            if (clip.kind == Kind::Image) {
                clip.inPoint = 0;
                clip.outPoint = 3.0;
                clip.sourceDuration = 3.0;
                clip.transition = QStringLiteral("fade");
                clip.transitionDur = 0.4;
            }
        }
        refreshPreview(true);
        refreshTransport();
        timeline->update();
        saveSession();
        setStatus(QStringLiteral("Слайдшоу: по 3 секунды и мягкий переход"));
    }

    void duplicateClip()
    {
        if (selected < 0 || selected >= project.clips.size())
            return;
        pushUndo();
        Clip copy = project.clips.at(selected);
        copy.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        project.clips.insert(selected + 1, copy);
        selected += 1;
        rebuildInspector();
        timeline->update();
        refreshTransport();
        saveSession();
    }

    void removeClip()
    {
        if (selected < 0 || selected >= project.clips.size())
            return;
        pushUndo();
        project.clips.removeAt(selected);
        selected = project.clips.isEmpty() ? -1 : qMin(selected, project.clips.size() - 1);
        playhead = qMin(playhead, projectDuration(project));
        rebuildInspector();
        refreshPreview(true);
        refreshTransport();
        saveSession();
    }

    void selectAudio(int index)
    {
        if (index < 0 || index >= project.audio.size())
            return;
        selectedAudio = index;
        if (timeline) {
            timeline->selectedAudio = index;
            timeline->update();
        }
        rebuildInspector();
    }

    void addAudioBed(const QString &path, const QString &name, qreal duration)
    {
        if (!QFileInfo::exists(path))
            return;
        importPath(path, false);
        if (duration <= 0.05)
            duration = probeFile(path).value(QStringLiteral("duration")).toDouble();
        if (duration <= 0.05)
            duration = 30.0;
        pushUndo();
        AudioBed bed;
        bed.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        bed.path = path;
        bed.name = name.isEmpty() ? QFileInfo(path).fileName() : name;
        bed.start = playhead;
        bed.inPoint = 0;
        bed.outPoint = duration;
        bed.sourceDuration = duration;
        project.audio.append(bed);
        project.musicPath = project.audio.first().path;
        project.musicVolume = project.audio.first().volume;
        selectedAudio = project.audio.size() - 1;
        if (timeline) {
            timeline->selectedAudio = selectedAudio;
            timeline->update();
        }
        rebuildInspector();
        refreshTransport();
        saveSession();
        setStatus(QStringLiteral("Аудиодорожка: ") + bed.name);
    }

    void removeSelectedAudio()
    {
        if (selectedAudio < 0 || selectedAudio >= project.audio.size())
            return;
        pushUndo();
        project.audio.removeAt(selectedAudio);
        selectedAudio = project.audio.isEmpty() ? -1 : qMin(selectedAudio, project.audio.size() - 1);
        project.musicPath = project.audio.isEmpty() ? QString() : project.audio.first().path;
        if (timeline) {
            timeline->selectedAudio = selectedAudio;
            timeline->update();
        }
        stopBedPlayers();
        rebuildInspector();
        refreshTransport();
        saveSession();
        setStatus(QStringLiteral("Звук убран с дорожки"));
    }

    void ensureBedPlayers()
    {
        while (bedPlayers.size() > project.audio.size()) {
            bedPlayers.takeLast()->deleteLater();
            bedOutputs.takeLast()->deleteLater();
        }
        while (bedPlayers.size() < project.audio.size()) {
            auto *output = new QAudioOutput(owner);
            auto *bedPlayer = new QMediaPlayer(owner);
            bedPlayer->setAudioOutput(output);
            bedOutputs.append(output);
            bedPlayers.append(bedPlayer);
        }
    }

    void stopBedPlayers()
    {
        for (QMediaPlayer *bedPlayer : bedPlayers)
            bedPlayer->pause();
    }

    void syncBedPlayback()
    {
        ensureBedPlayers();
        const bool duck = project.duckMusic && std::any_of(project.clips.begin(), project.clips.end(), [](const Clip &clip) {
            return clip.kind == Kind::Video && !clip.muted;
        });
        for (int i = 0; i < project.audio.size(); ++i) {
            const AudioBed &bed = project.audio.at(i);
            QMediaPlayer *bedPlayer = bedPlayers.at(i);
            QAudioOutput *output = bedOutputs.at(i);
            const qreal local = playhead - bed.start;
            const qreal length = audioBedLength(bed);
            const bool active = playing && !bed.muted && local >= -0.02 && local <= length + 0.02;
            output->setVolume(qBound(0.0, bed.volume * (duck ? 0.42 : 1.0), 1.0));
            output->setMuted(!active);
            if (!active) {
                if (bedPlayer->playbackState() != QMediaPlayer::StoppedState)
                    bedPlayer->pause();
                continue;
            }
            if (bedPlayer->source() != QUrl::fromLocalFile(bed.path))
                bedPlayer->setSource(QUrl::fromLocalFile(bed.path));
            const qint64 want = qint64(qMax(0.0, bed.inPoint + qMax(0.0, local)) * 1000.0);
            if (bedPlayer->playbackState() != QMediaPlayer::PlayingState
                || qAbs(bedPlayer->position() - want) > 180) {
                bedPlayer->setPosition(want);
                bedPlayer->play();
            }
        }
    }

    void pickMusic()
    {
        const QString path = QFileDialog::getOpenFileName(owner, QStringLiteral("Звук на дорожку"), QString(),
                                                          QStringLiteral("Аудио (*.mp3 *.wav *.m4a *.aac *.ogg *.flac)"));
        if (path.isEmpty())
            return;
        addAudioBed(path, QFileInfo(path).fileName(), 0);
    }

    QString findFlowPlugin() const
    {
        const QStringList roots{
            QString(APP_SRC_DIR) + QStringLiteral("/PLUGINS/googleFlow"),
            QCoreApplication::applicationDirPath() + QStringLiteral("/PLUGINS/googleFlow"),
            QString(APP_SRC_DIR) + QStringLiteral("/Plugins/googleFlow")
        };
        for (const QString &root : roots) {
            if (QFileInfo::exists(root + QStringLiteral("/gflow_plugin.py")))
                return root;
        }
        return {};
    }

    QJsonObject flowSettings() const
    {
        QSettings cfg(QString(APP_SRC_DIR) + QStringLiteral("/config.ini"), QSettings::IniFormat);
        QJsonObject settings;
        const QStringList groups{QStringLiteral("plugin_googleFlow"), QStringLiteral("plugin_gflow")};
        for (const QString &group : groups) {
            cfg.beginGroup(group);
            for (const QString &key : cfg.childKeys())
                settings.insert(key, cfg.value(key).toString());
            cfg.endGroup();
            if (!settings.isEmpty())
                break;
        }
        return settings;
    }

    QString pythonBin() const
    {
        const QString python3 = QStandardPaths::findExecutable(QStringLiteral("python3"));
        if (!python3.isEmpty())
            return python3;
        return QStandardPaths::findExecutable(QStringLiteral("python"));
    }

    void openGenerator(bool regenerate)
    {
        if (generating) {
            setStatus(QStringLiteral("Генерация уже идёт"));
            return;
        }
        if (regenerate && (selected < 0 || selected >= project.clips.size())) {
            setStatus(QStringLiteral("Для перегенерации выберите клип"));
            return;
        }

        QDialog dialog(owner);
        dialog.setWindowTitle(regenerate ? QStringLiteral("Перегенерация") : QStringLiteral("Генерация"));
        dialog.resize(460, 360);
        auto *layout = new QVBoxLayout(&dialog);
        auto *prompt = new QTextEdit(&dialog);
        prompt->setPlaceholderText(QStringLiteral("Что должно быть в кадре: объект, свет, движение камеры"));
        if (regenerate && currentClip())
            prompt->setPlainText(currentClip()->prompt);
        else if (currentClip())
            prompt->setPlainText(currentClip()->prompt);
        auto *kind = new QComboBox(&dialog);
        kind->addItem(QStringLiteral("Картинка"), QStringLiteral("image"));
        kind->addItem(QStringLiteral("Видео"), QStringLiteral("video"));
        if (regenerate && currentClip() && currentClip()->generatedAs == QLatin1String("video"))
            kind->setCurrentIndex(1);
        else if (regenerate && currentClip() && currentClip()->kind == Kind::Video)
            kind->setCurrentIndex(1);
        auto *aspect = new QComboBox(&dialog);
        aspect->addItems({QStringLiteral("9:16"), QStringLiteral("16:9"), QStringLiteral("1:1")});
        if (project.canvasPreset == QLatin1String("16:9") || project.canvasPreset == QLatin1String("1:1")
            || project.canvasPreset == QLatin1String("9:16"))
            aspect->setCurrentText(project.canvasPreset);
        auto *duration = new QDoubleSpinBox(&dialog);
        duration->setRange(2.0, 8.0);
        duration->setValue(6.0);
        duration->setSuffix(QStringLiteral(" с"));
        auto *allow = new QCheckBox(QStringLiteral("Разрешаю генерацию видео: это тратит кредиты Flow"), &dialog);
        const QJsonObject settings = flowSettings();
        allow->setChecked(settings.value(QStringLiteral("allow_video")).toString() == QLatin1String("true")
                          || settings.value(QStringLiteral("allow_video")).toString() == QLatin1String("1"));
        auto *note = new QLabel(QStringLiteral("Картинка ставится на таймлайн. Видео занимает несколько минут."), &dialog);
        note->setWordWrap(true);
        auto *start = new QPushButton(regenerate ? QStringLiteral("Перегенерировать") : QStringLiteral("Сгенерировать"), &dialog);
        auto *cancel = new QPushButton(QStringLiteral("Отмена"), &dialog);
        prompt->setStyleSheet(fieldCss(palette));
        kind->setStyleSheet(fieldCss(palette));
        aspect->setStyleSheet(fieldCss(palette));
        start->setStyleSheet(buttonCss(palette, true));
        cancel->setStyleSheet(buttonCss(palette));
        start->setFixedHeight(34);
        cancel->setFixedHeight(34);
        layout->addWidget(new QLabel(QStringLiteral("Промпт"), &dialog));
        layout->addWidget(prompt, 1);
        layout->addWidget(kind);
        layout->addWidget(aspect);
        layout->addWidget(duration);
        layout->addWidget(allow);
        layout->addWidget(note);
        auto *buttons = new QHBoxLayout();
        buttons->addStretch(1);
        buttons->addWidget(cancel);
        buttons->addWidget(start);
        layout->addLayout(buttons);
        QObject::connect(cancel, &QPushButton::clicked, &dialog, &QDialog::reject);
        QObject::connect(start, &QPushButton::clicked, &dialog, &QDialog::accept);
        if (dialog.exec() != QDialog::Accepted)
            return;

        const QString text = prompt->toPlainText().trimmed();
        if (text.isEmpty()) {
            setStatus(QStringLiteral("Нужен промпт"));
            return;
        }
        const QString kindValue = kind->currentData().toString();
        if (kindValue == QLatin1String("video") && !allow->isChecked()) {
            setStatus(QStringLiteral("Для видео отметьте разрешение на генерацию"));
            return;
        }
        startGeneration(text, kindValue, aspect->currentText(), duration->value(), regenerate);
    }

    void startGeneration(const QString &prompt, const QString &kind, const QString &aspect, qreal duration, bool regenerate)
    {
        const QString pluginDir = findFlowPlugin();
        const QString python = pythonBin();
        if (pluginDir.isEmpty() || python.isEmpty()) {
            setStatus(pluginDir.isEmpty() ? QStringLiteral("Плагин Google Flow не найден")
                                          : QStringLiteral("Не найден python3"));
            return;
        }
        if (genProcess) {
            genProcess->deleteLater();
            genProcess = nullptr;
        }
        pendingPrompt = prompt;
        pendingKind = kind;
        pendingRegen = regenerate;
        pendingClip = regenerate ? selected : -1;
        generating = true;
        refreshTransport();
        setStatus(kind == QLatin1String("video") ? QStringLiteral("Генерирую видео…")
                                                 : QStringLiteral("Генерирую картинку…"));

        QJsonObject settings = flowSettings();
        if (kind == QLatin1String("video"))
            settings.insert(QStringLiteral("allow_video"), QStringLiteral("true"));
        const QString dataDir = QCoreApplication::applicationDirPath() + QStringLiteral("/PluginData/googleFlow");
        QDir().mkpath(dataDir);
        QJsonObject args{
            {QStringLiteral("prompt"), prompt},
            {QStringLiteral("aspect"), aspect}
        };
        if (kind == QLatin1String("video")) {
            args.insert(QStringLiteral("duration"), duration);
            args.insert(QStringLiteral("resolution"), QStringLiteral("720p"));
            args.insert(QStringLiteral("filename"),
                        QStringLiteral("studio_%1.mp4").arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"))));
        }
        QJsonObject context{
            {QStringLiteral("chatId"), QStringLiteral("studio")},
            {QStringLiteral("dataDir"), dataDir},
            {QStringLiteral("settings"), settings}
        };
        QJsonObject payload{
            {QStringLiteral("function"), kind == QLatin1String("video") ? QStringLiteral("generateVideo")
                                                                        : QStringLiteral("generateImage")},
            {QStringLiteral("args"), args},
            {QStringLiteral("context"), context}
        };
        const QByteArray input = QJsonDocument(payload).toJson(QJsonDocument::Compact) + '\n';

        genTimedOut = false;
        genProcess = new QProcess(owner);
        genTimer = new QTimer(genProcess);
        genTimer->setSingleShot(true);
        QObject::connect(genProcess, &QProcess::started, owner, [this, input]() {
            genProcess->write(input);
            genProcess->closeWriteChannel();
        });
        QObject::connect(genProcess, &QProcess::errorOccurred, owner, [this](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart)
                finishGeneration(QStringLiteral("Не удалось запустить плагин генерации"));
        });
        QObject::connect(genProcess, &QProcess::finished, owner, [this](int, QProcess::ExitStatus) {
            if (!genProcess)
                return;
            if (genTimedOut) {
                finishGeneration(QStringLiteral("Генерация не уложилась во время"));
                return;
            }
            const QString out = QString::fromUtf8(genProcess->readAllStandardOutput()).trimmed();
            const QString err = QString::fromUtf8(genProcess->readAllStandardError()).trimmed();
            const QJsonObject res = QJsonDocument::fromJson(out.toUtf8()).object();
            if (res.isEmpty())
                finishGeneration(err.isEmpty() ? QStringLiteral("Плагин вернул пустой ответ") : err.right(280));
            else if (!res.value(QStringLiteral("ok")).toBool())
                finishGeneration(res.value(QStringLiteral("message")).toString());
            else
                finishGeneration(QString(), res.value(QStringLiteral("message")).toString());
        });
        QObject::connect(genTimer, &QTimer::timeout, owner, [this]() {
            genTimedOut = true;
            if (genProcess)
                genProcess->kill();
        });
        genProcess->setWorkingDirectory(pluginDir);
        genTimer->start(kind == QLatin1String("video") ? 3600000 : 420000);
        genProcess->start(python, {pluginDir + QStringLiteral("/gflow_plugin.py")});
    }

    void finishGeneration(const QString &error, const QString &message = QString())
    {
        if (!generating)
            return;
        generating = false;
        if (genTimer)
            genTimer->stop();
        refreshTransport();
        if (genProcess) {
            genProcess->deleteLater();
            genProcess = nullptr;
            genTimer = nullptr;
        }
        if (!error.isEmpty()) {
            setStatus(error.left(240));
            return;
        }
        const QRegularExpression pathRe(QStringLiteral(R"((/[^\n;]+?\.(?:png|jpe?g|webp|gif|mp4|mov|webm)))"),
                                        QRegularExpression::CaseInsensitiveOption);
        const QRegularExpressionMatch match = pathRe.match(message);
        const QString path = match.hasMatch() ? match.captured(1).trimmed() : QString();
        if (path.isEmpty() || !QFileInfo::exists(path)) {
            setStatus(message.isEmpty() ? QStringLiteral("Генерация не вернула файл") : message.left(240));
            return;
        }
        importPath(path, false);
        if (pendingRegen && pendingClip >= 0 && pendingClip < project.clips.size()) {
            pushUndo();
            Clip &clip = project.clips[pendingClip];
            const QJsonObject info = probeFile(path);
            clip.path = path;
            clip.name = QFileInfo(path).fileName();
            clip.kind = kindFromPath(path);
            clip.prompt = pendingPrompt;
            clip.generatedAs = pendingKind;
            clip.nativeSize = QSize(info.value(QStringLiteral("width")).toInt(), info.value(QStringLiteral("height")).toInt());
            const qreal keep = clipLength(clip);
            clip.sourceDuration = clip.kind == Kind::Image ? qMax(keep, 3.0)
                                                           : qMax(0.2, info.value(QStringLiteral("duration")).toDouble());
            clip.inPoint = 0;
            clip.outPoint = clip.kind == Kind::Image ? qMax(0.4, keep) : clip.sourceDuration;
            selected = pendingClip;
            selectedAudio = -1;
            if (timeline) {
                for (const Asset &asset : library) {
                    if (asset.path == path)
                        timeline->thumbs.insert(path, asset.thumb);
                }
                timeline->selected = selected;
                timeline->selectedAudio = -1;
                timeline->update();
            }
            rebuildInspector();
            refreshPreview(true);
            refreshTransport();
            saveSession();
            setStatus(QStringLiteral("Клип перегенерирован: ") + clip.name);
            return;
        }
        for (int i = 0; i < library.size(); ++i) {
            if (library.at(i).path == path) {
                addAssetToTimeline(i);
                if (Clip *clip = currentClip()) {
                    clip->prompt = pendingPrompt;
                    clip->generatedAs = pendingKind;
                    saveSession();
                }
                break;
            }
        }
        setStatus(QStringLiteral("Сгенерировано: ") + QFileInfo(path).fileName());
    }

    QString exportStillPath()
    {
        const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"));
        return mediaRoot() + QStringLiteral("/export/") + project.name + QLatin1Char('_') + stamp + QStringLiteral(".png");
    }

    void exportStill()
    {
        pause();
        refreshPreview(true);
        if (preview->frame.isNull()) {
            setStatus(QStringLiteral("Нечего сохранять"));
            return;
        }
        qreal local = 0;
        const int index = clipIndexAt(project, playhead, &local);
        if (index < 0)
            return;
        const Clip &clip = project.clips.at(index);
        const QImage source = sourceFrame(clip, local, true);
        const QImage full = composeClip(clip, source, true, QSize(project.canvasW, project.canvasH));
        const QString path = QFileDialog::getSaveFileName(owner, QStringLiteral("Сохранить кадр"), exportStillPath(),
                                                          QStringLiteral("PNG (*.png);;JPEG (*.jpg)"));
        if (path.isEmpty())
            return;
        if (!full.save(path, nullptr, path.endsWith(QLatin1String(".png"), Qt::CaseInsensitive) ? 100 : 92)) {
            setStatus(QStringLiteral("Не удалось сохранить кадр"));
            return;
        }
        setStatus(QStringLiteral("Кадр сохранён: ") + path);
    }

    QString fontFile() const
    {
        const QStringList fonts{
            QStringLiteral("/System/Library/Fonts/Supplemental/Arial.ttf"),
            QStringLiteral("/Library/Fonts/Arial.ttf"),
            QStringLiteral("/System/Library/Fonts/Supplemental/Arial Unicode.ttf"),
            QStringLiteral("C:/Windows/Fonts/arial.ttf")
        };
        for (const QString &font : fonts) {
            if (QFileInfo::exists(font))
                return font;
        }
        return {};
    }

    QString escapeFilterPath(const QString &path) const
    {
        QString out = path;
        out.replace(QLatin1Char('\\'), QLatin1Char('/'));
        out.replace(QLatin1Char(':'), QStringLiteral("\\:"));
        out.replace(QLatin1Char('\''), QStringLiteral("\\'"));
        return out;
    }

    QString gradeFilter(const Grade &g) const
    {
        const qreal brightness = qBound(-0.4, g.exposure * 0.08 + g.shadows / 400.0, 0.4);
        const qreal contrast = qBound(0.4, 1.0 + g.contrast / 100.0, 1.8);
        const qreal saturation = qBound(0.0, 1.0 + g.saturation / 100.0 + g.vibrance / 180.0, 2.2);
        QString filter = QStringLiteral("eq=brightness=%1:contrast=%2:saturation=%3")
                             .arg(brightness, 0, 'f', 3)
                             .arg(contrast, 0, 'f', 3)
                             .arg(saturation, 0, 'f', 3);
        if (std::abs(g.warmth) > 0.4 || std::abs(g.tint) > 0.4) {
            filter += QStringLiteral(",colorbalance=rs=%1:bs=%2:gm=%3")
                          .arg(g.warmth / 120.0, 0, 'f', 3)
                          .arg(-g.warmth / 120.0, 0, 'f', 3)
                          .arg(g.tint / 140.0, 0, 'f', 3);
        }
        if (g.vignette > 1)
            filter += QStringLiteral(",vignette=PI/%1").arg(qMax(3.0, 8.0 - g.vignette / 16.0), 0, 'f', 2);
        if (g.blur > 1)
            filter += QStringLiteral(",boxblur=%1:1").arg(qBound(1, int(g.blur / 8.0), 6));
        if (g.sharpen > 1)
            filter += QStringLiteral(",unsharp=5:5:%1").arg(qBound(0.2, g.sharpen / 40.0, 1.6), 0, 'f', 2);
        return filter;
    }

    void exportProject()
    {
        pause();
        if (project.clips.isEmpty()) {
            setStatus(QStringLiteral("Сначала добавьте фото или видео"));
            return;
        }
        const bool onlyStill = project.clips.size() == 1 && project.clips.first().kind == Kind::Image
                               && project.audio.isEmpty();
        if (onlyStill) {
            exportStill();
            return;
        }
        if (ffmpegBin().isEmpty()) {
            setStatus(QStringLiteral("Для ролика нужен ffmpeg"));
            return;
        }

        const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"));
        const QString suggested = mediaRoot() + QStringLiteral("/export/") + project.name + QLatin1Char('_') + stamp + QStringLiteral(".mp4");
        const QString outPath = QFileDialog::getSaveFileName(owner, QStringLiteral("Экспорт ролика"), suggested,
                                                             QStringLiteral("MP4 (*.mp4)"));
        if (outPath.isEmpty())
            return;

        setStatus(QStringLiteral("Собираю ролик…"));
        QApplication::setOverrideCursor(Qt::WaitCursor);
        QApplication::processEvents();

        const QString work = mediaRoot() + QStringLiteral("/cache/") + stamp;
        QDir().mkpath(work);
        QStringList parts;
        bool ok = true;
        QString error;
        for (int i = 0; i < project.clips.size() && ok; ++i) {
            const Clip &clip = project.clips.at(i);
            const QString part = work + QStringLiteral("/clip_%1.mp4").arg(i, 2, 10, QLatin1Char('0'));
            ok = renderClipFile(clip, part, &error);
        if (ok)
            ok = ensureAudio(part, &error);
        if (ok)
            parts << part;
        }
        if (ok)
            ok = concatParts(parts, outPath, &error);
        QApplication::restoreOverrideCursor();
        if (!ok) {
            setStatus(QStringLiteral("Экспорт не удался: ") + error);
            return;
        }
        setStatus(QStringLiteral("Ролик готов: ") + outPath);
    }

    bool renderClipFile(const Clip &clip, const QString &outPath, QString *error)
    {
        const qreal duration = clipLength(clip);
        QStringList args{QStringLiteral("-y"), QStringLiteral("-hide_banner"), QStringLiteral("-loglevel"), QStringLiteral("error")};
        if (clip.kind == Kind::Image) {
            args << QStringLiteral("-loop") << QStringLiteral("1") << QStringLiteral("-t") << QString::number(duration, 'f', 3)
                 << QStringLiteral("-i") << clip.path;
        } else {
            args << QStringLiteral("-ss") << QString::number(clip.inPoint, 'f', 3)
                 << QStringLiteral("-t") << QString::number((clip.outPoint - clip.inPoint), 'f', 3)
                 << QStringLiteral("-i") << clip.path;
        }

        QStringList filters;
        if (clip.crop.flipH)
            filters << QStringLiteral("hflip");
        if (clip.crop.flipV)
            filters << QStringLiteral("vflip");
        if (clip.crop.rotate == 90)
            filters << QStringLiteral("transpose=1");
        else if (clip.crop.rotate == 270)
            filters << QStringLiteral("transpose=2");
        else if (clip.crop.rotate == 180)
            filters << QStringLiteral("transpose=1,transpose=1");
        if (clip.crop.w < 0.999 || clip.crop.h < 0.999 || clip.crop.x > 0.001 || clip.crop.y > 0.001) {
            filters << QStringLiteral("crop=iw*%1:ih*%2:iw*%3:ih*%4")
                           .arg(clip.crop.w, 0, 'f', 4)
                           .arg(clip.crop.h, 0, 'f', 4)
                           .arg(clip.crop.x, 0, 'f', 4)
                           .arg(clip.crop.y, 0, 'f', 4);
        }
        filters << gradeFilter(clip.grade);
        if (clip.speed != 1.0 && clip.kind == Kind::Video)
            filters << QStringLiteral("setpts=%1*PTS").arg(1.0 / clip.speed, 0, 'f', 4);
        const QString scale = clip.fit == QLatin1String("contain")
                                  ? QStringLiteral("scale=%1:%2:force_original_aspect_ratio=decrease,pad=%1:%2:(ow-iw)/2:(oh-ih)/2:black")
                                        .arg(project.canvasW).arg(project.canvasH)
                                  : QStringLiteral("scale=%1:%2:force_original_aspect_ratio=increase,crop=%1:%2")
                                        .arg(project.canvasW).arg(project.canvasH);
        filters << scale;
        filters << QStringLiteral("fps=%1").arg(project.fps);
        QString overlayPath;
        if (!clip.texts.isEmpty()) {
            QImage overlay(project.canvasW, project.canvasH, QImage::Format_ARGB32);
            overlay.fill(Qt::transparent);
            paintTexts(overlay, clip.texts);
            overlayPath = outPath + QStringLiteral(".text.png");
            overlay.save(overlayPath, "PNG");
            args << QStringLiteral("-i") << overlayPath;
            const QString graph = QStringLiteral("[0:v]%1[base];[base][1:v]overlay=0:0,format=yuv420p[v]")
                                      .arg(filters.join(QLatin1Char(',')));
            args << QStringLiteral("-filter_complex") << graph << QStringLiteral("-map") << QStringLiteral("[v]");
        } else {
            filters << QStringLiteral("format=yuv420p");
            args << QStringLiteral("-vf") << filters.join(QLatin1Char(','));
        }
        if (clip.kind == Kind::Video && !clip.muted) {
            if (!overlayPath.isEmpty())
                args << QStringLiteral("-map") << QStringLiteral("0:a?");
            args << QStringLiteral("-af") << QStringLiteral("atempo=%1,volume=%2")
                                               .arg(qBound(0.5, clip.speed, 2.0), 0, 'f', 3)
                                               .arg(clip.volume, 0, 'f', 3);
        } else {
            args << QStringLiteral("-an");
        }
        args << QStringLiteral("-c:v") << QStringLiteral("libx264") << QStringLiteral("-preset") << QStringLiteral("veryfast")
             << QStringLiteral("-crf") << QStringLiteral("19") << QStringLiteral("-pix_fmt") << QStringLiteral("yuv420p")
             << QStringLiteral("-t") << QString::number(duration, 'f', 3)
             << outPath;

        QProcess process;
        process.start(ffmpegBin(), args);
        if (!process.waitForFinished(180000) || process.exitCode() != 0 || !QFileInfo::exists(outPath)) {
            if (error)
                *error = QString::fromUtf8(process.readAllStandardError()).right(240);
            if (error && error->isEmpty())
                *error = QStringLiteral("не собрался клип ") + clip.name;
            return false;
        }
        return true;
    }

    bool ensureAudio(const QString &path, QString *error)
    {
        const QString probe = ffprobeBin();
        if (!probe.isEmpty()) {
            const QString json = runCapture(probe, {
                QStringLiteral("-v"), QStringLiteral("error"),
                QStringLiteral("-select_streams"), QStringLiteral("a"),
                QStringLiteral("-show_entries"), QStringLiteral("stream=codec_type"),
                QStringLiteral("-of"), QStringLiteral("csv=p=0"),
                path
            }, 8000);
            if (json.contains(QLatin1String("audio")))
                return true;
        }
        const QString tmp = path + QStringLiteral(".a.mp4");
        QProcess process;
        process.start(ffmpegBin(), {
            QStringLiteral("-y"), QStringLiteral("-hide_banner"), QStringLiteral("-loglevel"), QStringLiteral("error"),
            QStringLiteral("-i"), path,
            QStringLiteral("-f"), QStringLiteral("lavfi"),
            QStringLiteral("-i"), QStringLiteral("anullsrc=channel_layout=stereo:sample_rate=48000"),
            QStringLiteral("-c:v"), QStringLiteral("copy"),
            QStringLiteral("-c:a"), QStringLiteral("aac"),
            QStringLiteral("-shortest"),
            tmp
        });
        if (!process.waitForFinished(60000) || process.exitCode() != 0 || !QFileInfo::exists(tmp)) {
            if (error)
                *error = QStringLiteral("не удалось добавить тишину к клипу");
            return false;
        }
        QFile::remove(path);
        return QFile::rename(tmp, path);
    }

    bool concatParts(const QStringList &parts, const QString &outPath, QString *error)
    {
        const QString joined = QFileInfo(parts.first()).absolutePath() + QStringLiteral("/joined.mp4");
        if (parts.size() == 1) {
            QFile::remove(joined);
            if (!QFile::copy(parts.first(), joined)) {
                if (error) *error = QStringLiteral("не удалось собрать клип");
                return false;
            }
        } else {
            const QString listPath = QFileInfo(parts.first()).absolutePath() + QStringLiteral("/list.txt");
            QFile list(listPath);
            if (!list.open(QIODevice::WriteOnly | QIODevice::Text)) {
                if (error) *error = QStringLiteral("не удалось записать список клипов");
                return false;
            }
            for (const QString &part : parts)
                list.write(QStringLiteral("file '%1'\n").arg(part).toUtf8());
            list.close();

            QStringList args{QStringLiteral("-y"), QStringLiteral("-hide_banner"), QStringLiteral("-loglevel"), QStringLiteral("error"),
                             QStringLiteral("-f"), QStringLiteral("concat"), QStringLiteral("-safe"), QStringLiteral("0"),
                             QStringLiteral("-i"), listPath,
                             QStringLiteral("-c:v"), QStringLiteral("libx264"), QStringLiteral("-preset"), QStringLiteral("veryfast"),
                             QStringLiteral("-crf"), QStringLiteral("19"), QStringLiteral("-c:a"), QStringLiteral("aac"),
                             QStringLiteral("-movflags"), QStringLiteral("+faststart"),
                             joined};
            QProcess process;
            process.start(ffmpegBin(), args);
            if (!process.waitForFinished(300000) || process.exitCode() != 0 || !QFileInfo::exists(joined)) {
                QStringList retry{QStringLiteral("-y"), QStringLiteral("-hide_banner"), QStringLiteral("-loglevel"), QStringLiteral("error"),
                                  QStringLiteral("-f"), QStringLiteral("concat"), QStringLiteral("-safe"), QStringLiteral("0"),
                                  QStringLiteral("-i"), listPath,
                                  QStringLiteral("-c"), QStringLiteral("copy"),
                                  QStringLiteral("-movflags"), QStringLiteral("+faststart"),
                                  joined};
                QProcess second;
                second.start(ffmpegBin(), retry);
                if (!second.waitForFinished(300000) || second.exitCode() != 0 || !QFileInfo::exists(joined)) {
                    if (error)
                        *error = QString::fromUtf8(second.readAllStandardError() + process.readAllStandardError()).right(240);
                    return false;
                }
            }
        }
        if (!ensureAudio(joined, error))
            return false;
        return mixAudioBeds(joined, outPath, error);
    }

    bool mixAudioBeds(const QString &videoPath, const QString &outPath, QString *error)
    {
        QVector<AudioBed> beds;
        for (const AudioBed &bed : project.audio) {
            if (!bed.muted && QFileInfo::exists(bed.path) && audioBedLength(bed) > 0.05)
                beds.append(bed);
        }
        const qreal duration = qMax(0.2, projectDuration(project));
        if (beds.isEmpty()) {
            QFile::remove(outPath);
            if (qAbs(duration - clipOnlyDuration()) < 0.05)
                return QFile::copy(videoPath, outPath);
        }

        QStringList args{QStringLiteral("-y"), QStringLiteral("-hide_banner"), QStringLiteral("-loglevel"), QStringLiteral("error"),
                         QStringLiteral("-i"), videoPath};
        for (const AudioBed &bed : beds)
            args << QStringLiteral("-i") << bed.path;

        const qreal videoDur = clipOnlyDuration();
        const qreal pad = qMax(0.0, duration - videoDur);
        QStringList filters;
        QString videoLabel = QStringLiteral("[0:v]");
        if (pad > 0.04) {
            filters << QStringLiteral("[0:v]tpad=stop_mode=clone:stop_duration=%1[vpad]").arg(pad, 0, 'f', 3);
            videoLabel = QStringLiteral("[vpad]");
        }
        filters << QStringLiteral("[0:a]apad,atrim=0:%1,asetpts=PTS-STARTPTS[base]").arg(duration, 0, 'f', 3);

        QStringList mixInputs{QStringLiteral("[base]")};
        const bool duck = project.duckMusic && std::any_of(project.clips.begin(), project.clips.end(), [](const Clip &clip) {
            return clip.kind == Kind::Video && !clip.muted;
        });
        for (int i = 0; i < beds.size(); ++i) {
            const AudioBed &bed = beds.at(i);
            const qreal length = audioBedLength(bed);
            const qreal fadeIn = qBound(0.0, bed.fadeIn, length * 0.45);
            const qreal fadeOut = qBound(0.0, bed.fadeOut, length * 0.45);
            const qreal volume = bed.volume * (duck ? 0.42 : 1.0);
            const int delayMs = qMax(0, int(bed.start * 1000.0 + 0.5));
            QString chain = QStringLiteral("[%1:a]aformat=sample_fmts=fltp:channel_layouts=stereo,atrim=start=%2:end=%3,asetpts=PTS-STARTPTS,volume=%4")
                                .arg(i + 1)
                                .arg(bed.inPoint, 0, 'f', 3)
                                .arg(bed.inPoint + length, 0, 'f', 3)
                                .arg(volume, 0, 'f', 3);
            if (fadeIn > 0.02)
                chain += QStringLiteral(",afade=t=in:st=0:d=%1").arg(fadeIn, 0, 'f', 3);
            if (fadeOut > 0.02)
                chain += QStringLiteral(",afade=t=out:st=%1:d=%2")
                             .arg(qMax(0.0, length - fadeOut), 0, 'f', 3)
                             .arg(fadeOut, 0, 'f', 3);
            if (delayMs > 0)
                chain += QStringLiteral(",adelay=%1|%1").arg(delayMs);
            chain += QStringLiteral("[bed%1]").arg(i);
            filters << chain;
            mixInputs << QStringLiteral("[bed%1]").arg(i);
        }
        filters << QStringLiteral("%1amix=inputs=%2:duration=first:dropout_transition=0:normalize=0[aout]")
                       .arg(mixInputs.join(QString()))
                       .arg(mixInputs.size());

        args << QStringLiteral("-filter_complex") << filters.join(QLatin1Char(';'))
             << QStringLiteral("-map") << videoLabel
             << QStringLiteral("-map") << QStringLiteral("[aout]")
             << QStringLiteral("-c:v") << QStringLiteral("libx264") << QStringLiteral("-preset") << QStringLiteral("veryfast")
             << QStringLiteral("-crf") << QStringLiteral("19") << QStringLiteral("-pix_fmt") << QStringLiteral("yuv420p")
             << QStringLiteral("-c:a") << QStringLiteral("aac")
             << QStringLiteral("-t") << QString::number(duration, 'f', 3)
             << QStringLiteral("-movflags") << QStringLiteral("+faststart")
             << outPath;

        if (beds.isEmpty() && pad <= 0.04) {
            QFile::remove(outPath);
            return QFile::copy(videoPath, outPath);
        }

        QProcess process;
        process.start(ffmpegBin(), args);
        if (!process.waitForFinished(300000) || process.exitCode() != 0 || !QFileInfo::exists(outPath)) {
            if (error)
                *error = QString::fromUtf8(process.readAllStandardError()).right(240);
            if (error && error->isEmpty())
                *error = QStringLiteral("не удалось свести аудиодорожки");
            return false;
        }
        return true;
    }

    qreal clipOnlyDuration() const
    {
        qreal total = 0;
        for (int i = 0; i < project.clips.size(); ++i) {
            total += clipLength(project.clips.at(i));
            total -= transitionOverlap(project.clips.at(i), i);
        }
        return qMax(0.0, total);
    }

    void handleDrop(const QMimeData *mime)
    {
        if (!mime || !mime->hasUrls())
            return;
        for (const QUrl &url : mime->urls()) {
            if (url.isLocalFile())
                importPath(url.toLocalFile(), true);
        }
    }

    void handleKey(QKeyEvent *event)
    {
        if (event->key() == Qt::Key_Space) {
            togglePlay();
            event->accept();
        } else if (event->key() == Qt::Key_S) {
            splitAtPlayhead();
        } else if (event->key() == Qt::Key_Delete || event->key() == Qt::Key_Backspace) {
            if (selectedAudio >= 0)
                removeSelectedAudio();
            else
                removeClip();
        } else if (event->matches(QKeySequence::Undo) || (event->key() == Qt::Key_Z && event->modifiers() & Qt::ControlModifier)) {
            undo();
        } else if (event->key() == Qt::Key_Left) {
            nudge(-1.0 / qMax(1, project.fps));
        } else if (event->key() == Qt::Key_Right) {
            nudge(1.0 / qMax(1, project.fps));
        }
    }

    QElapsedTimer playClock;
    qreal playAnchor = 0;
};

MediaStudio::MediaStudio(const WorkflowPalette &palette, QWidget *parent)
    : QWidget(parent)
    , d(new Impl(this, palette))
{
}

MediaStudio::~MediaStudio()
{
    delete d;
}

void MediaStudio::applyTheme(const WorkflowPalette &palette)
{
    if (!d)
        return;
    d->palette = palette;
    d->restyle();
}

void MediaStudio::activate()
{
    setFocus(Qt::OtherFocusReason);
    if (d)
        d->refreshPreview(true);
}

int MediaStudio::openFromChat(const QStringList &paths, const QString &sourceLabel)
{
    return d ? d->openFromChat(paths, sourceLabel) : 0;
}

QStringList MediaStudio::mediaPathsInText(const QString &text)
{
    QStringList paths;
    const QRegularExpression re(
        QStringLiteral(R"((?:file://)?((?:[A-Za-z]:)?[\\/][^\s\"'<>]+?\.(?:png|jpe?g|webp|gif|bmp|tiff?|mp4|mov|webm|mkv|m4v|avi|mp3|wav|m4a|aac|ogg|flac)))"),
        QRegularExpression::CaseInsensitiveOption);
    auto it = re.globalMatch(text);
    while (it.hasNext()) {
        const QString path = it.next().captured(1);
        if (QFileInfo::exists(path) && !paths.contains(path))
            paths.append(path);
    }
    return paths;
}

void MediaStudio::keyPressEvent(QKeyEvent *event)
{
    if (d)
        d->handleKey(event);
    QWidget::keyPressEvent(event);
}

void MediaStudio::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData() && event->mimeData()->hasUrls())
        event->acceptProposedAction();
}

void MediaStudio::dropEvent(QDropEvent *event)
{
    if (d)
        d->handleDrop(event->mimeData());
    event->acceptProposedAction();
}
