#include "main_window.hpp"

#include "aoc/day.hpp"
#include "aoc/input.hpp"
#include "aoc/parse.hpp"
#include "aoc/registry.hpp"

#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QComboBox>
#include <QDesktopServices>
#include <QFileDialog>
#include <QFontDatabase>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QSplitter>
#include <QStatusBar>
#include <QStringList>
#include <QTimer>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include <cstdlib>
#include <system_error>
#include <utility>
#include <vector>

namespace {

struct PartRun {
    aoc::Part part = aoc::Part::One;
    aoc::RunResult result{};
};

QString toQString(const std::string& text)
{
    return QString::fromStdString(text);
}

QString toQString(const std::filesystem::path& path)
{
    return QString::fromStdU16String(path.u16string());
}

std::filesystem::path toPath(const QString& text)
{
    return std::filesystem::path{text.toStdU16String()};
}

QString answerText(const aoc::Answer& answer)
{
    return answer.has_value() ? toQString(answer.str()) : QStringLiteral("?");
}

// Huge debug output would make the log widget very slow, so cap it.
QString formatOutput(const std::string& output)
{
    constexpr qsizetype maxChars = 200'000;
    QString text = toQString(output);
    while (text.endsWith(QLatin1Char('\n'))) {
        text.chop(1);
    }
    if (text.size() > maxChars) {
        const qsizetype dropped = text.size() - maxChars;
        text.truncate(maxChars);
        text += QStringLiteral("\n... (%1 more characters not shown)").arg(dropped);
    }
    return text;
}

const QString kGreen = QStringLiteral("color: #2e7d32;");
const QString kRed = QStringLiteral("color: #c62828;");

} // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
    QSettings settings;
    inputDir_ = toPath(settings.value(QStringLiteral("inputDir"), toQString(aoc::default_input_dir())).toString());

    buildUi();
    populateDayList();
    restoreGeometry(settings.value(QStringLiteral("geometry")).toByteArray());

    // Show registration problems once the window is visible.
    QTimer::singleShot(0, this, [this] {
        const auto& errors = aoc::registration_errors();
        if (errors.empty()) {
            return;
        }
        QStringList lines;
        for (const std::string& error : errors) {
            lines << toQString(error);
        }
        QMessageBox::warning(this, QStringLiteral("Day registration problems"), lines.join(QLatin1Char('\n')));
    });
}

// ---------------------------------------------------------------------------
// UI construction
// ---------------------------------------------------------------------------

