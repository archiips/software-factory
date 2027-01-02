#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickRenderControl>
#include <QQuickRenderTarget>
#include <QQuickWindow>
#include <memory>
#include <private/qrhi_p.h>

namespace {
QImage badge(const QImage &portrait, int shot) {
    constexpr int side = 192;
    constexpr int reach = 540;
    constexpr QPoint heads[] = {{420, 250}, {420, 262}, {420, 262}, {440, 275}, {420, 262}, {420, 262}};
    const QPoint corner = heads[shot] - QPoint(reach / 2, reach / 2);
    QImage round(side, side, QImage::Format_ARGB32_Premultiplied);
    round.fill(Qt::transparent);
    QPainter painter(&round);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    QPainterPath circle;
    circle.addEllipse(round.rect());
    painter.setClipPath(circle);
    const QImage head = portrait.copy(QRect(corner, QSize(reach, reach)))
                            .scaled(round.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    painter.drawImage(0, 0, head);
    return round;
}
} // namespace

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    if (app.arguments().size() != 3)
        qFatal("Usage: portraits <portraits.qml> <output folder>");
    constexpr QSize size(840, 840);
    QQuickRenderControl control;
    QQuickWindow window(&control);
    window.setColor(Qt::transparent);
    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl::fromLocalFile(app.arguments()[1]));
    std::unique_ptr<QObject> sheet(component.create());
    auto *item = qobject_cast<QQuickItem *>(sheet.get());
    if (!item)
        qFatal("%s", qPrintable(component.errorString()));
    item->setParentItem(window.contentItem());
    window.setGeometry(0, 0, size.width(), size.height());
    if (!control.initialize())
        qFatal("The graphics device is unavailable");
    QRhi *rhi = control.rhi();
    std::unique_ptr<QRhiTexture> texture(rhi->newTexture(
        QRhiTexture::RGBA8, size, 1, QRhiTexture::RenderTarget | QRhiTexture::UsedAsTransferSource));
    std::unique_ptr<QRhiRenderBuffer> depth(rhi->newRenderBuffer(QRhiRenderBuffer::DepthStencil, size));
    if (!texture->create() || !depth->create())
        qFatal("The picture buffers could not be created");
    QRhiTextureRenderTargetDescription description(QRhiColorAttachment(texture.get()));
    description.setDepthStencilBuffer(depth.get());
    std::unique_ptr<QRhiTextureRenderTarget> target(rhi->newTextureRenderTarget(description));
    std::unique_ptr<QRhiRenderPassDescriptor> pass(target->newCompatibleRenderPassDescriptor());
    target->setRenderPassDescriptor(pass.get());
    if (!target->create())
        qFatal("The picture target could not be created");
    window.setRenderTarget(QQuickRenderTarget::fromRhiRenderTarget(target.get()));
    for (int shot = 0; shot < 7; ++shot) {
        item->setProperty("shot", shot);
        QImage picture;
        for (int frame = 0; frame < 4; ++frame) {
            app.processEvents();
            control.polishItems();
            control.beginFrame();
            control.sync();
            control.render();
            QRhiReadbackResult read;
            auto *batch = rhi->nextResourceUpdateBatch();
            batch->readBackTexture({texture.get()}, &read);
            control.commandBuffer()->resourceUpdate(batch);
            control.endFrame();
            rhi->finish();
            picture = QImage(reinterpret_cast<const uchar *>(read.data.constData()), size.width(),
                             size.height(), QImage::Format_RGBA8888_Premultiplied)
                          .copy();
        }
        const QString name = shot == 6 ? "desk" : QString::number(shot);
        if (!picture.save(app.arguments()[2] + "/" + name + ".png"))
            qFatal("A picture could not be saved");
        if (shot < 6 && !badge(picture, shot).save(app.arguments()[2] + "/face" + name + ".png"))
            qFatal("A badge could not be saved");
    }
    window.setRenderTarget({});
    sheet.reset();
}
