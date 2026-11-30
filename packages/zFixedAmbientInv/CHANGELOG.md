# zFixedAmbientInv 1.0.6

## Co nowego
- Poprawiona współpraca z innymi pluginami podpinającymi `Hlp_Random`
  (np. **zGoblinMushroom** z tego samego repozytorium) – można ich używać jednocześnie.
- Dokładniejsze wyszukiwanie losowania w kodzie skryptu `B_CreateAmbientInv`.

# zFixedAmbientInv 1.0.5

## Co nowego
- Nowy zestaw dla **Mieszkańców** (`GIL_OUT`): jabłko, ser, esencja lecznicza, 17 złota.

# zFixedAmbientInv 1.0.4

Plugin Union 1.0m dla **Gothic II: Noc Kruka** (polska wersja Steam), napisany od nowa.

Losowy ekwipunek NPC tworzony przez `B_CreateAmbientInv` jest zawsze wymuszonym zestawem
gildii: obywatele, farmerzy, nowicjusze, najemnicy, Magowie Ognia, straż miejska,
łowcy smoków, paladyni, skazańcy, piraci, bandyci, postacie bez przynależności oraz mieszkańcy.

## Co nowego
- Działa przy **każdym** wywołaniu `B_CreateAmbientInv`: we wszystkich światach,
  dla NPC tworzonych w dowolnym momencie gry oraz dla **handlarzy ogłuszonych lub zabitych**
  (`B_ClearDeadTrader`), np. Isgaroth dostaje zestaw Magów Ognia.
- Nowy zestaw dla postaci **bez przynależności** (`GIL_NONE`): jabłko, ser, esencja
  lecznicza, 17 złota.
- Nowy sposób wykrywania losowania (znacznik w kodzie skryptu `B_CreateAmbientInv`)
  zamiast śledzenia tworzenia świata.
- Uproszczona konfiguracja: tylko `Enabled` w sekcji `[ZFIXEDAMBIENTINV]` w `Gothic.ini`.

## Pobieranie
- **zFixedAmbientInv-1.0.6.zip** – paczka z `Data\zFixedAmbientInv.vdf` i instrukcją `CZYTAJ_MNIE.txt`.
- **zFixedAmbientInv.vdf** – sam plugin.

## Instalacja
1. Wymagany Union 1.0m.
2. Skopiuj `zFixedAmbientInv.vdf` do `Gothic II\Data\`.
3. Rozpocznij nową grę.