void MainWindow::buildUi()
{
    setWindowTitle(QStringLiteral("Advent of Code 2026"));
    resize(1150, 780);

    const QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);

    // --- left: list of days ---
    dayList_ = new QListWidget;
    dayList_->setMinimumWidth(220);
    connect(dayList_, &QListWidget::currentRowChanged, this, &MainWindow::onDayChanged);

    // --- right: title ---
    titleLabel_ = new QLabel;
    QFont titleFont = titleLabel_->font();
    titleFont.setPointSizeF(titleFont.pointSizeF() * 1.5);
    titleFont.setBold(true);
    titleLabel_->setFont(titleFont);
    titleLabel_->setTextFormat(Qt::RichText);
    titleLabel_->setOpenExternalLinks(true);

    // --- input group ---
    sourceCombo_ = new QComboBox;
    sourceCombo_->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    connect(sourceCombo_, &QComboBox::currentIndexChanged, this, &MainWindow::onSourceChanged);

    pasteButton_ = new QPushButton(QStringLiteral("Save clipboard as input"));
    reloadButton_ = new QPushButton(QStringLiteral("Reload"));
    openFolderButton_ = new QPushButton(QStringLiteral("Open folder"));
    changeFolderButton_ = new QPushButton(QStringLiteral("Change folder..."));
    connect(pasteButton_, &QPushButton::clicked, this, &MainWindow::pasteFromClipboard);
    connect(reloadButton_, &QPushButton::clicked, this, &MainWindow::refreshInputView);
    connect(openFolderButton_, &QPushButton::clicked, this, &MainWindow::openInputFolder);
    connect(changeFolderButton_, &QPushButton::clicked, this, &MainWindow::chooseInputFolder);

    auto* sourceRow = new QHBoxLayout;
    sourceRow->addWidget(new QLabel(QStringLiteral("Source:")));
    sourceRow->addWidget(sourceCombo_);
    sourceRow->addStretch();
    sourceRow->addWidget(pasteButton_);
    sourceRow->addWidget(reloadButton_);
    sourceRow->addWidget(openFolderButton_);
    sourceRow->addWidget(changeFolderButton_);

    inputInfoLabel_ = new QLabel;
    inputInfoLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse);

    inputEdit_ = new QPlainTextEdit;
    inputEdit_->setFont(mono);
    inputEdit_->setLineWrapMode(QPlainTextEdit::NoWrap);

    auto* inputGroup = new QGroupBox(QStringLiteral("Input"));
    auto* inputLayout = new QVBoxLayout(inputGroup);
    inputLayout->addLayout(sourceRow);
    inputLayout->addWidget(inputInfoLabel_);
    inputLayout->addWidget(inputEdit_);

    // --- run buttons ---
    runPart1Button_ = new QPushButton(QStringLiteral("Run Part 1"));
    runPart2Button_ = new QPushButton(QStringLiteral("Run Part 2"));
    runBothButton_ = new QPushButton(QStringLiteral("Run Both"));
    checkExamplesButton_ = new QPushButton(QStringLiteral("Check examples"));
    runPart1Button_->setShortcut(QKeySequence(QStringLiteral("Ctrl+1")));
    runPart2Button_->setShortcut(QKeySequence(QStringLiteral("Ctrl+2")));
    runBothButton_->setShortcut(QKeySequence(QStringLiteral("F5")));
    checkExamplesButton_->setShortcut(QKeySequence(QStringLiteral("F6")));
    runPart1Button_->setToolTip(QStringLiteral("Ctrl+1"));
    runPart2Button_->setToolTip(QStringLiteral("Ctrl+2"));
    runBothButton_->setToolTip(QStringLiteral("F5"));
    checkExamplesButton_->setToolTip(QStringLiteral("F6 - runs all examples that have expected answers"));
    runBothButton_->setDefault(true);
    connect(runPart1Button_, &QPushButton::clicked, this, [this] { runParts(true, false); });
    connect(runPart2Button_, &QPushButton::clicked, this, [this] { runParts(false, true); });
    connect(runBothButton_, &QPushButton::clicked, this, [this] { runParts(true, true); });
    connect(checkExamplesButton_, &QPushButton::clicked, this, &MainWindow::checkExamples);

    auto* runRow = new QHBoxLayout;
    runRow->addWidget(runPart1Button_);
    runRow->addWidget(runPart2Button_);
    runRow->addWidget(runBothButton_);
    runRow->addStretch();
    runRow->addWidget(checkExamplesButton_);

    // --- results ---
    auto* resultsGroup = new QGroupBox(QStringLiteral("Results"));
    auto* grid = new QGridLayout(resultsGroup);
    for (int i = 0; i < 2; ++i) {
        ResultRow& row = results_[static_cast<std::size_t>(i)];
        row.answer = new QLineEdit;
        row.answer->setReadOnly(true);
        row.answer->setFont(mono);
        row.copy = new QToolButton;
        row.copy->setText(QStringLiteral("Copy"));
        row.time = new QLabel;
        row.time->setMinimumWidth(80);
        row.status = new QLabel;
        row.status->setMinimumWidth(220);
        connect(row.copy, &QToolButton::clicked, this,
                [answer = row.answer] { QApplication::clipboard()->setText(answer->text()); });

        grid->addWidget(new QLabel(QStringLiteral("Part %1").arg(i + 1)), i, 0);
        grid->addWidget(row.answer, i, 1);
        grid->addWidget(row.copy, i, 2);
        grid->addWidget(row.time, i, 3);
        grid->addWidget(row.status, i, 4);
    }
    grid->setColumnStretch(1, 1);

    auto* middle = new QWidget;
    auto* middleLayout = new QVBoxLayout(middle);
    middleLayout->setContentsMargins(0, 0, 0, 0);
    middleLayout->addLayout(runRow);
    middleLayout->addWidget(resultsGroup);

    // --- output log ---
    logEdit_ = new QPlainTextEdit;
    logEdit_->setReadOnly(true);
    logEdit_->setFont(mono);
    logEdit_->setMaximumBlockCount(20'000);
    logEdit_->setPlaceholderText(QStringLiteral("Results, errors and everything your code writes to std::cout appear here."));
    auto* clearLogButton = new QPushButton(QStringLiteral("Clear"));
    connect(clearLogButton, &QPushButton::clicked, logEdit_, &QPlainTextEdit::clear);

    auto* outputGroup = new QGroupBox(QStringLiteral("Output"));
    auto* outputLayout = new QVBoxLayout(outputGroup);
    outputLayout->addWidget(logEdit_);
    auto* clearRow = new QHBoxLayout;
    clearRow->addStretch();
    clearRow->addWidget(clearLogButton);
    outputLayout->addLayout(clearRow);

    // --- assemble ---
    auto* verticalSplitter = new QSplitter(Qt::Vertical);
    verticalSplitter->addWidget(inputGroup);
    verticalSplitter->addWidget(middle);
    verticalSplitter->addWidget(outputGroup);
    verticalSplitter->setStretchFactor(0, 3);
    verticalSplitter->setStretchFactor(1, 0);
    verticalSplitter->setStretchFactor(2, 2);
    verticalSplitter->setChildrenCollapsible(false);

    auto* right = new QWidget;
    auto* rightLayout = new QVBoxLayout(right);
    rightLayout->addWidget(titleLabel_);
    rightLayout->addWidget(verticalSplitter, 1);

    auto* mainSplitter = new QSplitter(Qt::Horizontal);
    mainSplitter->addWidget(dayList_);
    mainSplitter->addWidget(right);
    mainSplitter->setStretchFactor(0, 0);
    mainSplitter->setStretchFactor(1, 1);
    setCentralWidget(mainSplitter);

    statusBar()->showMessage(QStringLiteral("Ready"));
}

