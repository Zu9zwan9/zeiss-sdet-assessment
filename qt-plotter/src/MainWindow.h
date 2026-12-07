#pragma once
#include <QMainWindow>

class ChartTab;
class InputTab;
class QTabWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    QTabWidget *m_tabs;
    InputTab *m_input;
    ChartTab *m_chart;
};
