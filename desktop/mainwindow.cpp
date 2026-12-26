#include "mainwindow.h"

#include <QApplication>
#include <QByteArray>
#include <QCloseEvent>
#include <QComboBox>
#include <QFileDialog>
#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSaveFile>
#include <QShortcut>
#include <QSlider>
#include <QStatusBar>
#include <QTextBlockFormat>
#include <QTextCursor>
#include <QTextEdit>
#include <QTextDocument>
#include <QTextCharFormat>
#include <QtMath>
#include <QVBoxLayout>
#include <QWidget>
#include <QColor>
#include <QFileInfo>
#include <QSignalBlocker>
#include <QDir>

#include <algorithm>

namespace {

struct ThemeColors
{
  QString page;
  QString surface;
  QString text;
  QString muted;
  QString border;
  QString accent;
  QString accentHover;
};

ThemeColors colorsForTheme(const QString &theme)
{
  if (theme == QStringLiteral("dark")) {
    return {QStringLiteral("#171815"), QStringLiteral("#22231f"),
            QStringLiteral("#f4f5ef"), QStringLiteral("#aaaDA3"),
            QStringLiteral("#3a3b35"), QStringLiteral("#d6ff62"),
            QStringLiteral("#c7f34c")};
  }
  if (theme == QStringLiteral("warm")) {
    return {QStringLiteral("#ece3d5"), QStringLiteral("#faf5eb"),
            QStringLiteral("#342a20"), QStringLiteral("#827365"),
            QStringLiteral("#d9cbb8"), QStringLiteral("#edb86a"),
            QStringLiteral("#e2a84f")};
  }
  if (theme == QStringLiteral("sage")) {
    return {QStringLiteral("#e0e8df"), QStringLiteral("#f4f8f1"),
            QStringLiteral("#1e2b23"), QStringLiteral("#728075"),
            QStringLiteral("#ccd7ca"), QStringLiteral("#b5db93"),
            QStringLiteral("#a4cf7e")};
  }
  return {QStringLiteral("#e9eae4"), QStringLiteral("#f8f8f4"),
          QStringLiteral("#171815"), QStringLiteral("#777a70"),
          QStringLiteral("#d8d9d1"), QStringLiteral("#d6ff62"),
          QStringLiteral("#c7f34c")};
}

QLabel *makeValueLabel(const QString &text)
{
  auto *label = new QLabel(text);
  label->setObjectName(QStringLiteral("valueLabel"));
  label->setAlignment(Qt::AlignCenter);
  label->setMinimumWidth(54);
  return label;
}

QSlider *makeSlider(int minimum, int maximum, int value, QWidget *parent)
{
  auto *slider = new QSlider(Qt::Horizontal, parent);
  slider->setRange(minimum, maximum);
  slider->setValue(value);
  return slider;
}

QString voiceKey(const QVoice &voice)
{
  return voice.name() + QLatin1Char('|') + voice.locale().name();
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
  : QMainWindow(parent)
{
  setWindowTitle(tr("Read It - Desktop"));
  setMinimumSize(760, 640);
  resize(1120, 760);

  m_draftSaveTimer.setSingleShot(true);
  m_draftSaveTimer.setInterval(400);
  connect(&m_draftSaveTimer, &QTimer::timeout, this, [this] {
    m_settings.setValue(QStringLiteral("draft"), m_editor->toPlainText());
    m_settings.sync();
    if (m_settings.status() != QSettings::NoError)
      setStatus(tr("Unable to save the draft"), true);
  });

  buildUi();
  setupSpeech();
  loadSettings();
}

void MainWindow::buildUi()
{
  auto *central = new QWidget(this);
  auto *root = new QVBoxLayout(central);
  root->setContentsMargins(28, 20, 28, 20);
  root->setSpacing(18);

  auto *header = new QHBoxLayout;
  auto *brand = new QLabel(tr("Read It"));
  brand->setObjectName(QStringLiteral("brand"));
  header->addWidget(brand);
  header->addStretch();
  header->addWidget(new QLabel(tr("Theme")));

  m_themeCombo = new QComboBox;
  m_themeCombo->addItem(tr("Light"), QStringLiteral("light"));
  m_themeCombo->addItem(tr("Dark"), QStringLiteral("dark"));
  m_themeCombo->addItem(tr("Warm"), QStringLiteral("warm"));
  m_themeCombo->addItem(tr("Sage"), QStringLiteral("sage"));
  header->addWidget(m_themeCombo);

  auto *themeToggle = new QPushButton(tr("Toggle light/dark"));
  header->addWidget(themeToggle);
  root->addLayout(header);

  auto *workspace = new QHBoxLayout;
  workspace->setSpacing(22);

  auto *editorPanel = new QVBoxLayout;
  editorPanel->setSpacing(12);
  auto *textLabel = new QLabel(tr("Text"));
  textLabel->setObjectName(QStringLiteral("sectionLabel"));
  editorPanel->addWidget(textLabel);

  m_editor = new QPlainTextEdit;
  m_editor->setObjectName(QStringLiteral("textEditor"));
  m_editor->setPlaceholderText(tr("Type or paste something to read..."));
  editorPanel->addWidget(m_editor, 1);

  auto *editorFooter = new QHBoxLayout;
  m_characterCount = new QLabel;
  m_characterCount->setObjectName(QStringLiteral("mutedLabel"));
  m_readingTime = new QLabel;
  m_readingTime->setObjectName(QStringLiteral("mutedLabel"));
  editorFooter->addWidget(m_characterCount);
  editorFooter->addSpacing(12);
  editorFooter->addWidget(m_readingTime);
  editorFooter->addStretch();

  m_exportButton = new QPushButton(tr("Export .txt"));
  auto *clearButton = new QPushButton(tr("Clear"));
  editorFooter->addWidget(m_exportButton);
  editorFooter->addWidget(clearButton);
  editorPanel->addLayout(editorFooter);
  workspace->addLayout(editorPanel, 1);

  auto *controlsWidget = new QWidget;
  controlsWidget->setObjectName(QStringLiteral("controlsContent"));
  auto *controls = new QVBoxLayout(controlsWidget);
  controls->setSpacing(16);
  controls->setContentsMargins(0, 0, 0, 0);

  auto *voiceGroup = new QGroupBox(tr("Voice"));
  auto *voiceLayout = new QVBoxLayout(voiceGroup);
  m_voiceCombo = new QComboBox;
  voiceLayout->addWidget(m_voiceCombo);
  m_previewButton = new QPushButton(tr("Preview voice"));
  voiceLayout->addWidget(m_previewButton);
  controls->addWidget(voiceGroup);

  auto addSliderControl = [controls](const QString &title, QSlider *slider, QLabel *value) {
    auto *layout = new QVBoxLayout;
    auto *row = new QHBoxLayout;
    row->addWidget(new QLabel(title));
    row->addStretch();
    row->addWidget(value);
    layout->addLayout(row);
    layout->addWidget(slider);
    controls->addLayout(layout);
  };

  m_rateSlider = makeSlider(50, 200, 100, this);
  m_rateSlider->setSingleStep(10);
  m_rateValue = makeValueLabel(QStringLiteral("1.0x"));
  addSliderControl(tr("Speed"), m_rateSlider, m_rateValue);

  m_pitchSlider = makeSlider(50, 200, 100, this);
  m_pitchSlider->setSingleStep(10);
  m_pitchValue = makeValueLabel(QStringLiteral("1.0"));
  addSliderControl(tr("Pitch"), m_pitchSlider, m_pitchValue);

  auto *styleGroup = new QGroupBox(tr("Style options"));
  auto *styleLayout = new QFormLayout(styleGroup);
  styleLayout->setContentsMargins(14, 18, 14, 14);
  styleLayout->setSpacing(12);

  m_fontCombo = new QComboBox;
  m_fontCombo->addItem(tr("Serif"), QStringLiteral("serif"));
  m_fontCombo->addItem(tr("Sans-serif"), QStringLiteral("sans"));
  m_fontCombo->addItem(tr("Monospace"), QStringLiteral("mono"));
  styleLayout->addRow(tr("Text font"), m_fontCombo);

  m_fontSizeSlider = makeSlider(18, 36, 24, this);
  m_fontSizeValue = makeValueLabel(QStringLiteral("24 px"));
  auto *fontSizeRow = new QHBoxLayout;
  fontSizeRow->addWidget(m_fontSizeSlider, 1);
  fontSizeRow->addWidget(m_fontSizeValue);
  styleLayout->addRow(tr("Text size"), fontSizeRow);

  m_lineSpacingSlider = makeSlider(120, 200, 155, this);
  m_lineSpacingSlider->setSingleStep(5);
  m_lineSpacingSlider->setPageStep(10);
  m_lineSpacingValue = makeValueLabel(QStringLiteral("1.55"));
  auto *lineSpacingRow = new QHBoxLayout;
  lineSpacingRow->addWidget(m_lineSpacingSlider, 1);
  lineSpacingRow->addWidget(m_lineSpacingValue);
  styleLayout->addRow(tr("Line spacing"), lineSpacingRow);

  m_voicePresetCombo = new QComboBox;
  m_voicePresetCombo->addItem(tr("Natural"), QStringLiteral("natural"));
  m_voicePresetCombo->addItem(tr("Slow & clear"), QStringLiteral("slow"));
  m_voicePresetCombo->addItem(tr("Bright"), QStringLiteral("bright"));
  m_voicePresetCombo->addItem(tr("Deep"), QStringLiteral("deep"));
  m_voicePresetCombo->addItem(tr("Custom"), QStringLiteral("custom"));
  styleLayout->addRow(tr("Voice style"), m_voicePresetCombo);

  m_focusModeCombo = new QComboBox;
  m_focusModeCombo->addItem(tr("Off"), QStringLiteral("off"));
  m_focusModeCombo->addItem(tr("Current word"), QStringLiteral("word"));
  m_focusModeCombo->addItem(tr("Current sentence"), QStringLiteral("sentence"));
  styleLayout->addRow(tr("Reading focus"), m_focusModeCombo);
  controls->addWidget(styleGroup);

  auto *shortcutHint = new QLabel(tr("Shortcuts: Ctrl+Enter to speak or stop | Alt+P to pause | Esc to stop"));
  shortcutHint->setObjectName(QStringLiteral("mutedLabel"));
  shortcutHint->setWordWrap(true);
  controls->addWidget(shortcutHint);
  controls->addStretch();

  auto *controlsScroll = new QScrollArea;
  controlsScroll->setWidgetResizable(true);
  controlsScroll->setFrameShape(QFrame::NoFrame);
  controlsScroll->setMinimumWidth(300);
  controlsScroll->setMaximumWidth(380);
  controlsScroll->setWidget(controlsWidget);
  workspace->addWidget(controlsScroll, 0);
  root->addLayout(workspace, 1);

  auto *actions = new QHBoxLayout;
  actions->addStretch();
  m_pauseButton = new QPushButton(tr("Pause"));
  m_pauseButton->setEnabled(false);
  actions->addWidget(m_pauseButton);
  m_speakButton = new QPushButton(tr("Speak"));
  m_speakButton->setObjectName(QStringLiteral("primaryButton"));
  actions->addWidget(m_speakButton);
  root->addLayout(actions);

  setCentralWidget(central);
  statusBar()->showMessage(tr("Ready"));

  connect(m_editor, &QPlainTextEdit::textChanged, this, [this] {
    if (!m_trimmingText && m_editor->toPlainText().size() > 10000) {
      const QString text = m_editor->toPlainText();
      int limit = 10000;
      if (text.at(limit - 1).isHighSurrogate() && text.at(limit).isLowSurrogate())
        --limit;
      QTextCursor cursor(m_editor->document());
      cursor.setPosition(limit);
      cursor.setPosition(text.size(), QTextCursor::KeepAnchor);
      m_trimmingText = true;
      cursor.removeSelectedText();
      m_trimmingText = false;
      return;
    }
    updateCharacterCount();
    clearReadingFocus();
    m_draftSaveTimer.start();
  });
  connect(clearButton, &QPushButton::clicked, this, [this] {
    stopSpeech();
    m_editor->clear();
    m_settings.setValue(QStringLiteral("draft"), QString());
    m_draftSaveTimer.stop();
    updateCharacterCount();
    setStatus(tr("Ready"));
  });
  connect(m_exportButton, &QPushButton::clicked, this, [this] {
    const QString fileName = QFileDialog::getSaveFileName(
      this, tr("Export text"), QDir::home().filePath(QStringLiteral("read-it.txt")),
      tr("Text files (*.txt)"));
    if (fileName.isEmpty())
      return;

    QString path = fileName;
    if (QFileInfo(path).suffix().isEmpty())
      path += QStringLiteral(".txt");

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
      setStatus(tr("Unable to export: %1").arg(file.errorString()), true);
      return;
    }

    const QByteArray text = m_editor->toPlainText().toUtf8();
    if (file.write(text) != text.size() || !file.commit()) {
      const QString error = file.errorString();
      file.cancelWriting();
      setStatus(tr("Unable to export: %1").arg(error), true);
      return;
    }
    setStatus(tr("Text exported"));
  });

  connect(m_themeCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] {
    applyTheme(m_themeCombo->currentData().toString());
    saveSettings();
  });
  connect(themeToggle, &QPushButton::clicked, this, [this] {
    const QString next = m_theme == QStringLiteral("dark")
      ? QStringLiteral("light")
      : QStringLiteral("dark");
    m_themeCombo->setCurrentIndex(m_themeCombo->findData(next));
  });
  connect(m_fontCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] {
    applyFont(m_fontCombo->currentData().toString());
    saveSettings();
  });
  connect(m_fontSizeSlider, &QSlider::valueChanged, this, [this](int size) {
    m_fontSizeValue->setText(tr("%1 px").arg(size));
    QFont font = m_editor->font();
    font.setPixelSize(size);
    m_editor->setFont(font);
    m_settings.setValue(QStringLiteral("fontSize"), size);
  });
  connect(m_lineSpacingSlider, &QSlider::valueChanged, this, [this](int value) {
    m_lineSpacingValue->setText(QString::number(value / 100.0, 'f', 2));
    m_settings.setValue(QStringLiteral("lineSpacing"), value);
  });
  connect(m_lineSpacingSlider, &QSlider::sliderReleased, this, [this] {
    applyLineSpacing();
  });
  connect(m_rateSlider, &QSlider::valueChanged, this, [this] {
    updateSpeechParameters();
    if (!m_applyingVoicePreset)
      m_voicePresetCombo->setCurrentIndex(m_voicePresetCombo->findData(QStringLiteral("custom")));
  });
  connect(m_pitchSlider, &QSlider::valueChanged, this, [this] {
    updateSpeechParameters();
    if (!m_applyingVoicePreset)
      m_voicePresetCombo->setCurrentIndex(m_voicePresetCombo->findData(QStringLiteral("custom")));
  });
  connect(m_voicePresetCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] {
    applyVoicePreset(m_voicePresetCombo->currentData().toString());
    saveSettings();
  });
  connect(m_focusModeCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] {
    clearReadingFocus();
    if (m_focusModeCombo->currentData().toString() != QStringLiteral("off")
        && !m_wordProgressAvailable) {
      setStatus(tr("The speech engine does not support reading focus"), true);
    }
    saveSettings();
  });
  connect(m_voiceCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int index) {
    if (index >= 0 && index < m_voices.size())
      m_speech->setVoice(m_voices.at(index));
    saveSettings();
  });
  connect(m_previewButton, &QPushButton::clicked, this, [this] {
    if (m_speechAvailable)
      startSpeech(tr("This is a preview of the selected voice."), SpeechPurpose::Preview);
  });
  connect(m_speakButton, &QPushButton::clicked, this, [this] {
    if (speechIsActive()) {
      stopSpeech();
      setStatus(tr("Stopped"));
      return;
    }

    const QString text = m_editor->toPlainText().trimmed();
    if (text.isEmpty()) {
      setStatus(tr("Enter some text to begin"), true);
      m_editor->setFocus();
      return;
    }
    if (!m_speechAvailable) {
      setStatus(tr("No speech engine is available"), true);
      return;
    }
    startSpeech(text, SpeechPurpose::Reading);
  });
  connect(m_pauseButton, &QPushButton::clicked, this, [this] {
    if (m_speech->state() == QTextToSpeech::Paused) {
      m_speech->resume();
    } else if (m_speech->state() == QTextToSpeech::Speaking) {
      m_speech->pause();
    }
  });

  auto *speakShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Return")), this);
  connect(speakShortcut, &QShortcut::activated, m_speakButton, &QPushButton::click);
  auto *enterShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Enter")), this);
  connect(enterShortcut, &QShortcut::activated, m_speakButton, &QPushButton::click);
  auto *pauseShortcut = new QShortcut(QKeySequence(QStringLiteral("Alt+P")), this);
  connect(pauseShortcut, &QShortcut::activated, m_pauseButton, &QPushButton::click);
  auto *stopShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), this);
  connect(stopShortcut, &QShortcut::activated, this, [this] {
    if (speechIsActive()) {
      stopSpeech();
      setStatus(tr("Stopped"));
    }
  });
}

