import { initializeApp } from "https://www.gstatic.com/firebasejs/10.12.5/firebase-app.js";

import {
  getDatabase,
  ref,
  onValue,
  set,
} from "https://www.gstatic.com/firebasejs/10.12.5/firebase-database.js";

import {
  getAuth,
  signInAnonymously,
} from "https://www.gstatic.com/firebasejs/10.12.5/firebase-auth.js";

// FIREBASE KONFIGURACIJA
const firebaseConfig = {
  apiKey: "AIzaSyDfEz2QUiCie4BT9ce0znIgJutM21HUtPo",
  authDomain: "smartsafe-faeb3.firebaseapp.com",
  databaseURL:
    "https://smartsafe-faeb3-default-rtdb.europe-west1.firebasedatabase.app",
  projectId: "smartsafe-faeb3",
  storageBucket: "smartsafe-faeb3.firebasestorage.app",
  messagingSenderId: "29884502017",
  appId: "1:29884502017:web:1e6a70f14ac8def6137000",
};

// INICIJALIZACIJA FIREBASE
const app = initializeApp(firebaseConfig);
const db = getDatabase(app);
const auth = getAuth(app);

// HTML ELEMENTI
const $ = (id) => document.getElementById(id);

// FIREBASE REFERENCA - KORIJEN BAZE
const dataRef = ref(db);

// STANJA APLIKACIJE
let currentSystemEnabled = null;
let connected = false;

// PRIKAZ PORUKE
function showToast(message) {
  const toast = $("toast");

  toast.textContent = message;
  toast.classList.add("show");

  window.setTimeout(() => {
    toast.classList.remove("show");
  }, 2600);
}

// STATUS KONEKCIJE
function setConnection(isOnline, message) {
  connected = isOnline;

  $("connectionText").textContent = message;

  $("connectionDot").parentElement.classList.toggle("online", isOnline);

  $("connectionDot").parentElement.classList.toggle("offline", !isOnline);

  $("systemToggle").disabled = !isOnline || currentSystemEnabled === null;

  $("savePassword").disabled = !isOnline;
}

// PREVOD STATUSA SISTEMA
function formatState(state) {
  const names = {
    SYSTEM_OFF: "Isključen",
    WAITING_FOR_MOTION: "Čekanje pokreta",
    ENTERING_PASSWORD: "Unos šifre",
    WAITING_FOR_PIR_CLEAR: "Čekanje da pokret prestane",
  };

  return names[state] || state || "Nepoznato";
}

// AZURIRANJE WEB STRANICE
function updateDashboard(data) {
  // STATUS SISTEMA
  const enabled = Number(data.systemEnabled ?? 0) === 1;

  currentSystemEnabled = enabled;

  $("systemPill").classList.toggle("enabled", enabled);
  $("systemPill").classList.toggle("disabled", !enabled);

  $("systemPillText").textContent = enabled
    ? "Sistem je aktivan"
    : "Sistem je isključen";

  $("systemTitle").textContent = enabled
    ? "Sistem je uključen"
    : "Sistem je isključen";

  $("systemDescription").textContent = enabled
    ? "Pametni sef nadgleda prostor i čeka signal PIR senzora."
    : "Nadzor i unos šifre su pauzirani dok ponovo ne uključite sistem.";

  // DUGME ZA UKLJUCIVANJE I ISKLJUCIVANJE
  const toggle = $("systemToggle");

  toggle.textContent = enabled ? "Isključi sistem" : "Uključi sistem";

  toggle.classList.toggle("off", enabled);
  toggle.disabled = !connected;

  // PIR SENZOR
  const motion = Number(data.motionDetected ?? 0) === 1;

  $("motionValue").textContent = motion ? "Pokret" : "Nema pokreta";

  $("motionHint").textContent = motion
    ? "PIR je aktiviran"
    : "Prostor je miran";

  // TRENUTNO STANJE
  $("stateValue").textContent = formatState(data.currentState);

  // CRVENA LED
  $("redLedValue").textContent =
    Number(data.redLed ?? 0) === 1 ? "Uključena" : "Isključena";

  // ZELENA LED
  $("greenLedValue").textContent =
    Number(data.greenLed ?? 0) === 1 ? "Uključena" : "Isključena";

  // STATUS PRISTUPA
  $("accessValue").textContent =
    Number(data.accessGranted ?? 0) === 1 ? "Odobren" : "Nije odobren";

  // VRIJEME POSLJEDNJEG AŽURIRANJA
  $("lastUpdate").textContent =
    "Posljednje ažuriranje: " + new Date().toLocaleTimeString("bs-BA");
}

// INICIJALIZACIJA WEB APLIKACIJE
async function initializeDashboard() {
  try {
    // ANONIMNA FIREBASE AUTENTIFIKACIJA
    await signInAnonymously(auth);

    console.log("Firebase prijava uspjesna!");

    setConnection(true, "Firebase povezan");

    // PRAĆENJE CIJELE FIREBASE BAZE
    onValue(
      dataRef,

      (snapshot) => {
        const data = snapshot.val() || {};

        console.log("Firebase podaci:", data);

        updateDashboard(data);
      },

      (error) => {
        console.error("Greška pri čitanju Firebase podataka:", error);

        setConnection(false, "Greška pristupa bazi");

        showToast("Nije moguće čitati podatke iz Firebase baze.");
      },
    );
  } catch (error) {
    console.error("Firebase prijava nije uspjela:", error);

    setConnection(false, "Nije povezano");

    showToast(
      "Prijava nije uspjela. Provjerite Firebase konfiguraciju i Authentication.",
    );
  }
}

// UKLJUCIVANJE I ISKLJUCIVANJE SISTEMA
$("systemToggle").addEventListener("click", async () => {
  if (!connected || currentSystemEnabled === null) {
    return;
  }

  const newValue = currentSystemEnabled ? 0 : 1;

  $("systemToggle").disabled = true;

  try {
    // UPIS U KORIJEN FIREBASE BAZE
    await set(ref(db, "systemEnabled"), newValue);

    showToast(
      newValue === 1
        ? "Zahtjev za uključivanje je poslan."
        : "Zahtjev za isključivanje je poslan.",
    );
  } catch (error) {
    console.error(error);

    showToast("Promjena nije uspjela. Provjerite Firebase pravila.");
  } finally {
    $("systemToggle").disabled = !connected || currentSystemEnabled === null;
  }
});

// PROMJENA SIFRE
$("passwordForm").addEventListener("submit", async (event) => {
  event.preventDefault();

  const newPassword = $("newPassword").value.trim();

  const message = $("passwordMessage");

  message.className = "form-message";

  // PROVJERA ISPRAVNOSTI NOVE SIFRE
  if (!/^[1-3]{3}$/.test(newPassword)) {
    message.textContent = "Unesite tačno 3 cifre: 1, 2 ili 3.";

    message.classList.add("error");

    return;
  }

  if (!connected) {
    message.textContent = "Firebase nije povezan.";
    message.classList.add("error");
    return;
  }

  $("savePassword").disabled = true;

  try {
    // UPIS NOVE SIFRE U FIREBASE
    await set(ref(db, "correctPassword"), newPassword);

    $("newPassword").value = "";

    message.textContent = "Nova šifra je sačuvana u Firebase bazi.";

    message.classList.add("success");

    showToast("Šifra je ažurirana.");
  } catch (error) {
    console.error(error);

    message.textContent =
      "Greška pri spremanju šifre. Provjerite pravila baze.";

    message.classList.add("error");
  } finally {
    $("savePassword").disabled = !connected;
  }
});

// POKRETANJE APLIKACIJE
initializeDashboard();
