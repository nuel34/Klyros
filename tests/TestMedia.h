#pragma once

#include <QFile>
#include <QProcess>
#include <QString>

// Makes a clip with two audio tracks, subtitles and chapters, so the tests need
// no media files in the repository. Returns false if ffmpeg could not.
inline bool makeClip(const QString &folder, const QString &name, int seconds = 20)
{
    QFile subtitles(folder + "/source.srt.txt");
    QFile chapters(folder + "/source.ffmeta");
    if (!subtitles.open(QIODevice::WriteOnly) || !chapters.open(QIODevice::WriteOnly))
        return false;
    subtitles.write("1\n00:00:00,000 --> 00:00:19,000\nHello from Playfern\n");
    chapters.write(";FFMETADATA1\n[CHAPTER]\nTIMEBASE=1/1\nSTART=0\nEND=8\ntitle=Opening\n"
                   "[CHAPTER]\nTIMEBASE=1/1\nSTART=8\nEND=20\ntitle=Middle\n");
    subtitles.close();
    chapters.close();
    const QString length = QString::number(seconds);
    QProcess ffmpeg;
    ffmpeg.start("ffmpeg", {"-v", "error", "-y",
        "-f", "lavfi", "-i", "testsrc2=s=640x360:r=25:d=" + length,
        "-f", "lavfi", "-i", "sine=f=440:d=" + length, "-f", "lavfi", "-i", "sine=f=880:d=" + length,
        "-f", "srt", "-i", subtitles.fileName(), "-f", "ffmetadata", "-i", chapters.fileName(),
        "-map", "0", "-map", "1", "-map", "2", "-map", "3", "-map_metadata", "4", "-map_chapters", "4",
        "-c:v", "libx264", "-preset", "ultrafast", "-pix_fmt", "yuv420p", "-g", "25", "-c:a", "aac", "-c:s", "srt",
        "-metadata:s:a:0", "language=eng", "-metadata:s:a:1", "language=fra", folder + "/" + name});
    return ffmpeg.waitForFinished(30000) && ffmpeg.exitCode() == 0;
}