void MainWindow::setupSpeech()
{
  m_speech = new QTextToSpeech(this);
  const QTextToSpeech::Capabilities capabilities = m_speech->engineCapabilities();
  m_speechAvailable = !QTextToSpeech::availableEngines().isEmpty()
    && capabilities.testFlag(QTextToSpeech::Capability::Speak);
  m_wordProgressAvailable =
    capabilities.testFlag(QTextToSpeech::Capability::WordByWordProgress);
  if (!m_wordProgressAvailable) {
    m_focusModeCombo->setToolTip(
      tr("Reading focus requires a speech engine with word-by-word progress support."));
  }

  connect(m_speech, &QTextToSpeech::stateChanged, this, [this](QTextToSpeech::State state) {
    const bool active = state == QTextToSpeech::Speaking
      || state == QTextToSpeech::Synthesizing
      || state == QTextToSpeech::Paused;
    m_speakButton->setText(active ? tr("Stop") : tr("Speak"));
    m_pauseButton->setEnabled(m_speechAvailable
      && (state == QTextToSpeech::Speaking || state == QTextToSpeech::Paused));
    m_pauseButton->setText(state == QTextToSpeech::Paused ? tr("Resume") : tr("Pause"));

    if (state == QTextToSpeech::Speaking) {
      setStatus(m_speechPurpose == SpeechPurpose::Preview
        ? tr("Previewing voice") : tr("Speaking"));
    } else if (state == QTextToSpeech::Paused) {
      setStatus(tr("Paused"));
    } else if (state == QTextToSpeech::Ready) {
      if (m_speechPurpose == SpeechPurpose::Reading)
        setStatus(tr("Finished"));
      else if (m_speechPurpose == SpeechPurpose::Preview)
        setStatus(tr("Preview finished"));
      m_speechPurpose = SpeechPurpose::None;
      clearReadingFocus();
    } else if (state == QTextToSpeech::Error) {
      setStatus(m_speech->errorString(), true);
      m_speechPurpose = SpeechPurpose::None;
      clearReadingFocus();
    }
  });
  connect(m_speech, &QTextToSpeech::errorOccurred, this,
          [this](QTextToSpeech::ErrorReason, const QString &message) {
    setStatus(message, true);
  });
  connect(m_speech, &QTextToSpeech::sayingWord, this,
          [this](const QString &, qsizetype, qsizetype start, qsizetype length) {
    if (m_speechPurpose == SpeechPurpose::Reading
        && m_speech->state() == QTextToSpeech::Speaking) {
      updateReadingFocus(start, length);
    }
  });
  connect(m_speech, &QTextToSpeech::engineChanged, this, [this] {
    refreshVoices();
  });
  connect(m_speech, &QTextToSpeech::localeChanged, this, [this] {
    refreshVoices();
  });

  refreshVoices();
  m_previewButton->setEnabled(m_speechAvailable);
  if (!m_speechAvailable) {
    m_speakButton->setEnabled(false);
    setStatus(tr("No compatible text-to-speech engine is available"), true);
  }
}

