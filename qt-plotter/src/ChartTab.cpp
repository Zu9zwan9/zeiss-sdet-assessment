#include "ChartTab.h"

#include <QChart>
#include <QChartView>
#include <QEvent>
#include <QGraphicsLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLineSeries>
#include <QPushButton>
#include <QScatterSeries>
#include <QValueAxis>

// Both keep a contrast of 3:1 or more against a white and a near-black background.
constexpr QColor LineColor(0x1a, 0x8f, 0xd1);
constexpr QColor CursorColor(0xe8, 0x59, 0x0c);

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters): minimum before maximum, asserted below
ChartTab::ChartTab(int fieldCount, double minValue, double maxValue, QWidget *parent)
    : QWidget(parent),
      m_chart(new QChart),
      m_points(new QScatterSeries),
      m_cursor(new QScatterSeries),
      m_position(new QLabel),
      m_value(new QLineEdit),
      m_prev(new QPushButton(tr("Previous"))),
      m_next(new QPushButton(tr("Next")))
{
    Q_ASSERT(fieldCount > 0 && minValue < maxValue);
    m_points->setMarkerSize(8);
    m_points->setColor(LineColor);
    m_points->setBorderColor(LineColor);
    m_cursor->setMarkerSize(16);
    m_cursor->setColor(Qt::transparent);    // a ring, so the selection does not rely on hue
    m_cursor->setPen(QPen(CursorColor, 2));

    // Ranges run a little past the data so the outermost markers are not clipped.
    const double span = maxValue - minValue;
    auto *axisX = new QValueAxis;
    axisX->setRange(0.5, fieldCount + 0.5);
    axisX->setTickType(QValueAxis::TicksDynamic);
    axisX->setTickAnchor(1);
    axisX->setTickInterval(1);
    axisX->setLabelFormat(QStringLiteral("%d"));
    axisX->setTitleText(tr("Input field"));
    auto *axisY = new QValueAxis;
    axisY->setRange(minValue - (span / 20), maxValue + (span / 20));
    axisY->setTickType(QValueAxis::TicksDynamic);
    axisY->setTickAnchor(minValue);
    axisY->setTickInterval(span / 5);
    axisY->setLabelFormat(QStringLiteral("%d"));
    axisY->setTitleText(tr("Value"));

    m_axisX = axisX;
    m_axisY = axisY;
    m_chart->legend()->hide();
    m_chart->addAxis(axisX, Qt::AlignBottom);
    m_chart->addAxis(axisY, Qt::AlignLeft);
    for (QScatterSeries *s : {m_points, m_cursor}) {
        m_chart->addSeries(s);
        s->attachAxis(axisX);
        s->attachAxis(axisY);
    }
    auto *view = new QChartView(m_chart);
    view->setRenderHint(QPainter::Antialiasing);
    m_chart->layout()->setContentsMargins(0, 0, 0, 0);
    view->viewport()->setAutoFillBackground(false);

    m_value->setObjectName("valueField");
    m_value->setReadOnly(true);
    m_value->setAccessibleName(tr("Selected value"));
    m_value->setMaximumWidth(80);
    m_prev->setObjectName("prevButton");
    m_next->setObjectName("nextButton");
    connect(m_prev, &QPushButton::clicked, this, &ChartTab::previous);
    connect(m_next, &QPushButton::clicked, this, &ChartTab::next);

    auto *bar = new QHBoxLayout;
    bar->addWidget(m_prev);
    bar->addWidget(m_next);
    bar->addWidget(m_position);
    bar->addWidget(m_value);
    bar->addStretch();

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(view);
    layout->addLayout(bar);

    applyPalette();
    select(-1);
}

void ChartTab::applyPalette()
{
    const QColor text = palette().color(QPalette::Text);
    QColor grid = text;
    grid.setAlpha(48);
    m_chart->setBackgroundBrush(palette().base());
    for (QAbstractAxis *axis : {m_axisX, m_axisY}) {
        axis->setLabelsColor(text);
        axis->setTitleBrush(text);
        axis->setLinePenColor(text);
        axis->setGridLineColor(grid);
    }
}

void ChartTab::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::PaletteChange) {
        applyPalette();
    }
    QWidget::changeEvent(event);
}

QList<QPointF> ChartTab::points() const
{
    return m_points->points();
}

int ChartTab::lineCount() const
{
    return static_cast<int>(m_lines.size());
}

void ChartTab::setPoints(const QList<QPointF> &points)
{
    m_points->replace(points);
    drawLines(points);
    select(points.isEmpty() ? -1 : 0);
}

// A line is drawn only between adjacent fields. Joining field 2 to field 4
// across an empty field 3 would show a value for field 3 that nobody entered.
void ChartTab::drawLines(const QList<QPointF> &points)
{
    for (QLineSeries *line : std::as_const(m_lines)) {
        m_chart->removeSeries(line);
        delete line;
    }
    m_lines.clear();

    QLineSeries *line = nullptr;
    for (int i = 1; i < points.size(); ++i) {
        if (points.at(i).x() - points.at(i - 1).x() != 1) {
            line = nullptr;
            continue;
        }
        if (line == nullptr) {
            line = new QLineSeries;
            line->setColor(LineColor);
            m_chart->addSeries(line);
            line->attachAxis(m_axisX);
            line->attachAxis(m_axisY);
            m_lines << line;
            line->append(points.at(i - 1));
        }
        line->append(points.at(i));
    }
}

void ChartTab::clear()
{
    setPoints({});
}

void ChartTab::next()
{
    if (m_points->count() == 0) {
        return;
    }
    select((m_index + 1) % m_points->count());
}

void ChartTab::previous()
{
    if (m_points->count() == 0) {
        return;
    }
    select((m_index + m_points->count() - 1) % m_points->count());
}

// An index of -1 selects nothing and disables both buttons.
void ChartTab::select(int index)
{
    m_index = index;
    const bool valid = index >= 0;
    m_prev->setEnabled(valid);
    m_next->setEnabled(valid);
    m_value->setVisible(valid);
    if (!valid) {
        m_cursor->clear();
        m_value->clear();
        m_position->setText(tr("No data. Enter values on the Input tab and press Plot."));
        return;
    }
    const QPointF p = m_points->at(index);
    m_cursor->replace(QList<QPointF>{p});
    m_value->setText(QString::number(p.y()));
    m_position->setText(tr("Field %1 value:").arg(p.x()));
}
