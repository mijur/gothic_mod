// This file is included separately for each engine version.
//
// zFixedAmbientInv 1.0.6
// ----------------------
// Union 1.0m plugin for Gothic II: Noc Kruka (Gothic II Addon, Polish Steam version).
//
// The ambient inventory of NPCs is created by the script function
// (Story/NPC_Scripts/B_CreateAmbientInv.d):
//
//     func void B_CreateAmbientInv(var C_Npc slf)
//     {
//         var int zufall;
//         zufall = Hlp_Random(7);
//         if (slf.guild == GIL_VLK) { B_CreateAmbientInv_VLK(zufall); }
//         ...
//         else { B_CreateAmbientInv_BAU(zufall); };   // GIL_NONE, GIL_OUT, ...
//     };
//
// It is called from every NPC instance (NPC creation) and from
// B_ClearDeadTrader (trader knocked out or killed: Npc_ClearInventory, then
// B_CreateAmbientInv again).
//
// How the plugin works:
//   1. The external Hlp_Random is wrapped. Every normal call is passed to the
//      original engine function untouched.
//   2. In the compiled bytecode of B_CreateAmbientInv the instruction pair
//          PUSHINT 7 ; CALLEXTERN Hlp_Random
//      is located and the constant 7 is replaced by a marker value.
//   3. When the wrapper sees the marker as its argument, the call comes from
//      B_CreateAmbientInv. The NPC is read from the already assigned
//      parameter slf, and the index of the chosen item set for its guild is
//      returned, so the game itself creates exactly that set.
//      Guilds without a chosen set get a normal random value 0..6.
//
// This covers every call of B_CreateAmbientInv: all worlds, NPC creation at
// any time, and traders re-rolled on death / knock-out.

#include <random>
#include <cstring>

namespace GOTHIC_NAMESPACE
{
#if ENGINE == Engine_G2A

	namespace FixedAmbientInv
	{
		using ExternalFunc = int(__cdecl*)();

		constexpr int SetCount = 7;            // Hlp_Random(7) in vanilla
		constexpr int Marker = 0x5A1F0007;     // replaces the constant 7 in B_CreateAmbientInv

		struct GuildSet
		{
			const char* guildSymbol;  // Daedalus constant
			int fallbackValue;        // value from Constants.d if the symbol is missing
			int set;                  // InventorySet (branch of B_CreateAmbientInv_<GUILD>)
			int guildValue;           // resolved at runtime
		};

		static GuildSet Sets[] =
		{
			// Obywatele:          jabłko, ser, esencja lecznicza, 11 złota
			{ "GIL_VLK",   3, 6, -1 },
			// Farmerzy:           jabłko, ser, esencja lecznicza, 17 złota
			{ "GIL_BAU",   8, 3, -1 },
			// Nowicjusze:         3x jabłko, 2x ser, 2x piwo, siarka
			{ "GIL_NOV",   5, 3, -1 },
			// Najemnicy:          smażone mięso, ciemny grzyb, 17 złota
			{ "GIL_SLD",   7, 1, -1 },
			// Magowie Ognia:      roślina lecznicza, ciemny grzyb, ognista pokrzywa, 39 złota
			{ "GIL_KDF",   4, 5, -1 },
			// Strażnicy Miejscy:  ciemny grzyb, kiełbasa, 30 złota
			{ "GIL_MIL",   2, 4, -1 },
			// Łowcy Smoków:       ekstrakt leczniczy, 2x gin, wino, 46 złota
			{ "GIL_DJG",   6, 6, -1 },
			// Paladyni:           szynka, 2x ognista pokrzywa, siarka, goblinie jagody, 23 złota
			{ "GIL_PAL",   1, 3, -1 },
			// Skazańcy:           jabłko
			{ "GIL_STRF", 10, 2, -1 },
			// Piraci:             jabłko, 2x grog, 12 złota, 3x łodyga bagiennego ziela
			{ "GIL_PIR",  13, 2, -1 },
			// Bandyci:            jabłko, 2x gin, bryłka złota, 3x łodyga bagiennego ziela
			{ "GIL_BDT",   9, 2, -1 },
			// Bez przynależności: B_CreateAmbientInv_BAU(3) =
			//                     jabłko, ser, esencja lecznicza, 17 złota
			{ "GIL_NONE",  0, 3, -1 },
			// Mieszkańcy:         B_CreateAmbientInv_BAU(3) =
			//                     jabłko, ser, esencja lecznicza, 17 złota
			{ "GIL_OUT",  12, 3, -1 },
		};

