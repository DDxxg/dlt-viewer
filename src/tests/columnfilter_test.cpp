// SPDX-License-Identifier: MPL-2.0
#include <QtTest>
#include <QStandardItemModel>
#include <QTemporaryFile>
#include <QtEndian>
#include "columnfilterheader.h"
#include "columnfilterdialog.h"
#include <QListWidget>
#include <QLineEdit>
#include <QPushButton>
#include "qdltcolumnfilter.h"
#include "qdltfilterlist.h"
#include "qdltfile.h"
#include "qdltlrucache.hpp"
#include "dltfileindexer.h"

class ColumnFilterTest : public QObject
{
    Q_OBJECT
private slots:
    void exactSessionId()
    {
        QDltMsg msg;
        msg.setSessionid(4099);
        QDltColumnFilter filter;
        filter.selections[FieldNames::SessionId] = {"4099"};
        QVERIFY(filter.matches(msg));
        msg.setSessionid(40999);
        QVERIFY(!filter.matches(msg));
        msg.setSessionid(0xffffffffu);
        QCOMPARE(QDltColumnFilter::value(msg, FieldNames::SessionId), QString("4294967295"));
        filter.selections[FieldNames::SessionId] = {"4294967295"};
        QVERIFY(filter.matches(msg));
        msg.setSessionName("Friendly name");
        QVERIFY(filter.matches(msg)); // Name is not the session ID.
    }
    void combineColumns()
    {
        QDltColumnFilter filter;
        filter.selections[FieldNames::SessionId] = {"4099", "4103"};
        filter.selections[FieldNames::ContextId] = {"SYS2"};
        QDltMsg msg;
        msg.setSessionid(4103);
        msg.setCtid("SYS2");
        QVERIFY(filter.matches(msg));
        msg.setCtid("SYS0");
        QVERIFY(!filter.matches(msg));
        filter.selections.remove(FieldNames::ContextId);
        QVERIFY(filter.matches(msg));
    }
    void emptyAndBlank()
    {
        QDltColumnFilter filter;
        QDltMsg msg;
        QVERIFY(filter.matches(msg));
        filter.selections[FieldNames::EcuId] = {};
        QVERIFY(!filter.matches(msg));
        filter.selections[FieldNames::EcuId] = {""};
        msg.setEcuid("");
        QVERIFY(filter.matches(msg));
        msg.setEcuid("ECU1");
        QVERIFY(!filter.matches(msg));
    }
    void preserveFilterCompositionAndCache()
    {
        QDltFilterList filters;
        const auto originalHash = filters.createMD5();
        filters.columnFilter.selections[FieldNames::SessionId] = {"4099", "4103"};
        const auto filteredHash = filters.createMD5();
        QVERIFY(filteredHash != originalHash);
        QDltFilterList copy = filters;
        QCOMPARE(copy.createMD5(), filteredHash);
        copy = copy; // Self-assignment is safe.
        QCOMPARE(copy.createMD5(), filteredHash);
        auto *negative = new QDltFilter;
        negative->type = QDltFilter::negative;
        negative->enableFilter = true;
        negative->enableCtid = true;
        negative->ctid = "SYS0";
        filters.addFilter(negative);
        filters.updateSortedFilter();
        QDltMsg msg;
        msg.setSessionid(4099);
        msg.setCtid("SYS2");
        QVERIFY(filters.checkFilter(msg));
        msg.setCtid("SYS0");
        QVERIFY(!filters.checkFilter(msg));
        msg.setCtid("SYS2");
        msg.setSessionid(40999);
        QVERIFY(!filters.checkFilter(msg));
        copy.clearFilter();
        QVERIFY(copy.isEmpty());
        QCOMPARE(copy.createMD5(), originalHash);
    }
    void rowMappingAndMarkers()
    {
        QTemporaryFile file;
        QVERIFY(file.open());
        // Three small, synthetic DLTv1 frames carrying a session ID.
        for (quint32 session : {4098u, 4099u, 4100u}) {
            QByteArray storage = QByteArray::fromHex("444c5401000000000000000045435531");
            QByteArray frame = QByteArray::fromHex("2d00001245435531000000004100544553544d41494e");
            // standard(4)+ECU(4)+session(4)+extended(10)=22 bytes
            frame[2] = 0; frame[3] = 22;
            qToBigEndian(session, reinterpret_cast<uchar *>(frame.data() + 8));
            file.write(storage + frame);
        }
        file.flush();
        QDltFile logs;
        QVERIFY(logs.open(file.fileName()));
        QVERIFY(logs.createIndex());
        QCOMPARE(logs.size(), 3);
        QDltFilterList filters;
        filters.columnFilter.selections[FieldNames::SessionId] = {"4099"};
        logs.setFilterList(filters);
        logs.enableFilter(true);
        QVector<qint64> selected;
        for (int index = 0; index < logs.size(); ++index) {
            QDltMsg msg;
            QVERIFY(logs.getMsg(index, msg));
            if (filters.checkFilter(msg)) selected.append(index);
        }
        logs.setIndexFilter(selected);
        logs.setManualMarkerIndices({0});
        QCOMPARE(logs.sizeFilter(), 1);
        QCOMPARE(logs.getMsgFilterPos(0), 1);
        QCOMPARE(logs.getMsgFilterPos(1), -1);
        QDltMsg visible;
        QVERIFY(visible.setMsg(logs.getMsgFilter(0), true));
        QCOMPARE(visible.getSessionid(), 4099u);

        QDltPluginManager plugins;
        QDltDefaultFilter defaults;
        DltFileIndexer indexer(&logs, &plugins, &defaults);
        indexer.setPluginsEnabled(false);
        indexer.setFiltersEnabled(true);
        indexer.setFilterCacheEnabled(false);
        indexer.setMultithreaded(false);
        indexer.setMode(DltFileIndexer::modeFilter);
        indexer.run();
        QCOMPARE(logs.sizeFilter(), 1);
        QCOMPARE(logs.getMsgFilterPos(0), 1);
        filters.columnFilter.selections[FieldNames::SessionId] = {"4100"};
        logs.setFilterList(filters);
        indexer.run();
        QCOMPARE(logs.sizeFilter(), 1);
        QCOMPARE(logs.getMsgFilterPos(0), 2);
        filters.columnFilter.selections[FieldNames::SessionId] = {};
        logs.setFilterList(filters);
        indexer.run();
        QCOMPARE(logs.sizeFilter(), 0);
        filters.columnFilter.selections.clear();
        logs.setFilterList(filters);
        indexer.run();
        QCOMPARE(logs.sizeFilter(), 3);
        logs.close();
    }
    void realFileIndexer()
    {
        const QString input = qEnvironmentVariable("DLT_COLUMN_TEST_LOG");
        if (input.isEmpty()) QSKIP("Optional authorized local DLT not provided; no real data is bundled");
        QDltFile logs;
        QVERIFY(logs.open(input));
        QVERIFY(logs.createIndex());
        QVERIFY(logs.size() > 0);
        QMap<quint32, QVector<qint64>> expected;
        for (int index = 0; index < logs.size(); ++index) {
            QDltMsg msg;
            QVERIFY(logs.getMsg(index, msg));
            expected[msg.getSessionid()].append(index);
        }
        QDltPluginManager plugins;
        QDltDefaultFilter defaults;
        DltFileIndexer indexer(&logs, &plugins, &defaults);
        indexer.setPluginsEnabled(false);
        indexer.setFiltersEnabled(true);
        indexer.setFilterCacheEnabled(false);
        indexer.setMultithreaded(false);
        indexer.setMode(DltFileIndexer::modeFilter);
        for (auto it = expected.cbegin(); it != expected.cend(); ++it) {
            QDltFilterList filters;
            filters.columnFilter.selections[FieldNames::SessionId] = {QString::number(it.key())};
            logs.setFilterList(filters);
            indexer.run();
            QVERIFY(indexer.getIndexFilters() == it.value());
            QCOMPARE(logs.sizeFilter(), it.value().size());
            for (int row = 0; row < logs.sizeFilter(); ++row)
                QCOMPARE(logs.getMsgFilterPos(row), int(it.value()[row]));
        }
        QDltFilterList cleared;
        logs.setFilterList(cleared);
        indexer.run();
        QCOMPARE(logs.sizeFilter(), logs.size());
        qInfo() << "Authorized real-file SessionId/index regression passed:" << logs.size()
                << "records," << expected.size() << "session groups; payloads not emitted";
        logs.close();
    }
    void searchableDialog()
    {
        QDltColumnFilter current;
        ColumnFilterDialog dialog(FieldNames::SessionId, "SessionId", {"4099", "4103"}, false, current);
        dialog.show();
        auto *search = dialog.findChild<QLineEdit *>("columnValueSearch");
        auto *list = dialog.findChild<QListWidget *>("columnValueList");
        QVERIFY(search && list);
        search->setText("4103");
        QVERIFY(list->item(0)->isHidden());
        QVERIFY(!list->item(1)->isHidden());
        QVERIFY(dialog.selection().selections.isEmpty()); // Search alone is list-only.
        QTest::mouseClick(dialog.findChild<QPushButton *>("columnSelectVisible"), Qt::LeftButton);
        QCOMPARE(list->item(0)->checkState(), Qt::Unchecked);
        QCOMPARE(list->item(1)->checkState(), Qt::Checked);
        QTest::mouseClick(dialog.findChild<QPushButton *>("columnApply"), Qt::LeftButton);
        QCOMPARE(dialog.result(), int(QDialog::Accepted));
        QVERIFY(dialog.selection().selections.value(FieldNames::SessionId) == QSet<QString>{"4103"});
        QVERIFY(current.selections.isEmpty());
    }
    void exactDialogAndCancellation()
    {
        QDltColumnFilter current;
        current.selections[FieldNames::SessionId] = {"4099"};
        ColumnFilterDialog canceled(FieldNames::SessionId, "SessionId", {"4099"}, false, current);
        canceled.reject();
        QCOMPARE(canceled.result(), int(QDialog::Rejected));
        QVERIFY(canceled.selection().selections == current.selections);
        ColumnFilterDialog exact(FieldNames::SessionId, "SessionId", {"4099"}, true, current);
        exact.show();
        exact.findChild<QLineEdit *>("columnExactValue")->setText("4294967295");
        QTest::mouseClick(exact.findChild<QPushButton *>("columnExactApply"), Qt::LeftButton);
        QVERIFY(exact.selection().selections.value(FieldNames::SessionId) == QSet<QString>{"4294967295"});
        QCOMPARE(exact.result(), int(QDialog::Accepted));
    }
    void dialogClearAndNoSelection()
    {
        QDltColumnFilter current;
        current.selections[FieldNames::SessionId] = {"4099"};
        current.selections[FieldNames::ContextId] = {"SYS2"};
        ColumnFilterDialog clear(FieldNames::SessionId, "SessionId", {"4099", "4103"}, false, current);
        clear.show();
        QTest::mouseClick(clear.findChild<QPushButton *>("columnClear"), Qt::LeftButton);
        QVERIFY(!clear.selection().selections.contains(FieldNames::SessionId));
        QVERIFY(clear.selection().selections.contains(FieldNames::ContextId));
        ColumnFilterDialog empty(FieldNames::SessionId, "SessionId", {"4099"}, false, current);
        empty.show();
        QTest::mouseClick(empty.findChild<QPushButton *>("columnDeselectAll"), Qt::LeftButton);
        QTest::mouseClick(empty.findChild<QPushButton *>("columnApply"), Qt::LeftButton);
        QVERIFY(empty.selection().selections.contains(FieldNames::SessionId));
        QVERIFY(empty.selection().selections.value(FieldNames::SessionId).isEmpty());
        ColumnFilterDialog all(FieldNames::SessionId, "SessionId", {"4099"}, false, current);
        all.show();
        QTest::mouseClick(all.findChild<QPushButton *>("columnClearAll"), Qt::LeftButton);
        QVERIFY(all.selection().selections.isEmpty());
    }
    void clearModelCache()
    {
        QDltLruCache<int, QString> cache(1);
        cache.put(0, "old row");
        QVERIFY(cache.exists(0));
        cache.clear();
        QVERIFY(!cache.exists(0));
        cache.put(0, "new row");
        QCOMPARE(cache.get(0), QString("new row"));
    }
    void headerFunnelClick()
    {
        QStandardItemModel model(3, 14);
        ColumnFilterHeader header;
        header.setModel(&model);
        header.resize(1600, 32);
        header.resizeSection(FieldNames::SessionId, 110);
        header.show();
        QSignalSpy requests(&header, &ColumnFilterHeader::filterRequested);
        const int left = header.sectionViewportPosition(FieldNames::SessionId);
        QTest::mouseClick(header.viewport(), Qt::LeftButton, Qt::NoModifier, QPoint(left + 105, 15));
        QCOMPARE(requests.count(), 1);
        QCOMPARE(requests.takeFirst().at(0).toInt(), int(FieldNames::SessionId));
        QTest::mouseClick(header.viewport(), Qt::RightButton, Qt::NoModifier, QPoint(left + 25, 15));
        QCOMPARE(requests.count(), 1);
        header.setActiveColumns({FieldNames::SessionId});
        QVERIFY(!header.grab().isNull());
    }
};

QTEST_MAIN(ColumnFilterTest)
#include "columnfilter_test.moc"
