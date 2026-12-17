#include "PlayerSetupDialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFont>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

PlayerSetupDialog::PlayerSetupDialog(const GameInfo& info, QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("New game - ") + info.title);
    setModal(true);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(8);

    auto* titleLabel = new QLabel(info.title, this);
    QFont titleFont = titleLabel->font();
    titleFont.setBold(true);
    titleFont.setPointSize(titleFont.pointSize() + 2);
    titleLabel->setFont(titleFont);
    layout->addWidget(titleLabel);

    auto* rulesLabel = new QLabel(info.rules, this);
    rulesLabel->setWordWrap(true);
    rulesLabel->setMinimumWidth(420);
    layout->addWidget(rulesLabel);
    layout->addSpacing(8);

    nameEdit1 = new QLineEdit(this);
    nameEdit2 = new QLineEdit(this);
    typeCombo1 = new QComboBox(this);
    typeCombo2 = new QComboBox(this);

    for (QComboBox* box : { typeCombo1, typeCombo2 }) {
        box->addItem(QStringLiteral("Human"), static_cast<int>(bgf::PlayerType::HUMAN));
        box->addItem(QStringLiteral("Random computer"), static_cast<int>(bgf::PlayerType::RANDOM));
        box->addItem(QStringLiteral("Smart AI"), static_cast<int>(bgf::PlayerType::AI));
    }

    auto* grid = new QGridLayout();
    grid->setHorizontalSpacing(10);
    grid->setVerticalSpacing(6);
    grid->addWidget(new QLabel(QStringLiteral("Side"), this), 0, 0);
    grid->addWidget(new QLabel(QStringLiteral("Name"), this), 0, 1);
    grid->addWidget(new QLabel(QStringLiteral("Plays as"), this), 0, 2);

    grid->addWidget(new QLabel(info.role1, this), 1, 0);
    grid->addWidget(nameEdit1, 1, 1);
    grid->addWidget(typeCombo1, 1, 2);

    grid->addWidget(new QLabel(info.role2, this), 2, 0);
    grid->addWidget(nameEdit2, 2, 1);
    grid->addWidget(typeCombo2, 2, 2);

    grid->setColumnStretch(1, 1);
    layout->addLayout(grid);
    layout->addSpacing(8);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Cancel, this);
    QPushButton* startButton = buttons->addButton(QStringLiteral("Start game"),
                                                  QDialogButtonBox::AcceptRole);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(startButton, &QPushButton::clicked, this, &QDialog::accept);
    layout->addWidget(buttons);
}

void PlayerSetupDialog::setDefaults(const QString& name1,
                                    const QString& name2,
                                    bgf::PlayerType type1,
                                    bgf::PlayerType type2)
{
    nameEdit1->setText(name1);
    nameEdit2->setText(name2);

    const int index1 = typeCombo1->findData(static_cast<int>(type1));
    if (index1 >= 0) {
        typeCombo1->setCurrentIndex(index1);
    }
    const int index2 = typeCombo2->findData(static_cast<int>(type2));
    if (index2 >= 0) {
        typeCombo2->setCurrentIndex(index2);
    }
}

QString PlayerSetupDialog::name1() const
{
    const QString text = nameEdit1->text().trimmed();
    return text.isEmpty() ? QStringLiteral("Player 1") : text;
}

QString PlayerSetupDialog::name2() const
{
    const QString text = nameEdit2->text().trimmed();
    return text.isEmpty() ? QStringLiteral("Player 2") : text;
}

bgf::PlayerType PlayerSetupDialog::type1() const
{
    return typeFromCombo(typeCombo1);
}

bgf::PlayerType PlayerSetupDialog::type2() const
{
    return typeFromCombo(typeCombo2);
}

bgf::PlayerType PlayerSetupDialog::typeFromCombo(const QComboBox* box) const
{
    const int value = box->currentData().toInt();
    if (value == static_cast<int>(bgf::PlayerType::AI)) {
        return bgf::PlayerType::AI;
    }
    if (value == static_cast<int>(bgf::PlayerType::RANDOM)) {
        return bgf::PlayerType::RANDOM;
    }
    return bgf::PlayerType::HUMAN;
}