		static ExternalFunc OriginalHlpRandom = nullptr;
		static zCPar_Symbol* HookedSymbol = nullptr;  // HLP_RANDOM symbol our wrapper is installed on
		static zCPar_Symbol* SlfSymbol = nullptr;   // B_CREATEAMBIENTINV.SLF
		static bool SettingsLoaded = false;
		static bool Enabled = true;
		static std::mt19937 Rng{ std::random_device{}() };

		static void LoadSettings()
		{
			if (SettingsLoaded || !zoptions)
				return;

			SettingsLoaded = true;
			Enabled = zoptions->ReadBool("ZFIXEDAMBIENTINV", "Enabled", 1) != 0;
		}

		static void ResolveGuilds()
		{
			for (GuildSet& entry : Sets)
			{
				entry.guildValue = entry.fallbackValue;

				zCPar_Symbol* sym = parser->GetSymbol(entry.guildSymbol);
				if (sym && sym->type == zPAR_TYPE_INT && sym->ele == 1)
					entry.guildValue = sym->single_intdata;
			}
		}

		static int ChooseSet()
		{
			oCNpc* npc = (SlfSymbol && SlfSymbol->offset)
				? reinterpret_cast<oCNpc*>(SlfSymbol->offset)
				: nullptr;

			if (npc)
			{
				for (const GuildSet& entry : Sets)
				{
					if (entry.guildValue == npc->guild)
						return entry.set;
				}
			}

			// Guild without a chosen set (e.g. GIL_DMT, GIL_KDW): random.
			return std::uniform_int_distribution<int>(0, SetCount - 1)(Rng);
		}

		// Looks at the argument on the data stack without removing it.
		// The stack holds either [value] or [value, zPAR_TOK_PUSHINT].
		static bool ArgumentIsMarker(zCParser* par)
		{
			const zCPar_DataStack& ds = par->datastack;
			const int capacity = static_cast<int>(sizeof(ds.stack) / sizeof(ds.stack[0]));
			const int sp = ds.sptr;

			if (sp < 1 || sp > capacity)
				return false;

			const int top = ds.stack[sp - 1];
			if (top == Marker)
				return true;

			return top == zPAR_TOK_PUSHINT && sp >= 2 && ds.stack[sp - 2] == Marker;
		}

		int __cdecl Hlp_Random_Hooked()
		{
			zCParser* par = zCParser::GetParser();

			if (par && ArgumentIsMarker(par))
			{
				int marker = 0;
				par->GetParameter(marker);
				par->SetReturn(ChooseSet());
				return 0;
			}

			return OriginalHlpRandom ? OriginalHlpRandom() : 0;
		}

		// Installs the wrapper once per symbol table. Other plugins may wrap
		// Hlp_Random after us (e.g. zGoblinMushroom); we must never wrap again
		// on top of them, or the two wrappers would call each other forever.
		static bool InstallHlpRandomHook()
		{
			zCPar_Symbol* sym = parser->GetSymbol("HLP_RANDOM");
			if (!sym)
				return false;

			if (sym == HookedSymbol)
				return true;

			const int current = sym->single_intdata;
			if (current == 0)
				return false;

			OriginalHlpRandom = reinterpret_cast<ExternalFunc>(current);
			sym->single_intdata = reinterpret_cast<int>(&Hlp_Random_Hooked);
			HookedSymbol = sym;

			SlfSymbol = parser->GetSymbol("B_CREATEAMBIENTINV.SLF");
			ResolveGuilds();
			return true;
		}

