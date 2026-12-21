#pragma once

#include "core/chess/position.h"
#include "core/notation/pgn.h"
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QString>
#include <QStringList>
#include <QXmlStreamReader>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>
#include <zip.h>

namespace zelyrachess::learning {

// 1.5.1.0, 1.5.1.8 & 1.5.1.9: Multi-format chess book & study material importer,
// bibliographic metadata with explicit license/checksum tracking, duplicate detection,
// batch directory import, and non-destructive local library storage.

enum class LicenseStatus {
    VerifiedFreeRedistributable,
    PublicDomainVerified,
    PersonalLocalCopyOnly,
    UnclearNotRedistributable,
    OnlineOnlyNotRedistributable
};

inline QString licenseStatusToString(LicenseStatus s) {
    switch (s) {
        case LicenseStatus::VerifiedFreeRedistributable: return QStringLiteral("verified_free_redistributable");
        case LicenseStatus::PublicDomainVerified: return QStringLiteral("public_domain_verified");
        case LicenseStatus::PersonalLocalCopyOnly: return QStringLiteral("personal_local_copy_only");
        case LicenseStatus::UnclearNotRedistributable: return QStringLiteral("unclear_not_redistributable");
        case LicenseStatus::OnlineOnlyNotRedistributable: return QStringLiteral("online_only_not_redistributable");
    }
    return QStringLiteral("unclear_not_redistributable");
}

inline LicenseStatus licenseStatusFromString(const QString& s) {
    if (s == QStringLiteral("verified_free_redistributable")) return LicenseStatus::VerifiedFreeRedistributable;
    if (s == QStringLiteral("public_domain_verified")) return LicenseStatus::PublicDomainVerified;
    if (s == QStringLiteral("personal_local_copy_only")) return LicenseStatus::PersonalLocalCopyOnly;
    if (s == QStringLiteral("online_only_not_redistributable")) return LicenseStatus::OnlineOnlyNotRedistributable;
    return LicenseStatus::UnclearNotRedistributable;
}

struct BookMetadata {
    QString id;
    QString title;
    QString author;
    QString translator;
    QString language;
    QString publicationYear;
    QString edition;
    QString source;
    QString licenseName;
    LicenseStatus licenseStatus = LicenseStatus::PersonalLocalCopyOnly;
    bool isPublicCatalog = false;
    QString importedUtc;
    QString sha256Hex;
    QString originalFormat;
    QString originalFileName;
    QString managedCopyPath;
    QString version = QStringLiteral("1.0.0");

    // 1.5.1.8: Unclear or online-only works are NEVER marked as freely redistributable.
    [[nodiscard]] bool isFreelyRedistributable() const {
        if (licenseStatus != LicenseStatus::VerifiedFreeRedistributable
            && licenseStatus != LicenseStatus::PublicDomainVerified) {
            return false;
        }
        return !source.trimmed().isEmpty() && !licenseName.trimmed().isEmpty();
    }

    [[nodiscard]] QJsonObject toJson() const {
        return QJsonObject{
            {QStringLiteral("id"), id},
            {QStringLiteral("title"), title},
            {QStringLiteral("author"), author},
            {QStringLiteral("translator"), translator},
            {QStringLiteral("language"), language},
            {QStringLiteral("publicationYear"), publicationYear},
            {QStringLiteral("edition"), edition},
            {QStringLiteral("source"), source},
            {QStringLiteral("licenseName"), licenseName},
            {QStringLiteral("licenseStatus"), licenseStatusToString(licenseStatus)},
            {QStringLiteral("isPublicCatalog"), isPublicCatalog},
            {QStringLiteral("importedUtc"), importedUtc},
            {QStringLiteral("sha256Hex"), sha256Hex},
            {QStringLiteral("originalFormat"), originalFormat},
            {QStringLiteral("originalFileName"), originalFileName},
            {QStringLiteral("managedCopyPath"), managedCopyPath},
            {QStringLiteral("version"), version},
        };
    }

    static BookMetadata fromJson(const QJsonObject& obj) {
        BookMetadata m;
        m.id = obj.value(QStringLiteral("id")).toString();
        m.title = obj.value(QStringLiteral("title")).toString();
        m.author = obj.value(QStringLiteral("author")).toString();
        m.translator = obj.value(QStringLiteral("translator")).toString();
        m.language = obj.value(QStringLiteral("language")).toString();
        m.publicationYear = obj.value(QStringLiteral("publicationYear")).toString();
        m.edition = obj.value(QStringLiteral("edition")).toString();
        m.source = obj.value(QStringLiteral("source")).toString();
        m.licenseName = obj.value(QStringLiteral("licenseName")).toString();
        m.licenseStatus = licenseStatusFromString(obj.value(QStringLiteral("licenseStatus")).toString());
        m.isPublicCatalog = obj.value(QStringLiteral("isPublicCatalog")).toBool(false);
        m.importedUtc = obj.value(QStringLiteral("importedUtc")).toString();
        m.sha256Hex = obj.value(QStringLiteral("sha256Hex")).toString();
        m.originalFormat = obj.value(QStringLiteral("originalFormat")).toString();
        m.originalFileName = obj.value(QStringLiteral("originalFileName")).toString();
        m.managedCopyPath = obj.value(QStringLiteral("managedCopyPath")).toString();
        m.version = obj.value(QStringLiteral("version")).toString(QStringLiteral("1.0.0"));
        return m;
    }
};

struct BookChapter {
    QString id;
    QString title;
    QString contentText;
    QStringList extractedFens; // Strictly validated against chess::Position
    QStringList extractedPgns; // Strictly validated against notation::parsePgn
    QStringList imageRefs;

