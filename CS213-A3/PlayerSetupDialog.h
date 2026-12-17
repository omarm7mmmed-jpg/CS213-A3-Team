#pragma once

// The windowed version of what ConsoleUI asks for with prompts: a name and a
// kind (Human / Random computer / Smart AI) for each of the two sides.

#include "GameSession.h"

#include <QDialog>

class QComboBox;
class QLineEdit;

class PlayerSetupDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PlayerSetupDialog(const GameInfo& info, QWidget* parent = nullptr);

    void setDefaults(const QString& name1,
                     const QString& name2,
                     bgf::PlayerType type1,
                     bgf::PlayerType type2);

    QString name1() const;
    QString name2() const;
    bgf::PlayerType type1() const;
    bgf::PlayerType type2() const;

private:
    bgf::PlayerType typeFromCombo(const QComboBox* box) const;

    QLineEdit* nameEdit1 = nullptr;
    QLineEdit* nameEdit2 = nullptr;
    QComboBox* typeCombo1 = nullptr;
    QComboBox* typeCombo2 = nullptr;
};
