#include <QCoreApplication>
#include <QImage>
#include <QBuffer>
#import <AppKit/AppKit.h>

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    const QString mode = app.arguments().value(1);
    @autoreleasepool {
        NSPasteboard* board = NSPasteboard.generalPasteboard;
        [board clearContents];
        if (mode == "image" || mode == "large-image") {
            QImage image(mode == "image" ? QSize(32, 32) : QSize(4096, 4096), QImage::Format_RGB32);
            image.fill(Qt::red);
            QByteArray bytes;
            QBuffer buffer(&bytes);
            buffer.open(QIODevice::WriteOnly);
            if (!image.save(&buffer, "PNG")) return 2;
            return [board setData:[NSData dataWithBytes:bytes.constData() length:bytes.size()]
                           forType:NSPasteboardTypePNG] ? 0 : 3;
        }
        NSString* value = mode == "oversize" ? [@"x" stringByPaddingToLength:40000 withString:@"x" startingAtIndex:0]
                                              : @"ClipIt native test 🐧";
        if (![board setString:value forType:NSPasteboardTypeString]) return 4;
        if (mode == "concealed")
            [board setData:[NSData data] forType:@"org.nspasteboard.ConcealedType"];
    }
    return 0;
}
