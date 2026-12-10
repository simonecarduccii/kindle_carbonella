/* Pannello Carbonella (Mac): sola lettura. Solo GET verso /api/* della stessa origine; nessun contatto col Kindle. */
(function () {
  "use strict";

  var radice = document.getElementById("contenuto");
  var PAGINE = ["libreria", "letti", "raccolte", "nuovi", "stato"];
  var MESI_LUNGHI = ["gennaio", "febbraio", "marzo", "aprile", "maggio", "giugno", "luglio", "agosto", "settembre", "ottobre", "novembre", "dicembre"];
  var MESI = ["gen", "feb", "mar", "apr", "mag", "giu", "lug", "ago", "set", "ott", "nov", "dic"];

  // ?tema=chiaro|scuro forza il tema (utile per i controlli); altrimenti segue il Mac.
  try {
    var t = new URLSearchParams(location.search).get("tema");
    if (t === "chiaro" || t === "scuro") document.documentElement.setAttribute("data-tema", t);
  } catch (e) { /* ignora */ }

  function el(tag, classe, testo) {
    var n = document.createElement(tag);
    if (classe) n.className = classe;
    if (testo !== undefined && testo !== null) n.textContent = testo;
    return n;
  }
  function pillola(testo, tipo) {
    return el("span", "pillola" + (tipo ? " " + tipo : ""), testo);
  }
  function due(n) { return n < 10 ? "0" + n : String(n); }
  function plurale(n, uno, molti) { return n + " " + (n === 1 ? uno : molti); }

  function dataLunga(iso) {
    var d = new Date(iso);
    if (isNaN(d)) return null;
    return d.getDate() + " " + MESI_LUNGHI[d.getMonth()] + " " + d.getFullYear() + ", " + due(d.getHours()) + ":" + due(d.getMinutes());
  }
  function dataBreve(iso) {
    var d = new Date(iso);
    if (isNaN(d)) return "";
    return d.getDate() + " " + MESI[d.getMonth()] + " " + d.getFullYear();
  }
  // finito_il: AAAA-MM-GG | AAAA-MM | AAAA, mostrata com'è (precisione giorno/mese/anno).
  function dataLetto(finito, precisione) {
    if (!finito) return "data assente";
    var p = finito.split("-");
    if (precisione === "giorno") return parseInt(p[2], 10) + " " + MESI[parseInt(p[1], 10) - 1] + " " + p[0];
    if (precisione === "mese") return MESI[parseInt(p[1], 10) - 1] + " " + p[0];
    return p[0];
  }
  function voto(v) {
    return String(v).replace(".", ",") + " / 5";
  }
  function dimensione(b) {
    if (b < 1000) return b + " B";
    if (b < 1000000) return Math.round(b / 1000) + " KB";
    return (b / 1000000).toFixed(1).replace(".", ",") + " MB";
  }

  function carica(percorso) {
    return fetch(percorso, { method: "GET", cache: "no-store" }).then(function (r) {
      return r.json().then(function (j) {
        if (!r.ok) throw new Error((j && j.messaggio) || ("Errore " + r.status));
        return j;
      });
    });
  }

  function sottotitoloDati(stato, extra) {
    var quando = stato && stato.dati && stato.dati.aggiornati_il ? dataLunga(stato.dati.aggiornati_il) : null;
    var base = quando ? "ultimi dati salvati il " + quando : "nessun dato salvato";
    return extra ? base + " · " + extra : base;
  }
  function intestazione(titolo, sotto) {
    var h = el("header", "intestazione");
    h.appendChild(el("h1", "titolo", titolo));
    h.appendChild(el("p", "sottotitolo", sotto));
    return h;
  }
  function avvisi(lista) {
    if (!lista || !lista.length) return null;
    var d = el("div", "avvisi");
    lista.forEach(function (a) { d.appendChild(pillola(a, "avviso")); });
    return d;
  }
  function monta(nodi) {
    radice.replaceChildren.apply(radice, nodi.filter(Boolean));
  }
  function vuoto(titolo, testo, etichetta, tipo) {
    var v = el("div", "vuoto");
    v.appendChild(pillola(etichetta, tipo || ""));
    v.appendChild(el("h2", null, titolo));
    if (testo) v.appendChild(el("p", null, testo));
    return v;
  }

  // ---- Libreria
  function copertina(libro) {
    var c = el("div", "copertina");
    var testa = el("div", "testa");
    testa.appendChild(el("p", "autore", libro.autore || " "));
    testa.appendChild(el("p", "tit", libro.titolo || "Senza titolo"));
    c.appendChild(testa);
    c.appendChild(el("div", "segnaposto"));
    c.appendChild(el("p", "editore", libro.editore || " "));
    return c;
  }
  function cellaLibro(libro) {
    var cella = el("div", "cella");
    var cornice = el("div", "cornice");
    cornice.appendChild(copertina(libro));
    cella.appendChild(cornice);
    var info = el("div", "info");
    var sx = "";
    if (libro.percentuale >= 100) sx = "Letto 100%";
    else if (libro.percentuale > 0) sx = libro.percentuale + "%";
    info.appendChild(el("span", null, sx));
    info.appendChild(el("span", null, libro.pagine ? String(libro.pagine) : ""));
    cella.appendChild(info);
    return cella;
  }
  function paginaLibreria(stato, lib) {
    var n = lib.libri.length;
    var corpo;
    if (!n) {
      corpo = vuoto("Nessun libro nella copia dei dati", null, "Libreria vuota");
    } else {
      corpo = el("div", "griglia");
      lib.libri.forEach(function (l) { corpo.appendChild(cellaLibro(l)); });
    }
    monta([intestazione("Libreria", sottotitoloDati(stato, plurale(n, "libro", "libri"))), avvisi(lib.avvisi), corpo]);
  }

  // ---- Raccolte
  function cellaRaccolta(nome, n) {
    var cella = el("div", "cella");
    var cornice = el("div", "cornice");
    var f = el("div", "faldoni");
    for (var i = 0; i < 2; i++) {
      var fa = el("div", "faldone");
      fa.appendChild(el("i"));
      f.appendChild(fa);
    }
    cornice.appendChild(f);
    cella.appendChild(cornice);
    var info = el("div", "info");
    info.appendChild(el("span", "nome", nome));
    info.appendChild(el("span", null, String(n)));
    cella.appendChild(info);
    return cella;
  }
  function paginaRaccolte(stato, lib) {
    var voci = lib.raccolte.map(function (r) { return [r.nome, r.libri]; });
    var senza = lib.libri.filter(function (l) { return !l.raccolta; }).length;
    if (senza) voci.push(["Senza raccolta", senza]);
    var corpo;
    if (!voci.length) {
      corpo = vuoto("Nessuna raccolta", null, "Raccolte vuote");
    } else {
      corpo = el("div", "griglia");
      voci.forEach(function (v) { corpo.appendChild(cellaRaccolta(v[0], v[1])); });
    }
    var nota = el("p", "nota", "Le raccolte sono le sotto-cartelle di /documents/ sul Kindle · i libri nella radice stanno in «Senza raccolta».");
    var sotto = lib.raccolte.length ? plurale(lib.raccolte.length, "raccolta", "raccolte") : "nessuna raccolta";
    monta([intestazione("Raccolte", sottotitoloDati(stato, sotto)), avvisi(lib.avvisi), corpo, voci.length ? nota : null]);
  }

  // ---- Letti
  function rigaLetto(l) {
    var riga = el("div", "riga letto");
    var tx = el("div", "riga-testo");
    tx.appendChild(el("span", "pallino fatto"));
    var testi = el("div", "testi");
    testi.appendChild(el("p", "riga-titolo", l.titolo));
    var meta = [l.autore || "Autore sconosciuto"];
    if (l.editore) meta.push(l.editore);
    if (l.pagine) meta.push(l.pagine + " pagine");
    meta.push(dataLetto(l.finito_il, l.precisione));
    testi.appendChild(el("p", "riga-meta", meta.join(" · ")));
    tx.appendChild(testi);
    riga.appendChild(tx);
    riga.appendChild(l.voto ? pillola(voto(l.voto), "ok") : pillola("Senza voto", ""));
    return riga;
  }
  function paginaLetti(stato, letti) {
    var n = letti.libri.length;
    var anni = Object.keys(letti.per_anno || {}).sort().reverse();
    var senzaData = letti.libri.filter(function (l) { return !l.finito_il; }).length;
    var parti = anni.map(function (a) { return a + " · " + plurale(letti.per_anno[a], "libro", "libri"); });
    if (senzaData) parti.push("senza data · " + senzaData);
    var corpo;
    if (!n) {
      corpo = vuoto("Nessun libro letto", null, "Storico vuoto");
    } else {
      corpo = el("div", "lista");
      letti.libri.forEach(function (l) { corpo.appendChild(rigaLetto(l)); });
    }
    monta([
      intestazione("Letti", sottotitoloDati(stato, plurale(n, "libro letto", "libri letti"))),
      avvisi(letti.avvisi),
      n ? el("p", "sezione", parti.join(" · ")) : null,
      corpo
    ]);
  }

  // ---- Nuovi libri
  function rigaNuovo(f) {
    var riga = el("div", "riga");
    var tx = el("div", "riga-testo");
    tx.appendChild(el("span", "pallino"));
    var testi = el("div", "testi");
    testi.appendChild(el("p", "riga-titolo", f.nome));
    testi.appendChild(el("p", "riga-meta", dimensione(f.byte) + " · " + dataBreve(f.modificato)));
    tx.appendChild(testi);
    riga.appendChild(tx);
    riga.appendChild(pillola(f.estensione || "file", ""));
    return riga;
  }
  function paginaNuovi(stato, nuovi) {
    var n = nuovi.file.length;
    var sotto, corpo, riepilogo = null, av = null;
    if (!nuovi.cartella_presente) {
      // Cartella assente: distinta dal vuoto, con Etichetta Avviso.
      sotto = "cartella ~/Libri-Kindle · non presente";
      corpo = vuoto("La cartella dei libri non esiste", "~/Libri-Kindle non è stata trovata sul Mac.", "Cartella assente", "avviso");
    } else if (!n) {
      sotto = "cartella ~/Libri-Kindle · nessun file";
      corpo = vuoto("Nessun libro nuovo", "La cartella ~/Libri-Kindle non contiene file.", "Cartella vuota");
      av = avvisi(nuovi.avvisi);
    } else {
      sotto = "cartella ~/Libri-Kindle · " + plurale(n, "file da caricare", "file da caricare");
      riepilogo = el("p", "sezione", plurale(n, "file", "file") + " in ~/Libri-Kindle · solo l'elenco dei nomi");
      corpo = el("div", "lista");
      nuovi.file.forEach(function (f) { corpo.appendChild(rigaNuovo(f)); });
      av = avvisi(nuovi.avvisi);
    }
    monta([intestazione("Nuovi libri", sotto), av, riepilogo, corpo]);
  }

  // ---- Stato Kindle
  function scheda(titolo, sotto) {
    var s = el("div", "scheda");
    s.appendChild(el("h2", null, titolo));
    s.appendChild(el("p", null, sotto));
    return s;
  }
  var FONTI = { dati: "cartella dati", backup: "ultimo backup", assente: "nessuna" };
  function paginaStato(stato) {
    var d = stato.dati || {};
    var quando = d.aggiornati_il ? dataLunga(d.aggiornati_il) : null;
    var grande = scheda(quando ? "Ultimi dati salvati il " + quando : "Nessun dato salvato",
      "Dati locali · il Kindle non viene contattato, non è tempo reale");
    var schede = el("div", "schede");
    schede.appendChild(scheda(plurale(d.libri_in_libreria || 0, "libro", "libri") + " in libreria", "sulla copia dei dati"));
    schede.appendChild(scheda(plurale(d.libri_letti || 0, "libro letto", "libri letti"), "dallo storico"));
    schede.appendChild(scheda((d.libri_nuovi_da_caricare || 0) + " da caricare", "in ~/Libri-Kindle"));
    schede.appendChild(scheda("Fonte: " + (FONTI[d.fonte] || d.fonte || "—"), "da dove vengono i dati"));
    var motivo = el("div", "motivo");
    var k = stato.kindle || {};
    motivo.appendChild(pillola(k.raggiungibile ? "Kindle raggiungibile" : "Kindle non raggiungibile", k.raggiungibile ? "ok" : "avviso"));
    motivo.appendChild(el("p", null, k.motivo || ""));
    var elenco = null;
    if (stato.avvisi && stato.avvisi.length) {
      elenco = el("ul", "elenco-avvisi");
      stato.avvisi.forEach(function (a) { elenco.appendChild(el("li", null, a)); });
    }
    monta([intestazione("Stato Kindle", "sola lettura · il pannello non contatta il Kindle"), grande, schede, motivo, elenco]);
  }

  // ---- Zona drop (home): solo interfaccia. Nessun invio al server, nessuna copia, nessuna scrittura.
  // inizio-estensioni-ammesse
  var ESTENSIONI_AMMESSE = ["epub", "mobi", "azw3", "pdf"];
  function estensioneAmmessa(nome) {
    var m = /\.([^.\/\\]+)$/.exec(String(nome || ""));
    return !!m && ESTENSIONI_AMMESSE.indexOf(m[1].toLowerCase()) >= 0;
  }
  // fine-estensioni-ammesse

  function rigaTrascinato(f) {
    var riga = el("div", "riga");
    var tx = el("div", "riga-testo");
    tx.appendChild(el("span", "pallino"));
    var testi = el("div", "testi");
    testi.appendChild(el("p", "riga-titolo", f.name));
    testi.appendChild(el("p", "riga-meta", dimensione(f.size)));
    tx.appendChild(testi);
    riga.appendChild(tx);
    var est = f.name.split(".").pop().toUpperCase();
    riga.appendChild(pillola(est, ""));
    return riga;
  }
  function preparaZonaDrop() {
    var area = document.getElementById("zona-drop-area");
    var messaggio = document.getElementById("zona-drop-messaggio");
    var elenco = document.getElementById("zona-drop-elenco");
    if (!area) return;
    var profondita = 0;
    function haFile(e) {
      var tipi = e.dataTransfer && e.dataTransfer.types;
      return !!tipi && Array.prototype.indexOf.call(tipi, "Files") >= 0;
    }
    area.addEventListener("dragenter", function (e) {
      if (!haFile(e)) return;
      e.preventDefault();
      profondita++;
      area.classList.add("attiva");
    });
    area.addEventListener("dragover", function (e) {
      if (!haFile(e)) return;
      e.preventDefault();
      e.dataTransfer.dropEffect = "copy";
    });
    area.addEventListener("dragleave", function () {
      profondita = Math.max(0, profondita - 1);
      if (!profondita) area.classList.remove("attiva");
    });
    area.addEventListener("drop", function (e) {
      e.preventDefault();
      profondita = 0;
      area.classList.remove("attiva");
      var file = Array.prototype.slice.call((e.dataTransfer && e.dataTransfer.files) || []);
      var accettati = file.filter(function (f) { return estensioneAmmessa(f.name); });
      var ignorati = file.filter(function (f) { return !estensioneAmmessa(f.name); });
      elenco.replaceChildren.apply(elenco, accettati.map(rigaTrascinato));
      elenco.hidden = !accettati.length;
      if (ignorati.length) {
        messaggio.textContent = plurale(ignorati.length, "file ignorato", "file ignorati") +
          " perché non è EPUB, MOBI, AZW3 o PDF: " + ignorati.map(function (f) { return f.name; }).join(", ");
        messaggio.hidden = false;
      } else if (!accettati.length) {
        messaggio.textContent = "Nessun file ricevuto.";
        messaggio.hidden = false;
      } else {
        messaggio.hidden = true;
      }
    });
    // Un file lasciato cadere fuori dalla zona non deve aprirsi nella finestra.
    window.addEventListener("dragover", function (e) { e.preventDefault(); });
    window.addEventListener("drop", function (e) { e.preventDefault(); });
  }

  // ---- Router
  var ultima = 0;
  function pagina() {
    var h = (location.hash || "").replace(/^#\/?/, "");
    return PAGINE.indexOf(h) >= 0 ? h : "libreria";
  }
  function mostra() {
    var p = pagina();
    var ticket = ++ultima;
    var zona = document.getElementById("zona-drop");
    if (zona) zona.hidden = p !== "libreria";
    Array.prototype.forEach.call(document.querySelectorAll(".voce"), function (a) {
      if (a.getAttribute("data-pagina") === p) a.setAttribute("aria-current", "page");
      else a.removeAttribute("aria-current");
    });
    var richieste = [carica("/api/stato")];
    if (p === "libreria" || p === "raccolte") richieste.push(carica("/api/libreria"));
    if (p === "letti") richieste.push(carica("/api/letti"));
    if (p === "nuovi") richieste.push(carica("/api/nuovi"));
    Promise.all(richieste).then(function (r) {
      if (ticket !== ultima) return;
      if (p === "libreria") paginaLibreria(r[0], r[1]);
      else if (p === "raccolte") paginaRaccolte(r[0], r[1]);
      else if (p === "letti") paginaLetti(r[0], r[1]);
      else if (p === "nuovi") paginaNuovi(r[0], r[1]);
      else paginaStato(r[0]);
      document.title = "Carbonella";
    }).catch(function (e) {
      if (ticket !== ultima) return;
      monta([intestazione("Carbonella", "il servizio non risponde"), vuoto("Dati non disponibili", e.message, "Errore")]);
    });
  }
  preparaZonaDrop();
  window.addEventListener("hashchange", mostra);
  mostra();
})();
