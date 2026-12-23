# Rego 600/637 – registerreferens

Bekräftat på en Rego 637 med firmware 3.04 (IVT Greenline HT Plus). Rader utan ✓ kommer från andra källor och är inte kontrollerade. Andra firmwareversioner kan ha andra adresser, särskilt för menyer och panelstyrning.

Alla värden läses med 3×7-bitarskodning och är, om inget annat står, värdet × 10 (till exempel 215 = 21,5 °C).

## Givare, status och display

| Kommando | Register | Namn | Typ | ✓ |
| --- | --- | --- | --- | --- |
| 0x02 | 0x0209 | GT1 radiatorretur | Temp | ✓ |
| 0x02 | 0x020A | GT2 ute | Temp | ✓ |
| 0x02 | 0x020B | GT3 varmvatten | Temp | ✓ |
| 0x02 | 0x020C | GT4 framledning efter shunt. Finns bara med shuntgrupp (till exempel golvvärme eller extern värmekälla); utan givare visas ett orimligt fast värde. Ej testat | Temp |  |
| 0x02 | 0x020D | GT5 rum | Temp | ✓ |
| 0x02 | 0x020E | GT6 hetgas | Temp | ✓ |
| 0x02 | 0x020F | GT8 värmebärare ut | Temp | ✓ |
| 0x02 | 0x0210 | GT9 värmebärare retur | Temp | ✓ |
| 0x02 | 0x0211 | GT10 brine in | Temp | ✓ |
| 0x02 | 0x0212 | GT11 brine ut | Temp | ✓ |
| 0x02 | 0x0213 | Extern varmvattengivare. Finns på pumpar med separat varmvattenberedare i stället för inbyggd; utan givare visas ett orimligt fast värde. Ej testat | Temp |  |
| 0x02 | 0x0214 | Varmvattentemperaturen som regleringen räknar med: GT3, eller enligt firmware 3.06 den externa givaren om det finns en | Temp | ✓ |
| 0x02 | 0x01FD | Brinepump | Status | ✓ |
| 0x02 | 0x01FE | Kompressor | Status | ✓ |
| 0x02 | 0x01FF | Tillsats steg 1 | Status | ✓ |
| 0x02 | 0x0200 | Tillsats steg 2 | Status | ✓ |
| 0x02 | 0x0203 | Radiatorpump, utgång P1 (extra extern pump). Slås på vid värmedrift även om ingen pump är inkopplad; dold i VP-Rego som standard | Status | ✓ |
| 0x02 | 0x0204 | Värmebärarpump | Status | ✓ |
| 0x02 | 0x0205 | Växelventil varmvatten | Status | ✓ |
| 0x02 | 0x0206 | Larm | Status | ✓ |
| 0x00 | 0x0012 | LED ON/OFF | Status | ✓ |
| 0x00 | 0x0013 | LED värme | Status | ✓ |
| 0x00 | 0x0014 | LED tillsats | Status | ✓ |
| 0x00 | 0x0015 | LED varmvatten | Status | ✓ |
| 0x00 | 0x0016 | LED larm | Status | ✓ |
| 0x20 | 0x0000–0x0003 | Display rad 1–4 (20 tecken, ISO 8859-1) | Text | ✓ |
| 0x40 / 0x42 | – | Senaste / föregående larm | Text | ✓ |

## Inställningar och styrdata

✓ = verifierat i pumpen