void MainWindow::populateDayList()
{
    const auto days = aoc::all_days();
    for (const aoc::Day* day : days) {
        auto* item = new QListWidgetItem(QStringLiteral("Day %1   %2")
                                             .arg(day->number, 2, 10, QLatin1Char('0'))
                                             .arg(toQString(day->title)));
        item->setData(Qt::UserRole, day->number);
        dayList_->addItem(item);
    }

    if (days.empty()) {
        titleLabel_->setText(QStringLiteral("No days registered - create days/day01.cpp"));
        setBusy(false);
        return;
    }

    // Select the day used last time, otherwise the newest one.
    const int lastDay = QSettings().value(QStringLiteral("lastDay"), -1).toInt();
    int row = dayList_->count() - 1;
    for (int i = 0; i < dayList_->count(); ++i) {
        if (dayList_->item(i)->data(Qt::UserRole).toInt() == lastDay) {
            row = i;
        }
    }
    dayList_->setCurrentRow(row);
}

// ---------------------------------------------------------------------------
// Day / input selection
// ---------------------------------------------------------------------------

const aoc::Day* MainWindow::currentDay() const
{
    const QListWidgetItem* item = dayList_->currentItem();
    return item != nullptr ? aoc::find_day(item->data(Qt::UserRole).toInt()) : nullptr;
}

int MainWindow::currentSource() const
{
    return sourceCombo_->currentIndex() >= 0 ? sourceCombo_->currentData().toInt() : kSourcePuzzle;
}

std::filesystem::path MainWindow::puzzleInputPath() const
{
    const aoc::Day* day = currentDay();
    return day != nullptr ? inputDir_ / aoc::input_file_name(day->number) : inputDir_;
}

QString MainWindow::sourceDescription() const
{
    const int source = currentSource();
    if (source == kSourcePuzzle) {
        return QStringLiteral("puzzle input");
    }
    if (source == kSourceCustom) {
        return QStringLiteral("custom input");
    }
    return QStringLiteral("example %1").arg(source + 1);
}

void MainWindow::onDayChanged()
{
    const aoc::Day* day = currentDay();
    if (day == nullptr) {
        return;
    }
    QSettings().setValue(QStringLiteral("lastDay"), day->number);

    titleLabel_->setText(QStringLiteral("Day %1: %2 &nbsp;<a href=\"https://adventofcode.com/2026/day/%1\""
                                        " style=\"font-size: small;\">open puzzle</a>")
                             .arg(day->number)
                             .arg(toQString(day->title).toHtmlEscaped()));

    populateSourceCombo();
    resetResults();
    setBusy(false);
}

