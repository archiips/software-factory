#include "media.hpp"
#include "secrets.hpp"
#import <AVFoundation/AVFoundation.h>
#import <AppKit/AppKit.h>
#import <ImageIO/ImageIO.h>
#import <PDFKit/PDFKit.h>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStringDecoder>
#import <Speech/Speech.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#include <algorithm>
#include <cmath>
namespace live {
namespace {
constexpr int widest = 1600;
constexpr int most = 8;
constexpr qsizetype longest = 200000;
NSURL *url(const QString &path) {
    return [NSURL fileURLWithPath:path.toNSString()];
}
bool keep(CGImageRef image, const QString &path) {
    if (!image)
        return false;
    auto *to = CGImageDestinationCreateWithURL((__bridge CFURLRef)url(path),
                                               (__bridge CFStringRef)UTTypePNG.identifier, 1, nullptr);
    if (!to)
        return false;
    CGImageDestinationAddImage(to, image, nullptr);
    const bool saved = CGImageDestinationFinalize(to);
    CFRelease(to);
    return saved;
}
bool keep(const QString &text, const QString &path) {
    QFile file(path);
    const auto bytes = hush(text.left(longest)).toUtf8();
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
}
QString clock(double seconds) {
    const int whole = int(seconds);
    return QString("%1:%2").arg(whole / 60).arg(whole % 60, 2, 10, QChar('0'));
}
CGImageRef paint(CGRect box, void (^draw)(CGContextRef)) {
    const auto scale = std::min(2.0, widest / std::max(box.size.width, box.size.height));
    const auto wide = size_t(std::max(1.0, box.size.width * scale));
    const auto high = size_t(std::max(1.0, box.size.height * scale));
    auto *space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto *on = CGBitmapContextCreate(nullptr, wide, high, 8, 0, space,
                                     uint32_t(kCGImageAlphaPremultipliedLast));
    CGColorSpaceRelease(space);
    if (!on)
        return nullptr;
    CGContextSetRGBFillColor(on, 1, 1, 1, 1);
    CGContextFillRect(on, CGRectMake(0, 0, double(wide), double(high)));
    CGContextScaleCTM(on, scale, scale);
    CGContextTranslateCTM(on, -box.origin.x, -box.origin.y);
    draw(on);
    auto *image = CGBitmapContextCreateImage(on);
    CGContextRelease(on);
    return image;
}
void picture(const QString &file, const QString &folder, Taken &taken) {
    auto *from = CGImageSourceCreateWithURL((__bridge CFURLRef)url(file), nullptr);
    if (!from)
        return;
    NSDictionary *wanted = @{
        (id)kCGImageSourceCreateThumbnailFromImageAlways : @YES,
        (id)kCGImageSourceCreateThumbnailWithTransform : @YES,
        (id)kCGImageSourceThumbnailMaxPixelSize : @(widest)
    };
    auto *image = CGImageSourceCreateThumbnailAtIndex(from, 0, (__bridge CFDictionaryRef)wanted);
    if (keep(image, folder + "/picture.png"))
        taken.files << "picture.png";
    CGImageRelease(image);
    CFRelease(from);
}
void drawing(const QString &file, const QString &folder, Taken &taken) {
    NSImage *image = [[NSImage alloc] initWithContentsOfURL:url(file)];
    if (!image || image.size.width < 1 || image.size.height < 1)
        return;
    const auto box = CGRectMake(0, 0, image.size.width, image.size.height);
    auto *drawn = paint(box, ^(CGContextRef on) {
      [NSGraphicsContext saveGraphicsState];
      NSGraphicsContext.currentContext = [NSGraphicsContext graphicsContextWithCGContext:on flipped:NO];
      [image drawInRect:box];
      [NSGraphicsContext restoreGraphicsState];
    });
    if (keep(drawn, folder + "/picture.png"))
        taken.files << "picture.png";
    CGImageRelease(drawn);
}
void pages(const QString &file, const QString &folder, Taken &taken) {
    PDFDocument *paper = [[PDFDocument alloc] initWithURL:url(file)];
    if (!paper || paper.isLocked) {
        taken.problem = paper ? "It's locked with a password." : "It couldn't be opened.";
        return;
    }
    const int count = int(paper.pageCount);
    for (int i = 0; i < std::min(count, most); ++i) {
        PDFPage *page = [paper pageAtIndex:NSUInteger(i)];
        const auto box = [page boundsForBox:kPDFDisplayBoxCropBox];
        auto *drawn = paint(CGRectMake(0, 0, box.size.width, box.size.height), ^(CGContextRef on) {
          [page drawWithBox:kPDFDisplayBoxCropBox toContext:on];
        });
        const auto name = QString("page-%1.png").arg(i + 1);
        if (keep(drawn, folder + "/" + name))
            taken.files << name;
        CGImageRelease(drawn);
    }
    const auto text = QString::fromNSString(paper.string ?: @"").trimmed();
    if (!text.isEmpty() && keep(text, folder + "/words.txt"))
        taken.files << "words.txt";
    taken.note = count > most ? QString("Pictures of the first %1 of %2 pages").arg(most).arg(count)
                              : QString(count == 1 ? "%1 page" : "%1 pages").arg(count);
}
QString heard(const QString &sound, QString &why) {
    if (![NSBundle.mainBundle objectForInfoDictionaryKey:@"NSSpeechRecognitionUsageDescription"]) {
        why = "the words couldn't be read here";
        return {};
    }
    auto *wait = dispatch_semaphore_create(0);
    __block bool allowed = false;
    [SFSpeechRecognizer requestAuthorization:^(SFSpeechRecognizerAuthorizationStatus status) {
      allowed = status == SFSpeechRecognizerAuthorizationStatusAuthorized;
      dispatch_semaphore_signal(wait);
    }];
    if (dispatch_semaphore_wait(wait, dispatch_time(DISPATCH_TIME_NOW, 120 * NSEC_PER_SEC)) ||
        !allowed) {
        why = "macOS hasn't let the app turn speech into words";
        return {};
    }
    SFSpeechRecognizer *ear = [[SFSpeechRecognizer alloc] init];
    if (!ear.supportsOnDeviceRecognition) {
        why = "this Mac can't turn speech into words by itself";
        return {};
    }
    ear.queue = [[NSOperationQueue alloc] init];
    SFSpeechURLRecognitionRequest *ask = [[SFSpeechURLRecognitionRequest alloc] initWithURL:url(sound)];
    ask.requiresOnDeviceRecognition = YES;
    ask.shouldReportPartialResults = NO;
    ask.addsPunctuation = YES;
    __block NSString *words = nil;
    __block bool over = false;
    SFSpeechRecognitionTask *task =
        [ear recognitionTaskWithRequest:ask
                          resultHandler:^(SFSpeechRecognitionResult *result, NSError *error) {
                            if (over || (!error && !result.isFinal))
                                return;
                            over = true;
                            words = result.bestTranscription.formattedString;
                            dispatch_semaphore_signal(wait);
                          }];
    if (dispatch_semaphore_wait(wait, dispatch_time(DISPATCH_TIME_NOW, 300 * NSEC_PER_SEC)))
        [task cancel];
    const auto text = QString::fromNSString(words ?: @"").trimmed();
    if (text.isEmpty())
        why = "no speech was found";
    return text;
}
void recording(const QString &file, const QString &folder, Taken &taken) {
    AVURLAsset *asset = [AVURLAsset URLAssetWithURL:url(file) options:nil];
    auto *wait = dispatch_semaphore_create(0);
    __block bool moving = false;
    __block bool sounding = false;
    [asset loadTracksWithMediaType:AVMediaTypeVideo
                 completionHandler:^(NSArray<AVAssetTrack *> *tracks, NSError *) {
                   moving = tracks.count > 0;
                   dispatch_semaphore_signal(wait);
                 }];
    dispatch_semaphore_wait(wait, dispatch_time(DISPATCH_TIME_NOW, 30 * NSEC_PER_SEC));
    [asset loadTracksWithMediaType:AVMediaTypeAudio
                 completionHandler:^(NSArray<AVAssetTrack *> *tracks, NSError *) {
                   sounding = tracks.count > 0;
                   dispatch_semaphore_signal(wait);
                 }];
    dispatch_semaphore_wait(wait, dispatch_time(DISPATCH_TIME_NOW, 30 * NSEC_PER_SEC));
    if (!moving && !sounding)
        return;
    __block double length = 0;
    [asset loadValuesAsynchronouslyForKeys:@[ @"duration" ]
                         completionHandler:^{
                           length = CMTimeGetSeconds(asset.duration);
                           dispatch_semaphore_signal(wait);
                         }];
    dispatch_semaphore_wait(wait, dispatch_time(DISPATCH_TIME_NOW, 30 * NSEC_PER_SEC));
    if (!std::isfinite(length) || length <= 0)
        return;
    QStringList parts;
    if (moving) {
        taken.kind = "video";
        AVAssetImageGenerator *still = [AVAssetImageGenerator assetImageGeneratorWithAsset:asset];
        still.appliesPreferredTrackTransform = YES;
        still.maximumSize = CGSizeMake(1280, 1280);
        const int count = std::clamp(int(length), 1, most);
        for (int i = 0; i < count; ++i) {
            const double at = length * (i + 0.5) / count;
            __block CGImageRef image = nullptr;
            [still generateCGImageAsynchronouslyForTime:CMTimeMakeWithSeconds(at, 600)
                                      completionHandler:^(CGImageRef made, CMTime, NSError *) {
                                        image = CGImageRetain(made);
                                        dispatch_semaphore_signal(wait);
                                      }];
            dispatch_semaphore_wait(wait, DISPATCH_TIME_FOREVER);
            const auto name = QString("still-%1-at-%2.png").arg(i + 1).arg(clock(at).replace(':', '-'));
            if (keep(image, folder + "/" + name))
                taken.files << name;
            CGImageRelease(image);
        }
        parts << QString("%1 stills").arg(taken.files.size());
    } else
        taken.kind = "sound";
    if (sounding) {
        const auto sound = folder + "/sound.m4a";
        AVAssetExportSession *out =
            [AVAssetExportSession exportSessionWithAsset:asset presetName:AVAssetExportPresetAppleM4A];
        out.timeRange = CMTimeRangeMake(kCMTimeZero, CMTimeMakeWithSeconds(std::min(length, 600.0), 600));
        __block bool made = false;
        out.outputURL = url(sound);
        out.outputFileType = AVFileTypeAppleM4A;
        [out exportAsynchronouslyWithCompletionHandler:^{
          made = out.status == AVAssetExportSessionStatusCompleted;
          dispatch_semaphore_signal(wait);
        }];
        dispatch_semaphore_wait(wait, dispatch_time(DISPATCH_TIME_NOW, 120 * NSEC_PER_SEC));
        QString why = "the sound couldn't be read";
        const auto words = made ? heard(sound, why) : QString();
        QFile::remove(sound);
        if (!words.isEmpty() && keep(words, folder + "/words.txt")) {
            taken.files << "words.txt";
            parts << (length > 600 ? "the words from the first 10 minutes" : "the words said");
        } else
            parts << why;
    }
    taken.note = clock(length) + " long, " + parts.join(", ");
    if (taken.files.isEmpty())
        taken.problem = "Nothing could be read from it: " + parts.join(", ") + ".";
}
void writing(const QString &file, const QString &folder, UTType *type, Taken &taken) {
    NSDictionary *kinds = @{
        @"org.openxmlformats.wordprocessingml.document" : NSOfficeOpenXMLTextDocumentType,
        @"com.microsoft.word.doc" : NSDocFormatTextDocumentType,
        @"public.rtf" : NSRTFTextDocumentType
    };
    QString text;
    if (NSString *kind = kinds[type.identifier ?: @""]) {
        NSAttributedString *rich =
            [[NSAttributedString alloc] initWithURL:url(file)
                                            options:@{NSDocumentTypeDocumentAttribute : kind}
                                 documentAttributes:nil
                                              error:nil];
        text = QString::fromNSString(rich.string ?: @"");
    } else {
        QFile from(file);
        if (!from.open(QIODevice::ReadOnly))
            return;
        const auto bytes = from.read(longest * 4);
        QStringDecoder decoder(QStringDecoder::Utf8);
        text = decoder(bytes);
        if (bytes.contains('\0') || (decoder.hasError() && from.atEnd()))
            return;
    }
    if (text.trimmed().isEmpty())
        return;
    if (keep(text, folder + "/words.txt")) {
        taken.files << "words.txt";
        taken.note = text.size() > longest ? "Only the first part was kept" : "";
    }
}
}
QStringList pasted(const QString &folder) {
    @autoreleasepool {
        NSPasteboard *board = NSPasteboard.generalPasteboard;
        QStringList files;
        for (NSURL *one in [board readObjectsForClasses:@[ NSURL.class ]
                                                options:@{NSPasteboardURLReadingFileURLsOnlyKey : @YES}])
            files << QString::fromNSString(one.path);
        if (!files.isEmpty() || [board stringForType:NSPasteboardTypeString])
            return files;
        NSImage *image = [[NSImage alloc] initWithPasteboard:board];
        const auto place = folder + "/" + QString::number(board.changeCount);
        const auto path = place + "/Pasted picture.png";
        if (image && QDir().mkpath(place) &&
            keep([image CGImageForProposedRect:nil context:nil hints:nil], path))
            files << path;
        return files;
    }
}
Taken take(const QString &file, const QString &folder) {
    @autoreleasepool {
        const QFileInfo info(file);
        Taken taken{.kind = "", .name = info.fileName(), .note = "", .problem = "", .files = {}};
        if (!info.isFile() || !info.isReadable())
            taken.problem = "It couldn't be opened.";
        else if (concealed(info.fileName()))
            taken.problem = "It looks like it holds passwords or keys.";
        else if (info.size() > qint64(2) * 1024 * 1024 * 1024)
            taken.problem = "It's bigger than 2 GB.";
        if (!taken.problem.isEmpty() || !QDir().mkpath(folder))
            return taken;
        UTType *type = [UTType typeWithFilenameExtension:info.suffix().toLower().toNSString()];
        if ([type conformsToType:UTTypeSVG]) {
            taken.kind = "picture";
            drawing(file, folder, taken);
            if (QFile::copy(file, folder + "/drawing.svg"))
                taken.files << "drawing.svg";
        } else if ([type conformsToType:UTTypeImage]) {
            taken.kind = "picture";
            picture(file, folder, taken);
        } else if ([type conformsToType:UTTypePDF]) {
            taken.kind = "document";
            pages(file, folder, taken);
        } else if ([type conformsToType:UTTypeAudiovisualContent])
            recording(file, folder, taken);
        else if ([type conformsToType:UTTypeFont]) {
            taken.kind = "font";
            const auto name = "font." + info.suffix().toLower();
            if (QFile::copy(file, folder + "/" + name))
                taken.files << name;
        } else {
            taken.kind = "document";
            writing(file, folder, type, taken);
        }
        if (taken.files.isEmpty() && taken.problem.isEmpty())
            taken.problem = "Bots can't read this kind of file.";
        return taken;
    }
}
}