    [[nodiscard]] QJsonObject toJson() const {
        auto toArr = [](const QStringList& l) {
            QJsonArray a;
            for (const auto& s : l) a.append(s);
            return a;
        };
        return QJsonObject{
            {QStringLiteral("id"), id},
            {QStringLiteral("title"), title},
            {QStringLiteral("contentText"), contentText},
            {QStringLiteral("extractedFens"), toArr(extractedFens)},
            {QStringLiteral("extractedPgns"), toArr(extractedPgns)},
            {QStringLiteral("imageRefs"), toArr(imageRefs)},
        };
    }

    static BookChapter fromJson(const QJsonObject& obj) {
        BookChapter c;
        c.id = obj.value(QStringLiteral("id")).toString();
        c.title = obj.value(QStringLiteral("title")).toString();
        c.contentText = obj.value(QStringLiteral("contentText")).toString();
        for (const auto& s : obj.value(QStringLiteral("extractedFens")).toArray())
            if (s.isString()) c.extractedFens.push_back(s.toString());
        for (const auto& s : obj.value(QStringLiteral("extractedPgns")).toArray())
            if (s.isString()) c.extractedPgns.push_back(s.toString());
        for (const auto& s : obj.value(QStringLiteral("imageRefs")).toArray())
            if (s.isString()) c.imageRefs.push_back(s.toString());
        return c;
    }
};

struct BookDocument {
    static constexpr int kSchemaVersion = 1;

    BookMetadata metadata;
    std::vector<BookChapter> chapters;
    QStringList tableOfContents;
    QStringList warnings;

    [[nodiscard]] QJsonObject toJson() const {
        QJsonArray chArr;
        for (const auto& ch : chapters) chArr.append(ch.toJson());
        QJsonArray tocArr;
        for (const auto& t : tableOfContents) tocArr.append(t);
        QJsonArray warnArr;
        for (const auto& w : warnings) warnArr.append(w);
        return QJsonObject{
            {QStringLiteral("schemaVersion"), kSchemaVersion},
            {QStringLiteral("metadata"), metadata.toJson()},
            {QStringLiteral("chapters"), chArr},
            {QStringLiteral("tableOfContents"), tocArr},
            {QStringLiteral("warnings"), warnArr},
        };
    }

    static bool fromJson(const QJsonObject& obj, BookDocument& out) {
        if (obj.value(QStringLiteral("schemaVersion")).toInt(-1) != kSchemaVersion) return false;
        BookDocument doc;
        doc.metadata = BookMetadata::fromJson(obj.value(QStringLiteral("metadata")).toObject());
        if (doc.metadata.title.trimmed().isEmpty()) return false;
        for (const auto& c : obj.value(QStringLiteral("chapters")).toArray()) {
            if (c.isObject()) doc.chapters.push_back(BookChapter::fromJson(c.toObject()));
        }
        for (const auto& t : obj.value(QStringLiteral("tableOfContents")).toArray())
            if (t.isString()) doc.tableOfContents.push_back(t.toString());
        for (const auto& w : obj.value(QStringLiteral("warnings")).toArray())
            if (w.isString()) doc.warnings.push_back(w.toString());
        out = std::move(doc);
        return true;
    }
};

struct BookImportPreview {
    bool ok = false;
    bool drmProtected = false;
    bool unsupportedFormat = false;
    QString errorMessage;
    QString detectedFormat;
    QString detectedEncoding = QStringLiteral("UTF-8");
    BookDocument document;
};

namespace detail {

inline QString stripHtmlTags(const QString& html, QStringList* imageRefsOut = nullptr) {
    if (imageRefsOut) {
        static const QRegularExpression imgRe(QStringLiteral("<img[^>]+src\\s*=\\s*[\"']([^\"']+)[\"']"), QRegularExpression::CaseInsensitiveOption);
        auto it = imgRe.globalMatch(html);
        while (it.hasNext()) {
            const auto src = it.next().captured(1).trimmed();
            if (!src.isEmpty() && !imageRefsOut->contains(src)) imageRefsOut->push_back(src);
        }
    }
    QString text = html;
    text.replace(QRegularExpression(QStringLiteral("<(script|style)[^>]*>.*?</\\1>"),
                                    QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption),
                 QStringLiteral(" "));
    text.replace(QRegularExpression(QStringLiteral("<(br|p|div|h[1-6]|li|tr)[^>]*>"), QRegularExpression::CaseInsensitiveOption),
                 QStringLiteral("\n"));
    text.remove(QRegularExpression(QStringLiteral("<[^>]+>")));
    text.replace(QStringLiteral("&nbsp;"), QStringLiteral(" "));
    text.replace(QStringLiteral("&amp;"), QStringLiteral("&"));
    text.replace(QStringLiteral("&lt;"), QStringLiteral("<"));
    text.replace(QStringLiteral("&gt;"), QStringLiteral(">"));
    text.replace(QStringLiteral("&quot;"), QStringLiteral("\""));
    return text.trimmed();
}

// Extract and strictly validate FEN strings embedded in text against chess::Position.
inline void extractValidatedChessContent(const QString& text, QStringList& fensOut, QStringList& pgnsOut) {
    static const QRegularExpression fenRe(
        QStringLiteral("([rnbqkpRNBQKP1-8]{1,8}(?:/[rnbqkpRNBQKP1-8]{1,8}){7}\\s+[wb]\\s+(?:-|K?Q?k?q?)\\s+(?:-|[a-h][36])(?:\\s+\\d+\\s+\\d+)?)"));
    auto it = fenRe.globalMatch(text);
    while (it.hasNext()) {
        QString candidate = it.next().captured(1).trimmed();
        const auto parts = candidate.split(QLatin1Char(' '), Qt::SkipEmptyParts);
        if (parts.size() == 4) candidate += QStringLiteral(" 0 1");
        if (const auto pos = chess::Position::fromFen(candidate.toStdString())) {
            const auto canonical = QString::fromStdString(pos->toFen());
            if (!fensOut.contains(canonical)) fensOut.push_back(canonical);
        }
    }

    // Look for explicit PGN-like move lines starting with "1. " and validate strictly via parsePgn
    static const QRegularExpression pgnLineRe(
        QStringLiteral("(1\\.\\s*[KQRBN]?[a-h]?[1-8]?x?[a-h][1-8](?:=[QRBN])?[+#]?(?:\\s+[^\\n]{4,240}))"));
    auto pit = pgnLineRe.globalMatch(text);
    while (pit.hasNext()) {
        const auto candidate = pit.next().captured(1).trimmed();
        const auto parsed = notation::parsePgn(candidate.toStdString());
        if (parsed.game && parsed.game->mainline.plies.size() >= 2) {
            if (!pgnsOut.contains(candidate)) pgnsOut.push_back(candidate);
        }
    }
}

inline std::optional<QByteArray> readZipEntry(zip_t* archive, const QString& entryName) {
    const auto utf8 = entryName.toUtf8();
    zip_stat_t st;
    if (zip_stat(archive, utf8.constData(), 0, &st) != 0) return std::nullopt;
    if (st.size > 32 * 1024 * 1024) return std::nullopt;
    zip_file_t* zf = zip_fopen(archive, utf8.constData(), 0);
    if (!zf) return std::nullopt;
    QByteArray data;
    data.resize(static_cast<qsizetype>(st.size));
    const zip_int64_t got = zip_fread(zf, data.data(), st.size);
    zip_fclose(zf);
    if (got < 0) return std::nullopt;
    data.resize(static_cast<qsizetype>(got));
    return data;
}

inline QString decodeTextWithBom(const QByteArray& raw, QString& encodingOut) {
    if (raw.startsWith("\xEF\xBB\xBF")) {
        encodingOut = QStringLiteral("UTF-8 (BOM)");
        return QString::fromUtf8(raw.mid(3));
    }
    if (raw.startsWith("\xFF\xFE")) {
        encodingOut = QStringLiteral("UTF-16LE");
        return QString::fromUtf16(reinterpret_cast<const char16_t*>(raw.constData() + 2), (raw.size() - 2) / 2);
    }
    encodingOut = QStringLiteral("UTF-8");
    return QString::fromUtf8(raw);
}

} // namespace detail

class BookImporter final {
public:
    static QStringList supportedExtensions() {
        return {
            QStringLiteral("epub"), QStringLiteral("fb2"), QStringLiteral("mobi"), QStringLiteral("azw3"),
            QStringLiteral("pdf"), QStringLiteral("html"), QStringLiteral("htm"), QStringLiteral("md"),
            QStringLiteral("markdown"), QStringLiteral("txt"), QStringLiteral("docx"), QStringLiteral("odt"),
            QStringLiteral("pgn"), QStringLiteral("fen"), QStringLiteral("epd"), QStringLiteral("json"),
        };
    }