void MainWindow::loadSettings()
{
  QString draft = m_settings.value(QStringLiteral("draft")).toString();
  if (draft.size() > 10000) {
    int limit = 10000;
    if (draft.at(limit - 1).isHighSurrogate() && draft.at(limit).isLowSurrogate())
      --limit;
    draft.truncate(limit);
  }
  {
    const QSignalBlocker blocker(m_editor);
    m_editor->setPlainText(draft);
  }
  updateCharacterCount();

  const QString theme = m_settings.value(QStringLiteral("theme"), QStringLiteral("light")).toString();
  const int themeIndex = m_themeCombo->findData(theme);
  {
    const QSignalBlocker blocker(m_themeCombo);
    m_themeCombo->setCurrentIndex(themeIndex >= 0 ? themeIndex : 0);
  }
  applyTheme(m_themeCombo->currentData().toString());

  const QString font = m_settings.value(QStringLiteral("font"), QStringLiteral("serif")).toString();
  const int fontIndex = m_fontCombo->findData(font);
  {
    const QSignalBlocker blocker(m_fontCombo);
    m_fontCombo->setCurrentIndex(fontIndex >= 0 ? fontIndex : 0);
  }
  applyFont(m_fontCombo->currentData().toString());

  {
    const QSignalBlocker blocker(m_fontSizeSlider);
    m_fontSizeSlider->setValue(m_settings.value(QStringLiteral("fontSize"), 24).toInt());
  }
  m_fontSizeValue->setText(tr("%1 px").arg(m_fontSizeSlider->value()));
  QFont editorFont = m_editor->font();
  editorFont.setPixelSize(m_fontSizeSlider->value());
  m_editor->setFont(editorFont);

  {
    const QSignalBlocker blocker(m_lineSpacingSlider);
    m_lineSpacingSlider->setValue(m_settings.value(QStringLiteral("lineSpacing"), 155).toInt());
  }
  m_lineSpacingValue->setText(QString::number(m_lineSpacingSlider->value() / 100.0, 'f', 2));
  applyLineSpacing();

  {
    const QSignalBlocker rateBlocker(m_rateSlider);
    const QSignalBlocker pitchBlocker(m_pitchSlider);
    m_rateSlider->setValue(m_settings.value(QStringLiteral("rate"), 100).toInt());
    m_pitchSlider->setValue(m_settings.value(QStringLiteral("pitch"), 100).toInt());
  }
  m_rateValue->setText(QStringLiteral("%1x").arg(m_rateSlider->value() / 100.0, 0, 'f', 1));
  m_pitchValue->setText(QString::number(m_pitchSlider->value() / 100.0, 'f', 1));
  updateSpeechParameters();

  const QString preset = m_settings.value(QStringLiteral("voicePreset"), QStringLiteral("natural")).toString();
  const int presetIndex = m_voicePresetCombo->findData(preset);
  {
    const QSignalBlocker blocker(m_voicePresetCombo);
    m_voicePresetCombo->setCurrentIndex(presetIndex >= 0 ? presetIndex : 0);
  }
  if (m_voicePresetCombo->currentData().toString() != QStringLiteral("custom"))
    applyVoicePreset(m_voicePresetCombo->currentData().toString());

  const QString focusMode = m_settings.value(QStringLiteral("focusMode"), QStringLiteral("off")).toString();
  const int focusIndex = m_focusModeCombo->findData(focusMode);
  {
    const QSignalBlocker blocker(m_focusModeCombo);
    m_focusModeCombo->setCurrentIndex(focusIndex >= 0 ? focusIndex : 0);
  }

  const QString savedVoice = m_settings.value(QStringLiteral("voice")).toString();
  const int voiceIndex = m_voiceCombo->findData(savedVoice);
  if (voiceIndex >= 0) {
    const QSignalBlocker blocker(m_voiceCombo);
    m_voiceCombo->setCurrentIndex(voiceIndex);
    if (voiceIndex < m_voices.size())
      m_speech->setVoice(m_voices.at(voiceIndex));
  }
}

