# zFixedAmbientInv — plugin Union 1.0m dla Gothic II: Noc Kruka

Plugin sprawia, że **losowy ekwipunek NPC** (skrypt `B_CreateAmbientInv`) tworzony
podczas **pierwszego tworzenia każdego świata** — Khorinis (`NEWWORLD.ZEN`), Górniczej
Doliny (`OLDWORLD.ZEN`), Jarkendaru (`ADDONWORLD.ZEN`) i Wyspy Smoków (`DRAGONISLAND.ZEN`)
— jest zawsze tym samym, wybranym zestawem:

| Gildia | Stała | Zestaw (`InventorySet`) | Zawartość |
|---|---|---|---|
| Obywatele | `GIL_VLK` | 6 | jabłko, ser, esencja lecznicza, 11 złota |
| Farmerzy | `GIL_BAU` | 3 | jabłko, ser, esencja lecznicza, 17 złota |
| Nowicjusze | `GIL_NOV` | 3 | 3× jabłko, 2× ser, 2× piwo, siarka |
| Najemnicy | `GIL_SLD` | 1 | smażone mięso, ciemny grzyb, 17 złota |
| Magowie Ognia | `GIL_KDF` | 5 | roślina lecznicza, ciemny grzyb, ognista pokrzywa, 39 złota |
| Straż Miejska | `GIL_MIL` | 4 | ciemny grzyb, kiełbasa, 30 złota |
| Łowcy Smoków | `GIL_DJG` | 6 | ekstrakt leczniczy, 2× gin, wino, 46 złota |
| Paladyni | `GIL_PAL` | 3 | szynka, 2× ognista pokrzywa, siarka, goblinie jagody, 23 złota |
| Skazańcy | `GIL_STRF` | 2 | jabłko |
| Piraci | `GIL_PIR` | 2 | jabłko, 2× grog prawdziwego marynarza, 12 złota, 3× łodyga bagiennego ziela |
| Bandyci | `GIL_BDT` | 2 | jabłko, 2× gin, bryłka złota, 3× łodyga bagiennego ziela |

Pozostałe gildie (np. poszukiwacze `GIL_DMT`, Magowie Wody) zachowują oryginalne
losowanie. Listę światów można zawęzić opcją `Worlds` w `Gothic.ini`.

## Pobieranie

