# Pluginy Union 1.0m dla Gothic II: Noc Kruka

Repozytorium zawiera dwa niezależne pluginy Union 1.0m dla **Gothic II: Noc Kruka**
(polska wersja Steam). Każdy ma własną nazwę, wersję, paczkę i wydania. Można ich używać
osobno albo razem.

| Plugin | Wersja | Co robi | Pobieranie |
|---|---|---|---|
| **[zFixedAmbientInv](packages/zFixedAmbientInv/README.md)** | [`1.0.6`](packages/zFixedAmbientInv/CHANGELOG.md) | Losowy ekwipunek NPC (`B_CreateAmbientInv`) jest zawsze wybranym zestawem gildii — także u ogłuszonych/zabitych handlarzy. | [Wydania](https://github.com/mijur/gothic_mod/releases?q=zFixedAmbientInv&expanded=true) |
| **[zGoblinMushroom](packages/zGoblinMushroom/CZYTAJ_MNIE.txt)** | [`1.0.0`](packages/zGoblinMushroom/CHANGELOG.md) | Zwykły (zielony) goblin po śmierci zawsze zostawia ciemnego grzyba (`B_GiveDeathInv`). | [Wydania](https://github.com/mijur/gothic_mod/releases?q=zGoblinMushroom&expanded=true) |

Instalacja każdego pluginu: wymagany **Union 1.0m**; skopiuj `<nazwa>.vdf` do `Gothic II\Data\`.

## zGoblinMushroom — jak to działa

Łup zwykłego goblina (`Gobbo_Green`, `YGobbo_Green`) jest losowany w `B_GiveDeathInv`:

```
GoblinGreen_Randomizer = Hlp_Random(100);
if      (ID_GOBBO_GREEN && GoblinGreen_Randomizer == 0)  { srebrny pierścień }
else if (ID_GOBBO_GREEN && GoblinGreen_Randomizer <= 5)  { ciemny grzyb }
else if (ID_GOBBO_GREEN && GoblinGreen_Randomizer <= 15) { 5 złota }
else if (ID_GOBBO_GREEN && GoblinGreen_Randomizer <= 30) { ryba }
else if (ID_GOBBO_GREEN && GoblinGreen_Randomizer <= 50) { 2 złota };
```

Plugin podmienia zewnętrzną funkcję `Hlp_Random` (zwykłe wywołania przekazuje bez zmian),
w skompilowanym kodzie `B_GiveDeathInv` oznacza dokładnie to jedno losowanie
(`Hlp_Random(100)` przypisywane do `GoblinGreen_Randomizer`) i zwraca dla niego `1`, więc gra
zawsze wybiera ciemnego grzyba. Czarne gobliny i inne stworzenia nie są zmieniane.
Wyłączenie: `[ZGOBLINMUSHROOM] Enabled=0` w `Gothic.ini`.

## Struktura repozytorium

```
src/DllMain.cpp, src/IppFileTemplate.in   wspólne pliki szablonu
src/<plugin>/Plugin.ipp                    kod pluginu
packages/<plugin>/VERSION                  aktualna wersja pluginu
packages/<plugin>/CHANGELOG.md             opis zmian (treść wydania)
packages/<plugin>/CZYTAJ_MNIE.txt          instrukcja dołączana do paczki .zip
```

## Kompilacja

Projekt bazuje na [union-plugin-template](https://github.com/Patrix9999/union-plugin-template)
(Union API + Gothic API, MSVC x86). Plugin wybiera się zmienną `PLUGIN_NAME`:

```bash
git clone --recursive <url>
cmake --preset G2A-Release -B out/build/zGoblinMushroom -DPLUGIN_NAME=zGoblinMushroom
cmake --build out/build/zGoblinMushroom
```

Workflow **Build Plugin** (GitHub Actions):
- każdy push buduje oba pluginy i publikuje paczki jako artefakty,
- **Actions → Build Plugin → Run workflow**: wybierz plugin, zaznacz **Create release** —
  powstaje wydanie z tagiem `<plugin>-<wersja>` (wersja z `packages/<plugin>/VERSION`),
- albo wypchnij tag `<plugin>-<wersja>`, np. `zGoblinMushroom-1.0.0`.