void MainWindow::saveSettings()
{
  m_settings.setValue(QStringLiteral("theme"), m_themeCombo->currentData());
  m_settings.setValue(QStringLiteral("font"), m_fontCombo->currentData());
  m_settings.setValue(QStringLiteral("fontSize"), m_fontSizeSlider->value());
  m_settings.setValue(QStringLiteral("lineSpacing"), m_lineSpacingSlider->value());
  m_settings.setValue(QStringLiteral("voicePreset"), m_voicePresetCombo->currentData());
  m_settings.setValue(QStringLiteral("focusMode"), m_focusModeCombo->currentData());
  m_settings.setValue(QStringLiteral("rate"), m_rateSlider->value());
  m_settings.setValue(QStringLiteral("pitch"), m_pitchSlider->value());
  m_settings.setValue(QStringLiteral("voice"), selectedVoiceKey());
}

void MainWindow::refreshVoices()
{
  if (!m_speech)
    return;

  QString preferred = m_voiceCombo->currentData().toString();
  if (preferred.isEmpty())
    preferred = m_settings.value(QStringLiteral("voice")).toString();

  m_voices = m_speech->availableVoices();
  std::sort(m_voices.begin(), m_voices.end(), [](const QVoice &left, const QVoice &right) {
    const int localeOrder = QString::compare(left.locale().name(), right.locale().name(),
                                             Qt::CaseInsensitive);
    return localeOrder == 0
      ? QString::compare(left.name(), right.name(), Qt::CaseInsensitive) < 0
      : localeOrder < 0;
  });

  const QSignalBlocker blocker(m_voiceCombo);
  m_voiceCombo->clear();
  if (m_voices.isEmpty()) {
    m_voiceCombo->addItem(tr("System default voice"), QString());
    return;
  }

  for (const QVoice &voice : m_voices) {
    m_voiceCombo->addItem(
      QStringLiteral("%1 - %2").arg(voice.name(), voice.locale().name()), voiceKey(voice));
  }
  const int index = m_voiceCombo->findData(preferred);
  m_voiceCombo->setCurrentIndex(index >= 0 ? index : 0);
  if (m_voiceCombo->currentIndex() >= 0)
    m_speech->setVoice(m_voices.at(m_voiceCombo->currentIndex()));
}

