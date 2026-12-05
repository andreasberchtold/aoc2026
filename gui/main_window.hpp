#pragma once

// The GUI is generic: it lists whatever days are registered and runs them.
// You should not need to change anything here to add a new day.

#include "aoc/runner.hpp"

#include <QMainWindow>
#include <QString>

#include <array>
#include <filesystem>
#include <string>

class QCloseEvent;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QToolButton;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    // Where the input for a run comes from (stored as item data in the combo box).
    static constexpr int kSourcePuzzle = -1;
    static constexpr int kSourceCustom = -2;
    // values >= 0 are example indices

    void buildUi();
    void populateDayList();
    void populateSourceCombo();
    void refreshInputView();
    void resetResults();

    void onDayChanged();
    void onSourceChanged();
    void runParts(bool part1, bool part2);
    void checkExamples();
    void pasteFromClipboard();
    void openInputFolder();
    void chooseInputFolder();

    [[nodiscard]] const aoc::Day* currentDay() const;
    [[nodiscard]] int currentSource() const;
    [[nodiscard]] std::filesystem::path puzzleInputPath() const;
    [[nodiscard]] QString sourceDescription() const;
    // Fills `input` for the current source; returns false (and logs why) if unavailable.
    bool currentInput(std::string& input);

    void showResult(aoc::Part part, const aoc::RunResult& result, const aoc::Answer& expected);
    void setBusy(bool busy, const QString& message = {});
    void appendLog(const QString& text);

    // --- widgets ---
    QListWidget* dayList_ = nullptr;
    QLabel* titleLabel_ = nullptr;
    QComboBox* sourceCombo_ = nullptr;
    QLabel* inputInfoLabel_ = nullptr;
    QPlainTextEdit* inputEdit_ = nullptr;
    QPushButton* pasteButton_ = nullptr;
    QPushButton* reloadButton_ = nullptr;
    QPushButton* openFolderButton_ = nullptr;
    QPushButton* changeFolderButton_ = nullptr;
    QPushButton* runPart1Button_ = nullptr;
    QPushButton* runPart2Button_ = nullptr;
    QPushButton* runBothButton_ = nullptr;
    QPushButton* checkExamplesButton_ = nullptr;
    QPlainTextEdit* logEdit_ = nullptr;

    struct ResultRow {
        QLineEdit* answer = nullptr;
        QLabel* time = nullptr;
        QLabel* status = nullptr;
        QToolButton* copy = nullptr;
    };
    std::array<ResultRow, 2> results_{};

    // --- state ---
    std::filesystem::path inputDir_;
    QString customInput_;            // text of the "Custom" source, kept while switching
    int shownSource_ = kSourcePuzzle; // source currently shown in inputEdit_
    bool busy_ = false;
};