    // Non-destructive preview & format/DRM/chess validation (never modifies source file!)
    static BookImportPreview previewFile(const QString& filePath) {
        BookImportPreview res;
        QFileInfo fi(filePath);
        if (!fi.exists() || !fi.isFile()) {
            res.errorMessage = QStringLiteral("File does not exist.");
            return res;
        }
        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly)) {
            res.errorMessage = QStringLiteral("Could not open file for reading.");
            return res;
        }
        if (file.size() > 64 * 1024 * 1024) {
            res.errorMessage = QStringLiteral("File exceeds 64 MB local import safety limit.");
            return res;
        }
        const QByteArray raw = file.readAll();
        file.close();

        const QString sha256 = QString::fromLatin1(QCryptographicHash::hash(raw, QCryptographicHash::Sha256).toHex());
        const QString ext = fi.suffix().toLower();

        auto& meta = res.document.metadata;
        meta.id = QStringLiteral("book-%1").arg(sha256.left(12));
        meta.title = fi.completeBaseName();
        meta.originalFileName = fi.fileName();
        meta.sha256Hex = sha256;
        meta.importedUtc = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
        meta.source = QStringLiteral("Local file: %1").arg(fi.fileName());
        meta.licenseName = QStringLiteral("Personal local copy (unspecified)");
        meta.licenseStatus = LicenseStatus::PersonalLocalCopyOnly;
        meta.isPublicCatalog = false;

        if (ext == QStringLiteral("epub")) return importEpub(filePath, res);
        if (ext == QStringLiteral("docx")) return importDocx(filePath, res);
        if (ext == QStringLiteral("odt")) return importOdt(filePath, res);
        if (ext == QStringLiteral("fb2")) return importFb2(raw, res);
        if (ext == QStringLiteral("mobi") || ext == QStringLiteral("azw3")) return importMobi(raw, ext, res);
        if (ext == QStringLiteral("pdf")) return importPdf(raw, res);
        if (ext == QStringLiteral("pgn")) return importPgn(raw, res);
        if (ext == QStringLiteral("fen") || ext == QStringLiteral("epd")) return importFenEpd(raw, ext, res);
        if (ext == QStringLiteral("html") || ext == QStringLiteral("htm")) return importHtml(raw, res);
        if (ext == QStringLiteral("md") || ext == QStringLiteral("markdown") || ext == QStringLiteral("txt")) return importTextOrMarkdown(raw, ext, res);
        if (ext == QStringLiteral("json")) return importNativeJson(raw, res);

