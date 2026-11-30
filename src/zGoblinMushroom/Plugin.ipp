// This file is included separately for each engine version.
//
// zGoblinMushroom 1.0.0
// ---------------------
// Union 1.0m plugin for Gothic II: Noc Kruka (Gothic II Addon, Polish Steam version).
//
// The loot of a dead green goblin (Gobbo_Green, YGobbo_Green - ID_GOBBO_GREEN)
// is rolled in Story/B_Story/B_GiveDeathInv.d:
//
//     GoblinGreen_Randomizer = Hlp_Random(100);
//     if      (ID_GOBBO_GREEN && GoblinGreen_Randomizer == 0)  { ItMi_SilverRing }
//     else if (ID_GOBBO_GREEN && GoblinGreen_Randomizer <= 5)  { ItPl_Mushroom_01 }  <- ciemny grzyb
//     else if (ID_GOBBO_GREEN && GoblinGreen_Randomizer <= 15) { 5x ItMi_Gold }
//     else if (ID_GOBBO_GREEN && GoblinGreen_Randomizer <= 30) { ItFo_Fish }
//     else if (ID_GOBBO_GREEN && GoblinGreen_Randomizer <= 50) { 2x ItMi_Gold };
//
// How the plugin works:
//   1. The external Hlp_Random is wrapped. Every normal call is passed to the
//      original function untouched.
//   2. In the bytecode of B_GiveDeathInv the instructions
//          PUSHINT 100 ; CALLEXTERN Hlp_Random ; PUSHVAR GoblinGreen_Randomizer ; ASSIGN
//      are located and the constant 100 is replaced by a marker value.
//   3. When the wrapper sees the marker, it returns 1, so the script always
//      takes the "dark mushroom" branch.
//
// The randomizer is only used for ID_GOBBO_GREEN, so black goblins, goblin
// warriors, goblin skeletons and every other creature are not affected.

#include <cstring>

namespace GOTHIC_NAMESPACE
{
#if ENGINE == Engine_G2A

	namespace GoblinMushroom
	{
		using ExternalFunc = int(__cdecl*)();

		constexpr int RollRange = 100;          // Hlp_Random(100) in vanilla
		constexpr int Marker = 0x5A1F0064;      // replaces the constant 100
		constexpr int MushroomRoll = 1;         // 1..5 -> ItPl_Mushroom_01

		static ExternalFunc OriginalHlpRandom = nullptr;
		static zCPar_Symbol* HookedSymbol = nullptr;
		static bool SettingsLoaded = false;
		static bool Enabled = true;

		static void LoadSettings()
		{
			if (SettingsLoaded || !zoptions)
				return;

			SettingsLoaded = true;
			Enabled = zoptions->ReadBool("ZGOBLINMUSHROOM", "Enabled", 1) != 0;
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
				par->SetReturn(MushroomRoll);
				return 0;
			}

			return OriginalHlpRandom ? OriginalHlpRandom() : 0;
		}

		// Installs the wrapper once per symbol table. Other plugins may wrap
		// Hlp_Random after us (e.g. zFixedAmbientInv); we must never wrap again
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
			return (last && last > base + start) ? last : base + start + 4096;
		}

		// Replaces "PUSHINT 100; CALLEXTERN Hlp_Random; PUSHVAR GoblinGreen_Randomizer; ASSIGN"
		// in B_GiveDeathInv with "PUSHINT Marker; ...".
		static void PatchGiveDeathInv()
		{
			zCPar_Symbol* func = parser->GetSymbol("B_GIVEDEATHINV");
			const int hlpIndex = parser->GetIndex("HLP_RANDOM");
			const int varIndex = parser->GetIndex("GOBLINGREEN_RANDOMIZER");
			if (!func || hlpIndex < 0 || varIndex < 0 || func->type != zPAR_TYPE_FUNC || (func->flags & zPAR_FLAG_EXTERNAL))
				return;

			unsigned char* base = parser->stack.stack;
			if (!base || func->single_intdata < 0)
				return;

			unsigned char* code = base + func->single_intdata;
			unsigned char* end = FunctionCodeEnd(func->single_intdata);

			for (unsigned char* p = code; p + 16 <= end; p++)
			{
				if (p[0] != zPAR_TOK_PUSHINT || p[5] != zPAR_TOK_CALLEXTERN || p[10] != zPAR_TOK_PUSHVAR || p[15] != zPAR_OP_IS)
					continue;

				int value = 0;
				int callIndex = 0;
				int assignIndex = 0;
				std::memcpy(&value, p + 1, sizeof(int));
				std::memcpy(&callIndex, p + 6, sizeof(int));
				std::memcpy(&assignIndex, p + 11, sizeof(int));

				if (callIndex != hlpIndex || assignIndex != varIndex)
					continue;

				if (value == RollRange)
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
				PatchGiveDeathInv();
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
		GoblinMushroom::EnsureInstalled();
	}

	// Safety net: make sure everything is installed before NPCs/monsters are created.
	void __fastcall oCNpc_InitByScript(oCNpc* self, void* vtable, int instance, int savegame);
	auto Hook_oCNpc_InitByScript = Union::CreateHook(SIGNATURE_OF(&oCNpc::InitByScript), &oCNpc_InitByScript, Union::HookType::Hook_Detours);
	void __fastcall oCNpc_InitByScript(oCNpc* self, void* vtable, int instance, int savegame)
	{
		GoblinMushroom::EnsureInstalled();
		Hook_oCNpc_InitByScript(self, vtable, instance, savegame);
	}

	// Safety net for sessions started by loading a savegame.
	void __fastcall oCGame_LoadSaveGame(oCGame* self, void* vtable, int slot, zBOOL loadGlobals);
	auto Hook_oCGame_LoadSaveGame = Union::CreateHook(SIGNATURE_OF(&oCGame::LoadSavegame), &oCGame_LoadSaveGame, Union::HookType::Hook_Detours);
	void __fastcall oCGame_LoadSaveGame(oCGame* self, void* vtable, int slot, zBOOL loadGlobals)
	{
		GoblinMushroom::EnsureInstalled();
		Hook_oCGame_LoadSaveGame(self, vtable, slot, loadGlobals);
		GoblinMushroom::EnsureInstalled();
	}

#endif // ENGINE == Engine_G2A
}
