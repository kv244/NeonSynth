<!-- DRAFT: Romanian edition, sample for review (introduction and the Fourier chapter only).
     Translated from docs/NeonSynth-User-Manual.md at v1.18.3 (9326335), with PR 203's correction to step 2 of the exercise. Terms: docs/ro/TERMS.md. -->

# Manualul de utilizare NeonSynth

### De ce am făcut NeonSynth

În timpul pandemiei de COVID am simțit o nevoie disperată să învăț ceva, măcar ca să nu-mi pierd mințile. Aveam experiență în dezvoltarea de software tradițional și un interes mai vechi pentru muzică, așa că m-am hotărât să încerc sinteza sonoră, atât cu sintetizatoare hardware, cât și cu sintetizatoare software. N-a durat mult până am aflat că nu e atât de ușor pe cât pare.

Cantitatea de lucruri de învățat e copleșitoare. Există teoria muzicală, dar există și prelucrarea digitală a semnalelor (DSP), matematica din spatele ei și framework-uri de programare precum JUCE. Așa am pornit într-o călătorie de vreo doi ani: mult citit despre DSP și muzică, mult timp petrecut cu sintetizatoare reale și cu MIDI, iar la sfârșit ajunsesem să-mi programez propriile filtre. Atunci m-am gândit: de ce să nu încerc ceva mai mare, ceva care să mă învețe programarea sunetului de la un capăt la altul?

Asta m-a adus la NeonSynth. Este făcut cu ajutorul inteligenței artificiale și, având în vedere cât e de învățat, fără acest ajutor n-aș fi reușit atât de mult în doar câteva luni. Dar nu e 100% „vibe coded”: trebuie să știi ce ceri, iar în ceea ce găsești aici s-a investit gândire adevărată.

Înainte de toate, acesta este un sintetizator pentru învățat. Scopul lui este să înveți cum se face sinteza în cod și, totodată, să înveți JUCE: DSP, programare în timp real și ceva C++ avansat.

Îți arată, la propriu, codul pe care îl rulează, dar nu e o jucărie. Scoate niște sunete impresionante și are funcții avansate, precum etapa Volterra din spatele lui CHARACTER, pe care le găsești rar chiar și în sintetizatoare software consacrate.

Îl deschid pentru oricine vrea să se joace cu el și pentru oricine vrea să învețe programarea sunetului. Este gratuit și va fi mereu gratuit. Vine și cu manuale solide, pe care le poți descărca. Sintetizatorul, codul lui, manualele și explicațiile de DSP formează împreună minimul teoretic: ce îți trebuie ca să începi să scrii propriul software care produce, mixează și sintetizează sunet.

A fost o călătorie frumoasă și sper să te bucuri de ea la fel de mult ca mine.

<img src="images/signature.png" alt="Semnătura lui Julian" width="220">

**Julian**<br>
*iunie - decembrie 2026, Bangkok/Singapore/București*

## Fourier: cum auzi armonicele

Orice sunet cu înălțime definită este o sumă de unde sinusoidale la multipli întregi ai frecvenței notei: **armonicele**. Un dinte de fierăstrău le are pe toate, fiecare mai slabă decât precedenta; o undă dreptunghiulară le are doar pe cele impare. Capitolul acesta transformă ideea în trei lucruri pe care le poți auzi și vedea, toate cu sursa **Oscillator** (v1.12.0):

- **NAIVE** oprește limitarea de bandă, ca să auzi ce se întâmplă cu armonicele aflate peste jumătate din frecvența de eșantionare.
- **CUSTOM** cântă o undă pe care o construiești din cel mult 32 de armonice, în vizualizarea **HARMONICS**.
- **DRAW** te lasă să desenezi un ciclu în banda SHAPE; NeonSynth îl cântă sub forma primelor lui 32 de armonice.

Cele trei comutatoare stau pe rândul de deasupra benzii SHAPE, acolo unde, cu sursa Sample, apare numele sample-ului. Toate trei pornesc oprite, așa că o sesiune care nu le folosește niciodată sună exact ca înainte.

![Vizualizarea HARMONICS: butoanele SINE, SAW, SQUARE, TRIANGLE, ZERO PHASE și BUILD sus, un rând de inele, fiecare cu punctul de fază în stânga (180 de grade), și 32 de bare care scad ca ale unui dinte de fierăstrău, primele nouă aprinse și restul estompate, cu glisorul HARMONICS la 9 din 32.](images/fig11-harmonics.png)

Figura 11. Vizualizarea HARMONICS cu CUSTOM pornit, setul SAW și HARMONICS la 9, în timp ce BUILD trece prin această valoare (v1.12.0 la 150%). *Captură reală din aplicație.* Se aud doar primele nouă armonice; barele estompate își așteaptă rândul. Toate punctele de fază sunt în stânga: armonicele setului SAW pornesc toate de la 180°.

### NAIVE: cum auzi aliasingul

*(neobișnuit)*