        res.unsupportedFormat = true;
        res.errorMessage = QStringLiteral("Unsupported book format: .%1").arg(ext);
        return res;
    }

private:
    static BookImportPreview importEpub(const QString& filePath, BookImportPreview res) {
        res.detectedFormat = QStringLiteral("epub");
        res.document.metadata.originalFormat = QStringLiteral("epub");
        int zerr = 0;
        zip_t* archive = zip_open(filePath.toUtf8().constData(), ZIP_RDONLY, &zerr);
        if (!archive) {
            res.errorMessage = QStringLiteral("Invalid or corrupted EPUB archive.");
            return res;
        }
        // Strict DRM check: never bypass DRM!
        if (zip_name_locate(archive, "META-INF/encryption.xml", 0) >= 0
            || zip_name_locate(archive, "META-INF/rights.xml", 0) >= 0) {
            zip_close(archive);
            res.drmProtected = true;
            res.errorMessage = QStringLiteral("DRM-protected EPUB detected (META-INF/encryption.xml or rights.xml). DRM is never bypassed.");
            return res;
        }

        const auto containerBytes = detail::readZipEntry(archive, QStringLiteral("META-INF/container.xml"));
        QString opfPath;
        if (containerBytes) {
            QXmlStreamReader xml(*containerBytes);
            while (!xml.atEnd()) {
                xml.readNext();
                if (xml.isStartElement() && xml.name() == QStringLiteral("rootfile")) {
                    opfPath = xml.attributes().value(QStringLiteral("full-path")).toString();
                    break;
                }
            }
        }

        QStringList chapterPaths;
        const QString opfDir = opfPath.contains(QLatin1Char('/')) ? opfPath.left(opfPath.lastIndexOf(QLatin1Char('/')) + 1) : QString();
        if (!opfPath.isEmpty()) {
            if (const auto opfBytes = detail::readZipEntry(archive, opfPath)) {
                std::map<QString, QString> manifest;
                QXmlStreamReader xml(*opfBytes);
                xml.setNamespaceProcessing(false);
                while (!xml.atEnd()) {
                    xml.readNext();
                    if (!xml.isStartElement()) continue;
                    const auto name = xml.name().toString();
                    if (name == QStringLiteral("title") || name == QStringLiteral("dc:title")) {
                        const auto t = xml.readElementText().trimmed();
                        if (!t.isEmpty()) res.document.metadata.title = t;
                    } else if (name == QStringLiteral("creator") || name == QStringLiteral("dc:creator")) {
                        const auto a = xml.readElementText().trimmed();
                        if (!a.isEmpty()) res.document.metadata.author = a;
                    } else if (name == QStringLiteral("language") || name == QStringLiteral("dc:language")) {
                        const auto l = xml.readElementText().trimmed();
                        if (!l.isEmpty()) res.document.metadata.language = l;
                    } else if (name == QStringLiteral("date") || name == QStringLiteral("dc:date")) {
                        const auto d = xml.readElementText().trimmed();
                        if (!d.isEmpty()) res.document.metadata.publicationYear = d.left(4);
                    } else if (name == QStringLiteral("rights") || name == QStringLiteral("dc:rights")) {
                        const auto r = xml.readElementText().trimmed();
                        if (!r.isEmpty()) res.document.metadata.licenseName = r;
                    } else if (name == QStringLiteral("item")) {
                        const auto id = xml.attributes().value(QStringLiteral("id")).toString();
                        const auto href = xml.attributes().value(QStringLiteral("href")).toString();
                        if (!id.isEmpty() && !href.isEmpty()) manifest[id] = opfDir + href;
                    } else if (name == QStringLiteral("itemref")) {
                        const auto idref = xml.attributes().value(QStringLiteral("idref")).toString();
                        if (manifest.count(idref)) chapterPaths.push_back(manifest[idref]);
                    }
                }
            }
        }

        int chIndex = 1;
        for (const auto& path : chapterPaths) {
            if (const auto bytes = detail::readZipEntry(archive, path)) {
                BookChapter ch;
                ch.id = QStringLiteral("ch-%1").arg(chIndex);
                ch.title = QStringLiteral("Chapter %1").arg(chIndex);
                const QString html = QString::fromUtf8(*bytes);
                static const QRegularExpression hRe(QStringLiteral("<h[1-3][^>]*>(.*?)</h[1-3]>"),
                                                    QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption);
                if (const auto m = hRe.match(html); m.hasMatch()) {
                    const auto heading = detail::stripHtmlTags(m.captured(1)).simplified();
                    if (!heading.isEmpty()) ch.title = heading;
                }
                ch.contentText = detail::stripHtmlTags(html, &ch.imageRefs);
                detail::extractValidatedChessContent(ch.contentText, ch.extractedFens, ch.extractedPgns);
                res.document.tableOfContents.push_back(ch.title);
                res.document.chapters.push_back(std::move(ch));
                ++chIndex;
            }
        }
        zip_close(archive);
        if (res.document.chapters.empty()) {
            res.errorMessage = QStringLiteral("No readable chapters found in EPUB.");
            return res;
        }
        res.ok = true;
        return res;
    }

    static BookImportPreview importDocx(const QString& filePath, BookImportPreview res) {
        res.detectedFormat = QStringLiteral("docx");
        res.document.metadata.originalFormat = QStringLiteral("docx");
        int zerr = 0;
        zip_t* archive = zip_open(filePath.toUtf8().constData(), ZIP_RDONLY, &zerr);
        if (!archive) {
            res.errorMessage = QStringLiteral("Invalid or encrypted DOCX file.");
            return res;
        }
        if (zip_name_locate(archive, "EncryptedPackage", 0) >= 0) {
            zip_close(archive);
            res.drmProtected = true;
            res.errorMessage = QStringLiteral("Encrypted DOCX file detected.");
            return res;
        }
        const auto docXml = detail::readZipEntry(archive, QStringLiteral("word/document.xml"));
        zip_close(archive);
        if (!docXml) {
            res.errorMessage = QStringLiteral("DOCX does not contain word/document.xml.");
            return res;
        }
        QString text;
        QXmlStreamReader xml(*docXml);
        while (!xml.atEnd()) {
            xml.readNext();
            if (xml.isStartElement() && xml.name() == QStringLiteral("t")) {
                text += xml.readElementText();
            } else if (xml.isEndElement() && xml.name() == QStringLiteral("p")) {
                text += QLatin1Char('\n');
            }
        }
        BookChapter ch;
        ch.id = QStringLiteral("ch-1");
        ch.title = res.document.metadata.title;
        ch.contentText = text.trimmed();
        detail::extractValidatedChessContent(ch.contentText, ch.extractedFens, ch.extractedPgns);
        res.document.tableOfContents.push_back(ch.title);
        res.document.chapters.push_back(std::move(ch));
        res.ok = true;
        return res;
    }

    static BookImportPreview importOdt(const QString& filePath, BookImportPreview res) {
        res.detectedFormat = QStringLiteral("odt");
        res.document.metadata.originalFormat = QStringLiteral("odt");
        int zerr = 0;
        zip_t* archive = zip_open(filePath.toUtf8().constData(), ZIP_RDONLY, &zerr);
        if (!archive) {
            res.errorMessage = QStringLiteral("Invalid ODT archive.");
            return res;
        }
        if (const auto manifest = detail::readZipEntry(archive, QStringLiteral("META-INF/manifest.xml"))) {
            if (manifest->contains("encryption-data")) {
                zip_close(archive);
                res.drmProtected = true;
                res.errorMessage = QStringLiteral("Encrypted ODT file detected.");
                return res;
            }
        }
        const auto contentXml = detail::readZipEntry(archive, QStringLiteral("content.xml"));
        zip_close(archive);
        if (!contentXml) {
            res.errorMessage = QStringLiteral("ODT does not contain content.xml.");
            return res;
        }
        QString text;
        QXmlStreamReader xml(*contentXml);
        while (!xml.atEnd()) {
            xml.readNext();
            if (xml.isCharacters() && !xml.isWhitespace()) text += xml.text().toString();
            else if (xml.isEndElement() && (xml.name() == QStringLiteral("p") || xml.name() == QStringLiteral("h")))
                text += QLatin1Char('\n');
        }
        BookChapter ch;
        ch.id = QStringLiteral("ch-1");
        ch.title = res.document.metadata.title;
        ch.contentText = text.trimmed();
        detail::extractValidatedChessContent(ch.contentText, ch.extractedFens, ch.extractedPgns);
        res.document.tableOfContents.push_back(ch.title);
        res.document.chapters.push_back(std::move(ch));
        res.ok = true;
        return res;
    }

    static BookImportPreview importFb2(const QByteArray& raw, BookImportPreview res) {
        res.detectedFormat = QStringLiteral("fb2");
        res.document.metadata.originalFormat = QStringLiteral("fb2");
        QXmlStreamReader xml(raw);
        BookChapter current;
        int secIdx = 0;
        bool inSection = false;
        while (!xml.atEnd()) {
            xml.readNext();
            if (xml.isStartElement()) {
                const auto name = xml.name().toString();
                if (name == QStringLiteral("book-title")) {
                    res.document.metadata.title = xml.readElementText().trimmed();
                } else if (name == QStringLiteral("lang")) {
                    res.document.metadata.language = xml.readElementText().trimmed();
                } else if (name == QStringLiteral("section")) {
                    inSection = true;
                    ++secIdx;
                    current = BookChapter{QStringLiteral("ch-%1").arg(secIdx), QStringLiteral("Section %1").arg(secIdx), {}, {}, {}, {}};
                } else if (inSection && name == QStringLiteral("p")) {
                    current.contentText += xml.readElementText().trimmed() + QLatin1Char('\n');
                }
            } else if (xml.isEndElement() && xml.name() == QStringLiteral("section") && inSection) {
                detail::extractValidatedChessContent(current.contentText, current.extractedFens, current.extractedPgns);
                res.document.tableOfContents.push_back(current.title);
                res.document.chapters.push_back(std::move(current));
                inSection = false;
            }
        }
        if (xml.hasError() || res.document.chapters.empty()) {
            res.errorMessage = QStringLiteral("Invalid or empty FB2 file.");
            return res;
        }
        res.ok = true;
        return res;
    }

    static BookImportPreview importMobi(const QByteArray& raw, const QString& ext, BookImportPreview res) {
        res.detectedFormat = ext;
        res.document.metadata.originalFormat = ext;
        if (raw.size() < 96 || !raw.mid(60, 8).contains("BOOKMOBI")) {
            res.errorMessage = QStringLiteral("Invalid MOBI/AZW3 header.");
            return res;
        }
        // Check PalmDOC encryption field at record 0 + 12 bytes (big-endian uint16)
        const int mobiPos = raw.indexOf("MOBI");
        if (mobiPos >= 16) {
            const int encOff = mobiPos - 4;
            const std::uint16_t enc = (static_cast<std::uint8_t>(raw[encOff]) << 8)
                                    | static_cast<std::uint8_t>(raw[encOff + 1]);
            if (enc != 0) {
                res.drmProtected = true;
                res.errorMessage = QStringLiteral("DRM-encrypted MOBI/AZW3 detected. DRM is never bypassed.");
                return res;
            }
        }
        res.document.warnings.push_back(QStringLiteral("Unencrypted MOBI/AZW3 imported with basic text inspection; EPUB 2/3 is recommended for full interactive chess layout."));
        BookChapter ch;
        ch.id = QStringLiteral("ch-1");
        ch.title = res.document.metadata.title;
        ch.contentText = QString::fromLatin1(raw.left(std::min<qsizetype>(raw.size(), 65536))).remove(QRegularExpression(QStringLiteral("[^\\x20-\\x7E\\n]")));
        detail::extractValidatedChessContent(ch.contentText, ch.extractedFens, ch.extractedPgns);
        res.document.tableOfContents.push_back(ch.title);
        res.document.chapters.push_back(std::move(ch));
        res.ok = true;
        return res;
    }

    static BookImportPreview importPdf(const QByteArray& raw, BookImportPreview res) {
        res.detectedFormat = QStringLiteral("pdf");
        res.document.metadata.originalFormat = QStringLiteral("pdf");
        if (!raw.startsWith("%PDF-")) {
            res.errorMessage = QStringLiteral("Invalid PDF header.");
            return res;
        }
        if (raw.contains("/Encrypt")) {
            res.drmProtected = true;
            res.errorMessage = QStringLiteral("Encrypted/DRM-protected PDF detected. Encryption is never bypassed.");
            return res;
        }
        const QString latin = QString::fromLatin1(raw);
        static const QRegularExpression titleRe(QStringLiteral("/Title\\s*\\(([^\\)]+)\\)"));
        if (const auto m = titleRe.match(latin); m.hasMatch()) res.document.metadata.title = m.captured(1).trimmed();
        static const QRegularExpression authorRe(QStringLiteral("/Author\\s*\\(([^\\)]+)\\)"));
        if (const auto m = authorRe.match(latin); m.hasMatch()) res.document.metadata.author = m.captured(1).trimmed();

        BookChapter ch;
        ch.id = QStringLiteral("ch-1");
        ch.title = res.document.metadata.title;
        ch.contentText = latin;
        detail::extractValidatedChessContent(ch.contentText, ch.extractedFens, ch.extractedPgns);
        res.document.warnings.push_back(QStringLiteral("PDF text extraction is conservative: only core-validated FEN/PGN sequences are promoted to interactive chess notation; OCR is not enabled."));
        ch.contentText = QStringLiteral("PDF imported (%1 bytes, %2 core-validated FENs, %3 core-validated PGNs).")
            .arg(raw.size()).arg(ch.extractedFens.size()).arg(ch.extractedPgns.size());
        res.document.tableOfContents.push_back(ch.title);
        res.document.chapters.push_back(std::move(ch));
        res.ok = true;
        return res;
    }

    static BookImportPreview importPgn(const QByteArray& raw, BookImportPreview res) {
        res.detectedFormat = QStringLiteral("pgn");
        res.document.metadata.originalFormat = QStringLiteral("pgn");
        const QString text = detail::decodeTextWithBom(raw, res.detectedEncoding);
        const auto parsed = notation::parsePgn(text.toStdString());
        if (!parsed.game) {
            res.errorMessage = QStringLiteral("PGN could not be parsed by the chess core.");
            return res;
        }
        BookChapter ch;
        ch.id = QStringLiteral("ch-1");
        ch.title = res.document.metadata.title;
        ch.contentText = text.trimmed();
        ch.extractedPgns.push_back(text.trimmed());
        res.document.tableOfContents.push_back(ch.title);
        res.document.chapters.push_back(std::move(ch));
        res.ok = true;
        return res;
    }

    static BookImportPreview importFenEpd(const QByteArray& raw, const QString& ext, BookImportPreview res) {
        res.detectedFormat = ext;
        res.document.metadata.originalFormat = ext;
        const QString text = detail::decodeTextWithBom(raw, res.detectedEncoding);
        BookChapter ch;
        ch.id = QStringLiteral("ch-1");
        ch.title = res.document.metadata.title;
        ch.contentText = text.trimmed();
        for (const auto& line : text.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
            const auto trimmed = line.trimmed();
            if (trimmed.isEmpty() || trimmed.startsWith(QLatin1Char('#'))) continue;
            const auto parts = trimmed.split(QLatin1Char(' '), Qt::SkipEmptyParts);
            QString candidate = trimmed;
            if (parts.size() >= 4 && ext == QStringLiteral("epd")) {
                candidate = parts.mid(0, 4).join(QLatin1Char(' ')) + QStringLiteral(" 0 1");
            }
            if (const auto pos = chess::Position::fromFen(candidate.toStdString())) {
                ch.extractedFens.push_back(QString::fromStdString(pos->toFen()));
            }
        }
        if (ch.extractedFens.isEmpty()) {
            res.errorMessage = QStringLiteral("No valid FEN/EPD positions found.");
            return res;
        }
        res.document.tableOfContents.push_back(ch.title);
        res.document.chapters.push_back(std::move(ch));
        res.ok = true;
        return res;
    }

    static BookImportPreview importHtml(const QByteArray& raw, BookImportPreview res) {
        res.detectedFormat = QStringLiteral("html");
        res.document.metadata.originalFormat = QStringLiteral("html");
        const QString html = detail::decodeTextWithBom(raw, res.detectedEncoding);
        static const QRegularExpression titleRe(QStringLiteral("<title[^>]*>(.*?)</title>"),
                                                QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption);
        if (const auto m = titleRe.match(html); m.hasMatch()) {
            const auto t = detail::stripHtmlTags(m.captured(1)).simplified();
            if (!t.isEmpty()) res.document.metadata.title = t;
        }
        BookChapter ch;
        ch.id = QStringLiteral("ch-1");
        ch.title = res.document.metadata.title;
        ch.contentText = detail::stripHtmlTags(html, &ch.imageRefs);
        detail::extractValidatedChessContent(ch.contentText, ch.extractedFens, ch.extractedPgns);
        res.document.tableOfContents.push_back(ch.title);
        res.document.chapters.push_back(std::move(ch));
        res.ok = true;
        return res;
    }

    static BookImportPreview importTextOrMarkdown(const QByteArray& raw, const QString& ext, BookImportPreview res) {
        res.detectedFormat = (ext == QStringLiteral("txt")) ? QStringLiteral("txt") : QStringLiteral("markdown");
        res.document.metadata.originalFormat = res.detectedFormat;
        const QString text = detail::decodeTextWithBom(raw, res.detectedEncoding);
        const auto lines = text.split(QLatin1Char('\n'));

        BookChapter cur;
        cur.id = QStringLiteral("ch-1");
        cur.title = res.document.metadata.title;
        int chIdx = 1;
        for (const auto& line : lines) {
            if (res.detectedFormat == QStringLiteral("markdown") && line.startsWith(QStringLiteral("# "))) {
                if (!cur.contentText.trimmed().isEmpty()) {
                    detail::extractValidatedChessContent(cur.contentText, cur.extractedFens, cur.extractedPgns);
                    res.document.tableOfContents.push_back(cur.title);
                    res.document.chapters.push_back(std::move(cur));
                    ++chIdx;
                }
                cur = BookChapter{QStringLiteral("ch-%1").arg(chIdx), line.mid(2).trimmed(), {}, {}, {}, {}};
                if (chIdx == 1 && !cur.title.isEmpty()) res.document.metadata.title = cur.title;
            } else {
                cur.contentText += line + QLatin1Char('\n');
            }
        }
        if (!cur.contentText.trimmed().isEmpty() || res.document.chapters.empty()) {
            cur.contentText = cur.contentText.trimmed();
            detail::extractValidatedChessContent(cur.contentText, cur.extractedFens, cur.extractedPgns);
            res.document.tableOfContents.push_back(cur.title);
            res.document.chapters.push_back(std::move(cur));
        }
        res.ok = true;
        return res;
    }

    static BookImportPreview importNativeJson(const QByteArray& raw, BookImportPreview res) {
        res.detectedFormat = QStringLiteral("zelyra-book");
        const auto doc = QJsonDocument::fromJson(raw);
        BookDocument parsed;
        if (!doc.isObject() || !BookDocument::fromJson(doc.object(), parsed)) {
            res.errorMessage = QStringLiteral("JSON is not a valid versioned ZelyraChess book package (schemaVersion 1).");
            return res;
        }
        parsed.metadata.sha256Hex = res.document.metadata.sha256Hex;
        parsed.metadata.importedUtc = res.document.metadata.importedUtc;
        parsed.metadata.originalFormat = QStringLiteral("zelyra-book");
        res.document = std::move(parsed);
        res.ok = true;
        return res;
    }
};

