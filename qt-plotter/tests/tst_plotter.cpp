#include <QTest>
#include <memory>
#include <QChartView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScatterSeries>
#include <QTabWidget>
#include <QValidator>
#include <QValueAxis>
#include "ChartTab.h"
#include "MainWindow.h"

namespace {

class TestPlotter : public QObject
{
    Q_OBJECT
    std::unique_ptr<MainWindow> w;
    [[nodiscard]] QLineEdit *field(int n) const { return w->findChild<QLineEdit *>(QStringLiteral("field%1").arg(n)); }
    [[nodiscard]] QString message(int n) const { return w->findChild<QLabel *>(QStringLiteral("message%1").arg(n))->text(); }
    [[nodiscard]] QLineEdit *value() const { return w->findChild<QLineEdit *>("valueField"); }
    [[nodiscard]] ChartTab *chart() const { return w->findChild<ChartTab *>(); }
    [[nodiscard]] int currentTab() const { return w->findChild<QTabWidget *>()->currentIndex(); }
    void click(const char *name) { QTest::mouseClick(w->findChild<QPushButton *>(name), Qt::LeftButton); }

private slots:
    void init() { w = std::make_unique<MainWindow>(); }

    void hasTwoTabs() { QCOMPARE(w->findChild<QTabWidget *>()->count(), 2); }

    void typingStartsInTheFirstField() { QCOMPARE(w->focusWidget(), field(1)); }

    void aMessageDoesNotMoveOrSqueezeTheFields()
    {
        w->show();
        QVERIFY(QTest::qWaitForWindowExposed(w.get()));
        const QRect before = field(1)->geometry();
        const int windowWidth = w->width();
        QTest::keyClick(field(1), Qt::Key_X);
        QCoreApplication::processEvents();          // the layout reacts through a posted event
        QCOMPARE(field(1)->geometry(), before);
        QCOMPARE(w->width(), windowWidth);
    }

    void clearSitsApartFromPlot()
    {
        w->show();
        QVERIFY(QTest::qWaitForWindowExposed(w.get()));
        const auto *plot = w->findChild<QPushButton *>("plotButton");
        const auto *clear = w->findChild<QPushButton *>("clearButton");
        QVERIFY(plot->isDefault());
        QVERIFY(plot->x() - clear->geometry().right() > plot->width());     // a gap wider than a button
    }

    void typing_data()
    {
        QTest::addColumn<QString>("typed");
        QTest::addColumn<QString>("shown");
        QTest::newRow("zero") << "0" << "0";
        QTest::newRow("the maximum") << "50" << "50";
        QTest::newRow("point after the maximum") << "50." << "50.";
        QTest::newRow("zeros after the maximum") << "50.00" << "50.00";
        QTest::newRow("above the maximum stays visible") << "51" << "51";
        QTest::newRow("a hundredth above the maximum stays visible") << "50.01" << "50.01";
        QTest::newRow("three digits") << "100" << "10";
        QTest::newRow("negative") << "-3" << "3";
        QTest::newRow("plus sign") << "+5" << "5";
        QTest::newRow("third decimal") << "1.234" << "1.23";
        QTest::newRow("second decimal point") << "1.2.3" << "1.23";
        QTest::newRow("comma as decimal point") << "12,5" << "12.5";
        QTest::newRow("bare decimal point") << ".5" << ".5";
        QTest::newRow("exponent") << "1e1" << "11";
        QTest::newRow("letter") << "4x2" << "42";
        QTest::newRow("leading space") << " 5" << "5";
        QTest::newRow("leading zero") << "05" << "0";
        QTest::newRow("zero point five") << "0.5" << "0.5";
    }

    void typing()
    {
        QFETCH(QString, typed);
        QFETCH(QString, shown);
        QTest::keyClicks(field(1), typed);
        QCOMPARE(field(1)->text(), shown);
    }