void MainWindow::updateCharacterCount()
{
  const QString text = m_editor->toPlainText();
  const int characterCount = text.size();
  const int wordCount = text.trimmed().isEmpty()
    ? 0
    : text.trimmed().split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts).size();
  const int seconds = wordCount == 0
    ? 0
    : qMax(1, qRound(wordCount * 60.0 / 200.0));

  m_characterCount->setText(tr("%1 %2")
    .arg(characterCount)
    .arg(characterCount == 1 ? tr("character") : tr("characters")));
  const QString readingTime = seconds < 60
    ? tr("~%1 sec read").arg(seconds)
    : tr("~%1 min read").arg(qCeil(seconds / 60.0));
  m_readingTime->setText(tr("%1 %2 | %3")
    .arg(wordCount)
    .arg(wordCount == 1 ? tr("word") : tr("words"))
    .arg(readingTime));
  m_exportButton->setEnabled(characterCount > 0);
}

void MainWindow::updateSpeechParameters()
{
  m_rateValue->setText(QStringLiteral("%1x").arg(m_rateSlider->value() / 100.0, 0, 'f', 1));
  m_pitchValue->setText(QString::number(m_pitchSlider->value() / 100.0, 'f', 1));
  if (m_speech) {
    m_speech->setRate(sliderValueToSpeechValue(m_rateSlider->value()));
    m_speech->setPitch(sliderValueToSpeechValue(m_pitchSlider->value()));
  }
  m_settings.setValue(QStringLiteral("rate"), m_rateSlider->value());
  m_settings.setValue(QStringLiteral("pitch"), m_pitchSlider->value());
}