struct BatchImportReport {
    std::size_t imported = 0;
    std::size_t duplicatesSkipped = 0;
    std::size_t drmRejected = 0;
    std::size_t failed = 0;
    QStringList messages;
};

class LocalBookLibrary final {
public:
    static constexpr int kIndexVersion = 1;

    explicit LocalBookLibrary(QString libraryRootDir) : rootDir_(std::move(libraryRootDir)) {}

    bool loadIndex() {
        index_.clear();
        QFile file(indexPath());
        if (!file.exists()) return true;
        if (!file.open(QIODevice::ReadOnly) || file.size() > 16 * 1024 * 1024) return false;
        const auto doc = QJsonDocument::fromJson(file.readAll());
        if (!doc.isObject()) return false;
        const auto root = doc.object();
        if (root.value(QStringLiteral("version")).toInt(-1) != kIndexVersion) return false;
        for (const auto& item : root.value(QStringLiteral("books")).toArray()) {
            if (item.isObject()) index_.push_back(BookMetadata::fromJson(item.toObject()));
        }
        return true;
    }

    [[nodiscard]] const std::vector<BookMetadata>& books() const { return index_; }

    [[nodiscard]] std::optional<BookMetadata> findDuplicateBySha256(const QString& sha256Hex) const {
        if (sha256Hex.trimmed().isEmpty()) return std::nullopt;
        for (const auto& b : index_) {
            if (b.sha256Hex.compare(sha256Hex, Qt::CaseInsensitive) == 0) return b;
        }
        return std::nullopt;
    }