    void pasting_data()
    {
        QTest::addColumn<QString>("pasted");
        QTest::addColumn<QString>("shown");
        QTest::newRow("a number") << "12.5" << "12.5";
        QTest::newRow("comma as decimal point") << "5,5" << "5.5";
        QTest::newRow("comma as thousands separator") << "1,234" << "";
        QTest::newRow("letters") << "abc" << "";
        QTest::newRow("exponent") << "1e2" << "";
        QTest::newRow("spaces around") << " 7 " << "";
        QTest::newRow("not a number") << "nan" << "";
        QTest::newRow("infinity") << "inf" << "";
        QTest::newRow("non-Latin digit") << QString(QChar(0x0665)) << "";
        QTest::newRow("leading zero") << "05" << "";
        QTest::newRow("above the maximum stays visible") << "50.01" << "50.01";
    }

    void pasting()
    {
        QFETCH(QString, pasted);
        QFETCH(QString, shown);
        field(1)->insert(pasted);       // the path a paste takes
        QCOMPARE(field(1)->text(), shown);
    }

    void validatorStates_data()
    {
        using State = QValidator::State;
        QTest::addColumn<QString>("text");
        QTest::addColumn<State>("state");
        QTest::newRow("zero") << "0" << State::Acceptable;
        QTest::newRow("the maximum") << "50" << State::Acceptable;
        QTest::newRow("zeros after the maximum") << "50.00" << State::Acceptable;
        QTest::newRow("trailing point") << "5." << State::Acceptable;
        QTest::newRow("bare decimal point") << ".5" << State::Acceptable;
        QTest::newRow("comma as decimal point") << "12,5" << State::Acceptable;
        QTest::newRow("empty") << "" << State::Intermediate;
        QTest::newRow("lone point") << "." << State::Intermediate;
        QTest::newRow("one above the maximum") << "51" << State::Intermediate;
        QTest::newRow("a hundredth above the maximum") << "50.01" << State::Intermediate;
        QTest::newRow("two digits above the maximum") << "75" << State::Intermediate;
        QTest::newRow("three digits") << "100" << State::Invalid;
        QTest::newRow("third decimal") << "5.123" << State::Invalid;
        QTest::newRow("negative") << "-1" << State::Invalid;
        QTest::newRow("plus sign") << "+5" << State::Invalid;
        QTest::newRow("exponent") << "1e1" << State::Invalid;
        QTest::newRow("leading space") << " 5" << State::Invalid;
        QTest::newRow("leading zero") << "050" << State::Invalid;
        QTest::newRow("infinity") << "inf" << State::Invalid;
        QTest::newRow("not a number") << "nan" << State::Invalid;
    }

    void validatorStates()
    {
        QFETCH(QString, text);
        QFETCH(QValidator::State, state);
        int position = 0;
        QCOMPARE(field(1)->validator()->validate(text, position), state);
    }

    // setText() skips the validator, so Plot has to check the text again.
    void textSetWithoutTheKeyboardIsStillChecked_data()
    {
        QTest::addColumn<QString>("text");
        QTest::newRow("out of range") << "75";
        QTest::newRow("infinity") << "inf";
        QTest::newRow("not a number") << "nan";
    }

    void textSetWithoutTheKeyboardIsStillChecked()
    {
        QFETCH(QString, text);
        field(1)->setText(text);
        click("plotButton");
        QVERIFY(chart()->points().isEmpty());
        QVERIFY(!message(1).isEmpty());
        QCOMPARE(currentTab(), 0);
    }

    void aNumberOutOfRangeIsFlaggedAndNotPlotted()
    {
        QTest::keyClicks(field(2), "51");
        QVERIFY(message(2).contains("between 0 and 50"));
        click("plotButton");
        QVERIFY(chart()->points().isEmpty());
        QCOMPARE(currentTab(), 0);
        QCOMPARE(field(2)->text(), QString("51"));

        QTest::keyClick(field(2), Qt::Key_Backspace);
        QVERIFY(message(2).isEmpty());
        click("plotButton");
        QCOMPARE(chart()->points(), (QList<QPointF>{{2, 5}}));
        QCOMPARE(currentTab(), 1);
    }