void MainWindow::applyLineSpacing()
{
  const QTextCursor originalCursor = m_editor->textCursor();
  const int position = originalCursor.position();
  const int anchor = originalCursor.anchor();
  QTextCursor cursor(m_editor->document());
  cursor.select(QTextCursor::Document);
  QTextBlockFormat format;
  format.setLineHeight(m_lineSpacingSlider->value(), QTextBlockFormat::ProportionalHeight);
  cursor.mergeBlockFormat(format);

  QTextCursor restored(m_editor->document());
  restored.setPosition(qMin(anchor, m_editor->document()->characterCount() - 1));
  restored.setPosition(qMin(position, m_editor->document()->characterCount() - 1),
                       QTextCursor::KeepAnchor);
  m_editor->setTextCursor(restored);
}

void MainWindow::applyTheme(const QString &theme)
{
  m_theme = theme;
  const ThemeColors colors = colorsForTheme(theme);
  const QString style = QStringLiteral(
    "QWidget { background-color: %1; color: %2; }"
    "QMainWindow { background-color: %1; }"
    "QGroupBox { border: 1px solid %5; border-radius: 10px; margin-top: 10px; padding-top: 10px; }"
    "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 5px; color: %4; }"
    "QPlainTextEdit { background-color: %3; border: 1px solid %5; border-radius: 12px; padding: 16px; selection-background-color: %6; }"
    "QComboBox, QPushButton { background-color: %3; border: 1px solid %5; border-radius: 8px; padding: 8px 12px; }"
    "QComboBox::drop-down { border: 0; width: 22px; }"
    "QComboBox QAbstractItemView { background-color: %3; selection-background-color: %6; }"
    "QPushButton:hover { background-color: %1; }"
    "QPushButton#primaryButton { background-color: %6; border-color: %6; color: #171815; font-weight: 700; }"
    "QPushButton#primaryButton:hover { background-color: %7; border-color: %7; }"
    "QPushButton:disabled { color: %4; }"
    "QLabel#brand { font-size: 22px; font-weight: 700; }"
    "QLabel#sectionLabel { color: %4; font-weight: 700; letter-spacing: 1px; }"
    "QLabel#mutedLabel { color: %4; }"
    "QLabel#valueLabel { background-color: %1; border-radius: 6px; padding: 4px; font-weight: 600; }"
    "QSlider::groove:horizontal { height: 4px; background: %5; border-radius: 2px; }"
    "QSlider::handle:horizontal { background: %2; border: 2px solid %3; width: 14px; height: 14px; margin: -6px 0; border-radius: 8px; }"
  ).arg(colors.page, colors.text, colors.surface, colors.muted,
        colors.border, colors.accent, colors.accentHover);
  qApp->setStyleSheet(style);
  m_settings.setValue(QStringLiteral("theme"), theme);
}

