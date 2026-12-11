# Mateo Vocal Processor

Wokalny instrument VST3 (Windows, 64-bit) w stylu Mateo: czerwony panel, drewniana obudowa, logo M, pokrętła 3D.
Dwie warstwy wokalne (A i B), BPM Sync / Length Lock, spektralny Morph, 15 Transformów, randomizacja SSR / AAR / Cloud,
4 tryby charakteru, efekty master i 32 presety fabryczne.

![Mateo Vocal Processor](docs/screenshot.png)

---

## 1. Budowanie na GitHubie

1. Utwórz nowe repozytorium na GitHubie, np. `MateoVocalProcessor`.
2. Wgraj **całą zawartość** tego folderu (razem z ukrytym folderem `.github`) – *Add file → Upload files*, przeciągnij wszystkie pliki i foldery, *Commit changes*.
3. Wejdź w zakładkę **Actions** – build startuje sam (albo kliknij *Run workflow*). Trwa ok. 10–15 minut.
4. Po zakończeniu, na dole strony builda, w sekcji **Artifacts** pobierz:
   - `Mateo-Vocal-Processor-VST3-Windows-x64` – wtyczka VST3,
   - `Mateo-Vocal-Processor-Standalone-Windows-x64` – wersja samodzielna (do szybkiego testu bez DAW-a).

## 2. Instalacja

