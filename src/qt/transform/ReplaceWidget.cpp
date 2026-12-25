
// You may need to build the project (run Qt uic code generator) to get "ui_ReplaceWidget.h" resolved

#include "ReplaceWidget.h"
#include "FunctionNames.h"
#include "ui_ReplaceWidget.h"
#include "qt/widget/ComboHelper.h"
#include "qt/widget/DialogHelper.h"
#include "model/transform/CellFunction.h"
#include "qt/ErrorDialog.h"

#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"

#include <QCheckBox>
#include <QRegularExpression>

namespace dtp {
static auto logger = spdlog::basic_logger_mt("ReplaceWidget", LOG_FILE());
namespace {
// Expands \\N back-references (N = 0..99) in replacement, matching QString::replace(QRegularExpression, ...).
QString expandBackReferences(const QString& replacement, const QRegularExpressionMatch& found) {
    QString expanded;
    const qsizetype size = replacement.size();
    for (qsizetype i = 0; i < size; ++i) {
        if (replacement[i] != u'\\' || i + 1 >= size || !replacement[i + 1].isDigit()) {
            expanded += replacement[i];
            continue;
        }
        int group = replacement[i + 1].digitValue();
        qsizetype digits = 1;
        if (i + 2 < size && replacement[i + 2].isDigit()) {
            const int twoDigitGroup = group * 10 + replacement[i + 2].digitValue();
            if (twoDigitGroup <= found.lastCapturedIndex()) {
                group = twoDigitGroup;
                digits = 2;
            }
        }
        if (group <= found.lastCapturedIndex()) {
            expanded += found.captured(group);
        }
        i += digits;
    }
    return expanded;
}
}  // namespace

ReplaceWidget::ReplaceWidget(const DataFrameSpec& input, const DataFrameSpec& output, const FieldSpecPtr& inField, const FieldSpecPtr& outField,
                      const MapStepPtr& mapStep, QWidget* parent)
    : TransformWidget(mapStep, inField, outField, parent), _input(input), _output(output), _ui(new Ui::ReplaceWidget) {
    _ui->setupUi(this);
    dialog::applyButtonFrameLayout(this, _ui->buttonFrame, {_ui->saveButton, _ui->cancelButton});
    connect(_ui->saveButton, &QPushButton::clicked, this, &ReplaceWidget::save);
    connect(_ui->cancelButton, &QPushButton::clicked, this, &ReplaceWidget::cancel);
    connect(_ui->testButton, &QPushButton::clicked, this, &ReplaceWidget::runTest);
    connect(_ui->regexCheck, &QCheckBox::checkStateChanged, this, &ReplaceWidget::setUseRegex);
    connect(_ui->allMatchesCheck, &QCheckBox::checkStateChanged, this, &ReplaceWidget::setReplaceAll);
    // the app stylesheet (QLineEdit min-width: 3em) replaces the minimumSize from ReplaceWidget.ui when an edit is polished
    for (QLineEdit* edit : {_ui->sampleText, _ui->resultText}) {
        const int width = edit->minimumWidth();
        edit->ensurePolished();
        edit->setMinimumWidth(width);
    }
    combo::populateFieldCombo(_ui->inputCombo, _input);
    combo::populateFieldCombo(_ui->outputCombo, _output);
    combo::selectField(_ui->inputCombo, inField);
    combo::selectField(_ui->outputCombo, outField);
    // show the arguments of the mapping the widget was opened from. the check box signal updates _replaceAll
    if (const SingleTransform* tf = openedTransform()) {
        if (const auto* args = std::get_if<ReplaceArgs>(&tf->functionArgs)) {
            _ui->matchText->setText(QString::fromStdString(args->match));
            _ui->replaceText->setText(QString::fromStdString(args->replacement));
            _ui->allMatchesCheck->setChecked(args->replaceAll);
            _replaceAll = args->replaceAll;
        }
    }
}

ReplaceWidget::~ReplaceWidget() {
    delete _ui;
}

void ReplaceWidget::runTest() {
    const QString sample = _ui->sampleText->text();
    const QString match = _ui->matchText->text();
    const QString replace = _ui->replaceText->text();

    if (match.isEmpty()) {
        _ui->resultText->setText(sample);
        return;
    }
    if (!_useRegex) {
        QString result = sample;
        if (_replaceAll) {
            result.replace(match, replace);
        } else if (const qsizetype pos = result.indexOf(match); pos >= 0) {
            result.replace(pos, match.size(), replace);
        }
        _ui->resultText->setText(result);
        return;
    }

    const QRegularExpression regex(match);
    if (!regex.isValid()) {
        _ui->resultText->setText(tr("Invalid regular expression: %1").arg(regex.errorString()));
        return;
    }

    QString result = sample;
    if (_replaceAll) {
        result.replace(regex, replace);
    } else if (const QRegularExpressionMatch found = regex.match(sample); found.hasMatch()) {
        result.replace(found.capturedStart(), found.capturedLength(), expandBackReferences(replace, found));
    }
    _ui->resultText->setText(result);
}

void ReplaceWidget::setReplaceAll(Qt::CheckState replaceAll) {
    _replaceAll = replaceAll == Qt::CheckState::Checked;
}

void ReplaceWidget::setUseRegex(Qt::CheckState useRegex) {
    _useRegex = useRegex == Qt::CheckState::Checked;
}

void ReplaceWidget::save() {
    // makeReplace matches plain text only
    if (_useRegex) {
        showWarningDialog("Regex Not Supported", "Regular expression replace is not supported yet.", logger);
        return;
    }
    ReplaceArgs args{.match = _ui->matchText->text().toStdString(), .replacement = _ui->replaceText->text().toStdString(), .caseSensitive = true,
                     .replaceAll = _replaceAll};
    const CellFunction cf = makeReplace(args.match, args.replacement, args.caseSensitive, args.replaceAll);
    if (!saveTransform(_ui->inputCombo, _ui->outputCombo, _input, _output, cf, std::string(FUNC_REPLACE), std::move(args))) {
        return;
    }
    emit transformSaved();
}

void ReplaceWidget::cancel() {
    cancelTransform();
}

}  // namespace dtp