**[⬇ Pobierz najnowszą wersję (Releases)](https://github.com/mijur/gothic_mod/releases/latest)**

Na stronie wydania znajdziesz:
- **`zFixedAmbientInv-<wersja>.zip`** — gotowa paczka: `Data\zFixedAmbientInv.vdf`,
  instrukcja `CZYTAJ_MNIE.txt` i przykładowa konfiguracja `Gothic.ini.przyklad.txt`,
- **`zFixedAmbientInv.vdf`** — sam plugin
  ([bezpośredni link](https://github.com/mijur/gothic_mod/releases/latest/download/zFixedAmbientInv.vdf)).

Wersje testowe (budowane z każdego commita) są dostępne jako artefakty w zakładce
[Actions → Build Plugin](https://github.com/mijur/gothic_mod/actions/workflows/plugin.yml)
(wymaga zalogowania na GitHubie).

## Jak to działa

W oryginalnych skryptach `B_CreateAmbientInv(slf)` wykonuje `zufall = Hlp_Random(7)`
i wywołuje `B_CreateAmbientInv_<GILDIA>(zufall)`, który tworzy jeden z 7 zestawów.
Plugin podmienia zewnętrzną funkcję `Hlp_Random`, ale zmienia wynik **tylko** dla tego
jednego wywołania — gdy NPC jest właśnie inicjalizowany (`oCNpc::InitByScript`),
skrypt wszedł do `B_CreateAmbientInv` dla tego NPC i trwa `STARTUP_<ŚWIAT>`
(`oCGame::CallScriptStartup`) jednego z wybranych światów. Zwracany jest numer zestawu
z tabeli powyżej, więc przedmioty tworzy sama gra (bez ręcznego dodawania/usuwania).
Wszystkie inne wywołania `Hlp_Random` trafiają do oryginalnej funkcji silnika.

### NPC bez losowego ekwipunku

Nie każdy NPC woła w swoim skrypcie `B_CreateAmbientInv`. W polskiej wersji nie robi tego
20 z 22 piratów (m.in. Francis, Samuel, Alligator Jack, Morgan, Henry, Bill, Garett, Skip,
Bones, Matt, Brandon, Owen, Malcom, Angus, Hank), a także Pyrokar, Gorax, większość
handlarzy w mieście, Fortuno, Bloodwyn i Scatty. Dla gildii z listy `AddMissingInv`
(domyślnie `PIR`) plugin sam wywołuje `B_CreateAmbientInv_<GILDIA>(zestaw)` po utworzeniu
takiego NPC, więc dostaje on ten sam zestaw co reszta gildii.

### Handlarze

Handlarze (np. Isgaroth, Karras, Gorax, Bosper, Constantino, Zuris, Bennet, Fisk, Huno,
Garett) po ogłuszeniu lub śmierci mają cały ekwipunek czyszczony przez skrypt
`B_ClearDeadTrader`, który od razu losuje go ponownie przez `B_CreateAmbientInv`.
Plugin wymusza zestaw gildii także w tym przypadku (opcja `TraderDeathInv`), więc np.
pokonany Isgaroth dropi to samo co inni Magowie Ognia. Wykrywa to przez podpięcie funkcji
`Npc_ClearInventory`, którą `B_ClearDeadTrader` woła tuż przed `B_CreateAmbientInv`.
Gra tworzy ten ekwipunek tylko przy pierwszym pokonaniu handlarza, za które dostajesz
doświadczenie. Przy kolejnym ogłuszeniu jego ekwipunek zostaje pusty, tak jak w oryginale.

Wczytywanie zapisów nie zmienia ekwipunku — działa to tylko przy pierwszym wejściu
do danego świata (nowa gra → Khorinis, pierwsze wejście do Jarkendaru, pierwsze
przypłynięcie na Wyspę Smoków).

## Instalacja

1. Zainstaluj **Union 1.0m** (np. z paczką Gothic 2 NK ze Steam).
2. Pobierz `zFixedAmbientInv.vdf` (zobacz [Pobieranie](#pobieranie)).
3. Skopiuj go do `Gothic II\Data\`.
4. Rozpocznij **nową grę** (zapisy z już utworzonymi światami nie są zmieniane).

Plik `.vdf` zawiera `System\Autorun\zFixedAmbientInv.dll` oraz `UnionAPI.dll`.

## Konfiguracja (opcjonalna) — `Gothic.ini`

```ini
[ZFIXEDAMBIENTINV]
Enabled=1
; 1 = tylko NPC tworzeni przy pierwszym tworzeniu świata (STARTUP_*)
; 0 = także NPC dodani później przez Wld_InsertNpc (np. w kolejnych rozdziałach)
OnlyWorldStartup=1
; 1 = ogłuszony/zabity handlarz (B_ClearDeadTrader) też dostaje zestaw swojej gildii
; 0 = oryginalne losowanie u handlarzy
TraderDeathInv=1
; Gildie, których NPC dostają zestaw, nawet jeśli ich skrypt w ogóle nie tworzy
; ekwipunku (B_CreateAmbientInv) - np. większość piratów Grega, Pyrokar, Gorax,
; część handlarzy. Lista kluczy: VLK,BAU,NOV,SLD,KDF,MIL,DJG,PAL,STRF,PIR,BDT,
; * = wszystkie, pusto = nikt
AddMissingInv=PIR
; Światy, w których plugin działa: * = wszystkie,
; albo lista, np. NEWWORLD.ZEN,OLDWORLD.ZEN,ADDONWORLD.ZEN,DRAGONISLAND.ZEN
Worlds=*
; numer zestawu 0..6 z B_CreateAmbientInv_<GILDIA>, -1 = oryginalne losowanie
Set_VLK=6
Set_BAU=3
Set_NOV=3
Set_SLD=1
Set_KDF=5
Set_MIL=4
Set_DJG=6
Set_PAL=3
Set_STRF=2
Set_PIR=2
Set_BDT=2
```

## Kompilacja

Projekt bazuje na [union-plugin-template](https://github.com/Patrix9999/union-plugin-template)
(Union API + Gothic API, MSVC x86).

```bash
git clone --recursive <url>
cmake --preset G2A-Release
cmake --build --preset G2A-Release
```

Każdy push uruchamia workflow **Build Plugin** (GitHub Actions, Windows/MSVC), który
publikuje gotowy `zFixedAmbientInv.vdf` jako artefakt. Wypchnięcie taga tworzy Release.