void MainWindow::populateSourceCombo()
{
    const aoc::Day* day = currentDay();
    const bool keepCustom = (currentSource() == kSourceCustom);

    if (shownSource_ == kSourceCustom) {
        customInput_ = inputEdit_->toPlainText();
    }

    {
        const QSignalBlocker blocker(sourceCombo_); // no onSourceChanged while refilling
        sourceCombo_->clear();
        sourceCombo_->addItem(QStringLiteral("Puzzle input"), kSourcePuzzle);
        if (day != nullptr) {
            for (std::size_t i = 0; i < day->examples.size(); ++i) {
                sourceCombo_->addItem(QStringLiteral("Example %1").arg(i + 1), static_cast<int>(i));
            }
        }
        sourceCombo_->addItem(QStringLiteral("Custom"), kSourceCustom);
        sourceCombo_->setCurrentIndex(keepCustom ? sourceCombo_->count() - 1 : 0);
    }
    shownSource_ = kSourcePuzzle; // prevents overwriting customInput_ again
    refreshInputView();
}

void MainWindow::onSourceChanged()
{
    if (shownSource_ == kSourceCustom) {
        customInput_ = inputEdit_->toPlainText();
    }
    refreshInputView();
    resetResults();
}

void MainWindow::refreshInputView()
{
    const aoc::Day* day = currentDay();
    const int source = currentSource();
    shownSource_ = source;

    pasteButton_->setEnabled(source == kSourcePuzzle || source == kSourceCustom);
    pasteButton_->setText(source == kSourceCustom ? QStringLiteral("Paste from clipboard")
                                                  : QStringLiteral("Save clipboard as input"));
    reloadButton_->setEnabled(source == kSourcePuzzle);
    inputEdit_->setReadOnly(source != kSourceCustom);

    if (source == kSourceCustom) {
        inputEdit_->setPlainText(customInput_);
        inputEdit_->setPlaceholderText(QStringLiteral("Type or paste any input here."));
        inputInfoLabel_->setText(QStringLiteral("Custom input - editable, handy for your own small test cases."));
        return;
    }

    if (source == kSourcePuzzle) {
        const auto path = puzzleInputPath();
        if (const auto text = aoc::read_text_file(path)) {
            inputEdit_->setPlainText(toQString(*text));
            const auto lineCount = aoc::lines(*text).size();
            inputInfoLabel_->setText(QStringLiteral("%1   (%2 lines)").arg(toQString(path)).arg(lineCount));
        } else {
            inputEdit_->clear();
            inputEdit_->setPlaceholderText(
                QStringLiteral("No puzzle input yet.\n\n"
                               "Open the puzzle input on adventofcode.com, select all, copy it and click "
                               "\"Save clipboard as input\" - or save it yourself as:\n%1")
                    .arg(toQString(path)));
            inputInfoLabel_->setText(QStringLiteral("Missing: %1").arg(toQString(path)));
        }
        return;
    }

    // An example.
    if (day == nullptr || source < 0 || static_cast<std::size_t>(source) >= day->examples.size()) {
        inputEdit_->clear();
        return;
    }
    const aoc::Example& example = day->examples[static_cast<std::size_t>(source)];
    inputEdit_->setPlainText(toQString(example.input));
    inputInfoLabel_->setText(QStringLiteral("Example %1 of %2   -   expected: part 1 = %3, part 2 = %4")
                                 .arg(source + 1)
                                 .arg(day->examples.size())
                                 .arg(answerText(example.part1), answerText(example.part2)));
}

