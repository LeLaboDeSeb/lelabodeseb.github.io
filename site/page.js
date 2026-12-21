// Lit le programme et les nouveautés à chaque visite : corriger un fichier du dépôt suffit.
const section = document.querySelector("[data-code]");
let code = "";

async function chargeProgramme() {
  if (!section) return;
  const bloc = section.querySelector("code");
  try {
    const r = await fetch(section.dataset.code, { cache: "no-cache" });
    if (!r.ok) throw new Error(r.status);
    code = await r.text();
  } catch {
    bloc.textContent = "Le programme ne se charge pas. Utilise le bouton Télécharger.";
    return;
  }
  bloc.textContent = "";
  let aRemplir = false;
  for (const ligne of code.split("\n")) {
    if (ligne.startsWith("// À remplir")) aRemplir = true;
    if (!ligne.trim()) aRemplir = false;
    const el = document.createElement(aRemplir ? "mark" : "span");
    el.textContent = aRemplir ? ligne : ligne + "\n";
    bloc.append(el);
  }
}

async function chargeNouveautes() {
  const boite = document.querySelector("[data-fiche]");
  if (!boite) return;
  const contenu = boite.querySelector(".contenu");
  const p = document.createElement("p");
  try {
    const r = await fetch("/mises-a-jour.json", { cache: "no-cache" });
    if (!r.ok) throw new Error(r.status);
    const { imprime, fiches } = await r.json();
    const liste = fiches[boite.dataset.fiche] || [];
    if (!liste.length) {
      p.textContent = `Rien n’a changé depuis le ${imprime} : ta fiche en papier est à jour.`;
      contenu.replaceChildren(p);
      return;
    }
    const ul = document.createElement("ul");
    for (const { date, texte } of liste) {
      const li = document.createElement("li");
      const t = document.createElement("time");
      t.textContent = date;
      li.append(t, " : " + texte);
      ul.append(li);
    }
    boite.classList.add("change");
    contenu.replaceChildren(ul);
  } catch {
    p.textContent = "Impossible de lire les nouveautés pour l’instant. Recharge la page un peu plus tard.";
    contenu.replaceChildren(p);
  }
}

const programmeLu = chargeProgramme();
chargeNouveautes();

for (const bouton of document.querySelectorAll("[data-copie]")) {
  const nom = bouton.textContent;
  bouton.addEventListener("click", async () => {
    await programmeLu;
    let texte = code;
    if (bouton.dataset.copie === "ia") {
      texte = document.getElementById("contexte").content.textContent;
      if (code) texte += "\n\nLe programme :\n\n" + code;
      texte += "\n\nMa question : ";
    }
    try {
      if (!texte) throw new Error("vide");
      await navigator.clipboard.writeText(texte);
      bouton.textContent = "C’est copié";
    } catch {
      bouton.textContent = "La copie n’a pas marché";
    }
    setTimeout(() => { bouton.textContent = nom; }, 2200);
  });
}