    // Commits a previewed (and optionally user-edited) book as a managed copy, leaving original untouched.
    std::optional<QString> commitBook(BookDocument doc, bool rejectDuplicate = true) {
        if (rejectDuplicate && findDuplicateBySha256(doc.metadata.sha256Hex).has_value()) {
            return std::nullopt;
        }
        if (doc.metadata.id.trimmed().isEmpty()) {
            doc.metadata.id = QStringLiteral("book-%1").arg(doc.metadata.sha256Hex.left(12));
        }
        QString uniqueId = doc.metadata.id;
        int suffix = 2;
        while (std::any_of(index_.begin(), index_.end(), [&](const BookMetadata& b) { return b.id == uniqueId; })) {
            uniqueId = QStringLiteral("%1-%2").arg(doc.metadata.id).arg(suffix++);
        }
        doc.metadata.id = uniqueId;
        const QString copyPath = rootDir_ + QStringLiteral("/books/%1.json").arg(uniqueId);
        doc.metadata.managedCopyPath = copyPath;

        if (!QDir().mkpath(QFileInfo(copyPath).absolutePath())) return std::nullopt;
        const auto bytes = QJsonDocument(doc.toJson()).toJson(QJsonDocument::Compact);
        QSaveFile f(copyPath);
        if (!f.open(QIODevice::WriteOnly) || f.write(bytes) != bytes.size() || !f.commit()) {
            f.cancelWriting();
            return std::nullopt;
        }

        index_.push_back(doc.metadata);
        if (!persistIndex()) return std::nullopt;
        return uniqueId;
    }

