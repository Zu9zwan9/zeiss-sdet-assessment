#include "InputTab.h"

#include <QAction>
#include <QDialogButtonBox>
#include <QDoubleValidator>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

namespace {

class NumberValidator : public QDoubleValidator
{
    Q_OBJECT
public:
    explicit NumberValidator(QObject *parent)
        : QDoubleValidator(InputTab::MinValue, InputTab::MaxValue, InputTab::Decimals, parent)
    {
        QLocale locale = QLocale::c();
        locale.setNumberOptions(QLocale::RejectGroupSeparator);
        setLocale(locale);
        setNotation(StandardNotation);
    }
    State validate(QString &input, int &pos) const override
    {
        input.replace(u',', u'.');
        // "05" is most often "0.5" with the point missed, and no value here needs a sign.
        if (input.startsWith(u'+') || (input.size() > 1 && input.startsWith(u'0') && input.at(1) != u'.')) {
            return Invalid;
        }
        return QDoubleValidator::validate(input, pos);
    }
};

// The sign carries the warning for readers who cannot rely on color.
void showMessage(QLabel *label, QLineEdit *field, const QString &text)
{
    label->setText(text.isEmpty() ? text : QStringLiteral("⚠ ") + text);
    field->setAccessibleDescription(text);
}

}   // namespace

InputTab::InputTab(QWidget *parent) : QWidget(parent)
{
    auto *form = new QFormLayout;
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    for (int index = 0; index < FieldCount; ++index) {
        auto *edit = new QLineEdit;
        edit->setObjectName(QStringLiteral("field%1").arg(index + 1));
        edit->setAccessibleName(tr("Field %1").arg(index + 1));
        edit->setValidator(new NumberValidator(edit));
        edit->setPlaceholderText(tr("%1 to %2").arg(MinValue).arg(MaxValue));
        edit->setFixedWidth(120);
        auto *message = new QLabel;
        message->setWordWrap(true);
        message->setObjectName(QStringLiteral("message%1").arg(index + 1));

        connect(edit, &QLineEdit::inputRejected, this, [edit, message] {
            showMessage(message, edit, tr("Not accepted. Type %1 to %2, up to %3 decimals.")
                                           .arg(MinValue).arg(MaxValue).arg(Decimals));
        });
        connect(edit, &QLineEdit::textChanged, this, [this, edit, message, index] {
            showMessage(message, edit, problem(index, When::Typing));
        });

        auto *row = new QHBoxLayout;
        row->addWidget(edit);
        row->addWidget(message, 1);
        form->addRow(tr("Field %1").arg(index + 1), row);
        m_fields << edit;
        m_messages << message;
    }

    auto *buttons = new QDialogButtonBox;
    QPushButton *plotButton = buttons->addButton(tr("Plot"), QDialogButtonBox::AcceptRole);
    QPushButton *clearButton = buttons->addButton(tr("Clear"), QDialogButtonBox::ResetRole);
    plotButton->setObjectName("plotButton");
    plotButton->setDefault(true);
    clearButton->setObjectName("clearButton");
    connect(plotButton, &QPushButton::clicked, this, &InputTab::plot);
    connect(clearButton, &QPushButton::clicked, this, &InputTab::clear);

    auto *plotKeys = new QAction(this);
    plotKeys->setShortcuts({Qt::Key_Return, Qt::Key_Enter});
    connect(plotKeys, &QAction::triggered, this, &InputTab::plot);
    addAction(plotKeys);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addStretch();
    layout->addWidget(buttons);

    setFocusProxy(m_fields.first());
}

// Why a field cannot be plotted, or an empty string. A lone "." is a problem only once Plot is pressed.
QString InputTab::problem(int index, When when) const
{
    const QLineEdit *field = m_fields.at(index);
    if (field->text().isEmpty() || field->hasAcceptableInput()) {
        return {};
    }
    bool isNumber = false;
    field->text().toDouble(&isNumber);
    if (isNumber) {
        return tr("Must be between %1 and %2.").arg(MinValue).arg(MaxValue);
    }
    return when == When::Plotting ? tr("Enter a number.") : QString();
}

void InputTab::plot()
{
    QLineEdit *firstProblem = nullptr;
    for (int index = 0; index < m_fields.size(); ++index) {
        const QString text = problem(index, When::Plotting);
        showMessage(m_messages.at(index), m_fields.at(index), text);
        if (!text.isEmpty() && firstProblem == nullptr) {
            firstProblem = m_fields.at(index);
        }
    }
    if (firstProblem != nullptr) {
        firstProblem->setFocus();
        emit clearRequested();      // an old chart would read as the result of these values
        return;
    }

    QList<QPointF> points;
    for (int index = 0; index < m_fields.size(); ++index) {
        QLineEdit *field = m_fields.at(index);
        if (field->text().isEmpty()) {
            continue;
        }
        const double value = field->text().toDouble();
        field->setText(QString::number(value));     // "7.50" -> "7.5", "12." -> "12", ".5" -> "0.5"
        points << QPointF(index + 1, value);
    }
    emit plotRequested(points);
}

void InputTab::clear()
{
    for (int index = 0; index < m_fields.size(); ++index) {
        m_fields.at(index)->clear();
        showMessage(m_messages.at(index), m_fields.at(index), {});      // an empty field emits no change
    }
    m_fields.first()->setFocus();
    emit clearRequested();
}

#include "InputTab.moc"
