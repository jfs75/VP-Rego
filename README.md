# VP-Rego

ESPHome-firmware för IVT-värmepumpar med styrsystemet Rego 600-serien. Ett ESP32-kort kopplas direkt till pumpens serviceuttag och gör pumpen tillgänglig i Home Assistant och på en egen webbsida.

**Testad på:** IVT Greenline HT Plus med **Rego 637, firmware 3.04**. Har din pump en annan firmware, läs [Annan firmware](#annan-firmware) innan du installerar.

[English version](README.en.md)

## Varning

> **Användning sker helt på egen risk.**
>
> VP-Rego läser från och skriver till styrsystemet i din värmepump. Ett fel i koppling, hårdvara, programvara eller inställningar kan ge felaktig drift, skada på pumpen eller annan utrustning, höga elkostnader eller ett kallt hus. Projektet lämnas som det är, utan någon garanti, och upphovspersonerna tar inget ansvar för vad som händer med din pump, ditt hus eller något annat. Läs [LICENSE](LICENSE).
>
> - Projektet har ingen koppling till IVT eller Bosch.
> - Ingrepp i pumpen kan påverka garanti och försäkring.
> - Inställningarna på /rego kan ändras utan inloggning av alla som når sidan. Öppna den inte mot internet utan ett eget skydd framför.
> - Inställningar sparas i pumpens flashminne. Ändra dem inte från automationer som körs ofta.
> - Service- och fabriksnivån ger tillgång till inställningar som kan skada pumpen. Ändra inget du inte förstår.
> - Arbete i elcentral eller på fast installation ska göras av behörig elektriker. Själva kopplingen här är lågspänning via serviceuttaget.

## Testat på

| Pump | Styrsystem | Firmware | Status |
| --- | --- | --- | --- |
| IVT Greenline HT Plus | Rego 637 | 3.04 | **Verifierat**, i drift |
| Andra pumpar med Rego 600–637 | Rego 6xx | – | Ej testat. Grundkomponenten stöder hela serien, men menyadresser och panelstyrning kan skilja mellan firmwareversioner. |

## Börja med att bara läsa

Gör alltid så här, i den här ordningen. Gå inte vidare förrän steget före fungerar.

1. **Läs i minst ett dygn utan att ändra något.** Kontrollera att *Kontakt med pumpen* är på hela tiden och att temperaturer, drift (kompressor, tillsats, pumpar) och displayen stämmer med det pumpen själv visar. VP-Rego skriver ingenting till pumpen så länge du inte ändrar en inställning eller klickar i panelen. Undantagen är klocksynken, se [Annan firmware](#annan-firmware), och [varmvattenspets i tidsfönster](docs/install.sv.md#varmvattenspets-i-tidsfönster) om du slår på det.
2. **Skriv en ofarlig inställning.** Börja med **värmekurvan** (meny 1.1). Anteckna värdet, ändra ett steg i Home Assistant och kontrollera i pumpens meny 1.1 att det ändrades. Ändra sedan tillbaka och kontrollera igen.
3. **Ta övriga inställningar en i taget** och kontrollera varje ändring på pumpens display.
4. **Rör inte service- och fabriksnivån** om du inte vet exakt vad du gör.

## Annan firmware

Allt är verifierat på firmware 3.04. Grundprotokollet är detsamma i hela Rego 600-serien, men menyadresser och panelstyrning skiljer sig mellan versioner. Firmwareversionen visas på pumpens versionsbild, se pumpens manual. Den finns också i register 0x0041 (rådata 3040 = 3.04), som går att läsa med registerskannern.

Har din pump en annan firmware än 3.04:

- **Ta bort nattliga klocksynken innan du installerar.** I `vp-rego.yaml` under `time:` → `on_time:`, ta bort blocket med `hours: 3`. Det stegar genom pumpens menyer med adresser som bara är kontrollerade på 3.04.
- Kör läs-steget ovan extra noga, och jämför varje värde med pumpens display.
- Var försiktig med panelen och behörighetsnivåerna på /rego.
- Rapportera gärna vad som fungerar på din version.

## Funktioner

- **Givare:** alla GT-givare (radiatorretur, ute, varmvatten, rum, hetgas, värmebärare, brine), börvärden och tillsatsens effekt.
- **Drift:** driftläge i klartext (vad pumpen gör och varför), kompressor, tillsats steg 1 och 2, pumpar, växelventil, larm och panelens lysdioder.
- **Display:** pumpens fyra textrader, senaste larm och larmhistorik.
- **Timrar och drifttider:** tillskottstimer, återstartstimer, tid till elpatron, nästa varmvattenspets och drifttider (meny 7).
- **Rumsgivarens inverkan:** hur mycket rumsgivaren höjer eller sänker börvärdet just nu. Visar om värmekurvan är för hög eller för låg.
- **Inställningar som går att ändra:** värmekurva, finjustering, kopplingsdifferens, varmvattendifferens, kurvjustering vid −35 till +20 °C, rumsbörvärde, rumsgivarens påverkan, sommarurkoppling, tillskottstimer och blockerat tillskott. Dessutom extra varmvatten, semesterläge, varmvattnets stopptemperatur, elpatron tillåten och extern styrning.
- **Snabbåterstart:** samma som servicemeny 5.6, kortar återstartstimern till 20 s. Ligger under fjärrstyrningen på /rego och kräver inloggning, se [installationsguiden](docs/install.sv.md#snabbåterstart).
- **Varmvattenspets i tidsfönster:** legionellakörningen kan styras till en del av dygnet, till exempel 19–07. Av från början, se [installationsguiden](docs/install.sv.md#varmvattenspets-i-tidsfönster).
- **Klocksynk:** pumpens klocka kontrolleras varje timme och ställs automatiskt via meny 10 om den avviker.
- **Egen webbsida** (`/rego`): översikt, display, panel du kan klicka på och larmlogg. På svenska eller engelska (SV | EN uppe till höger).
- **Registerverktyg** på ESPHome-sidan: egna register, registerskanner och sökning i pumpens minne. Verktygen läser bara.

En komplett lista över register finns i [docs/registers.sv.md](docs/registers.sv.md).

## Hårdvara i korthet

ESP32, en Schottkydiod, ett 10 kΩ-motstånd och en DB9-kontakt.

![Kopplingsschema](docs/wiring.png)

Detaljer om vilka ESP32-kort och dioder som fungerar, kontakt, kabellängd och komponentlista finns i [docs/hardware.sv.md](docs/hardware.sv.md).

## Kom igång

1. Bygg hårdvaran enligt [docs/hardware.sv.md](docs/hardware.sv.md).
2. Följ [docs/install.sv.md](docs/install.sv.md): lägg filerna i ESPHome, skapa `vp-rego/secrets.yaml`, installera via USB och lägg till i Home Assistant.
3. Läs först och skriv sedan försiktigt, enligt [Börja med att bara läsa](#börja-med-att-bara-läsa).

## Filer

| Fil / mapp | Innehåll |
| --- | --- |
| `vp-rego.yaml` | ESPHome-konfigurationen |
| `vp-rego/security.yaml` | API, OTA, wifi och inloggning (läser `vp-rego/secrets.yaml`) |
| `vp-rego/secrets.yaml.example` | Mall för dina egna lösenord och nycklar |
| `rego6xx/` | ESPHome-komponenten och protokollbiblioteket |
| `docs/` | Hårdvara, installation, registerreferens och kopplingsschema |

## Tack till

- **[BlueAndi/IVTRego6xxControl](https://github.com/BlueAndi/IVTRego6xxControl)** (Andreas Merkle, MIT-licens): ESPHome-komponenten och protokollbiblioteket i `rego6xx/` bygger på det projektet.
- **[manicken/rego600_reverseEngineer](https://github.com/manicken/rego600_reverseEngineer)**: menydump och registeradresser.
- **openHAB-forumets tråd om Rego 6xx-bindingen**: drifttidsregistren.
- **[rago600](https://rago600.sourceforge.io/)**: stiftplaceringen för serviceuttaget.

IVT och Rego är varumärken som tillhör respektive ägare och nämns bara för att beskriva kompatibilitet.

## Licens

MIT, se [LICENSE](LICENSE). Koden i `rego6xx/` har sin egen MIT-licens från Andreas Merkle i [rego6xx/LICENSE](rego6xx/LICENSE), och den måste följa med.
