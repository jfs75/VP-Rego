# Installation

[English version](install.en.md)

Den här guiden tar dig från ett tomt ESP32-kort till en värmepump i Home Assistant. Läs [varningen i README](../README.md#varning) innan du börjar.

## 1. Det här behöver du

- Hårdvaran i [hardware.sv.md](hardware.sv.md), kopplad enligt kopplingsschemat.
- **ESPHome 2026.10 eller senare** (testat med 2026.11). Antingen tillägget *ESPHome Device Builder* i Home Assistant eller ESPHome på datorn (`pip install esphome`).
- En USB-kabel till ESP32-kortet för den första installationen.
- Ett wifi på 2,4 GHz som når pannrummet.
- Vetskap om pumpens firmwareversion. VP-Rego är testat på **Rego 637, firmware 3.04**. Har du en annan version: ta bort nattliga klocksynken innan installationen, se [Annan firmware](../README.md#annan-firmware).

## 2. Lägg filerna i ESPHome-mappen

Ladda ner repot och lägg följande i din ESPHome-mapp (i Home Assistant är det `/config/esphome/`):

```
esphome/
├── vp-rego.yaml
├── rego6xx/                 (hela mappen)
└── vp-rego/
    ├── security.yaml
    └── secrets.yaml.example
```

Mapparna `docs/` och övriga filer behövs inte på enheten.

## 3. Skapa secrets.yaml

Alla lösenord och nycklar för VP-Rego ligger i `vp-rego/secrets.yaml`, separat från ESPHomes gemensamma `secrets.yaml`.

1. Kopiera `vp-rego/secrets.yaml.example` till `vp-rego/secrets.yaml` i samma mapp.
2. Fyll i dina egna värden:

| Nyckel | Vad |
| --- | --- |
| `rego_wifi_ssid` | Namnet på ditt wifi |
| `rego_wifi_password` | Lösenordet till ditt wifi |
| `rego_api_key` | Krypteringsnyckel för Home Assistant, se nedan |
| `rego_ap_password` | Lösenord till reservnätet "VP-Rego fallback", minst 8 tecken |
| `rego_web_user` | Användarnamn för ESPHome-sidan och för att fjärrstyra panelen på /rego |
| `rego_web_password` | Lösenord till samma inloggning |

**API-nyckeln** ska vara 32 slumpmässiga byte i base64, alltså 44 tecken som slutar med `=`. Skapa en egen med knappen *Generate* på [esphome.io/components/api](https://esphome.io/components/api.html), eller med:

```
python3 -c "import os,base64;print(base64.b64encode(os.urandom(32)).decode())"
```

Använd aldrig en nyckel som du har sett i någon annans fil. Lägg aldrig upp `secrets.yaml` någonstans. Den finns i `.gitignore`.

## 4. Valfria ändringar i vp-rego.yaml

Överst i filen under `substitutions:`:

- `device_name: vp-rego` är namnet på nätverket (`vp-rego.local`). Ändra om du har flera.
- `friendly_name: Värmepump` är namnet i Home Assistant.

Längre ner:

- `time:` har tidszonen `Europe/Stockholm` och svenska NTP-servrar. Ändra om du bor någon annanstans. Klockan används för att hålla pumpens klocka rätt.
- `p1_pump_internal: "true"` döljer **Radiatorpump** (utgång P1, en extra extern pump som de flesta inte har). Regulatorn slår på utgången vid värmedrift även om ingen pump är inkopplad. Har du en pump på P1, sätt `"false"`.
- Under `uart:` står pinnarna. Ändra bara om du har kopplat till andra pinnar än GPIO32/33.

## 5. Första installationen (via USB)

Första gången måste firmwaren in via USB-kabel. Därefter sker uppdateringar trådlöst.

**Med ESPHome Device Builder i Home Assistant:**

1. Öppna ESPHome. VP-Rego dyker upp som en enhet när filerna ligger i mappen.
2. Klicka **Install** → **Manual download** → **Factory format**. Bygget tar några minuter första gången.
3. Anslut ESP32-kortet till datorn med USB och öppna [web.esphome.io](https://web.esphome.io) i Chrome eller Edge.
4. Klicka **Connect**, välj kortets port och sedan **Install**, och välj filen du laddade ner.

Kör du Home Assistant i webbläsaren på samma dator som kortet sitter i kan du i stället välja **Install** → **Plug into this computer**.

**Med ESPHome på datorn:**

```
esphome run vp-rego.yaml
```

Välj USB-porten när den frågar.

Hittar inte datorn kortet behöver du en drivrutin för USB-kretsen på kortet (oftast CP210x eller CH340). Vissa kort kräver också att du håller in knappen **BOOT** medan installationen startar.

## 6. Wifi

Efter installationen startar ESP:n om och ansluter till ditt wifi.

Hittar den inte ditt wifi, till exempel för att lösenordet är fel, startar den efter ungefär en minut ett eget nät som heter **VP-Rego fallback**:

1. Anslut till det med telefonen. Lösenordet är `rego_ap_password`.
2. En sida öppnas automatiskt. Gör den inte det, gå till `http://192.168.4.1`.
3. Välj ditt wifi och skriv lösenordet. ESP:n startar om och ansluter.

Vill du ändra wifi permanent: ändra i `vp-rego/secrets.yaml` och installera igen.

## 7. Lägg till i Home Assistant

1. Gå till **Inställningar → Enheter och tjänster**. VP-Rego ska synas som en ny upptäckt ESPHome-enhet.
2. Klicka **Konfigurera** och skriv in din API-nyckel (`rego_api_key`).

Syns den inte: **Lägg till integration → ESPHome** och skriv `vp-rego.local` eller ESP:ns IP-adress.

Entiteterna har svenska namn. Du kan döpa om dem i Home Assistant.

## 8. Anslut till pumpen

1. Koppla ur eventuellt annat gränssnitt från serviceuttaget. **Bara en enhet får sitta på uttaget åt gången.**
2. Stäng gärna av värmepumpen på arbetsbrytaren medan du ansluter kabeln.
3. Anslut DB9-kontakten och slå på pumpen igen.
4. Kontrollera att sensorn **Kontakt med pumpen** blir *på* och att temperaturerna dyker upp.

## 9. Läs först, skriv sedan

1. **Låt den bara läsa i minst ett dygn.** Ändra ingenting. Jämför temperaturer, drift och display med det pumpen själv visar.
2. **Prova att skriva värmekurvan** (meny 1.1): anteckna värdet, ändra ett steg, kontrollera i pumpens meny att det ändrades, och ändra sedan tillbaka.
3. **Ta övriga inställningar en i taget** och kontrollera varje ändring på pumpens display.

## 10. Webbsidorna

| Adress | Vad |
| --- | --- |
| `http://vp-rego.local/rego` | Värmepumpens egen sida: översikt, display och panel, larm, temperaturer, drift och inställningar. Öppen utan inloggning. Startsidan skickar dig hit. |
| `http://vp-rego.local/?esphome=1` | ESPHome-sidan med loggar och **Registerverktyg** (egna register, registerskanner, sökning i pumpens minne). Kräver inloggning. |

Panelen på /rego styr pumpen som om du tryckte på knapparna. För att fjärrstyra panelen (knappar, ratt och behörighetsnivå) krävs inloggningen. Den efterfrågas när du kryssar i Fjärrstyr panelen. Fabriksnivån fungerar bara när displayen visar versionsbilden.

Inställningarna på /rego (värmekurva, rumsbörvärde, tid för varmvattenspets och så vidare) kan ändras **utan inloggning** av alla som når sidan. Öppna den därför inte mot internet utan ett eget skydd framför, till exempel VPN eller Cloudflare Access.

Sidan följer webbläsarens språk första gången. Byt med **SV | EN** uppe till höger; valet sparas i den webbläsaren. Texten på pumpens egen display är alltid svensk.

### Snabbåterstart

Efter ett kompressorstopp väntar pumpen 15 minuter (återstartstimern) innan kompressorn får starta igen. **Snabbåterstart (20 s)** gör samma sak som servicemeny 5.6 och kortar väntan till 20 sekunder.

- Den finns på /rego under **Fjärrstyr panelen** och kräver inloggningen.
- Den förbigår kompressorns skydd mot täta starter en gång. Använd den bara vid behov, till exempel vid test eller service, aldrig från en automation.
- Tekniskt flyttar den fram timern 0x04:0x000A (tid sedan kompressorstopp) så att 20 s av spärren återstår. Värdet räknas fram ur det pumpen rapporterat, timern flyttas bara framåt och ingenting skrivs om spärren redan har 20 s eller mindre kvar. Timern ligger i RAM, så det blir ingen flashskrivning. Testat på firmware 3.04. Kompressorn startar först när pumpen har ett behov, så utan behov händer inget synligt. Återstartstiden (900 s) är inställningen i 0x0061. Den ska aldrig ändras.

**Vill du ha knappen i Home Assistant också:** lägg till `fast_restart_internal: "false"` under `substitutions:` i din egen YAML-fil (eller ändra värdet överst i `vp-rego.yaml`) och installera igen. Den syns då under Konfiguration på enheten och på ESPHome-sidan. Tänk på att den då inte längre skyddas av /rego-inloggningen, utan av Home Assistants egen behörighet.

### Varmvattenspets i tidsfönster

Varmvattenspetsen är pumpens legionellakörning: med jämna mellanrum (meny 2.2) värms varmvattnet till en högre temperatur (meny 2.6), sista biten med elpatronen. Pumpen har ingen inställning för klockslaget. När räknaren har gått ut körs spetsen vid nästa vanliga varmvattenladdning, oavsett tid på dygnet.

Med ett tidsfönster, till exempel 19:00–07:00, gör ESP:n körningen i stället:

- Ställ in tiderna på /rego under **Tid för varmvattenspets**, eller med *Varmvattenspets i tidsfönster* (på/av), *Varmvattenspets tidigast* och *Varmvattenspets senast* i Home Assistant. Funktionen är av från början.
- Körningen startar när fönstret öppnar, den sista gången innan pumpens räknare skulle gå ut. Den är klar när varmvattnet har passerat spetstemperaturen, oftast inom en till två timmar, och håller sig inom fönstret om det är minst 2 timmar långt.
- ESP:n startar **extra varmvatten**, som värmer till samma temperatur, stoppar det när temperaturen är nådd och ställer om pumpens räknare till hela intervallet. Det är timrar i pumpens RAM, så VP-Rego gör ingen flashskrivning.
- **Pumpens egen räknare är reserv.** Är ESP:n borta, eller når körningen inte temperaturen, rörs inte räknaren och pumpen kör själv som vanligt. Tiden mellan två körningar blir alltså inte längre än det som är inställt i pumpen. Efter två misslyckade försök i rad lämnas det åt pumpen. Startar ESP:n om mitt i en körning ligger extra varmvatten kvar tills tiden är slut, högst tre timmar.
- Elpatronen används även om *Elpatron tillåten* är av eller tillskottet är blockerat, precis som när pumpen kör spetsen själv.
- Spetsen måste vara på i pumpen. Står intervallet i meny 2.2 på 0 händer ingenting.
- Knappen *Kör varmvattenspets nu* i Home Assistant och på ESPHome-sidan startar en körning direkt, även utanför fönstret.

Hur pumpen gör spetsen är utläst ur firmware 3.06. Att starta och stoppa extra varmvatten är testat på 3.04, men inte att ställa om räknaren.

## 11. Uppdatera

1. Ladda ner den nya versionen.
2. Ersätt `vp-rego.yaml`, `rego6xx/` och `vp-rego/security.yaml`. **Behåll din `vp-rego/secrets.yaml`.**
3. Installera trådlöst: **Install → Wirelessly** i ESPHome, eller `esphome run vp-rego.yaml`.

## Felsökning

| Problem | Kontrollera |
| --- | --- |
| *Kontakt med pumpen* är av, inga värden | Diodens riktning (strecket mot pumpen), att TX och RX inte är omkastade, att GND är ansluten, och att inget annat gränssnitt sitter i samtidigt. |
| Värdena kommer ibland och försvinner | Kabellängd och kontakter. Pumpen svarar inte under cirka 9 sekunder runt varje hel timme på sin egen klocka, och det är normalt. |
| ESP:n når inte wifi | Antenn (U-moduler måste ha extern antenn) och avstånd. Se avsnitt 6. |
| Home Assistant säger att nyckeln är fel | `rego_api_key` i `vp-rego/secrets.yaml` måste vara samma som du skrev in i Home Assistant. |
| Displayen på /rego står still en stund efter att du sparat en inställning | Känt beteende hos pumpen. Den kommer ikapp av sig själv efter 1–3 minuter, och styrningen fungerar under tiden. |

Loggen på ESPHome-sidan visar trafiken till och från pumpen.