    // Fast bulk commit for large downloaded packs (writes index once at the end).
    std::size_t commitBooksBulk(std::vector<BookDocument> docs, bool rejectDuplicate = true) {
        if (docs.empty()) return 0;
        const QString booksDir = rootDir_ + QStringLiteral("/books");
        if (!QDir().mkpath(booksDir)) return 0;

        QSet<QString> existingSha;
        QSet<QString> existingIds;
        for (const auto& b : index_) {
            if (!b.sha256Hex.isEmpty()) existingSha.insert(b.sha256Hex.toLower());
            existingIds.insert(b.id);
        }

        std::size_t added = 0;
        for (auto& doc : docs) {
            const QString shaLow = doc.metadata.sha256Hex.toLower();
            if (rejectDuplicate && !shaLow.isEmpty() && existingSha.contains(shaLow)) continue;
            if (doc.metadata.id.trimmed().isEmpty()) {
                doc.metadata.id = QStringLiteral("book-%1").arg(shaLow.left(12));
            }
            QString uniqueId = doc.metadata.id;
            int suffix = 2;
            while (existingIds.contains(uniqueId)) {
                uniqueId = QStringLiteral("%1-%2").arg(doc.metadata.id).arg(suffix++);
            }
            doc.metadata.id = uniqueId;
            const QString copyPath = booksDir + QStringLiteral("/%1.json").arg(uniqueId);
            doc.metadata.managedCopyPath = copyPath;

            const auto bytes = QJsonDocument(doc.toJson()).toJson(QJsonDocument::Compact);
            QFile f(copyPath);
            if (!f.open(QIODevice::WriteOnly) || f.write(bytes) != bytes.size()) continue;
            f.close();

            existingIds.insert(uniqueId);
            if (!shaLow.isEmpty()) existingSha.insert(shaLow);
            index_.push_back(doc.metadata);
            ++added;
        }
        if (added > 0) (void)persistIndex();
        return added;
    }