1. Rozpakuj ZIP z artefaktem VST3.
2. Skopiuj folder **`Mateo Vocal Processor.vst3`** do `C:\Program Files\Common Files\VST3\`.
3. W DAW-ie zrób ponowne skanowanie wtyczek. Wtyczka jest **instrumentem** (Mateo → Mateo Vocal Processor) – wstaw ją na ścieżkę instrumentu / MIDI.

Foldery tworzone przez wtyczkę (w Dokumentach):

| Folder | Do czego |
|---|---|
| `Dokumenty\Mateo\Vocal Processor\Samples` | Twoje własne próbki (WAV, AIFF, MP3, FLAC, OGG, także w podfolderach) – strzałki `<` `>` przy warstwie przechodzą po nich |
| `Dokumenty\Mateo\Vocal Processor\Presets` | Presety użytkownika (*.xml) |

Folder sampli można zmienić w **ADVANCED → SAMPLE FOLDER**.

---

## 3. Panel – wszystkie ustawienia

### Nagłówek
- **PRESET `<` nazwa `>`** – strzałki przełączają presety, kliknięcie nazwy otwiera przeglądarkę (zakładki FACTORY / USER, filtry kategorii).
- **SAVE** – zapis aktualnego brzmienia jako preset użytkownika (nazwa + kategoria).
- **ADVANCED** – panel ustawień zaawansowanych.
- Okno można powiększać / zmniejszać (prawy dolny róg) – proporcje są zachowane.

### Warstwa A (złota) i B (błękitna) – każda ma komplet:
| Kontrolka | Działanie |
|---|---|
| **LAYER A / B** (dioda) | włącza / wyłącza warstwę (porównanie A/B) |
| **Tryb BPM**: Free | oryginalna prędkość nagrania |
| Sync | rozciąganie do tempa DAW-a bez zmiany wysokości (0,0625×–16×); tempo źródła ustawiasz pokrętłem **SRC BPM** |
| Lock 1/16 … Lock 2 Bars | Length Lock – długość regionu = wartość rytmiczna przy tempie DAW-a, prędkość 1,0× (cięcia w tempie) |
| **LOOP** | zapętlanie między znacznikami Start / End (wyłączony = fraza gra raz) |
| **`<` nazwa sampla `>`** | wybór źródła; kliknięcie nazwy = menu (głosy wbudowane, folder sampli, *Load audio file…*) |
| **+** | wczytanie pliku audio z dysku |
| **Waveform** | przeciągnij znaczniki **Start / End**; biała linia = pozycja odtwarzania; **przeciągnij i upuść** plik WAV/AIFF/MP3/FLAC/OGG, aby zrobić z niego instrument |
| **SSR** | Sample Start Random – losowe przesunięcie startu o ±2,5 % na nutę |
| **AAR** | Attack Automation Random – losowa zmiana ataku o ±30 ms na nutę |
| **CLOUD** | dryfująca mikropętla 50–200 ms → faktury granularne |
| **Obwiednia A / R** | trapez – przeciągaj punkty **A** i **R** albo użyj pokręteł |
| **VOLUME** | od ciszy do 100 % |
| **TUNE** | strojenie ±24 półtony |
| **SRC BPM** | tempo oryginalnej frazy (dla trybu Sync) |
| **ATTACK** | od natychmiastowego do 2 s |
| **RELEASE** | 40 ms – 5 s |
| **MOTION 1** | animowany filtr EQ wokół 300 Hz |
| **MOTION 2** | animowany filtr EQ wokół 1500 Hz (trochę wolniejszy) |
| **FILTER** | dwukierunkowy: w lewo low-pass, w prawo high-pass, środek = wyłączony |
| **DELAY** | wysyłka na wspólny delay zsynchronizowany z BPM |
| **REVERB** | wysyłka na wspólny pogłos |

### Środek
| Kontrolka | Działanie |
|---|---|
| **TRANSFORMS** | 15 transformów opartych na splocie (convolution): Clean, Cathedral, Chamber, Hall, Plate, Spring, Cave, Wood Box, Metal Pipe, Glass Bowl, Telephone, Old Radio, Bottle, Shimmer Air, Reverse Swell |
| **Łuk dolny – BLEND** | crossfade równej mocy: 0 % = A, 50 % = pół na pół, 100 % = B |
| **Łuk górny – MORPH** | spektralne „krzyżowanie” obu warstw – im więcej, tym nowsza barwa (hybryda głosów) |
| Dwuklik na łuku | reset (Blend 50 %, Morph 0 %) |
| **CHARACTER** | NEUTR (neutralny, hi-fi) · SILK (łagodna góra, miękkie sklejenie) · DARK (nasycenie średnicy, ciemna góra) · EDGY (agresywny, wysunięta obecność) |
| **DRIVE** | saturacja soft-clip / taśma |
| **BRIGHT** | tilt EQ – powietrze i góra |
| **SMOOTH** | łagodne obcięcie wysokich |
| **CHORUS** | stereofoniczny chorus na dwóch delayach |
| **OUTPUT** | głośność wyjściowa (−24 … +6 dB) + miernik |

### ADVANCED
| Sekcja | Ustawienia |
|---|---|
| TRANSFORMER | **WET** (ilość transformu) i **DRY** (sygnał suchy – do łagodzenia mocnych efektów) |
| MOTION | **BLEND MOTION** (automatyczne „kołysanie” Blendu) i **MOTION SPEED** (tempo Motion 1/2) |
| DELAY (BPM SYNC) | **RATE**: 1/2, 1/4, 1/4 D, 1/4 T, 1/8, 1/8 D, 1/8 T, 1/16 + **FEEDBACK** |
| GLOBAL REVERB | **ROOM / HALL**, **SIZE**, **DAMPING** |
| PLAYING | **VELOCITY TONE** – barwa zależna od siły uderzenia |
| SAMPLE FOLDER | zmiana / odświeżenie / otwarcie folderu sampli |

Wszystkie parametry są automatyzowalne w DAW-ie. Preset zapisuje obie warstwy, wybrane sample, efekty, transform i ustawienia Advanced.

---

## 4. Źródła dźwięku

Wtyczka ma 8 wbudowanych głosów syntezowanych formantowo (bez praw autorskich, działają od razu):
**Choir Aah, Choir Ooh, Solo Eeh, Hum Mmm, Breath Air, Vowel Drift, Chant Pulse** (fraza 120 BPM – do testu Sync/Lock), **Throat Drone**.

Prawdziwe nagrania wokalne wczytujesz sam: przeciągnij plik na waveform, użyj **+** albo wrzuć pliki do folderu `Samples`.
Nuta **C3 (MIDI 60)** gra sampel w oryginalnej wysokości; inne nuty przestrajają go bez zmiany tempa.

## 5. Presety fabryczne (32)

- **Ambient:** Init Clean Layers, Silk Choir Pad, Breathing Space, Hum Horizon, Glass Choir, Cloud Drift, Soft Ooh Bed, Morning Mist
- **Cinematic:** Cathedral Voices, Epic Aah Swell, Dark Ritual Drone, Desert Chant, Reverse Prayer, Tension Morph, Ancient Hall, Heroic Unison
- **Electronic:** Chant Chopper, Sync Phrase, Vocal Pluck, Telephone Hook, Radio Ghost, Stutter 1/16, Pumping Ooh, Neon Choir
- **Experimental:** Metal Throat, Bottle Spirits, Spring Chant, Granular Fog, Spectral Hybrid, Alien Radio, Wood Box Whisper, Reverse Cloud

## 6. Uwagi techniczne

- Polifonia 24 głosy, pedał sustain (CC64), All Notes Off.
- Opóźnienie 1024 próbek (spektralny Morph) – DAW kompensuje je automatycznie przy odtwarzaniu.
- Zmiana wysokości: granularna z wyrównaniem fazy (WSOLA) – strój dokładny w zakresie ±1 oktawy.
- Projekt: JUCE 8.0.9 + CMake. Lokalnie (Visual Studio 2022+):
  `cmake -S . -B build -A x64` → `cmake --build build --config Release --target MateoVocalProcessor_VST3`.
