# zFixedAmbientInv — plugin Union 1.0m dla Gothic II: Noc Kruka

Plugin sprawia, że **losowy ekwipunek NPC** tworzony przez skrypt `B_CreateAmbientInv`
jest **zawsze tym samym, wymuszonym zestawem** dla danej gildii, w każdym świecie i w każdym
momencie gry: przy tworzeniu NPC oraz przy ponownym losowaniu ekwipunku po ogłuszeniu lub
śmierci handlarza.

## Pobieranie

**[⬇ Pobierz najnowszą wersję (Releases)](https://github.com/mijur/gothic_mod/releases/latest)**

Na stronie wydania znajdziesz:
- **`zFixedAmbientInv-<wersja>.zip`** — gotowa paczka: `Data\zFixedAmbientInv.vdf`
  i instrukcja `CZYTAJ_MNIE.txt`,
- **`zFixedAmbientInv.vdf`** — sam plugin
  ([bezpośredni link](https://github.com/mijur/gothic_mod/releases/latest/download/zFixedAmbientInv.vdf)).

## Zestawy

| Gildia | Stała | Zestaw | Zawartość |
|---|---|---|---|
| Obywatele | `GIL_VLK` | `B_CreateAmbientInv_VLK(6)` | jabłko, ser, esencja lecznicza, 11 złota |
| Farmerzy | `GIL_BAU` | `B_CreateAmbientInv_BAU(3)` | jabłko, ser, esencja lecznicza, 17 złota |
| Nowicjusze | `GIL_NOV` | `B_CreateAmbientInv_NOV(3)` | 3× jabłko, 2× ser, 2× piwo, siarka |
| Najemnicy | `GIL_SLD` | `B_CreateAmbientInv_SLD(1)` | smażone mięso, ciemny grzyb, 17 złota |
| Magowie Ognia | `GIL_KDF` | `B_CreateAmbientInv_KDF(5)` | roślina lecznicza, ciemny grzyb, ognista pokrzywa, 39 złota |
| Strażnicy Miejscy | `GIL_MIL` | `B_CreateAmbientInv_MIL(4)` | ciemny grzyb, kiełbasa, 30 złota |
| Łowcy Smoków | `GIL_DJG` | `B_CreateAmbientInv_DJG(6)` | ekstrakt leczniczy, 2× gin, wino, 46 złota |
| Paladyni | `GIL_PAL` | `B_CreateAmbientInv_PAL(3)` | szynka, 2× ognista pokrzywa, siarka, goblinie jagody, 23 złota |
| Skazańcy | `GIL_STRF` | `B_CreateAmbientInv_STRF(2)` | jabłko |
| Piraci | `GIL_PIR` | `B_CreateAmbientInv_PIR(2)` | jabłko, 2× grog prawdziwego marynarza, 12 złota, 3× łodyga bagiennego ziela |
| Bandyci | `GIL_BDT` | `B_CreateAmbientInv_BDT(2)` | jabłko, 2× gin, bryłka złota, 3× łodyga bagiennego ziela |
| Bez przynależności | `GIL_NONE` | `B_CreateAmbientInv_BAU(3)` | jabłko, ser, esencja lecznicza, 17 złota |
| Mieszkańcy | `GIL_OUT` | `B_CreateAmbientInv_BAU(3)` | jabłko, ser, esencja lecznicza, 17 złota |

Pozostałe gildie (np. Magowie Wody `GIL_KDW`, poszukiwacze `GIL_DMT`) losują jak w oryginale.

## Kiedy działa

`B_CreateAmbientInv` jest wywoływane w dwóch sytuacjach i plugin obejmuje obie:

1. **Tworzenie NPC** — w skrypcie postaci (`B_CreateAmbientInv(self)`), we wszystkich
   światach (Khorinis, Górnicza Dolina, Jarkendar, Irdorath), zarówno przy tworzeniu świata,
   jak i dla NPC dodawanych później (np. w kolejnych rozdziałach).
2. **Ogłuszenie lub śmierć handlarza** — `B_ClearDeadTrader` czyści cały ekwipunek handlarza
   (np. Isgaroth, Karras, Gorax, Bosper, Constantino, Zuris, Bennet, Fisk, Garett) i losuje
   go od nowa przez `B_CreateAmbientInv`. Handlarz dostaje wtedy zestaw swojej gildii.

Ograniczenia wynikające ze skryptów gry:
- NPC, których skrypt w ogóle nie wywołuje `B_CreateAmbientInv` (np. większość piratów Grega,
  Pyrokar), nie mają losowego ekwipunku, więc plugin niczego im nie zmienia — dopóki nie
  zostaną pokonani jako handlarze.
- `B_ClearDeadTrader` tworzy ekwipunek tylko przy pierwszym pokonaniu handlarza (za które
  dostajesz doświadczenie). Przy kolejnym ogłuszeniu handlarz zostaje z pustym ekwipunkiem.
- Wczytanie zapisu nie zmienia ekwipunku NPC, który już istnieje w zapisie.

## Jak to działa

Oryginalny skrypt:

```
func void B_CreateAmbientInv(var C_Npc slf)
{
    var int zufall;
    zufall = Hlp_Random(7);
    if (slf.guild == GIL_VLK) { B_CreateAmbientInv_VLK(zufall); }
    ...
    else { B_CreateAmbientInv_BAU(zufall); };
};
```

1. Plugin podmienia zewnętrzną funkcję `Hlp_Random`. Wszystkie zwykłe wywołania trafiają
   bez zmian do oryginalnej funkcji silnika.
2. W skompilowanym kodzie `B_CreateAmbientInv` znajduje instrukcje `PUSHINT 7; CALLEXTERN
   Hlp_Random` i zamienia stałą `7` na specjalny znacznik.
3. Gdy `Hlp_Random` dostaje znacznik, wiadomo, że to losowanie zestawu w `B_CreateAmbientInv`.
   Plugin odczytuje NPC z parametru `slf` i zwraca numer zestawu jego gildii, więc przedmioty
   tworzy sama gra, dokładnie tak jak w oryginale.

## Instalacja

1. Zainstaluj **Union 1.0m**.
2. Skopiuj `zFixedAmbientInv.vdf` do `Gothic II\Data\`.
3. Rozpocznij nową grę (albo wejdź do świata, w którym jeszcze nie byłeś).

Plik `.vdf` zawiera `System\Autorun\zFixedAmbientInv.dll` oraz `UnionAPI.dll`.

Wyłączenie bez usuwania pliku — w `Gothic II\System\Gothic.ini`:

```ini
[ZFIXEDAMBIENTINV]
Enabled=0
```

## Kompilacja

Projekt bazuje na [union-plugin-template](https://github.com/Patrix9999/union-plugin-template)
(Union API + Gothic API, MSVC x86). Logika pluginu: `src/Plugin.ipp`.

```bash
git clone --recursive <url>
cmake --preset G2A-Release
cmake --build --preset G2A-Release
```

Każdy push uruchamia workflow **Build Plugin** (GitHub Actions), który buduje paczkę jako
artefakt. Wydanie: **Actions → Build Plugin → Run workflow**, podaj wersję (np. `1.0.4`,
bez litery `v`, np. `1.0.5`) i zaznacz **Create release**.
