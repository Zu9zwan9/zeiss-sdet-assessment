#pragma once
#include <cstdint>
#include <QList>
#include <QPointF>
#include <QWidget>

class QLabel;
class QLineEdit;

class InputTab : public QWidget
{
    Q_OBJECT
public:
    static constexpr int FieldCount = 6;
    static constexpr int MinValue = 0;
    static constexpr int MaxValue = 50;
    static constexpr int Decimals = 2;
    static_assert(FieldCount > 0 && MinValue < MaxValue);

    explicit InputTab(QWidget *parent = nullptr);

signals:
    // x = field number (1-6), y = entered value. Empty fields are left out.
    void plotRequested(const QList<QPointF> &points);
    void clearRequested();

private:
    enum class When : std::uint8_t { Typing, Plotting };

    void plot();
    void clear();
    [[nodiscard]] QString problem(int index, When when) const;

    QList<QLineEdit *> m_fields;
    QList<QLabel *> m_messages;
};
