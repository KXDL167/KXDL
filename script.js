const textInput = document.querySelector("#textInput");
const charCount = document.querySelector("#charCount");
const readingStats = document.querySelector("#readingStats");
const clearButton = document.querySelector("#clearButton");
const exportButton = document.querySelector("#exportButton");
const voiceSelect = document.querySelector("#voiceSelect");
const previewButton = document.querySelector("#previewButton");
const rateRange = document.querySelector("#rateRange");
const pitchRange = document.querySelector("#pitchRange");
const rateValue = document.querySelector("#rateValue");
const pitchValue = document.querySelector("#pitchValue");
const speakButton = document.querySelector("#speakButton");
const pauseButton = document.querySelector("#pauseButton");
const status = document.querySelector("#status");
const statusText = document.querySelector("#statusText");
const themeButton = document.querySelector("#themeButton");
const themeSelect = document.querySelector("#themeSelect");
const fontSelect = document.querySelector("#fontSelect");
const fontSizeRange = document.querySelector("#fontSizeRange");
const fontSizeValue = document.querySelector("#fontSizeValue");
const lineHeightRange = document.querySelector("#lineHeightRange");
const lineHeightValue = document.querySelector("#lineHeightValue");
const voicePresetSelect = document.querySelector("#voicePresetSelect");
const focusModeSelect = document.querySelector("#focusModeSelect");
const readingFocus = document.querySelector("#readingFocus");

let voices = [];
let speechSession = 0;
let lastBoundary = null;

function setStatus(message, state = "") {
  statusText.textContent = message;
  status.className = `status ${state}`.trim();
}

function loadVoices() {
  if (!("speechSynthesis" in window)) {
    voiceSelect.innerHTML = '<option value="">Speech unavailable</option>';
    previewButton.disabled = true;
    return;
  }

  previewButton.disabled = false;
  voices = speechSynthesis.getVoices();
  voiceSelect.innerHTML = "";

  if (!voices.length) {
    const option = document.createElement("option");
    option.textContent = "Default voice";
    voiceSelect.appendChild(option);
    return;
  }

  const preferredLanguages = ["en-US", "en-GB"];
  const sortedVoices = [...voices].sort((a, b) => {
    const aPreferred = preferredLanguages.includes(a.lang) ? 0 : 1;
    const bPreferred = preferredLanguages.includes(b.lang) ? 0 : 1;
    return aPreferred - bPreferred || a.name.localeCompare(b.name);
  });

  for (const voice of sortedVoices) {
    const option = document.createElement("option");
    option.value = voices.indexOf(voice).toString();
    option.textContent = `${voice.name} — ${voice.lang}`;
    voiceSelect.appendChild(option);
  }
}

function updateCharacterCount() {
  const count = textInput.value.length;
  charCount.textContent = `${count.toLocaleString()} ${count === 1 ? "character" : "characters"}`;
  const words = textInput.value.trim().match(/\S+/g) || [];
  const seconds = words.length ? Math.max(1, Math.round((words.length / 200) * 60)) : 0;
  const readingTime = seconds < 60
    ? `~${seconds} sec read`
    : `~${Math.ceil(seconds / 60)} min read`;
  readingStats.textContent = `${words.length.toLocaleString()} ${words.length === 1 ? "word" : "words"} · ${readingTime}`;
  exportButton.disabled = count === 0;
}

function stopSpeech() {
  speechSession += 1;
  lastBoundary = null;
  readingFocus.hidden = true;
  if ("speechSynthesis" in window) {
    speechSynthesis.cancel();
  }
  pauseButton.disabled = true;
  pauseButton.querySelector("span").textContent = "Pause";
  speakButton.querySelector("span").textContent = "Speak";
}

function playSpeech(text, startMessage, endMessage) {
  stopSpeech();
  const utterance = new SpeechSynthesisUtterance(text);
  utterance.rate = Number(rateRange.value);
  utterance.pitch = Number(pitchRange.value);
  const currentSession = speechSession;

  if (voices.length && voiceSelect.value !== "") {
    utterance.voice = voices[Number(voiceSelect.value)];
  }

  utterance.onstart = () => {
    if (currentSession !== speechSession) return;
    setStatus(startMessage, "speaking");
    pauseButton.disabled = false;
    speakButton.querySelector("span").textContent = "Stop";
  };

  utterance.onend = () => {
    if (currentSession !== speechSession) return;
    stopSpeech();
    setStatus(endMessage);
  };

  utterance.onerror = (event) => {
    if (currentSession !== speechSession) return;
    stopSpeech();
    setStatus(event.error === "canceled" ? "Stopped" : "Unable to play speech", "error");
  };

  utterance.onboundary = (event) => {
    if (currentSession !== speechSession || focusModeSelect.value === "off") return;
    lastBoundary = { text, charIndex: event.charIndex, charLength: event.charLength };
    renderReadingFocus(lastBoundary);
  };

  speechSynthesis.speak(utterance);
}