void MainWindow::applyFont(const QString &fontName)
{
  QFont font;
  if (fontName == QStringLiteral("sans")) {
    font.setFamilies({QStringLiteral("Inter"), QStringLiteral("Segoe UI"), QStringLiteral("Arial")});
  } else if (fontName == QStringLiteral("mono")) {
    font.setFamilies({QStringLiteral("Cascadia Code"), QStringLiteral("Consolas"),
                      QStringLiteral("Monospace")});
  } else {
    font.setFamilies({QStringLiteral("Georgia"), QStringLiteral("Times New Roman"),
                      QStringLiteral("Serif")});
  }
  font.setPixelSize(m_fontSizeSlider->value());
  m_editor->setFont(font);
  m_settings.setValue(QStringLiteral("font"), fontName);
}

void MainWindow::applyVoicePreset(const QString &preset)
{
  int rate = 100;
  int pitch = 100;
  if (preset == QStringLiteral("slow")) {
    rate = 80;
    pitch = 110;
  } else if (preset == QStringLiteral("bright")) {
    rate = 110;
    pitch = 120;
  } else if (preset == QStringLiteral("deep")) {
    rate = 90;
    pitch = 80;
  } else if (preset == QStringLiteral("custom")) {
    return;
  }

  m_applyingVoicePreset = true;
  m_rateSlider->setValue(rate);
  m_pitchSlider->setValue(pitch);
  m_applyingVoicePreset = false;
  updateSpeechParameters();
}

