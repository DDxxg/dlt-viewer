// SPDX-License-Identifier: MPL-2.0
#include <QtTest>
#include <QDir>
#include <QPainter>
#include <QStandardItemModel>
#include <QStyle>
#include <QStyleFactory>
#include <QTableView>
#include <QtMath>
#include "columnfilterheader.h"

class HeaderPaintTest : public QObject
{
    Q_OBJECT
private slots:
    void continuousBackgroundAndVisibleFunnel_data()
    {
        QTest::addColumn<QString>("styleName");
        QTest::addColumn<int>("theme");
        QTest::addColumn<qreal>("scale");
        for (const auto &style : QStyleFactory::keys())
            for (int theme = 0; theme != 3; ++theme)
                for (qreal scale : {1.0, 1.5, 2.0}) {
                    const QByteArray name = QString("%1-theme%2-scale%3").arg(style).arg(theme).arg(scale).toLatin1();
                    QTest::newRow(name.constData()) << style << theme << scale;
                }
    }
    void continuousBackgroundAndVisibleFunnel()
    {
        QFETCH(QString, styleName);
        QFETCH(int, theme);
        QFETCH(qreal, scale);
        QScopedPointer<QStyle> style(QStyleFactory::create(styleName));
        QTableView table;
        table.setFont(QFont("Segoe UI", 10));
        QStandardItemModel model(2, 3);
        model.setHorizontalHeaderLabels({"Timestamp", "SessionId", "Subtype"});
        table.setStyle(style.data());
        table.setStyleSheet(theme == 2 ?
            "QHeaderView::section { background: #20252b; color: #f0f0f0; border: 1px solid #48505a; }" :
            "QTableView:focus { border-color:lightgray; border-style:solid; border-width:1px; }");
        table.setModel(&model);
        auto *header = new ColumnFilterHeader(&table);
        table.setHorizontalHeader(header);
        header->setStyle(style.data());
        if (theme == 1) {
            // A model background must also cover the area behind the funnel.
            for (int column = 0; column != 3; ++column)
                model.setHeaderData(column, Qt::Horizontal, QBrush(QColor("#e8f4fa")), Qt::BackgroundRole);
        }
        header->setFixedHeight(38);
        for (int column = 0; column != 3; ++column) header->resizeSection(column, 150);
        header->setActiveColumns({1});
        table.resize(480, 150);
        table.show();
        QCoreApplication::processEvents();

        QImage image(QSize(qCeil(header->viewport()->width() * scale), qCeil(header->height() * scale)), QImage::Format_ARGB32_Premultiplied);
        image.setDevicePixelRatio(scale);
        image.fill(Qt::magenta);
        QPainter painter(&image);
        header->viewport()->render(&painter);
        painter.end();
        const QString output = qEnvironmentVariable("DLT_HEADER_RENDER_DIR");
        if (!output.isEmpty()) {
            QVERIFY(QDir().mkpath(output));
            QVERIFY(image.save(QDir(output).filePath(QString::fromLatin1(QTest::currentDataTag()) + ".png")));
        }
        const auto colorAt = [&](int x, int y) { return image.pixelColor(qFloor(x * scale), qFloor(y * scale)); };
        for (int column = 0; column != 3; ++column) {
            const int left = header->sectionViewportPosition(column);
            const int right = left + header->sectionSize(column) - 1;
            // Away from text/icon and native borders, the column is one surface.
            QCOMPARE(colorAt(right - 6, 5), colorAt(left + 8, 5));
        }
        int blue = 0;
        const int right = header->sectionViewportPosition(1) + header->sectionSize(1) - 1;
        for (int y = 8; y < 31; ++y)
            for (int x = right - 18; x < right - 2; ++x) {
                const QColor color = colorAt(x, y);
                if (color.blue() > 150 && color.blue() > color.red() + 70 && color.green() > 60) ++blue;
            }
        QVERIFY2(blue > 20, "The active funnel must be visible, not clipped by the native header painter");
    }
};

QTEST_MAIN(HeaderPaintTest)
#include "headerpaint_test.moc"
