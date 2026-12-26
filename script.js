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

let voices = [];
let speechSession = 0;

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

  speechSynthesis.speak(utterance);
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
});

pitchRange.addEventListener("input", () => {
  pitchValue.textContent = Number(pitchRange.value).toFixed(1);
});

themeButton.addEventListener("click", () => {
  const isDark = document.documentElement.classList.toggle("dark");
  themeButton.setAttribute("aria-label", isDark ? "Switch to light mode" : "Switch to dark mode");
  localStorage.setItem("read-it-theme", isDark ? "dark" : "light");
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

if (localStorage.getItem("read-it-theme") === "dark") {
  document.documentElement.classList.add("dark");
  themeButton.setAttribute("aria-label", "Switch to light mode");
}

loadVoices();
if ("speechSynthesis" in window) {
  speechSynthesis.addEventListener("voiceschanged", loadVoices);
}
