const textInput = document.querySelector("#textInput");
const charCount = document.querySelector("#charCount");
const clearButton = document.querySelector("#clearButton");
const voiceSelect = document.querySelector("#voiceSelect");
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

function setStatus(message, state = "") {
  statusText.textContent = message;
  status.className = `status ${state}`.trim();
}

function loadVoices() {
  if (!("speechSynthesis" in window)) {
    voiceSelect.innerHTML = '<option value="">Speech unavailable</option>';
    return;
  }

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
}

function stopSpeech() {
  if ("speechSynthesis" in window) {
    speechSynthesis.cancel();
  }
  pauseButton.disabled = true;
  pauseButton.querySelector("span").textContent = "Pause";
  speakButton.querySelector("span").textContent = "Speak";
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

  stopSpeech();
  const utterance = new SpeechSynthesisUtterance(text);
  utterance.rate = Number(rateRange.value);
  utterance.pitch = Number(pitchRange.value);

  if (voices.length && voiceSelect.value !== "") {
    utterance.voice = voices[Number(voiceSelect.value)];
  }

  utterance.onstart = () => {
    setStatus("Speaking", "speaking");
    pauseButton.disabled = false;
    speakButton.querySelector("span").textContent = "Stop";
  };

  utterance.onend = () => {
    stopSpeech();
    setStatus("Finished");
  };

  utterance.onerror = (event) => {
    stopSpeech();
    setStatus(event.error === "canceled" ? "Stopped" : "Unable to play speech", "error");
  };

  speechSynthesis.speak(utterance);
}

textInput.addEventListener("input", updateCharacterCount);

clearButton.addEventListener("click", () => {
  stopSpeech();
  textInput.value = "";
  updateCharacterCount();
  setStatus("Ready");
  textInput.focus();
});

speakButton.addEventListener("click", () => {
  if (speechSynthesis.speaking) {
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

if (localStorage.getItem("read-it-theme") === "dark") {
  document.documentElement.classList.add("dark");
  themeButton.setAttribute("aria-label", "Switch to light mode");
}

loadVoices();
if ("speechSynthesis" in window) {
  speechSynthesis.addEventListener("voiceschanged", loadVoices);
}