function renderReadingFocus(boundary) {
  const { text, charIndex, charLength } = boundary;
  if (!Number.isFinite(charIndex)) return;
  const index = Math.max(0, Math.min(charIndex, text.length));
  const length = Number.isFinite(charLength) && charLength > 0 ? charLength : 0;
  let wordStart = index;
  let wordEnd = index + length;

  if (!length) {
    while (wordStart > 0 && !/\s/.test(text[wordStart - 1])) wordStart -= 1;
    while (wordEnd < text.length && !/\s/.test(text[wordEnd])) wordEnd += 1;
  }

  let segmentStart = wordStart;
  let segmentEnd = wordEnd;
  if (focusModeSelect.value === "sentence") {
    while (segmentStart > 0 && !/[.!?\n]/.test(text[segmentStart - 1])) segmentStart -= 1;
    while (segmentStart < segmentEnd && /\s/.test(text[segmentStart])) segmentStart += 1;
    while (segmentEnd < text.length && !/[.!?\n]/.test(text[segmentEnd])) segmentEnd += 1;
    if (segmentEnd < text.length && /[.!?]/.test(text[segmentEnd])) segmentEnd += 1;
  }

  readingFocus.replaceChildren(
    document.createTextNode(text.slice(segmentStart, wordStart)),
    Object.assign(document.createElement("mark"), { textContent: text.slice(wordStart, wordEnd) }),
    document.createTextNode(text.slice(wordEnd, segmentEnd))
  );
  readingFocus.hidden = false;
}

function speak() {
  const text = textInput.value.trim();

  if (!text) {
    setStatus("Enter some text to begin", "error");
    textInput.focus();
    return;
  }

  if (!("speechSynthesis" in window)) {
    setStatus("Speech is not supported in this browser", "error");
    return;
  }

  playSpeech(text, "Speaking", "Finished");
}

textInput.addEventListener("input", () => {
  updateCharacterCount();
  localStorage.setItem("read-it-draft", textInput.value);
});

clearButton.addEventListener("click", () => {
  stopSpeech();
  textInput.value = "";
  localStorage.removeItem("read-it-draft");
  updateCharacterCount();
  setStatus("Ready");
  textInput.focus();
});

exportButton.addEventListener("click", () => {
  if (!textInput.value) return;

  const file = new Blob([textInput.value], { type: "text/plain;charset=utf-8" });
  const url = URL.createObjectURL(file);
  const download = document.createElement("a");
  download.href = url;
  download.download = "read-it.txt";
  document.body.appendChild(download);
  download.click();
  download.remove();
  setTimeout(() => URL.revokeObjectURL(url), 1000);
});

previewButton.addEventListener("click", () => {
  if (!("speechSynthesis" in window)) {
    setStatus("Speech is not supported in this browser", "error");
    return;
  }

  playSpeech("This is a preview of the selected voice.", "Previewing voice", "Preview finished");
});

speakButton.addEventListener("click", () => {
  if ("speechSynthesis" in window && (speechSynthesis.speaking || speechSynthesis.pending)) {
    stopSpeech();
    setStatus("Stopped");
  } else {
    speak();
  }
});

pauseButton.addEventListener("click", () => {
  if (speechSynthesis.paused) {
    speechSynthesis.resume();
    pauseButton.querySelector("span").textContent = "Pause";
    setStatus("Speaking", "speaking");
  } else {
    speechSynthesis.pause();
    pauseButton.querySelector("span").textContent = "Resume";
    setStatus("Paused");
  }
});

rateRange.addEventListener("input", () => {
  rateValue.textContent = `${Number(rateRange.value).toFixed(1)}×`;
  voicePresetSelect.value = "custom";
  localStorage.setItem("read-it-voice-preset", "custom");
  localStorage.setItem("read-it-rate", rateRange.value);
});

pitchRange.addEventListener("input", () => {
  pitchValue.textContent = Number(pitchRange.value).toFixed(1);
  voicePresetSelect.value = "custom";
  localStorage.setItem("read-it-voice-preset", "custom");
  localStorage.setItem("read-it-pitch", pitchRange.value);
});

function applyTheme(theme) {
  document.documentElement.classList.remove("dark", "warm", "sage");
  if (theme !== "light") document.documentElement.classList.add(theme);
  themeSelect.value = theme;
  themeButton.setAttribute("aria-label", theme === "dark" ? "Switch to light mode" : "Switch to dark mode");
  localStorage.setItem("read-it-theme", theme);
}

themeSelect.addEventListener("change", () => applyTheme(themeSelect.value));

themeButton.addEventListener("click", () => {
  applyTheme(document.documentElement.classList.contains("dark") ? "light" : "dark");
});

fontSelect.addEventListener("change", () => {
  const fonts = {
    serif: 'Georgia, "Times New Roman", serif',
    sans: 'Inter, "Segoe UI", Arial, sans-serif',
    mono: 'ui-monospace, "Cascadia Code", Consolas, monospace'
  };
  document.documentElement.style.setProperty("--reader-font", fonts[fontSelect.value]);
  localStorage.setItem("read-it-font", fontSelect.value);
});