    void aRefusedKeySaysWhy()
    {
        QTest::keyClicks(field(3), "5");
        QVERIFY(message(3).isEmpty());
        QTest::keyClick(field(3), Qt::Key_X);
        QVERIFY(message(3).contains("Not accepted"));
        QVERIFY(message(1).isEmpty());
        QTest::keyClick(field(3), Qt::Key_Period);      // the next accepted edit replaces it
        QVERIFY(message(3).isEmpty());
    }

    void aRefusedPlotClearsTheOldChart()
    {
        QTest::keyClicks(field(1), "10");
        click("plotButton");
        QTest::keyClicks(field(2), "77");
        click("plotButton");
        QVERIFY(chart()->points().isEmpty());           // the old chart would read as the new result
        QVERIFY(value()->text().isEmpty());
    }

    void aLonePointIsReportedOnPlot()
    {
        QTest::keyClicks(field(1), ".");
        QVERIFY(message(1).isEmpty());                  // unfinished, not yet wrong
        click("plotButton");
        QVERIFY(message(1).contains("Enter a number"));
        QVERIFY(chart()->points().isEmpty());
    }

    void plotRewritesFieldsAsTheNumbersItPlotted_data()
    {
        QTest::addColumn<QString>("typed");
        QTest::addColumn<QString>("shown");
        QTest::addColumn<double>("plotted");
        QTest::newRow("a decimal") << "12.5" << "12.5" << 12.5;
        QTest::newRow("trailing zero") << "7.50" << "7.5" << 7.5;
        QTest::newRow("trailing point") << "12." << "12" << 12.0;
        QTest::newRow("point after the maximum") << "50." << "50" << 50.0;
        QTest::newRow("bare decimal point") << ".5" << "0.5" << 0.5;
    }

    void plotRewritesFieldsAsTheNumbersItPlotted()
    {
        QFETCH(QString, typed);
        QFETCH(QString, shown);
        QFETCH(double, plotted);
        QTest::keyClicks(field(1), typed);
        click("plotButton");
        QCOMPARE(chart()->points(), (QList<QPointF>{{1, plotted}}));
        QCOMPARE(field(1)->text(), shown);
        QCOMPARE(value()->text(), shown);
    }

    void plotPopulatesChart()
    {
        const QStringList in{"0", "10", "20", "30", "40", "50"};
        for (int i = 0; i < 6; ++i) {
            QTest::keyClicks(field(i + 1), in.at(i));
        }
        click("plotButton");

        QCOMPARE(chart()->points().size(), 6);
        QCOMPARE(chart()->points().at(2), QPointF(3, 20));
        QCOMPARE(value()->text(), QString("0"));
        QVERIFY(value()->isReadOnly());
        QVERIFY(!value()->isHidden());
    }

    void returnPlots_data()
    {
        QTest::addColumn<Qt::Key>("key");
        QTest::newRow("Return") << Qt::Key_Return;
        QTest::newRow("keypad Enter") << Qt::Key_Enter;
    }

    void returnPlots()
    {
        QFETCH(const Qt::Key, key);
        w->show();          // a shortcut reaches only an active window
        QVERIFY(QTest::qWaitForWindowActive(w.get()));
        QTest::keyClicks(field(1), "7");
        QTest::keyClick(field(1), key);
        QCOMPARE(chart()->points(), (QList<QPointF>{{1, 7}}));
        QCOMPARE(currentTab(), 1);
    }

    void plottingNothingShowsAnEmptyChart()
    {
        click("plotButton");
        QVERIFY(chart()->points().isEmpty());
        QCOMPARE(currentTab(), 1);
        QVERIFY(!w->findChild<QPushButton *>("nextButton")->isEnabled());
    }

    void plottingAgainReplacesThePoints()
    {
        QTest::keyClicks(field(1), "10");
        click("plotButton");
        QTest::keyClicks(field(2), "20");
        click("plotButton");
        QCOMPARE(chart()->points(), (QList<QPointF>{{1, 10}, {2, 20}}));
        QCOMPARE(value()->text(), QString("10"));
    }

