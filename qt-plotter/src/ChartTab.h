#pragma once
#include <QList>
#include <QPointF>
#include <QWidget>

class QAbstractAxis;
class QChart;
class QLabel;
class QLineEdit;
class QLineSeries;
class QPushButton;
class QScatterSeries;

class ChartTab : public QWidget
{
    Q_OBJECT
public:
    ChartTab(int fieldCount, double minValue, double maxValue, QWidget *parent = nullptr);

    [[nodiscard]] QList<QPointF> points() const;
    [[nodiscard]] int lineCount() const;      // a gap in the fields splits the line

public slots:   // NOLINT(readability-redundant-access-specifiers): Qt's marker for slots
    void setPoints(const QList<QPointF> &points);
    void clear();
    void next();
    void previous();

protected:
    void changeEvent(QEvent *event) override;

private:
    void applyPalette();
    void select(int index);
    void drawLines(const QList<QPointF> &points);

    QChart *m_chart;
    QAbstractAxis *m_axisX;
    QAbstractAxis *m_axisY;
    QScatterSeries *m_points;
    QList<QLineSeries *> m_lines;   // one per run of adjacent fields
    QScatterSeries *m_cursor;
    QLabel *m_position;
    QLineEdit *m_value;
    QPushButton *m_prev;
    QPushButton *m_next;
    int m_index = -1;
};
