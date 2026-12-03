#include "ui/emoji_panel.h"
#include "ui/kaomoji_panel.h"
#include "ui/symbol_panel.h"

#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QSignalSpy>
#include <QTabBar>
#include <QTest>
#include <QToolButton>

class TestPickerCategories : public QObject
{
    Q_OBJECT

private:
    void checkPanel(ui::PickerPanel& panel, const QString& searchText,
                    const QString& expectedGlyph, const QString& firstCategoryGlyph)
    {
        auto* categories = panel.findChild<QTabBar*>("pickerCategories");
        auto* heading = panel.findChild<QLabel*>("pickerHeading");
        auto* search = panel.findChild<QLineEdit*>();
        auto* grid = panel.findChild<QListWidget*>();
        QVERIFY(categories);
        QVERIFY(heading);
        QVERIFY(search);
        QVERIFY(grid);
        QVERIFY(categories->count() > 1);
        QCOMPARE(categories->tabText(0), firstCategoryGlyph);
        for (int i = 0; i < categories->count(); ++i)
        {
            const QString name = categories->tabData(i).toString();
            QVERIFY(!name.isEmpty());
            QVERIFY(categories->tabText(i) != name);
            QCOMPARE(categories->tabToolTip(i), name);
            QCOMPARE(categories->accessibleTabName(i), name);
        }

        panel.show();
        panel.onShown();
        QCoreApplication::processEvents();
        const int firstCount = grid->count();
        QVERIFY(firstCount > 0);
        QCOMPARE(heading->text(), categories->tabData(0).toString());

        categories->setCurrentIndex(1);
        QVERIFY(grid->count() > 0);
        QCOMPARE(heading->text(), categories->tabData(1).toString());

        search->setText(searchText);
        QCOMPARE(heading->text(), QStringLiteral("Search results"));
        QListWidgetItem* match = nullptr;
        for (int i = 0; i < grid->count(); ++i)
        {
            if (grid->item(i)->text() == expectedGlyph)
                match = grid->item(i);
        }
        QVERIFY(match);

        QSignalSpy selected(&panel, &ui::PickerPanel::characterSelected);
        QTest::mouseClick(grid->viewport(), Qt::LeftButton, {},
                          grid->visualItemRect(match).center());
        QCOMPARE(selected.size(), 1);
        QCOMPARE(selected.first().first().toString(), expectedGlyph);

        search->clear();
        QCOMPARE(heading->text(), categories->tabData(1).toString());
        QVERIFY(grid->count() > 0);
    }

private slots:
    void emoji()
    {
        ui::EmojiPanel panel;
        const auto buttons = panel.findChildren<QToolButton*>(QStringLiteral("emojiCategory"));
        auto* heading = panel.findChild<QLabel*>(QStringLiteral("emojiHeading"));
        auto* empty = panel.findChild<QLabel*>(QStringLiteral("emojiEmpty"));
        auto* search = panel.findChild<QLineEdit*>(QStringLiteral("emojiSearch"));
        auto* grid = panel.findChild<QListWidget*>(QStringLiteral("emojiGrid"));
        QVERIFY(heading);
        QVERIFY(empty);
        QVERIFY(search);
        QVERIFY(grid);
        QCOMPARE(buttons.size(), 8);
        QCOMPARE(buttons.at(0)->accessibleName(), QStringLiteral("Recently used"));
        QCOMPARE(buttons.at(1)->accessibleName(), QStringLiteral("Smileys & people"));
        QCOMPARE(buttons.at(3)->accessibleName(), QStringLiteral("Food & drink"));
        QCOMPARE(buttons.at(4)->accessibleName(), QStringLiteral("Activity"));
        QCOMPARE(buttons.at(5)->accessibleName(), QStringLiteral("Travel & places"));
        QVERIFY(buttons.at(1)->isChecked());

        panel.show();
        panel.onShown();
        QCoreApplication::processEvents();
        QCOMPARE(heading->text(), QStringLiteral("Smileys & people"));
        QVERIFY(grid->count() > 0);
        QVERIFY(!empty->isVisible());

        buttons.at(0)->click();
        QCOMPARE(heading->text(), QStringLiteral("Recently used"));
        QCOMPARE(grid->count(), 0);
        QVERIFY(empty->isVisible());

        search->setText(QStringLiteral("trophy"));
        QCOMPARE(heading->text(), QStringLiteral("Search results"));
        QListWidgetItem* match = nullptr;
        for (int i = 0; i < grid->count(); ++i)
        {
            if (grid->item(i)->text() == QStringLiteral("🏆"))
                match = grid->item(i);
        }
        QVERIFY(match);

        QSignalSpy selected(&panel, &ui::PickerPanel::characterSelected);
        QTest::mouseClick(grid->viewport(), Qt::LeftButton, {},
                          grid->visualItemRect(match).center());
        QCOMPARE(selected.size(), 1);
        QCOMPARE(selected.first().first().toString(), QStringLiteral("🏆"));

        search->clear();
        buttons.at(0)->click();
        QCOMPARE(heading->text(), QStringLiteral("Recently used"));
        QCOMPARE(grid->count(), 1);
        QCOMPARE(grid->item(0)->text(), QStringLiteral("🏆"));
        QCOMPARE(grid->item(0)->toolTip(), QStringLiteral("trophy"));
    }

    void kaomoji()
    {
        ui::KaomojiPanel panel;
        checkPanel(panel, QStringLiteral("loving"), QStringLiteral("(◕‿◕)♡"),
                   QStringLiteral("(^_^)"));
    }

    void symbols()
    {
        ui::SymbolPanel panel;
        checkPanel(panel, QStringLiteral("quarter note"), QStringLiteral("♩"),
                   QStringLiteral("→"));
    }
};

QTEST_MAIN(TestPickerCategories)
#include "test_picker_categories.moc"