Un oscilator digital poate reprezenta doar frecvențe aflate sub jumătate din frecvența lui de eșantionare, adică sub frecvența **Nyquist**: 24 kHz la 48 kHz. Un dinte de fierăstrău sau o undă dreptunghiulară ca la carte sare instantaneu, iar un salt instantaneu are armonice la nesfârșit. Cele de peste Nyquist nu dispar: se repliază în jos, la |k × notă − m × frecvența de eșantionare|, ca tonuri care nu sunt deloc armonice ale notei. Acesta este **aliasingul**. În mod normal, oscilatoarele NeonSynth netezesc fiecare salt și fiecare colț, așa încât aproape nimic nu se repliază (limitare de bandă, din v1.6.0); **NAIVE** oprește această netezire.

- Cu NAIVE pornit, Square, Sawtooth și Triangle sunt formele ca la carte, iar treptele lui Random și tăieturile lui CHOP au margini abrupte. Sine nu are armonice care să se replieze, deci rămâne neschimbată. Cu CUSTOM pornit, se aud toate armonicele pe care le-ai setat, chiar și cele de peste Nyquist.
- Nivelul nu se schimbă, așa că poți comuta înainte și înapoi ca să compari.
- Comutarea are loc la începutul ciclului următor, deci nu produce niciodată un clic.
- Wavefolderul și DRIVE-ul filtrului își păstrează propriul anti-aliasing, așa că NAIVE privește doar oscilatorul.

Cu NAIVE pornit, **SPECTRUM** marchează cu roșu unde ajung, după repliere, armonicele de peste Nyquist, pentru cea mai joasă notă care sună: câte un romb roșu pentru fiecare, la nivelul acelei armonice. Marcajele roșii se aliniază cu vârfurile suplimentare din analizor, cele care nu cad pe armonicele notei.

