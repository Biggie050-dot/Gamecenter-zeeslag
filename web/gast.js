// Wat alle spelpagina's delen: meedoen met naam en code, en praten met het spel op de pc van je vriend.
// Een pagina roept op het einde startPagina(pagina) op, met deze functies:
//   teken()             toont de toestand op het scherm
//   bijNieuweFase()     (mag ontbreken) de toestand kreeg een andere fase, bv. van "spelen" naar "gedaan"
//   bijWeigering(pad)   (mag ontbreken) het spel weigerde een actie

const el = id => document.getElementById(id);
let token = sessionStorage.getItem("token");  // blijft bewaard als je de pagina vernieuwt
let toestand = null;                          // laatste antwoord van het spel
let geenVerbinding = false;
let pagina = null;

// Stuurt een bericht naar het spel en geeft het antwoord terug. Gooit een Error met uitleg als het misgaat.
async function vraag(pad, gegevens) {
  let antwoord;
  try {
    antwoord = await fetch(pad, {
      method: gegevens ? "POST" : "GET",
      headers: { "X-Token": token || "" },
      body: gegevens ? JSON.stringify(gegevens) : undefined
    });
  } catch {
    throw new Error("Geen verbinding met het spel. We proberen opnieuw...");
  }
  const inhoud = await antwoord.json();
  if (!antwoord.ok) {
    const fout = new Error(inhoud.fout);
    fout.status = antwoord.status;
    throw fout;
  }
  return inhoud;
}

// Haalt de toestand op, of voert een actie uit (die ook de toestand teruggeeft), en tekent het resultaat.
async function werkBij(pad = "/api/toestand", gegevens) {
  try {
    const nieuw = await vraag(pad, gegevens);
    const andereFase = !toestand || toestand.fase !== nieuw.fase;
    toestand = nieuw;
    if (andereFase && pagina.bijNieuweFase) {
      pagina.bijNieuweFase();
    }
    if (gegevens || geenVerbinding) {  // laat andere uitleg staan tot je iets doet
      el("fout").textContent = "";
    }
    geenVerbinding = false;
  } catch (fout) {
    el("fout").textContent = fout.message;
    geenVerbinding = !fout.status;
    if (fout.status === 401) {  // het spel is herstart of iemand anders nam je plaats in
      token = null;
      toestand = null;
      sessionStorage.removeItem("token");
    } else if (pagina.bijWeigering) {
      pagina.bijWeigering(pad);
    }
  }
  tekenPagina();
}

function tekenPagina() {
  el("meedoen").hidden = Boolean(toestand);
  el("spel").hidden = !toestand;
  if (toestand) {
    pagina.teken();
  }
}

// Vraagt elke seconde hoe het spel ervoor staat.
async function volg() {
  while (token) {
    await werkBij();
    await new Promise(klaar => setTimeout(klaar, 1000));
  }
}

function startPagina(nieuwePagina) {
  pagina = nieuwePagina;
  el("formulier").addEventListener("submit", async gebeurtenis => {
    gebeurtenis.preventDefault();
    el("doemee").disabled = true;
    el("fout").textContent = "";
    try {
      token = (await vraag("/api/meedoen", { naam: el("naam").value, code: el("code").value })).token;
      sessionStorage.setItem("token", token);
      volg();
    } catch (fout) {
      el("fout").textContent = fout.message;
    }
    el("doemee").disabled = false;
  });
  // Staat de code al in de link (?code=ABC123), vul ze dan alvast in.
  el("code").value = new URLSearchParams(location.search).get("code") || "";
  volg();
}