    [[nodiscard]] std::optional<BookDocument> loadBook(const QString& bookId) const {
        for (const auto& b : index_) {
            if (b.id == bookId) {
                QFile f(b.managedCopyPath);
                if (!f.open(QIODevice::ReadOnly)) return std::nullopt;
                const auto doc = QJsonDocument::fromJson(f.readAll());
                BookDocument out;
                if (doc.isObject() && BookDocument::fromJson(doc.object(), out)) return out;
                return std::nullopt;
            }
        }
        return std::nullopt;
    }

    // 1.5.1.9: Batch-import all supported files in a directory with duplicate detection & DRM safety
    BatchImportReport importDirectoryBatch(const QString& dirPath, bool recursive = true) {
        BatchImportReport rep;
        const auto exts = BookImporter::supportedExtensions();
        QDirIterator it(dirPath, QDir::Files, recursive ? QDirIterator::Subdirectories : QDirIterator::NoIteratorFlags);
        while (it.hasNext()) {
            const auto path = it.next();
            const auto ext = QFileInfo(path).suffix().toLower();
            if (!exts.contains(ext)) continue;

            auto preview = BookImporter::previewFile(path);
            if (preview.drmProtected) {
                ++rep.drmRejected;
                rep.messages.push_back(QStringLiteral("DRM rejected: %1").arg(QFileInfo(path).fileName()));
                continue;
            }
            if (!preview.ok) {
                ++rep.failed;
                rep.messages.push_back(QStringLiteral("Failed: %1 (%2)").arg(QFileInfo(path).fileName(), preview.errorMessage));
                continue;
            }
            if (findDuplicateBySha256(preview.document.metadata.sha256Hex).has_value()) {
                ++rep.duplicatesSkipped;
                rep.messages.push_back(QStringLiteral("Duplicate skipped: %1").arg(QFileInfo(path).fileName()));
                continue;
            }
            if (commitBook(std::move(preview.document), true).has_value()) {
                ++rep.imported;
            } else {
                ++rep.failed;
            }
        }
        return rep;
    }

private:
    QString indexPath() const { return rootDir_ + QStringLiteral("/library-index-v1.json"); }

    bool persistIndex() const {
        if (!QDir().mkpath(rootDir_)) return false;
        QJsonArray arr;
        for (const auto& b : index_) arr.append(b.toJson());
        const auto bytes = QJsonDocument(QJsonObject{
            {QStringLiteral("version"), kIndexVersion},
            {QStringLiteral("books"), arr},
        }).toJson(QJsonDocument::Compact);
        QSaveFile f(indexPath());
        if (!f.open(QIODevice::WriteOnly) || f.write(bytes) != bytes.size()) {
            f.cancelWriting();
            return false;
        }
        return f.commit();
    }

    QString rootDir_;
    std::vector<BookMetadata> index_;
};

} // namespace zelyrachess::learning
