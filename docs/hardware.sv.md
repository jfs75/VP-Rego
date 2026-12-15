# Hårdvara

[English version](hardware.en.md)

Varje uppgift är märkt **Verifierat** (byggt och i drift på en pump) eller **Ej testat** (borde fungera enligt datablad och elektronik, men ingen har provat det i det här projektet). Hittar du något som fungerar, eller inte fungerar, så får du gärna skicka en rapport.

Testinstallationen: IVT Greenline HT Plus med Rego 637, firmware 3.04.

## Kopplingsschema

![Kopplingsschema](wiring.png)

([SVG](wiring.svg))

| Pumpens DB9 | Signal | Till ESP32 |
| --- | --- | --- |
| Stift 2 | RxD (pumpen tar emot) | GPIO33 (TX), direkt |
| Stift 3 | TxD (pumpen skickar) | Schottkydiod, katoden (strecket) mot pumpen, sedan GPIO32 (RX) |
| – | – | 10 kΩ mellan GPIO32 och 3V3 |
| Stift 4 | +5 V från pumpen | **Inte ansluten** |
| Stift 5 | GND | GND |

**Så fungerar det:** Pumpens TxD är en 5 V-signal som ligger låg i vila. Dioden släpper bara igenom låg nivå, och 10 kΩ drar upp GPIO32 till 3,3 V när pumpen släpper. ESP:n ser alltså aldrig 5 V. Signalen blir inverterad, och därför står `inverted: true` på RX i YAML-filen. ESP:ns TX på 3,3 V går direkt till pumpens RxD, och pumpen läser den utan problem. **Verifierat.**

## ESP32

| Kort / modul | Status |
| --- | --- |
| ESP32-WROOM-32U på ett utvecklingskort (chiprevision v3.1, 4 MB flash) | **Verifierat** |
| Andra ESP32-kort med originalchippet (ESP32-D0WD), till exempel ESP32-WROOM-32, -32D, -32E, -32UE, ESP32 DevKitC, NodeMCU-32S | Ej testat. Samma chip och samma pinnar, så det borde fungera utan ändringar. |
| ESP32-WROVER (med PSRAM) | Ej testat. GPIO32/33 är lediga även där. |
| ESP32-S2, -S3, -C3, -C6 | Ej testat. Kräver att `board:` och pinnarna ändras i YAML-filen, eftersom GPIO32/33 inte finns eller används till annat. |
| ESP8266 | **Fungerar inte.** Webbsidan /rego finns bara för ESP32. |

Krav och råd:

- Minst 4 MB flash.
- **Antenn:** moduler som slutar på **U** (till exempel WROOM-32U) har ingen inbyggd antenn och måste ha en extern antenn i U.FL-kontakten. Utan antenn blir wifi-räckvidden mycket kort. Vanliga WROOM-32/32E har kretskortsantenn. Pannrummet ligger ofta långt från routern, så tänk på räckvidden.
- **Andra pinnar:** GPIO32 och GPIO33 är valda för att de är fria på de flesta kort. Byter du pinnar, undvik strappinnarna (GPIO0, 2, 5, 12 och 15) och använd inte GPIO34–39 till TX, eftersom de bara är ingångar. Ändra då `tx_pin` och `rx_pin` under `uart:`.

## Diod

Dioden måste vara en **Schottkydiod**. Den har lågt spänningsfall (cirka 0,3 V), så låg nivå hos ESP:n hamnar säkert under gränsen för logisk nolla.

| Diod | Typ | Status |
| --- | --- | --- |
| SB150 (1 A, 50 V) | Schottky, hålmonterad | **Verifierat** |
| 1N5817, 1N5818, 1N5819 | Schottky, hålmonterad | Ej testat, likvärdig |
| SB140, SB160 | Schottky, hålmonterad | Ej testat, likvärdig |
| BAT85, BAT43, BAT46 | Schottky för små signaler, hålmonterad | Ej testat, borde fungera |
| BAT54 (SOT-23) | Schottky, ytmonterad | Ej testat, borde fungera |
| 1N4148 och andra vanliga kiseldioder | Kisel | **Avråds.** Spänningsfallet (cirka 0,6–0,7 V) ger en låg nivå nära ESP32:ans gräns, så det kan fungera ibland och ge fel ibland. |

Strömmen genom dioden är bara cirka 0,3 mA, så storleken spelar ingen roll. Det viktiga är Schottkytypen och att strecket (katoden) vänds mot pumpen.

## Pull-up-motstånd

| Värde | Status |
| --- | --- |
| 10 kΩ till 3V3 | **Verifierat** |
| 4,7 kΩ till 3V3 | Ej testat, borde fungera och ge lite brantare flanker |

Koppla motståndet till **3V3**, aldrig till 5 V.

## Kontakt

Pumpens serviceuttag är en 9-polig D-sub (DB9), samma uttag som andra Rego-gränssnitt ansluts till. Bara stift 2, 3, 4 och 5 används, se tabellen ovan. Samma stiftplacering finns i andra Rego 600-projekt.

- **Verifierat:** testinstallationen använder en DB9-kontakt i pumpens uttag med stiften ovan.
- Bygger du en egen kabel: kontrollera vilket kön uttaget på din pump har och köp en DB9 av motsatt kön med kåpa. Stiftnumren står präglade i plasten bredvid stiften.

## Kabel och längd

| Längd | Status |
| --- | --- |
| Cirka 1,5 m vanlig fyrledare | **Verifierat** |
| Upp till ungefär 3 m | Ej testat. Borde fungera vid 19200 baud. |
| Längre än så | Ej testat och avråds. Signalerna är vanliga 3,3/5 V-nivåer utan differentiell överföring, så störningar och kapacitans ökar med längden. |

Placera hellre ESP:n nära pumpen och låt wifi ta avståndet. Använd gärna partvinnad eller skärmad kabel och låt GND följa med i samma kabel.

## Strömförsörjning

- **Verifierat:** ESP:n matas från en egen USB-laddare på 5 V. Den ska klara minst 500 mA.
- Pumpens +5 V (stift 4) används **inte**. Ingen vet hur mycket ström pumpen klarar att ge där, och ESP32 kan dra över 300 mA vid wifi-sändning. Ej testat, och därför avråds det.
- ESP:ns GND och pumpens GND kopplas ihop via stift 5. Det behövs för att signalerna ska fungera.

## Komponentlista

| Antal | Del |
| --- | --- |
| 1 | ESP32-utvecklingskort (se ovan), och extern antenn om modulen är en U-modell |
| 1 | Schottkydiod, till exempel SB150 eller 1N5819 |
| 1 | Motstånd 10 kΩ, 1/4 W |
| 1 | DB9-kontakt som passar pumpens uttag, med kåpa |
| 1 | Fyrledare, kortare än cirka 3 m |
| 1 | USB-laddare 5 V, minst 500 mA, och USB-kabel |
| 1 | Låda, gärna ett plintkort för ESP32 så att du slipper löda på kortet |