fontSizeRange.addEventListener("input", () => {
  fontSizeValue.textContent = `${fontSizeRange.value}px`;
  textInput.style.fontSize = `${fontSizeRange.value}px`;
  localStorage.setItem("read-it-font-size", fontSizeRange.value);
});

lineHeightRange.addEventListener("input", () => {
  lineHeightValue.textContent = Number(lineHeightRange.value).toFixed(2);
  textInput.style.lineHeight = lineHeightRange.value;
  localStorage.setItem("read-it-line-height", lineHeightRange.value);
});

const voicePresets = {
  natural: { rate: 1, pitch: 1 },
  slow: { rate: 0.8, pitch: 1.1 },
  bright: { rate: 1.1, pitch: 1.2 },
  deep: { rate: 0.9, pitch: 0.8 }
};

voicePresetSelect.addEventListener("change", () => {
  const preset = voicePresets[voicePresetSelect.value];
  if (preset) {
    rateRange.value = preset.rate;
    pitchRange.value = preset.pitch;
    rateValue.textContent = `${preset.rate.toFixed(1)}×`;
    pitchValue.textContent = preset.pitch.toFixed(1);
    localStorage.setItem("read-it-rate", preset.rate);
    localStorage.setItem("read-it-pitch", preset.pitch);
  }
  localStorage.setItem("read-it-voice-preset", voicePresetSelect.value);
});

focusModeSelect.addEventListener("change", () => {
  if (focusModeSelect.value === "off") {
    readingFocus.hidden = true;
  } else if (lastBoundary) {
    renderReadingFocus(lastBoundary);
  }
  localStorage.setItem("read-it-focus-mode", focusModeSelect.value);
});

document.addEventListener("keydown", (event) => {
  if (event.isComposing) return;

  if (event.ctrlKey && !event.altKey && !event.shiftKey && event.key === "Enter") {
    event.preventDefault();
    speakButton.click();
  } else if (event.altKey && event.key.toLowerCase() === "p" && !pauseButton.disabled) {
    event.preventDefault();
    pauseButton.click();
  } else if (event.key === "Escape" && "speechSynthesis" in window &&
    (speechSynthesis.speaking || speechSynthesis.pending)) {
    stopSpeech();
    setStatus("Stopped");
  }
});

textInput.value = (localStorage.getItem("read-it-draft") || "").slice(0, textInput.maxLength);
updateCharacterCount();

const savedTheme = localStorage.getItem("read-it-theme");
applyTheme(["light", "dark", "warm", "sage"].includes(savedTheme) ? savedTheme : "light");

fontSelect.value = ["serif", "sans", "mono"].includes(localStorage.getItem("read-it-font"))
  ? localStorage.getItem("read-it-font")
  : "serif";
fontSelect.dispatchEvent(new Event("change"));

const savedFontSize = Number(localStorage.getItem("read-it-font-size"));
if (savedFontSize >= Number(fontSizeRange.min) && savedFontSize <= Number(fontSizeRange.max)) {
  fontSizeRange.value = savedFontSize;
  fontSizeRange.dispatchEvent(new Event("input"));
} else {
  fontSizeValue.textContent = "Auto";
}

const savedLineHeight = Number(localStorage.getItem("read-it-line-height"));
if (savedLineHeight >= Number(lineHeightRange.min) && savedLineHeight <= Number(lineHeightRange.max)) {
  lineHeightRange.value = savedLineHeight;
}
lineHeightRange.dispatchEvent(new Event("input"));

const savedRate = Number(localStorage.getItem("read-it-rate"));
if (savedRate >= Number(rateRange.min) && savedRate <= Number(rateRange.max)) {
  rateRange.value = savedRate;
}
rateValue.textContent = `${Number(rateRange.value).toFixed(1)}×`;

const savedPitch = Number(localStorage.getItem("read-it-pitch"));
if (savedPitch >= Number(pitchRange.min) && savedPitch <= Number(pitchRange.max)) {
  pitchRange.value = savedPitch;
}
pitchValue.textContent = Number(pitchRange.value).toFixed(1);

const savedVoicePreset = localStorage.getItem("read-it-voice-preset");
voicePresetSelect.value = ["natural", "slow", "bright", "deep", "custom"].includes(savedVoicePreset)
  ? savedVoicePreset
  : "natural";
if (voicePresetSelect.value !== "custom") {
  voicePresetSelect.dispatchEvent(new Event("change"));
}

const savedFocusMode = localStorage.getItem("read-it-focus-mode");
focusModeSelect.value = ["off", "word", "sentence"].includes(savedFocusMode) ? savedFocusMode : "off";

loadVoices();
if ("speechSynthesis" in window) {
  speechSynthesis.addEventListener("voiceschanged", loadVoices);
}