void MainWindow::startSpeech(const QString &text, SpeechPurpose purpose)
{
  if (speechIsActive()) {
    m_speechPurpose = SpeechPurpose::None;
    m_speech->stop();
  }

  m_spokenText = text;
  m_speechPurpose = purpose;
  updateSpeechParameters();
  if (m_voiceCombo->currentIndex() >= 0
      && m_voiceCombo->currentIndex() < m_voices.size()) {
    m_speech->setVoice(m_voices.at(m_voiceCombo->currentIndex()));
  }
  setStatus(purpose == SpeechPurpose::Preview ? tr("Previewing voice") : tr("Speaking"));
  m_speech->say(text);
}

void MainWindow::stopSpeech()
{
  m_speechPurpose = SpeechPurpose::None;
  if (m_speech && speechIsActive())
    m_speech->stop();
  clearReadingFocus();
}

void MainWindow::updateReadingFocus(qsizetype start, qsizetype length)
{
  const QString currentText = m_editor->toPlainText();
  if (m_focusModeCombo->currentData().toString() == QStringLiteral("off")
      || currentText != m_spokenText || start < 0 || start >= currentText.size()) {
    clearReadingFocus();
    return;
  }

  const int wordStart = static_cast<int>(start);
  const int wordEnd = qMin(currentText.size(), wordStart + qMax<qsizetype>(length, 1));
  int segmentStart = wordStart;
  int segmentEnd = wordEnd;

  if (m_focusModeCombo->currentData().toString() == QStringLiteral("sentence")) {
    while (segmentStart > 0) {
      const QChar previous = currentText.at(segmentStart - 1);
      if (previous == QLatin1Char('.') || previous == QLatin1Char('!')
          || previous == QLatin1Char('?') || previous == QLatin1Char('\n')) {
        break;
      }
      --segmentStart;
    }
    while (segmentStart < wordStart && currentText.at(segmentStart).isSpace())
      ++segmentStart;

    while (segmentEnd < currentText.size()) {
      const QChar next = currentText.at(segmentEnd);
      if (next == QLatin1Char('.') || next == QLatin1Char('!')
          || next == QLatin1Char('?') || next == QLatin1Char('\n')) {
        if (next != QLatin1Char('\n'))
          ++segmentEnd;
        break;
      }
      ++segmentEnd;
    }
  }

  QList<QTextEdit::ExtraSelection> selections;
  const ThemeColors colors = colorsForTheme(m_theme);
  if (segmentEnd > segmentStart && segmentEnd <= currentText.size()) {
    QTextEdit::ExtraSelection sentence;
    sentence.cursor = QTextCursor(m_editor->document());
    sentence.cursor.setPosition(segmentStart);
    sentence.cursor.setPosition(segmentEnd, QTextCursor::KeepAnchor);
    sentence.format.setBackground(QColor(colors.accent).lighter(175));
    selections.append(sentence);
  }

  QTextEdit::ExtraSelection word;
  word.cursor = QTextCursor(m_editor->document());
  word.cursor.setPosition(wordStart);
  word.cursor.setPosition(wordEnd, QTextCursor::KeepAnchor);
  word.format.setBackground(QColor(colors.accent));
  word.format.setForeground(QColor(QStringLiteral("#171815")));
  selections.append(word);
  m_editor->setExtraSelections(selections);
}

void MainWindow::clearReadingFocus()
{
  if (m_editor)
    m_editor->setExtraSelections({});
}

void MainWindow::setStatus(const QString &message, bool isError)
{
  statusBar()->setStyleSheet(isError ? QStringLiteral("color: #d85b50;") : QString());
  statusBar()->showMessage(message);
}

bool MainWindow::speechIsActive() const
{
  if (!m_speech)
    return false;
  const QTextToSpeech::State state = m_speech->state();
  return state == QTextToSpeech::Speaking || state == QTextToSpeech::Synthesizing
    || state == QTextToSpeech::Paused;
}

double MainWindow::sliderValueToSpeechValue(int value) const
{
  return value < 100 ? (value - 100) / 50.0 : (value - 100) / 100.0;
}

QString MainWindow::selectedVoiceKey() const
{
  return m_voiceCombo ? m_voiceCombo->currentData().toString() : QString();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
  m_draftSaveTimer.stop();
  saveSettings();
  m_settings.setValue(QStringLiteral("draft"), m_editor->toPlainText());
  m_settings.sync();
  QMainWindow::closeEvent(event);
}
