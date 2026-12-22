#include "tags.h"

#include <QFile>
#include <QFileInfo>
#include <QStringDecoder>

namespace Tags {

namespace {

quint32 be32(const char *p) { return quint32(uchar(p[0])) << 24 | quint32(uchar(p[1])) << 16 | quint32(uchar(p[2])) << 8 | uchar(p[3]); }
quint32 be24(const char *p) { return quint32(uchar(p[0])) << 16 | quint32(uchar(p[1])) << 8 | uchar(p[2]); }
quint16 be16(const char *p) { return quint16(uchar(p[0]) << 8 | uchar(p[1])); }
quint32 le32(const char *p) { return quint32(uchar(p[3])) << 24 | quint32(uchar(p[2])) << 16 | quint32(uchar(p[1])) << 8 | uchar(p[0]); }
quint16 le16(const char *p) { return quint16(uchar(p[1]) << 8 | uchar(p[0])); }
quint32 syncsafe(const char *p) { return quint32(uchar(p[0]) & 0x7f) << 21 | quint32(uchar(p[1]) & 0x7f) << 14 | quint32(uchar(p[2]) & 0x7f) << 7 | (uchar(p[3]) & 0x7f); }

// "3/12" → 3.
int leadingNumber(const QString &s)
{
    int n = 0;
    for (QChar c : s.trimmed()) {
        if (!c.isDigit()) break;
        n = n * 10 + c.digitValue();
    }
    return n;
}

void setField(Info *info, const QString &keyIn, const QString &valueIn)
{
    const QString key = keyIn.toUpper();
    const QString value = valueIn.trimmed();
    if (value.isEmpty()) return;
    if (key == "TITLE") info->title = value;
    else if (key == "ARTIST") info->artist = value;
    else if (key == "ALBUM") info->album = value;
    else if (key == "ALBUMARTIST" || key == "ALBUM ARTIST") info->albumArtist = value;
    else if (key == "GENRE") info->genre = value;
    else if (key == "DATE" || key == "YEAR") info->year = leadingNumber(value.left(4));
    else if (key == "TRACKNUMBER" || key == "TRACK") info->track = leadingNumber(value);
    else if (key == "DISCNUMBER" || key == "DISC") info->disc = leadingNumber(value);
}

// --- ID3v2 ---

QString id3Text(const QByteArray &data)
{
    if (data.isEmpty()) return {};
    const char enc = data[0];
    QByteArray body = data.mid(1);
    QString s;
    switch (enc) {
    case 1: { // UTF-16 with a byte-order mark
        QStringDecoder d(body.startsWith("\xfe\xff") ? QStringDecoder::Utf16BE : QStringDecoder::Utf16LE);
        if (body.startsWith("\xff\xfe") || body.startsWith("\xfe\xff")) body.remove(0, 2);
        s = d(body);
        break;
    }
    case 2: s = QStringDecoder(QStringDecoder::Utf16BE)(body); break;
    case 3: s = QString::fromUtf8(body); break;
    default: s = QString::fromLatin1(body); break;
    }
    // Several values are separated by NULs: the first.
    const qsizetype nul = s.indexOf(QChar(0));
    return (nul >= 0 ? s.left(nul) : s).trimmed();
}

// The bytes of an APIC frame's picture.
QByteArray id3Picture(const QByteArray &data, bool v22)
{
    if (data.size() < 4) return {};
    const char enc = data[0];
    qsizetype at = 1;
    if (v22) at += 3; // "JPG"
    else { at = data.indexOf('\0', 1); if (at < 0) return {}; ++at; } // MIME type
    ++at; // picture type
    // The description, ended by a NUL (two in UTF-16).
    if (enc == 1 || enc == 2) {
        while (at + 1 < data.size() && !(data[at] == 0 && data[at + 1] == 0)) at += 2;
        at += 2;
    } else {
        while (at < data.size() && data[at] != 0) ++at;
        ++at;
    }
    return at < data.size() ? data.mid(at) : QByteArray();
}

// Reads an ID3v2 tag at `offset`; its total size (0 if there's none).
qint64 readId3(QFile &f, qint64 offset, Info *info, bool withCover)
{
    f.seek(offset);
    const QByteArray head = f.read(10);
    if (head.size() < 10 || !head.startsWith("ID3")) return 0;
    const int version = uchar(head[3]);
    const quint32 size = syncsafe(head.constData() + 6);
    const qint64 total = 10 + qint64(size) + ((uchar(head[5]) & 0x10) ? 10 : 0);
    if (version < 2 || version > 4) return total;
    QByteArray tag = f.read(size);
    if (uchar(head[5]) & 0x80) // unsynchronised: FF 00 → FF
        tag.replace(QByteArray("\xff\x00", 2), QByteArray("\xff", 1));
    qsizetype at = 0;
    if (version >= 3 && (uchar(head[5]) & 0x40) && tag.size() >= 4) // an extended header
        at = version == 4 ? syncsafe(tag.constData()) : be32(tag.constData()) + 4;
    const bool v22 = version == 2;
    const int headLen = v22 ? 6 : 10;
    while (at + headLen <= tag.size()) {
        const QByteArray id = tag.mid(at, v22 ? 3 : 4);
        if (id[0] == 0) break; // padding
        const quint32 len = v22 ? be24(tag.constData() + at + 3)
                          : version == 4 ? syncsafe(tag.constData() + at + 4) : be32(tag.constData() + at + 4);
        at += headLen;
        if (len > quint32(tag.size() - at)) break;
        const QByteArray data = tag.mid(at, len);
        at += len;
        if (id == "TIT2" || id == "TT2") info->title = id3Text(data);
        else if (id == "TPE1" || id == "TP1") info->artist = id3Text(data);
        else if (id == "TALB" || id == "TAL") info->album = id3Text(data);
        else if (id == "TPE2" || id == "TP2") info->albumArtist = id3Text(data);
        else if (id == "TCON" || id == "TCO") info->genre = id3Text(data);
        else if (id == "TYER" || id == "TYE" || id == "TDRC") info->year = leadingNumber(id3Text(data).left(4));
        else if (id == "TRCK" || id == "TRK") info->track = leadingNumber(id3Text(data));
        else if (id == "TPOS" || id == "TPA") info->disc = leadingNumber(id3Text(data));
        else if ((id == "APIC" || id == "PIC") && info->cover.isEmpty()) info->cover = withCover ? id3Picture(data, v22) : QByteArray("1");
    }
    return total;
}

// ID3v1 at the end of an MP3, for what ID3v2 didn't say.
void readId3v1(QFile &f, Info *info)
{
    if (f.size() < 128) return;
    f.seek(f.size() - 128);
    const QByteArray t = f.read(128);
    if (!t.startsWith("TAG")) return;
    auto field = [&](int at, int len) { return QString::fromLatin1(t.mid(at, len)).section(QChar(0), 0, 0).trimmed(); };
    if (info->title.isEmpty()) info->title = field(3, 30);
    if (info->artist.isEmpty()) info->artist = field(33, 30);
    if (info->album.isEmpty()) info->album = field(63, 30);
    if (!info->year) info->year = leadingNumber(field(93, 4));
    if (!info->track && t[125] == 0 && t[126] != 0) info->track = uchar(t[126]);
}

// An MP3's length: from its Xing/Info/VBRI header, else from its bitrate.
double mp3Seconds(QFile &f, qint64 audioStart)
{
    f.seek(audioStart);
    const QByteArray b = f.read(64 * 1024);
    for (qsizetype i = 0; i + 4 <= b.size(); ++i) {
        const uchar h1 = uchar(b[i]), h2 = uchar(b[i + 1]), h3 = uchar(b[i + 2]), h4 = uchar(b[i + 3]);
        if (h1 != 0xff || (h2 & 0xe0) != 0xe0) continue;
        const int ver = (h2 >> 3) & 3;   // 0: 2.5, 2: 2, 3: 1
        const int layer = (h2 >> 1) & 3; // 1: III
        const int bri = h3 >> 4, sri = (h3 >> 2) & 3;
        if (ver == 1 || layer == 0 || bri == 0 || bri == 15 || sri == 3) continue;
        static const int rates[3] = {44100, 48000, 32000};
        const int rate = rates[sri] >> (ver == 3 ? 0 : ver == 2 ? 1 : 2);
        static const int br1[16] = {0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 0};
        static const int br2[16] = {0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160, 0};
        const int kbps = (ver == 3 ? br1 : br2)[bri];
        const int samples = layer == 3 ? 384 : (layer == 1 && ver != 3) ? 576 : 1152;
        const bool mono = (h4 >> 6) == 3;
        const int side = ver == 3 ? (mono ? 17 : 32) : (mono ? 9 : 17);
        const qsizetype x = i + 4 + side;
        if (x + 12 <= b.size() && (b.mid(x, 4) == "Xing" || b.mid(x, 4) == "Info") && (be32(b.constData() + x + 4) & 1))
            return double(be32(b.constData() + x + 8)) * samples / rate;
        if (i + 36 + 18 <= b.size() && b.mid(i + 36, 4) == "VBRI")
            return double(be32(b.constData() + i + 36 + 14)) * samples / rate;
        qint64 bytes = f.size() - audioStart - i;
        f.seek(f.size() - 128);
        if (f.read(3) == "TAG") bytes -= 128;
        return kbps ? bytes * 8.0 / (kbps * 1000.0) : 0;
    }
    return 0;
}

// --- FLAC and Vorbis comments ---

void readVorbisComments(const QByteArray &c, Info *info, bool withCover);

QByteArray flacPicture(const QByteArray &p)
{
    if (p.size() < 32) return {};
    qsizetype at = 4;
    at += 4 + be32(p.constData() + at);       // MIME type
    if (at + 4 > p.size()) return {};
    at += 4 + be32(p.constData() + at);       // description
    at += 16;                                 // width, height, depth, colours
    if (at + 4 > p.size()) return {};
    const quint32 len = be32(p.constData() + at);
    return p.mid(at + 4, len);
}

void readVorbisComments(const QByteArray &c, Info *info, bool withCover)
{
    if (c.size() < 8) return;
    qsizetype at = 4 + le32(c.constData());   // the vendor
    if (at + 4 > c.size()) return;
    const quint32 n = le32(c.constData() + at);
    at += 4;
    for (quint32 k = 0; k < n && at + 4 <= c.size(); ++k) {
        const quint32 len = le32(c.constData() + at);
        at += 4;
        if (len > quint32(c.size() - at)) break;
        const QByteArray kv = c.mid(at, len);
        at += len;
        const qsizetype eq = kv.indexOf('=');
        if (eq <= 0) continue;
        const QString key = QString::fromUtf8(kv.left(eq)).toUpper();
        if (key == QLatin1String("METADATA_BLOCK_PICTURE")) {
            if (info->cover.isEmpty()) info->cover = withCover ? flacPicture(QByteArray::fromBase64(kv.mid(eq + 1))) : QByteArray("1");
        } else {
            setField(info, key, QString::fromUtf8(kv.mid(eq + 1)));
        }
    }
}

bool readFlac(QFile &f, qint64 start, Info *info, bool withCover)
{
    f.seek(start);
    if (f.read(4) != "fLaC") return false;
    for (bool last = false; !last;) {
        const QByteArray h = f.read(4);
        if (h.size() < 4) break;
        last = uchar(h[0]) & 0x80;
        const int type = uchar(h[0]) & 0x7f;
        const quint32 len = be24(h.constData() + 1);
        if (type == 0 && len >= 18) {
            const QByteArray s = f.read(len);
            const quint32 rate = be24(s.constData() + 10) >> 4;
            const quint64 total = (quint64(uchar(s[13]) & 0x0f) << 32) | be32(s.constData() + 14);
            if (rate) info->seconds = double(total) / rate;
        } else if (type == 4) {
            readVorbisComments(f.read(len), info, withCover);
        } else if (type == 6 && info->cover.isEmpty()) {
            if (withCover) info->cover = flacPicture(f.read(len));
            else { info->cover = "1"; f.skip(len); }
        } else {
            f.skip(len);
        }
    }
    return true;
}

// --- Ogg (Vorbis, Opus) ---

bool readOgg(QFile &f, Info *info, bool withCover)
{
    // The first packets, joined across pages: identification, then comments.
    f.seek(0);
    QList<QByteArray> packets;
    QByteArray current;
    while (packets.size() < 2) {
        const QByteArray h = f.read(27);
        if (h.size() < 27 || !h.startsWith("OggS")) break;
        const int segments = uchar(h[26]);
        const QByteArray lacing = f.read(segments);
        for (int s = 0; s < segments; ++s) {
            const int len = uchar(lacing[s]);
            current += f.read(len);
            if (len < 255) { packets << current; current.clear(); }
        }
        if (current.size() > 16 << 20) break;
    }
    if (packets.isEmpty()) return false;
    int rate = 0, preSkip = 0;
    bool opus = false;
    if (packets[0].startsWith("\x01vorbis") && packets[0].size() >= 16) rate = int(le32(packets[0].constData() + 12));
    else if (packets[0].startsWith("OpusHead") && packets[0].size() >= 12) { opus = true; rate = 48000; preSkip = le16(packets[0].constData() + 10); }
    else return false;
    if (packets.size() > 1) {
        if (!opus && packets[1].startsWith("\x03vorbis")) readVorbisComments(packets[1].mid(7), info, withCover);
        if (opus && packets[1].startsWith("OpusTags")) readVorbisComments(packets[1].mid(8), info, withCover);
    }
    // The length: the last page's granule position.
    const qint64 tail = std::max<qint64>(0, f.size() - 64 * 1024);
    f.seek(tail);
    const QByteArray end = f.read(64 * 1024);
    const qsizetype last = end.lastIndexOf("OggS");
    if (last >= 0 && last + 14 <= end.size() && rate) {
        qint64 granule = 0;
        for (int k = 7; k >= 0; --k) granule = granule << 8 | uchar(end[last + 6 + k]);
        info->seconds = double(granule - preSkip) / rate;
    }
    return true;
}

// --- MP4 (M4A) ---

void readIlst(QFile &f, qint64 from, qint64 to, Info *info, bool withCover)
{
    qint64 at = from;
    while (at + 8 <= to) {
        f.seek(at);
        const QByteArray h = f.read(8);
        const qint64 size = be32(h.constData());
        if (size < 8 || at + size > to) break;
        const QByteArray name = h.mid(4, 4);
        // Its 'data' child: 8 bytes of header, 8 of type and locale, then the value.
        const QByteArray d = f.read(16);
        if (d.mid(4, 4) == "data") {
            const qint64 len = qint64(be32(d.constData())) - 16;
            if (name == "covr") {
                if (info->cover.isEmpty()) info->cover = withCover ? f.read(len) : QByteArray("1");
            } else if (len > 0 && len < 1 << 20) {
                const QByteArray v = f.read(len);
                const QString s = QString::fromUtf8(v);
                if (name == "\xa9nam") info->title = s;
                else if (name == "\xa9" "ART") info->artist = s;
                else if (name == "\xa9" "alb") info->album = s;
                else if (name == "aART") info->albumArtist = s;
                else if (name == "\xa9gen") info->genre = s;
                else if (name == "\xa9" "day") info->year = leadingNumber(s.left(4));
                else if (name == "trkn" && v.size() >= 4) info->track = be16(v.constData() + 2);
                else if (name == "disk" && v.size() >= 4) info->disc = be16(v.constData() + 2);
            }
        }
        at += size;
    }
}

void walkAtoms(QFile &f, qint64 from, qint64 to, Info *info, bool withCover, int depth)
{
    qint64 at = from;
    while (at + 8 <= to && depth < 8) {
        f.seek(at);
        const QByteArray h = f.read(8);
        if (h.size() < 8) return;
        qint64 size = be32(h.constData());
        qint64 headLen = 8;
        if (size == 1) { const QByteArray x = f.read(8); size = qint64(be32(x.constData())) << 32 | be32(x.constData() + 4); headLen = 16; }
        else if (size == 0) size = to - at;
        if (size < headLen || at + size > to) return;
        const QByteArray name = h.mid(4, 4);
        if (name == "moov" || name == "udta" || name == "trak" || name == "mdia")
            walkAtoms(f, at + headLen, at + size, info, withCover, depth + 1);
        else if (name == "meta")
            walkAtoms(f, at + headLen + 4, at + size, info, withCover, depth + 1); // version and flags first
        else if (name == "ilst")
            readIlst(f, at + headLen, at + size, info, withCover);
        else if (name == "mvhd") {
            const QByteArray m = f.read(32);
            if (m.size() >= 32) {
                const bool v1 = m[0] == 1;
                const quint32 scale = be32(m.constData() + (v1 ? 20 : 12));
                const quint64 dur = v1 ? (quint64(be32(m.constData() + 24)) << 32 | be32(m.constData() + 28)) : be32(m.constData() + 16);
                if (scale) info->seconds = double(dur) / scale;
            }
        }
        at += size;
    }
}

// --- WAV ---

bool readWav(QFile &f, Info *info, bool withCover)
{
    f.seek(0);
    const QByteArray h = f.read(12);
    if (!h.startsWith("RIFF") || h.mid(8, 4) != "WAVE") return false;
    quint32 byteRate = 0;
    qint64 at = 12;
    while (at + 8 <= f.size()) {
        f.seek(at);
        const QByteArray c = f.read(8);
        if (c.size() < 8) break;
        const QByteArray id = c.left(4);
        const quint32 len = le32(c.constData() + 4);
        if (id == "fmt " && len >= 16) {
            const QByteArray fmt = f.read(16);
            byteRate = le32(fmt.constData() + 8);
        } else if (id == "data") {
            if (byteRate) info->seconds = double(std::min<qint64>(len, f.size() - at - 8)) / byteRate;
        } else if (id == "LIST" && len >= 4 && len < 1 << 20) {
            const QByteArray list = f.read(len);
            if (list.startsWith("INFO")) {
                qsizetype p = 4;
                while (p + 8 <= list.size()) {
                    const QByteArray sid = list.mid(p, 4);
                    const quint32 sl = le32(list.constData() + p + 4);
                    const QString v = QString::fromUtf8(list.mid(p + 8, sl)).section(QChar(0), 0, 0).trimmed();
                    if (sid == "INAM") info->title = v;
                    else if (sid == "IART") info->artist = v;
                    else if (sid == "IPRD") info->album = v;
                    else if (sid == "IGNR") info->genre = v;
                    else if (sid == "ICRD") info->year = leadingNumber(v.left(4));
                    else if (sid == "IPRT" || sid == "ITRK") info->track = leadingNumber(v);
                    p += 8 + sl + (sl & 1);
                }
            }
        } else if (id == "id3 " || id == "ID3 ") {
            readId3(f, at + 8, info, withCover);
        }
        at += 8 + len + (len & 1);
    }
    return true;
}

} // namespace

bool isAudio(const QString &fileName)
{
    static const QStringList exts = {"mp3", "m4a", "mp4", "aac", "flac", "ogg", "oga", "opus", "wav"};
    return exts.contains(QFileInfo(fileName).suffix().toLower());
}

bool read(const QString &path, Info *info, bool withCover)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return false;
    const QByteArray head = f.read(12);
    bool ok = true;
    if (head.startsWith("RIFF")) {
        ok = readWav(f, info, withCover);
    } else if (head.startsWith("fLaC")) {
        ok = readFlac(f, 0, info, withCover);
    } else if (head.startsWith("OggS")) {
        ok = readOgg(f, info, withCover);
    } else if (head.mid(4, 4) == "ftyp") {
        walkAtoms(f, 0, f.size(), info, withCover, 0);
    } else {
        // MP3 (or FLAC) after an ID3 tag, or a bare MP3.
        const qint64 id3 = readId3(f, 0, info, withCover);
        f.seek(id3);
        if (f.read(4) == "fLaC") ok = readFlac(f, id3, info, withCover);
        else { info->seconds = mp3Seconds(f, id3); readId3v1(f, info); }
    }
    if (info->title.isEmpty()) info->title = QFileInfo(path).completeBaseName();
    return ok;
}

} // namespace Tags