		// End of a script function's bytecode: start of the next function,
		// prototype or instance in the code stack.
		static unsigned char* FunctionCodeEnd(int start)
		{
			unsigned char* base = parser->stack.stack;
			int end = -1;

			const int count = parser->symtab.table.GetNum();
			for (int i = 0; i < count; i++)
			{
				zCPar_Symbol* sym = parser->symtab.table[i];
				if (!sym || (sym->flags & zPAR_FLAG_EXTERNAL))
					continue;

				if (sym->type != zPAR_TYPE_FUNC && sym->type != zPAR_TYPE_PROTOTYPE && sym->type != zPAR_TYPE_INSTANCE)
					continue;

				const int pos = sym->single_intdata;
				if (pos > start && (end < 0 || pos < end))
					end = pos;
			}

			if (end > start)
				return base + end;

			unsigned char* last = parser->stack.stacklast;
			return (last && last > base + start) ? last : base + start + 256;
		}

		// Replaces "PUSHINT 7; CALLEXTERN Hlp_Random" in B_CreateAmbientInv
		// with "PUSHINT Marker; CALLEXTERN Hlp_Random".
		static void PatchCreateAmbientInv()
		{
			zCPar_Symbol* func = parser->GetSymbol("B_CREATEAMBIENTINV");
			const int hlpIndex = parser->GetIndex("HLP_RANDOM");
			if (!func || hlpIndex < 0 || func->type != zPAR_TYPE_FUNC || (func->flags & zPAR_FLAG_EXTERNAL))
				return;

			unsigned char* base = parser->stack.stack;
			if (!base || func->single_intdata < 0)
				return;

			unsigned char* code = base + func->single_intdata;
			unsigned char* end = FunctionCodeEnd(func->single_intdata);

			for (unsigned char* p = code; p + 10 <= end; p++)
			{
				if (p[0] != zPAR_TOK_PUSHINT || p[5] != zPAR_TOK_CALLEXTERN)
					continue;

				int value = 0;
				int index = 0;
				std::memcpy(&value, p + 1, sizeof(int));
				std::memcpy(&index, p + 6, sizeof(int));

				if (index != hlpIndex)
					continue;

				if (value == SetCount)
				{
					std::memcpy(p + 1, &Marker, sizeof(int));
					return;
				}

				if (value == Marker)
					return; // already patched
			}
		}

		static void EnsureInstalled()
		{
			LoadSettings();

			if (!Enabled || !parser)
				return;

			// The wrapper must be active before the marker can appear.
			// Patch once per loaded script set.
			static zCPar_Symbol* patchedFor = nullptr;
			if (InstallHlpRandomHook() && patchedFor != HookedSymbol)
			{
				PatchCreateAmbientInv();
				patchedFor = HookedSymbol;
			}
		}
	}

	// Scripts are loaded during oCGame::Init.
	void __fastcall oCGame_Init(oCGame* self, void* vtable);
	auto Hook_oCGame_Init = Union::CreateHook(SIGNATURE_OF(&oCGame::Init), &oCGame_Init, Union::HookType::Hook_Detours);
	void __fastcall oCGame_Init(oCGame* self, void* vtable)
	{
		Hook_oCGame_Init(self, vtable);
		FixedAmbientInv::EnsureInstalled();
	}

	// Safety net: make sure everything is installed before any NPC instance runs.
	void __fastcall oCNpc_InitByScript(oCNpc* self, void* vtable, int instance, int savegame);
	auto Hook_oCNpc_InitByScript = Union::CreateHook(SIGNATURE_OF(&oCNpc::InitByScript), &oCNpc_InitByScript, Union::HookType::Hook_Detours);
	void __fastcall oCNpc_InitByScript(oCNpc* self, void* vtable, int instance, int savegame)
	{
		FixedAmbientInv::EnsureInstalled();
		Hook_oCNpc_InitByScript(self, vtable, instance, savegame);
	}

	// Safety net for sessions started by loading a savegame (traders re-rolled on death).
	void __fastcall oCGame_LoadSaveGame(oCGame* self, void* vtable, int slot, zBOOL loadGlobals);
	auto Hook_oCGame_LoadSaveGame = Union::CreateHook(SIGNATURE_OF(&oCGame::LoadSavegame), &oCGame_LoadSaveGame, Union::HookType::Hook_Detours);
	void __fastcall oCGame_LoadSaveGame(oCGame* self, void* vtable, int slot, zBOOL loadGlobals)
	{
		FixedAmbientInv::EnsureInstalled();
		Hook_oCGame_LoadSaveGame(self, vtable, slot, loadGlobals);
		FixedAmbientInv::EnsureInstalled();
	}

#endif // ENGINE == Engine_G2A
}