bool MainWindow::currentInput(std::string& input)
{
    const aoc::Day* day = currentDay();
    const int source = currentSource();

    if (source == kSourceCustom) {
        input = inputEdit_->toPlainText().toStdString();
        return true;
    }
    if (source == kSourcePuzzle) {
        // Read the file again so edits made outside the GUI are picked up.
        if (auto text = aoc::read_text_file(puzzleInputPath())) {
            input = std::move(*text);
            return true;
        }
        appendLog(QStringLiteral("Cannot run: puzzle input file %1 does not exist.").arg(toQString(puzzleInputPath())));
        return false;
    }
    if (day != nullptr && source >= 0 && static_cast<std::size_t>(source) < day->examples.size()) {
        input = day->examples[static_cast<std::size_t>(source)].input;
        return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// Running
// ---------------------------------------------------------------------------

void MainWindow::runParts(bool part1, bool part2)
{
    const aoc::Day* day = currentDay();
    if (day == nullptr || busy_) {
        return;
    }

    std::string input;
    if (!currentInput(input)) {
        return;
    }

    // Expected answers are only known when running an example.
    aoc::Answer expected1;
    aoc::Answer expected2;
    if (const int source = currentSource(); source >= 0) {
        const aoc::Example& example = day->examples[static_cast<std::size_t>(source)];
        expected1 = example.part1;
        expected2 = example.part2;
    }

    const QString what = QStringLiteral("Day %1, %2").arg(day->number).arg(sourceDescription());
    setBusy(true, QStringLiteral("Running %1 ...").arg(what));

    // The solver runs on a worker thread so the window stays responsive.
    // `day` points into the static registry, so it stays valid; `input` is moved
    // into the lambda so the worker owns its own copy.
    QtConcurrent::run([day, input = std::move(input), part1, part2] {
        std::vector<PartRun> runs;
        if (part1) {
            runs.push_back({aoc::Part::One, aoc::run_part(*day, aoc::Part::One, input)});
        }
        if (part2) {
            runs.push_back({aoc::Part::Two, aoc::run_part(*day, aoc::Part::Two, input)});
        }
        return runs;
    }).then(this, [this, what, expected1, expected2](std::vector<PartRun> runs) {
        // Back on the GUI thread.
        for (const PartRun& run : runs) {
            const int partNumber = static_cast<int>(run.part);
            const aoc::RunResult& result = run.result;
            if (!result.output.empty()) {
                appendLog(formatOutput(result.output));
            }
            if (!result.ok()) {
                appendLog(QStringLiteral("%1, part %2: EXCEPTION: %3").arg(what).arg(partNumber).arg(toQString(result.error)));
            } else {
                appendLog(QStringLiteral("%1, part %2: %3   (%4)")
                              .arg(what)
                              .arg(partNumber)
                              .arg(toQString(result.answer.str()), toQString(aoc::format_duration(result.elapsed))));
            }
            showResult(run.part, result, run.part == aoc::Part::One ? expected1 : expected2);
        }
        setBusy(false);
    });
}

void MainWindow::checkExamples()
{
    const aoc::Day* day = currentDay();
    if (day == nullptr || busy_) {
        return;
    }
    if (day->examples.empty()) {
        appendLog(QStringLiteral("Day %1 has no examples yet - add them to .examples in days/day%2.cpp.")
                      .arg(day->number)
                      .arg(day->number, 2, 10, QLatin1Char('0')));
        return;
    }

    setBusy(true, QStringLiteral("Checking examples of day %1 ...").arg(day->number));

    QtConcurrent::run([day] { return aoc::check_examples(*day); })
        .then(this, [this, number = day->number](std::vector<aoc::ExampleCheck> checks) {
            int passed = 0;
            int failed = 0;
            int notImplemented = 0;
            for (const aoc::ExampleCheck& check : checks) {
                if (!check.result.output.empty()) {
                    appendLog(formatOutput(check.result.output));
                }
                const QString prefix = QStringLiteral("Day %1, example %2, part %3: ")
                                           .arg(number)
                                           .arg(check.index + 1)
                                           .arg(static_cast<int>(check.part));
                switch (check.status) {
                case aoc::ExampleStatus::Passed:
                    ++passed;
                    appendLog(prefix + QStringLiteral("✓ passed   %1   (%2)")
                                           .arg(toQString(check.result.answer.str()),
                                                toQString(aoc::format_duration(check.result.elapsed))));
                    break;
                case aoc::ExampleStatus::Failed:
                    ++failed;
                    appendLog(prefix + QStringLiteral("✗ FAILED   got %1, expected %2")
                                           .arg(toQString(check.result.answer.str()), toQString(check.expected.str())));
                    break;
                case aoc::ExampleStatus::Error:
                    ++failed;
                    appendLog(prefix + QStringLiteral("✗ EXCEPTION: %1").arg(toQString(check.result.error)));
                    break;
                case aoc::ExampleStatus::NotImplemented:
                    ++notImplemented;
                    appendLog(prefix + QStringLiteral("- not implemented yet"));
                    break;
                }
            }
            if (checks.empty()) {
                appendLog(QStringLiteral("Day %1: no example has an expected answer yet.").arg(number));
            } else {
                appendLog(QStringLiteral("Day %1 examples: %2 passed, %3 failed, %4 not implemented")
                              .arg(number)
                              .arg(passed)
                              .arg(failed)
                              .arg(notImplemented));
            }
            setBusy(false);
        });
}

void MainWindow::showResult(aoc::Part part, const aoc::RunResult& result, const aoc::Answer& expected)
{
    ResultRow& row = results_[part == aoc::Part::One ? 0u : 1u];
    row.time->setText(toQString(aoc::format_duration(result.elapsed)));
    row.status->setStyleSheet({});
    row.status->clear();

    if (!result.ok()) {
        row.answer->clear();
        row.answer->setPlaceholderText(QStringLiteral("exception"));
        row.status->setText(QStringLiteral("✗ exception - see output"));
        row.status->setStyleSheet(kRed);
        row.copy->setEnabled(false);
        return;
    }
    if (!result.answer.has_value()) {
        row.answer->clear();
        row.answer->setPlaceholderText(QStringLiteral("not implemented yet"));
        row.time->clear();
        row.copy->setEnabled(false);
        return;
    }

    row.answer->setText(toQString(result.answer.str()));
    row.copy->setEnabled(true);
    if (expected.has_value()) {
        if (result.answer == expected) {
            row.status->setText(QStringLiteral("✓ matches example"));
            row.status->setStyleSheet(kGreen);
        } else {
            row.status->setText(QStringLiteral("✗ expected %1").arg(toQString(expected.str())));
            row.status->setStyleSheet(kRed);
        }
    }
}

void MainWindow::resetResults()
{
    for (ResultRow& row : results_) {
        row.answer->clear();
        row.answer->setPlaceholderText(QStringLiteral("-"));
        row.time->clear();
        row.status->clear();
        row.status->setStyleSheet({});
        row.copy->setEnabled(false);
    }
}

void MainWindow::setBusy(bool busy, const QString& message)
{
    busy_ = busy;
    const bool canRun = !busy && currentDay() != nullptr;
    for (QPushButton* button : {runPart1Button_, runPart2Button_, runBothButton_, checkExamplesButton_}) {
        button->setEnabled(canRun);
    }
    dayList_->setEnabled(!busy);
    sourceCombo_->setEnabled(!busy);

    if (busy) {
        setCursor(Qt::BusyCursor);
        statusBar()->showMessage(message);
    } else {
        unsetCursor();
        statusBar()->showMessage(message.isEmpty() ? QStringLiteral("Ready") : message);
    }
}

void MainWindow::appendLog(const QString& text)
{
    logEdit_->appendPlainText(text);
}

// ---------------------------------------------------------------------------
// Input file helpers
// ---------------------------------------------------------------------------

void MainWindow::pasteFromClipboard()
{
    const QString text = QApplication::clipboard()->text();
    if (text.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Clipboard is empty"),
                                 QStringLiteral("Copy your puzzle input first."));
        return;
    }

    if (currentSource() == kSourceCustom) {
        inputEdit_->setPlainText(text);
        return;
    }

    const auto path = puzzleInputPath();
    std::error_code ec;
    if (std::filesystem::exists(path, ec)) {
        const auto answer = QMessageBox::question(
            this, QStringLiteral("Overwrite input?"),
            QStringLiteral("%1 already exists. Replace it with the clipboard content?").arg(toQString(path)));
        if (answer != QMessageBox::Yes) {
            return;
        }
    }

    if (!aoc::write_text_file(path, aoc::normalize_newlines(text.toStdString()))) {
        QMessageBox::warning(this, QStringLiteral("Saving failed"),
                             QStringLiteral("Could not write %1").arg(toQString(path)));
        return;
    }
    appendLog(QStringLiteral("Saved puzzle input to %1").arg(toQString(path)));
    refreshInputView();
}

void MainWindow::openInputFolder()
{
    std::error_code ec;
    std::filesystem::create_directories(inputDir_, ec);
    QDesktopServices::openUrl(QUrl::fromLocalFile(toQString(inputDir_)));
}

void MainWindow::chooseInputFolder()
{
    const QString dir = QFileDialog::getExistingDirectory(this, QStringLiteral("Folder with dayNN.txt input files"),
                                                          toQString(inputDir_));
    if (dir.isEmpty()) {
        return;
    }
    inputDir_ = toPath(dir);
    QSettings().setValue(QStringLiteral("inputDir"), dir);
    refreshInputView();
}

// ---------------------------------------------------------------------------

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (busy_) {
        // A running solver cannot be interrupted safely (it might be stuck in an
        // endless loop), and Qt would wait for the worker thread on exit.
        const auto answer = QMessageBox::question(
            this, QStringLiteral("Solver still running"),
            QStringLiteral("A solver is still running. Quit anyway (the solver is killed)?"));
        if (answer != QMessageBox::Yes) {
            event->ignore();
            return;
        }
        QSettings().setValue(QStringLiteral("geometry"), saveGeometry());
        std::_Exit(0); // end the process immediately, without waiting for the worker
    }
    QSettings().setValue(QStringLiteral("geometry"), saveGeometry());
    QMainWindow::closeEvent(event);
}