    void iteratesThroughPoints()
    {
        QTest::keyClicks(field(2), "7");
        QTest::keyClicks(field(5), "42");
        click("plotButton");
        QCOMPARE(value()->text(), QString("7"));
        click("nextButton");
        QCOMPARE(value()->text(), QString("42"));
        click("nextButton");
        QCOMPARE(value()->text(), QString("7"));
        click("prevButton");
        QCOMPARE(value()->text(), QString("42"));
    }

    void emptyFieldBreaksTheLine()
    {
        // Fields 1-2 and 4-6 filled, field 3 empty: five points, two lines.
        const QStringList in{"10", "20", "", "40", "30", "20"};
        for (int i = 0; i < 6; ++i) {
            QTest::keyClicks(field(i + 1), in.at(i));
        }
        click("plotButton");
        QCOMPARE(chart()->points().size(), 5);
        QCOMPARE(chart()->lineCount(), 2);

        click("clearButton");
        QTest::keyClicks(field(1), "10");   // fields 1 and 3 are not adjacent
        QTest::keyClicks(field(3), "30");
        click("plotButton");
        QCOMPARE(chart()->lineCount(), 0);
    }

    void emptyChartIgnoresNextAndPrevious()
    {
        QVERIFY(!w->findChild<QPushButton *>("nextButton")->isEnabled());
        QVERIFY(!w->findChild<QPushButton *>("prevButton")->isEnabled());
        chart()->next();        // public slots: must be safe without the buttons
        chart()->previous();
        QVERIFY(value()->text().isEmpty());
        QVERIFY(value()->isHidden());   // an empty box would look like a value of nothing
    }

    void yAxisFollowsTheRangeItIsGiven()
    {
        ChartTab other(6, 0, 100);
        auto *axis = qobject_cast<QValueAxis *>(
            other.findChild<QChartView *>()->chart()->axes(Qt::Vertical).constFirst());
        QCOMPARE(axis->min(), -5.0);
        QCOMPARE(axis->max(), 105.0);
        QCOMPARE(axis->tickInterval(), 20.0);
    }

    void chartTakesItsColorsFromThePalette()
    {
        ChartTab other(6, 0, 50);
        QPalette dark;
        dark.setColor(QPalette::Base, Qt::black);
        dark.setColor(QPalette::Text, Qt::white);
        other.setPalette(dark);
        const QChart *shown = other.findChild<QChartView *>()->chart();
        QCOMPARE(shown->backgroundBrush().color(), QColor(Qt::black));
        QCOMPARE(shown->axes(Qt::Vertical).constFirst()->labelsColor(), QColor(Qt::white));
    }

    void aRingMarksTheSelectedPoint()
    {
        QTest::keyClicks(field(2), "7");
        QTest::keyClicks(field(5), "42");
        click("plotButton");
        click("nextButton");
        const auto *cursor = qobject_cast<QScatterSeries *>(
            w->findChild<QChartView *>()->chart()->series().at(1));
        QCOMPARE(cursor->points(), (QList<QPointF>{{5, 42}}));
        QCOMPARE(cursor->color().alpha(), 0);       // hollow: the shape marks it, not the hue
    }

    void clearEmptiesFieldsChartAndMessages()
    {
        QTest::keyClicks(field(1), "12");
        click("plotButton");
        QTest::keyClick(field(2), Qt::Key_X);
        QVERIFY(!message(2).isEmpty());
        click("clearButton");
        QVERIFY(field(1)->text().isEmpty());
        QCOMPARE(w->focusWidget(), field(1));
        QVERIFY(message(2).isEmpty());
        QVERIFY(chart()->points().isEmpty());
        QVERIFY(value()->text().isEmpty());
    }
};

}   // namespace

QTEST_MAIN(TestPlotter)
#include "tst_plotter.moc"