| Register (0x02/0x03) | Namn | Typ | Intervall | ✓ |
| --- | --- | --- | --- | --- |
| 0x0000 | Värmekurva | Temp | 0–10 | ✓ |
| 0x0001 | Finjustering värmekurva | Temp | −10–10 | ✓ |
| 0x0002 | Kopplingsdifferens | Temp | 2–15 | ✓ |
| 0x0003 | Shuntkurva | Temp | 0–10 |  |
| 0x0004 | Shuntkurva finjustering | Temp | −10–10 |  |
| 0x0006 | Shuntkurva maxtemp | Temp | 30–70 |  |
| 0x0007 | Shuntkurva neutralzon | Temp | 0–9 |  |
| 0x0008 | Kurvjustering −35 °C | Temp |  |  |
| 0x000A | Kurvjustering −30 °C | Temp |  |  |
| 0x000C | Kurvjustering −25 °C | Temp |  |  |
| 0x000E | Kurvjustering −20 °C | Temp |  |  |
| 0x0010 | Kurvjustering −15 °C | Temp |  | ✓ |
| 0x0012 | Kurvjustering −10 °C | Temp |  | ✓ |
| 0x0014 | Kurvjustering −5 °C | Temp |  | ✓ |
| 0x0016 | Kurvjustering 0 °C | Temp |  | ✓ |
| 0x0018 | Kurvjustering +5 °C | Temp |  |  |
| 0x001A | Kurvjustering +10 °C | Temp |  |  |
| 0x001C | Kurvjustering +15 °C | Temp |  |  |
| 0x001E | Kurvjustering +20 °C | Temp |  |  |
| 0x0021 | Rumsbörvärde | Temp | 10–30 | ✓ |
| 0x0022 | Rumsgivarens påverkan | Temp | 0–10 (heltal) | ✓ |
| 0x0023 | Semesterläge, minuter kvar, räknar ner ca 1 per minut; 1 dag = 1440, 0 = av | Number | 0–65535 (utan tecken) | ✓ |
| 0x0024 | Sommarurkoppling (meny 1.14) | Temp | 10–30 | ✓ |
| 0x0028 | RAD-drift mintid (meny 1.18): kortaste tid med värme när varmvatten också behövs. Fabriksvärde 20 min | s | 5–60 min |  |
| 0x0029 | Extra varmvatten, inställning från panelen (meny 2), minuter. Startar inte ensamt: panelen sätter också timer 0x000F | Number | 0–48 h i menyn | ✓ |
| 0x002A | Varmvattenspets, intervall (meny 2.2), 0 = av | min, utan tecken | 0–30 dygn | ✓ |
| 0x002B | Varmvatten stopptemperatur, °C × 10 | Temp | 35–54 | ✓ |
| 0x002C | VV-differens | Temp | 2–15 | ✓ |
| 0x002D | VV-starttemp | Temp | 25–48 |  |
| 0x002E | VV-spets stopp (meny 2.6). Fabriksvärde 65 | Temp | 50–70 |  |
| 0x002F | VV-spets maxtid (meny 2.7). Fabriksvärde 180 min | s | 60–300 min |  |
| 0x0030 | VV-maxtid (meny 2.8): längsta tid med varmvatten när värme också behövs. Fabriksvärde 30 min | s | 5–120 min | ✓ |
| 0x0032 | Värmepump +/− | Temp | −20–20 |  |
| 0x003A | Enbart tillskott (meny 5.4) | Number | 0/1 |  |
| 0x003B | Elpatron tillåten = meny 5.5 Val av funktion tillskott (0 = Tillskott nej, 1 = Tillskott ja, stämmer mot pumpens meny). Enligt 3.06 stoppar 0 bara tillskott som ska hjälpa värmepumpen, se [Så räknar pumpen](#så-räknar-pumpen) | Number | 1 = tillåten, 0 = av | ✓ |
| 0x003C | Extern styrning läge, meny 5.7: vad som stoppas när EXT-ingången kortsluts. 0 = ingen påverkan (fabriksvärde), 1 = värmepump, tillskott och varmvatten stoppas, 2 = tillskott och varmvatten stoppas, 3 = tillskott stoppas (belastningsvakt), 4 = varmvatten stoppas. Lägena enligt installationshandboken för Greenline HT Plus, och de stämmer med pumpens meny 5.7. Att registret följer menyn är ej kontrollerat | Number | 0–4 |  |
| 0x0041 | Firmwareversion, 3040 = 3.04 | Number |  | ✓ |
| 0x0042 | Ramptid öppna, tillsats 0→100 % (meny 8.3.4), sekunder | Number |  | ✓ |
| 0x0043 | Ramptid stäng, tillsats 100→0 % (meny 8.3.5), sekunder | Number |  | ✓ |
| 0x0046 | Total tid som styrsystemet varit igång (meny 7.6). Räknar upp 1 per timme, tiondelar i 0x0047 | Timmar, utan tecken | 0–65535 | ✓ |
| 0x0048 | Drifttid värmepump, värme | Timmar, utan tecken | 0–65535 | ✓ |
| 0x0049 | Drifttid värmepump, värme: tiondelar till 0x0048. Räknar upp var 6:e minut i värmedrift; vid 9 → 0 ökar 0x0048 med 1 h | 0,1 h | 0–9 | ✓ |
| 0x004A | Drifttid värmepump, varmvatten | Timmar, utan tecken | 0–65535 | ✓ |
| 0x004B | Drifttid värmepump, varmvatten: tiondelar till 0x004A (enligt 3.06, samma mönster som 0x0049) | 0,1 h | 0–9 |  |
| 0x004C | Drifttid tillskott, värme | Timmar, utan tecken | 0–65535 | ✓ |
| 0x004D | Drifttid tillskott, värme: tiondelar till 0x004C (enligt 3.06, samma mönster som 0x0049) | 0,1 h | 0–9 |  |
| 0x004E | Drifttid tillskott, varmvatten | Timmar, utan tecken | 0–65535 | ✓ |
| 0x004F | Drifttid tillskott, varmvatten: tiondelar till 0x004E (enligt 3.06, samma mönster som 0x0049) | 0,1 h | 0–9 |  |
| 0x0052 | Tillskottstimer, inställning i sekunder (meny 8.1) | Number |  | ✓ |
| 0x0053 | Blockerat tillskott (meny 8.2): tillskottet får bara värma huset när det är kallare ute än så här. 20,1 = ingen spärr (fabriksvärde i 3.06) | Temp | −10–20,1 | ✓ |
| 0x0058 | Tillsats ur vid GT9 (meny 8.4). Fabriksvärde 55 | Temp | 30–60 |  |
| 0x0059 | Block VP utetemp (meny 9.1): kompressorn spärras när det är kallare ute än så här. −20,1 = ingen spärr (fabriksvärde) | Temp | −20,1–10 |  |
| 0x005A | VB in hög retur GT9, larmgräns (meny 9.2). Fabriksvärde 57 | Temp | 30–60 |  |
| 0x005B | VB ut max GT8, larmgräns (meny 9.3). Fabriksvärde 70 | Temp | 40–75 |  |
| 0x005C | Köldbärare in min GT10, larmgräns (meny 9.4). Fabriksvärde −10 | Temp | −10–35 |  |
| 0x005D | Köldbärare ut min GT11, larmgräns (meny 9.5). Fabriksvärde −10 | Temp | −10–35 |  |
| 0x005E | Kompressor max GT6, larmgräns (meny 9.6). Fabriksvärde 125 | Temp | 100–140 |  |
| 0x005F | LP tidsfördröjning (meny 9.7): så länge efter start räknas inte lågtrycksvakten. Fabriksvärde 150 | s | 0–300 |  |
| 0x0060 | Larmtimer tid (meny 9.8): så länge ett larm ska ha stoppat kompressorn innan tillskottet tar över. Fabriksvärde 3600 s | s | 5–120 min | ✓ |
| 0x0061 | Återstartstid (Omstart VP RAD, meny 9.9): hur länge kompressorn spärras efter stopp eller strömpåslag. Fabriksvärde 900 s. Kompressorns skydd mot täta starter, ändra inte | s | 0–30 min | ✓ |
| 0x0062 | Återstartstid för varmvatten (Omstart VP VV, meny 9.10), som 0x0061. Fabriksvärde 300 s, läst på pumpen. Betydelsen är från 3.06 | s | 0–30 min |  |
| 0x006A | Driftläge: vad pumpen gör och varför, samma som texten under Info på startbilden. Koderna står under [Driftläge](#driftläge) | Kod | 0–25 | ✓ |
| 0x006B | Anslutningseffekt elkassett (meny 5.2) | Number | 0–3 |  |
| 0x006C | Eleffekt i drift, % (meny 8.5). Begärd nivå som rampar enligt 0x0042; med anslutningseffekt 2/3 kopplas steg 1 in vid 50 %. Ligger på 0,1 % i vila när kompressorn står still, så räkna först från 1 % som rampning | Number |  | ✓ |
| 0x006D | Börvärde framledning | Temp |  | ✓ |
| 0x006E | GT1 börvärde | Temp |  | ✓ |
| 0x006F | GT1 till | Temp |  | ✓ |
| 0x0070 | GT1 från | Temp |  | ✓ |
| 0x0073 | GT3 till | Temp |  | ✓ |
| 0x0074 | GT3 från | Temp |  | ✓ |
| 0x0075 | Snabbåterstart (meny 5.6): flagga som i 3.06 kortar återstartsspärren, men bara när pumpen har ett behov. På 3.04 kvitterades skrivningen utan synlig effekt. VP-Rego använder den inte | Number | 0/1 |  |
| 0x0077 | Fjärrstyrning värme (meny 1.13). 20,1 = av (fabriksvärde) | Temp | 10–20,1 |  |
| 0x0083 | Max värmebärardelta GT8 − GT9, larmgräns (meny 9.12). Fabriksvärde 13 | Temp | 0–30 |  |

## Timerregister

| Register (0x04) | Namn | Enhet | ✓ |
| --- | --- | --- | --- |
| 0x0000 | Tillskottstimer, tid kvar innan tillsatsen får starta (meny 6.2) | s, räknar ner från inställningen 0x0052 | ✓ |
| 0x0001 | Larmtimer, tid kvar innan tillskottet tar över när ett larm har stoppat kompressorn (meny 6.3). Hålls på 0x0060 så länge inget sådant larm finns | s | ✓ |
| 0x0002 | Återstartstimer, tid kvar innan kompressorn får starta. Fylls bara i när pumpen har ett behov, annars 0 även om spärren löper. Skrivning hit kvitteras men ignoreras; service-meny 5.6 kortar spärren till 20 s | s | ✓ |
| 0x000A | Tid sedan kompressorstopp: hålls på 3600 medan kompressorn går (och sätts till 3600 vid strömpåslag), räknar sedan ned 1 per sekund efter stopp. Återstående spärr = 0x0061 − (3600 − 0x000A). Går att skriva med cmd 0x05 (flyktigt, fastnar och räknar vidare); att flytta fram den kortar spärren, verifierat på 3.04 | s | ✓ |
| 0x000E | Varmvattenspets, tid kvar till nästa (meny 6.1). Samma som 0x06:0x0000. VP-Rego ställer den med 0x07:0x0000 när varmvattenspetsen körs i ett tidsfönster (skrivningen är inte testad på 3.04 än) | min, utan tecken, räknar ner 1 per minut | ✓ |
| 0x000F | Extra varmvatten kvar, när det startats från panelen. Skrivning hit startar extra varmvatten | min, räknar ner ca 1 per minut | ✓ |

## Larmkoder (BA91)

| Kod | Larm |
| --- | --- |
| 1 | Givare GT1 |
| 2 | Givare GT2 |
| 3 | Givare GT3 |
| 4 | Givare GT4 |
| 5 | Givare GT5 |
| 6 | Givare GT6 |
| 7 | Givare GT8 |
| 8 | Givare GT9 |
| 9 | Givare GT10 |
| 10 | Givare GT11 |
| 11 | Kompressorns motorskydd |
| 12 | Elkassett |
| 13 | Pumpens motorskydd (MB2) |
| 14 | Lågtryckspressostat |
| 15 | Högtryckspressostat |
| 16 | Hög retur (GT9) |
| 17 | Värmebärare ut max (GT8) |
| 18 | Brine in under gräns (GT10) |
| 19 | Brine ut under gräns (GT11) |
| 20 | Kompressor överhettning (GT6) |
| 21 | Fel fasföljd |
| 22 | Strömavbrott |
| 23 | För stor temperaturdifferens |

## Driftläge

Koderna i register 0x006A, från firmware 3.06. På 3.04 är registret läst i värmedrift och visade rätt kod (3); övriga koder är inte kontrollerade där. Startbilden på pumpen visar samma läge i ord under Info.

| Kod | Läge |
| --- | --- |
| 0 / 18 | Vila, inget behov |
| 1 / 2 | Värmebehov / varmvattenbehov, väntar på omstart |
| 3 / 4 / 7 | Värme: värmepump / värmepump + tillskott / enbart tillskott |
| 5 / 6 / 8 | Varmvatten: värmepump / värmepump + tillskott / enbart tillskott |
| 9 / 10 / 11 | Varmvattenspets: värmepump / värmepump + tillskott / enbart tillskott |
| 12 / 13 / 14 | Extra varmvatten: värmepump / värmepump + tillskott / enbart tillskott |
| 15 / 16 | Semester: värmepump / tillskott |
| 17 / 21 | Sommar, inget behov |
| 19 / 20 / 22 | Som 3 / 4 / 7, när värmen regleras på GT9 |
| 24 / 25 | Fjärrstyrd värme: värmepump / tillskott |

## Så räknar pumpen

Utläst ur firmware 3.06. Börvärdesformeln är kontrollerad mot tre avläsningar på 3.04 (högst 0,1 °C fel). Resten är inte provat på 3.04, men inställningarna och timrarna som används ligger på samma register där. Larmgränserna 0x005A–0x005E och 0x0083 är också lästa på 3.04 och hade fabriksvärdena.

- **Börvärdet för radiatorreturen (0x006E)** = kurvan vid aktuell utetemperatur + rumsgivarens inverkan, lägst 10 °C. Start- och stoppgränsen ligger halva kopplingsdifferensen under och över.
- **Kurvan** = 20 + 0,16 × värmekurva × (20 − ute) + finjustering + kurvjustering. Kurvjusteringarna ligger var 5:e grad, med rät linje däremellan. Pumpen räknar med heltal, så det kan skilja några tiondelar.
- **Rumsgivarens inverkan** = påverkan × (rumsbörvärde − inne). Används inte i semesterläge eller när en tidsstyrning (meny 4.1) flyttar kurvan. Ligger den stadigt under 0 är kurvan för hög vid den utetemperaturen.
- **Omstart:** efter ett stopp väntar kompressorn 0x0061 (15 min) för värme och 0x0062 (5 min) för varmvatten. Behövs båda gäller den kortaste tiden.
- **Värme och varmvatten samtidigt** turas om: varmvatten i högst 0x0030 (30 min), sedan värme i minst 0x0028 (20 min).
- **Tillskottet:** tillskottstimern börjar om när kompressorn står still, och varje gång returen stiger medan den ligger över startgränsen. När den är nere på 0 rampar tillskottet upp så länge returen ligger mer än en fjärdedel av kopplingsdifferensen under börvärdet, och ner när den ligger mer än en åttondel över.
- **Tillskott nej (meny 5.5)** stoppar bara det som ska hjälpa värmepumpen. Elpatronen används ändå vid extra varmvatten och varmvattenspets, och som reserv när ett larm har stoppat kompressorn i 0x0060 (60 min).
- **Blockerat tillskott (meny 8.2)** gäller även reserven vid larm: är det varmare ute än gränsen värmer inte tillskottet huset. Extra varmvatten och varmvattenspets påverkas inte.
- **Semesterläge** håller cirka 15 °C inne med rumsgivaren och använder inte kurvan.

## Panelstyrning och klocka (Rego637, firmware 3.04)

Frontpanelen, behörighetsnivån och klockan går att styra via serieporten. Menyadresserna gäller firmware 3.04; protokollarket för 3.06 ger andra värden.

| Kommando | Register | Innehåll | Värden | ✓ |
| --- | --- | --- | --- | --- |
| 0x01 | 0x0009 / 0x000A / 0x000B | Vänster / mitten / höger knapp | 1 = ett tryck | ✓ |
| 0x01 | 0x0044 | Ratt | 1 = medurs, 0x1FFFFF = moturs | ✓ |
| 0x01 | 0x0038 | Behörighetsnivå | 1 KUND1, 2 KUND2, 4 Service, 8 Fabrik | ✓ |
| 0x07 (läs 0x02: 0x0436) | 0x0028 | DisplayTimeout, räknar ner ca 1 per sekund | 0x0708 (1800) ≈ 30 min | ✓ |
| 0x07 (läs 0x02: 0x0447) | 0x0039 | Menypekare | Startbild 0x1EFA, meny 1 0x1F1A, 2 0x237A, 3 0x259A, 10 Klocka 0x369A | ✓ |
| 0x02 | 0x7B5E–0x7B64 | Pumpens klocka: sek, min, tim, dag, mån, veckodag, år | BCD, bara läsning | ✓ |
| 0x07 (läs 0x06) | 0x0001 | Extra varmvatten. Startar inom ca 10 s med steg 2, växelventil och kompressor; pumpen räknar ner och avslutar själv | Minuter, 0 = av | ✓ |
| 0x00 (endast läs) | 0x001D | EXT-ingång: 1 när pumpens EXT-plintar är kortslutna. Pumpen skriver om den från den fysiska ingången vid varje inläsning, så skrivning via 0x01:0x201D kvitteras men skrivs över direkt (verifierat på 3.04) | 0/1 | ✓ |

- KUND2, Service och Fabrik håller bara om DisplayTimeout sätts till 0x0708 först; annars faller nivån till KUND1 efter ca 1 s.
- Fabriksnivån tas bara emot när displayen visar versionsbilden.
- En knapp kan inte hållas inne via serieporten; upprepade skrivningar blir korta tryck.
- Skrivning till klockregistren (frontpanel 0x0001–0x0007) bekräftas men skrivs genast över från klockchippet.
- Klockan ställs i meny 10 (kräver KUND2): Välj, ändra, sedan fälten år, månad, dag, timme, minut och sekund med ratten och ->, sist Spara. Klockan står still under redigeringen och går från den sparade tiden när Spara trycks.
- Pumpen svarar inte under ca 9 s runt varje hel timme på sin egen klocka.
- Lysdioderna från vänster på panelen: larm (0x0016), varmvatten (0x0015), tillsats (0x0014), värme (0x0013), ON/OFF (0x0012).

Källa för adresserna: [rego600\_reverseEngineer](https://github.com/manicken/rego600_reverseEngineer), kontrollerade mot en egen pump. Drifttiderna 0x0048–0x004E kommer från openHAB-tråden om Rego 6xx.
