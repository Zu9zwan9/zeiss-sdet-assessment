#include "MainWindow.h"
#include "ChartTab.h"
#include "InputTab.h"

#include <QTabWidget>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      m_tabs(new QTabWidget),
      m_input(new InputTab),
      m_chart(new ChartTab(InputTab::FieldCount, InputTab::MinValue, InputTab::MaxValue))
{
    m_tabs->addTab(m_input, tr("Input"));
    m_tabs->addTab(m_chart, tr("Chart"));
    // The layout puts the platform's margin around the tabs. Flush against the
    // window edges, the macOS tab pane left a dark band under the title bar only.
    auto *central = new QWidget;
    auto *layout = new QVBoxLayout(central);
    layout->addWidget(m_tabs);
    setCentralWidget(central);
    m_input->setFocus();
    setWindowTitle(tr("Plotter"));
    resize(640, 480);

    connect(m_input, &InputTab::plotRequested, m_chart, &ChartTab::setPoints);
    connect(m_input, &InputTab::plotRequested, this, [this] { m_tabs->setCurrentWidget(m_chart); });
    connect(m_input, &InputTab::clearRequested, m_chart, &ChartTab::clear);
}