![Două spectre ale unui dinte de fierăstrău la C#7 (2217 Hz), pe o axă liniară de frecvență până la 24 kHz. Sus, cu bandă limitată: cele zece armonice ale notei și urme repliate nu mai sus de −48 dBFS. Jos, NAIVE: aceleași armonice plus un pieptene des de parțiale repliate între ele, cele mai puternice la circa −39 dBFS, cu armonicele de la 11 la 22 numerotate acolo unde ajung.](images/fig12-aliasing.png)

Figura 12. Un dinte de fierăstrău la C#7 (2217 Hz), cu bandă limitată și NAIVE. *Grafic obținut din audio randat* (48 kHz; liniile gri marchează armonicele proprii ale notei). Cu NAIVE pornit, armonica 11 (24,4 kHz) se repliază la 23,6 kHz, armonica 12 la 21,4 kHz și tot așa în jos, fiecare între două armonice ale notei. Și limitarea de bandă lasă urme mici, dar cu 10 dB sau mai mult dedesubt și mai ales spre frecvențele cele mai înalte, unde urechea e cel mai puțin sensibilă.

### CUSTOM și vizualizarea HARMONICS

*(neobișnuit)*

**CUSTOM** înlocuiește meniul WAVEFORM cu o undă formată din cel mult 32 de armonice. Alege **HARMONICS**, lângă SCOPE și SPECTRUM, ca să le vezi și să le setezi (Figura 11):

| Control | Ce face |
|---|---|
| Barele 1–32 | Nivelul fiecărei armonice, 0–100%. Trage de o bară sau trage peste mai multe, ca să o setezi pe fiecare peste care trece cursorul mouse-ului; dublu clic pe o bară o pune la 0. Barele de peste valoarea HARMONICS sunt estompate. |
| Inelele de fază | Inelul de deasupra fiecărei bare arată faza ca un punct pe un cerc: dreapta înseamnă 0°, sus înseamnă 90°. Fazele vin din preseturi și dintr-un ciclu desenat; barele nu le schimbă. |
| SINE, SAW, SQUARE, TRIANGLE | Setează nivelurile și fazele ca la carte ale undei respective. |
| ZERO PHASE | Pune toate fazele la 0 și păstrează nivelurile. |
| BUILD | Crește HARMONICS pas cu pas de la 1 la 32, cam trei pe secundă, și aprinde fiecare bară când se alătură; dă clic din nou ca să se oprească. |
| HARMONICS | Câte dintre cele 32 se aud, numărate de la fundamentală. Este un parametru al pluginului, deci un DAW îl poate automatiza sau poate înregistra un BUILD. |

Un nivel de 100% este fundamentala unei unde dreptunghiulare de amplitudine maximă, așa că presetul SQUARE se aude la același nivel ca forma de undă Square. Fundamentala presetului SAW este 50%: fundamentala unui dinte de fierăstrău este jumătate din cea a undei dreptunghiulare.

**Curat la orice înălțime a sunetului.** Unda custom este citită din 32 de tabele de unde, câte unul pentru fiecare număr de armonice. Fiecare voce citește tabelul care se oprește sub Nyquist la înălțimea sunetului ei și trece la următorul printr-un crossfade de 5 ms când înălțimea se mișcă (un glide, un pitch bend, vibrato sau LFO-ul), așa că o undă custom nu produce niciodată aliasing, decât dacă NAIVE e pornit. O schimbare a lui HARMONICS face același crossfade, iar o schimbare a nivelurilor sau a fazelor alunecă în 5 ms, deci niciuna nu produce clicuri. Pornirea sau oprirea lui CUSTOM are loc la ciclul următor, ca o schimbare de WAVEFORM.

Tot ce urmează după oscilator tratează o undă custom ca pe oricare alta: CHOP, NOISE, FOLD, filtrul și anvelopele. Banda SHAPE desenează unda custom. Cele 32 de niveluri și faze se salvează odată cu sesiunea (nu sunt parametri ai pluginului, deci DAW-ul nu îi vede); o sesiune salvată înainte de v1.12.0 se încarcă cu setul SAW și cu CUSTOM oprit.

### DRAW: desenează un ciclu

*(neobișnuit)*

Cu **CUSTOM** și **DRAW** pornite, mouse-ul desenează în banda SHAPE în loc să seteze pașii lui CHOP. Trage de-a lungul benzii ca să desenezi un ciclu; dacă tragi repede, punctele sărite se completează singure. Când dai drumul, NeonSynth măsoară primele 32 de armonice ale desenului, pune barele pe ele și le cântă. Dublu clic pe bandă ca să o iei de la capăt, de la o sinusoidă.

![În stânga, panoul SOURCE cu CUSTOM și DRAW pornite și textul „Draw one cycle; it plays as its first 32 harmonics”: un ciclu care rămâne sus, cade aproape dintr-odată și urcă înapoi în rampă, cântat cu ondulații lângă cădere și o supracreștere rotunjită la baza ei. În dreapta, vizualizarea HARMONICS cu cele 32 de niveluri produse de desen.](images/fig13-draw.png)

Figura 13. Un ciclu desenat și ce se aude (v1.12.0 la 150%). *Captură reală din aplicație.* Desenul cade în circa 1% din ciclu; 32 de armonice nu pot face o cădere atât de abruptă, așa că unda care se aude oscilează lângă ea și depășește ținta la baza ei: din nou ondulațiile Gibbs. Linia desenată, magenta pal, se vede doar unde cele două diferă.

Ce se aude este versiunea cu 32 de armonice a desenului tău, nu desenul însuși. O formă netedă se întoarce aproape neschimbată; un colț ascuțit se întoarce rotunjit, cu ondulații alături. Banda îți arată linia, estompată, în spatele undei care se aude, ca să vezi diferența. Dacă apoi schimbi barele, alegi un preset sau apeși ZERO PHASE, desenul dispare, fiindcă nu mai descrie ce se aude. Desenul se salvează odată cu sesiunea.

Cu DRAW oprit, cu CUSTOM oprit sau cu sursa Random (a cărei undă nu poate fi înlocuită de un desen), clicurile în bandă setează pașii lui CHOP, ca înainte; textul de lângă bandă îți spune ce face un clic (vezi [Ce face un clic în bandă](NeonSynth-User-Manual.md#what-a-click-in-the-strip-does-and-when-you-hear-it)).

### Exercițiu de ascultare: construiește, strică și desenează o undă

Cântă C4 (Do4) cu filtrul oprit și Source pe Oscillator.

1. **Construiește un dinte de fierăstrău.** Pornește CUSTOM, alege HARMONICS, dă clic pe SAW, apoi pe BUILD. Prima bară singură este o sinusoidă pură; fiecare armonică adăugată face sunetul mai strălucitor și ciclul din banda SHAPE mai asemănător cu o rampă. La 32, afișajul spune *Gibbs: 9% overshoot at the jump* (supracreștere de 9% la salt): ondulațiile de lângă fiecare salt nu dispar niciodată, oricâte armonice ai adăuga. Acesta este fenomenul Gibbs și de aceea un dinte de fierăstrău cu bandă limitată nu e niciodată perfect drept.
2. **Auzi că faza nu contează.** Dă clic pe TRIANGLE, ascultă, apoi dă clic pe ZERO PHASE. În bandă, laturile drepte se curbează în cocoașe rotunjite; sunetul nu se schimbă. (Cu SQUARE nu s-ar vedea nimic aici: fazele lui sunt deja 0.) Urechea aude nivelurile armonicelor, nu cum se aliniază ele.
3. **Provoacă aliasing.** Dă din nou clic pe SAW și cântă sus, în jur de C7, cu SPECTRUM pe ecran. Pornește NAIVE și cântă un pasaj lent urcător: nota urcă, dar parțialele repliate, marcate cu roșu, coboară, ca un fluierat împotriva melodiei. Oprește NAIVE și au dispărut.
4. **Desenează o undă.** Pornește DRAW și desenează o formă cu partea de sus plată și o cădere abruptă. Când dai drumul, barele arată armonicele ei, iar linia estompată arată cât de departe sunt 32 de armonice de desenul tău. Desenează un deal neted și se întoarce aproape exact.
