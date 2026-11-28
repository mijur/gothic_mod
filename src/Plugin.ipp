// This file is included separately for each engine version.
//
// zFixedAmbientInv
// ----------------
// Gothic II: Noc Kruka (Gothic II Addon) -- Union 1.0m plugin.
//
// Vanilla scripts (Story/NPC_Scripts/B_CreateAmbientInv.d):
//
//     func void B_CreateAmbientInv(var C_Npc slf)
//     {
//         var int zufall;
//         zufall = Hlp_Random(7);
//         if (slf.guild == GIL_VLK) { B_CreateAmbientInv_VLK(zufall); }
//         ...
//     };
//
// Each B_CreateAmbientInv_<GUILD>(InventorySet) creates one of seven fixed
// item sets (InventorySet 0..6). This plugin intercepts the external
// Hlp_Random only for that one call (the first Hlp_Random executed inside
// B_CreateAmbientInv for an NPC that is currently being initialised by
// oCNpc::InitByScript) and returns the index of the set chosen by the user,
// so the game itself creates exactly that set. Every other Hlp_Random call
// in the game is passed through to the original engine function untouched.
//
// Traders (e.g. Isgaroth, Karras, Gorax, Bosper, Bennet, Fisk ...) get their
// whole inventory replaced when they are knocked out or killed:
//
//     func void B_ClearDeadTrader(var C_Npc Trader)
//     {
//         Npc_ClearInventory(Trader);
//         if (Trader.aivar[AIV_VictoryXPGiven] == FALSE) { B_CreateAmbientInv(Trader); };
//         ...
//     };
//
// The external Npc_ClearInventory is wrapped as well: it arms a one-shot
// context, and if B_CreateAmbientInv is entered next for the same NPC that is
// B_ClearDeadTrader.Trader, its Hlp_Random(7) is forced too (TraderDeathInv).

#include <string>
#include <vector>
#include <cctype>

namespace GOTHIC_NAMESPACE
{
#if ENGINE == Engine_G2A

	namespace FixedAmbientInv
	{
		using ExternalFunc = int(__cdecl*)();

		constexpr const char* IniSection = "ZFIXEDAMBIENTINV";
		constexpr int VanillaSetCount = 7; // Hlp_Random(7) in B_CreateAmbientInv
		constexpr int UseVanillaRandom = -1;

		struct GuildRule
		{
			const char* guildSymbol;   // Daedalus constant, e.g. GIL_VLK
			int fallbackGuildValue;    // value from Constants.d, used if the symbol is missing
			const char* iniKey;        // key in Gothic.ini
			int defaultSet;            // InventorySet chosen by default
			int resolvedGuild;
			int set;
			bool addMissing;           // AddMissingInv: create the set if the NPC never calls B_CreateAmbientInv
		};

		// Default sets (indices of the branches in B_CreateAmbientInv_<GUILD>):
		static GuildRule Rules[] =
		{
			// Obywatele:        ItFo_Apple, ItFo_Cheese, ItPo_Health_01, 11x ItMi_Gold
			{ "GIL_VLK",   3, "Set_VLK",  6, -1, 6, false },
			// Farmerzy:         ItFo_Apple, ItFo_Cheese, ItPo_Health_01, 17x ItMi_Gold
			{ "GIL_BAU",   8, "Set_BAU",  3, -1, 3, false },
			// Nowicjusze:       3x ItFo_Apple, 2x ItFo_Cheese, 2x ItFo_Beer, ItMi_Sulfur
			{ "GIL_NOV",   5, "Set_NOV",  3, -1, 3, false },
			// Najemnicy:        ItFoMutton, ItPl_Mushroom_01, 17x ItMi_Gold
			{ "GIL_SLD",   7, "Set_SLD",  1, -1, 1, false },
			// Magowie Ognia:    ItPl_Health_Herb_01, ItPl_Mushroom_01, ItPl_Mana_Herb_01, 39x ItMi_Gold
			{ "GIL_KDF",   4, "Set_KDF",  5, -1, 5, false },
			// Straz Miejska:    ItPl_Mushroom_01, ItFo_Sausage, 30x ItMi_Gold
			{ "GIL_MIL",   2, "Set_MIL",  4, -1, 4, false },
			// Lowcy Smokow:     ItPo_Health_02, 2x ItFo_Booze, ItFo_Wine, 46x ItMi_Gold
			{ "GIL_DJG",   6, "Set_DJG",  6, -1, 6, false },
			// Paladyni:         ItFo_Bacon, 2x ItPl_Mana_Herb_01, ItMi_Sulfur, ItPl_Dex_Herb_01, 23x ItMi_Gold
			{ "GIL_PAL",   1, "Set_PAL",  3, -1, 3, false },
			// Skazancy:         ItFo_Apple
			{ "GIL_STRF", 10, "Set_STRF", 2, -1, 2, false },
			// Piraci:           ItFo_Apple, 2x ItFo_Addon_Grog, 12x ItMi_Gold, 3x ItMi_Joint
			{ "GIL_PIR",  13, "Set_PIR",  2, -1, 2, false },
			// Bandyci:          ItFo_Apple, 2x ItFo_Booze, ItMi_GoldNugget_Addon, 3x ItMi_Joint
			{ "GIL_BDT",   9, "Set_BDT",  2, -1, 2, false },
		};

		struct NpcContext
		{
			oCNpc* npc;
			zCPar_Symbol* slfSymbol; // B_CREATEAMBIENTINV.SLF
			bool handled;
		};

		static ExternalFunc OriginalHlpRandom = nullptr;
		static ExternalFunc OriginalNpcClearInventory = nullptr;
		static zCPar_Symbol* SlfSymbol = nullptr;     // B_CREATEAMBIENTINV.SLF
		static zCPar_Symbol* TraderSymbol = nullptr;  // B_CLEARDEADTRADER.TRADER
		static bool TraderArmed = false;
		static std::vector<NpcContext> NpcStack;
		static int StartupDepth = 0;
		static bool StartupWorldAllowed = false;

		static bool SettingsLoaded = false;
		static bool Enabled = true;
		static bool OnlyWorldStartup = true;
		static bool TraderDeathInv = true;
		static zCPar_Symbol* SelfSymbol = nullptr;    // global SELF
		static std::vector<std::string> AllowedWorlds;
		static bool AllWorlds = true;

		// Default of version 1.0.0 (written into Gothic.ini on first run).
		constexpr const char* LegacyDefaultWorlds = "NEWWORLD.ZEN,ADDONWORLD.ZEN,DRAGONISLAND.ZEN";

		static std::string ToUpper(std::string s)
		{
			for (char& c : s)
				c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
			return s;
		}

		static std::string Trim(const std::string& s)
		{
			size_t b = s.find_first_not_of(" \t\r\n");
			if (b == std::string::npos)
				return std::string();
			size_t e = s.find_last_not_of(" \t\r\n");
			return s.substr(b, e - b + 1);
		}

		// "NEWWORLD\\NEWWORLD.ZEN" -> "NEWWORLD.ZEN"
		static std::string BaseName(const std::string& path)
		{
			size_t pos = path.find_last_of("\\/");
			return pos == std::string::npos ? path : path.substr(pos + 1);
		}

		static void LoadSettings()
		{
			if (SettingsLoaded || !zoptions)
				return;

			SettingsLoaded = true;

			Enabled = zoptions->ReadBool(IniSection, "Enabled", 1) != 0;
			OnlyWorldStartup = zoptions->ReadBool(IniSection, "OnlyWorldStartup", 1) != 0;
			TraderDeathInv = zoptions->ReadBool(IniSection, "TraderDeathInv", 1) != 0;

			// "*" = every world (NEWWORLD, OLDWORLD, ADDONWORLD, DRAGONISLAND, mod worlds)
			zSTRING worlds = zoptions->ReadString(IniSection, "Worlds", "*");
			std::string list = ToUpper(Trim(worlds.ToChar()));

			// Upgrade the unchanged 1.0.0 default to all worlds.
			if (list == LegacyDefaultWorlds)
			{
				list = "*";
				zoptions->WriteString(IniSection, "Worlds", zSTRING("*"), 0);
			}

			AllWorlds = false;
			AllowedWorlds.clear();
			size_t start = 0;
			while (start <= list.size())
			{
				size_t comma = list.find_first_of(",;", start);
				std::string item = Trim(list.substr(start, comma == std::string::npos ? std::string::npos : comma - start));
				if (item == "*")
					AllWorlds = true;
				else if (!item.empty())
					AllowedWorlds.push_back(BaseName(item));
				if (comma == std::string::npos)
					break;
				start = comma + 1;
			}

			// Guilds (e.g. PIR,KDF,VLK or *) whose NPCs get the set even when their
			// script never calls B_CreateAmbientInv (most of Greg's pirates, Pyrokar, ...).
			zSTRING addMissing = zoptions->ReadString(IniSection, "AddMissingInv", "PIR");
			std::string addList = "," + ToUpper(addMissing.ToChar()) + ",";
			for (char& c : addList)
				if (c == ';' || c == ' ' || c == '\t') c = ',';
			bool addAll = addList.find(",*,") != std::string::npos;

			for (GuildRule& rule : Rules)
			{
				int value = zoptions->ReadInt(IniSection, rule.iniKey, rule.defaultSet);
				rule.set = (value >= 0 && value < VanillaSetCount) ? value : UseVanillaRandom;

				std::string key = std::string(",") + (rule.iniKey + 4) + ","; // "Set_PIR" -> ",PIR,"
				rule.addMissing = addAll || addList.find(key) != std::string::npos;
			}
		}

		static void ResolveGuildValues()
		{
			for (GuildRule& rule : Rules)
			{
				rule.resolvedGuild = rule.fallbackGuildValue;

				zCPar_Symbol* sym = parser->GetSymbol(rule.guildSymbol);
				if (sym && sym->type == zPAR_TYPE_INT && sym->ele == 1)
					rule.resolvedGuild = sym->single_intdata;
			}
		}

		static bool IsCurrentWorldAllowed()
		{
			if (!ogame)
				return false;

			oCWorld* world = ogame->GetGameWorld();
			if (!world)
				return false;

			if (AllWorlds)
				return true;

			std::string name = ToUpper(BaseName(world->GetWorldFilename().ToChar()));
			for (const std::string& allowed : AllowedWorlds)
			{
				if (name == allowed)
					return true;
			}

			return false;
		}

		static bool IsInWorldStartup()
		{
			return StartupDepth > 0 || (ogame && ogame->inScriptStartup);
		}

		static const GuildRule* FindRule(oCNpc* npc)
		{
			for (const GuildRule& rule : Rules)
			{
				if (rule.resolvedGuild == npc->guild)
					return &rule;
			}

			return nullptr;
		}

		static bool GetGuildSet(oCNpc* npc, int& outSet)
		{
			const GuildRule* rule = FindRule(npc);
			if (!rule || rule->set == UseVanillaRandom)
				return false;

			outSet = rule->set;
			return true;
		}

		// B_CreateAmbientInv called from oCNpc::InitByScript (NPC creation)
		static bool TryGetForcedSet(oCNpc* npc, int& outSet)
		{
			if (!Enabled || !npc)
				return false;

			if (OnlyWorldStartup)
			{
				if (!IsInWorldStartup())
					return false;

				bool worldOk = StartupDepth > 0 ? StartupWorldAllowed : IsCurrentWorldAllowed();
				if (!worldOk)
					return false;
			}
			else if (!IsCurrentWorldAllowed())
			{
				return false;
			}

			return GetGuildSet(npc, outSet);
		}

		// B_CreateAmbientInv called from B_ClearDeadTrader (trader knocked out / killed)
		static bool TryGetForcedTraderSet(oCNpc* npc, int& outSet)
		{
			if (!Enabled || !TraderDeathInv || !npc)
				return false;

			if (!IsCurrentWorldAllowed())
				return false;

			return GetGuildSet(npc, outSet);
		}

		static void ReturnForcedSet(int forcedSet)
		{
			zCParser* par = zCParser::GetParser();
			int range = 0;
			par->GetParameter(range);

			if (range == VanillaSetCount)
			{
				par->SetReturn(forcedSet);
			}
			else
			{
				// Scripts were modified (different number of sets) --
				// keep the random behaviour.
				par->SetReturn(range > 0 ? static_cast<int>(GetTickCount() % static_cast<DWORD>(range)) : 0);
			}
		}

		int __cdecl Hlp_Random_Hooked()
		{
			if (!NpcStack.empty())
			{
				NpcContext& ctx = NpcStack.back();

				// The parameter slf of B_CreateAmbientInv is cleared before the NPC
				// instance runs, so it points to this NPC only after the script has
				// entered B_CreateAmbientInv. Its first statement is Hlp_Random(7).
				if (!ctx.handled && ctx.slfSymbol &&
					ctx.slfSymbol->offset == reinterpret_cast<int>(ctx.npc))
				{
					ctx.handled = true;

					int forcedSet = 0;
					if (TryGetForcedSet(ctx.npc, forcedSet))
					{
						ReturnForcedSet(forcedSet);
						return 0;
					}

					return OriginalHlpRandom ? OriginalHlpRandom() : 0;
				}
			}

			// slf was cleared by Npc_ClearInventory; it is non-zero again only
			// once B_CreateAmbientInv has been entered.
			if (TraderArmed && SlfSymbol && SlfSymbol->offset != 0)
			{
				TraderArmed = false;

				if (TraderSymbol && TraderSymbol->offset == SlfSymbol->offset)
				{
					oCNpc* npc = reinterpret_cast<oCNpc*>(SlfSymbol->offset);
					int forcedSet = 0;
					if (TryGetForcedTraderSet(npc, forcedSet))
					{
						ReturnForcedSet(forcedSet);
						return 0;
					}
				}
			}

			return OriginalHlpRandom ? OriginalHlpRandom() : 0;
		}

		int __cdecl Npc_ClearInventory_Hooked()
		{
			// B_ClearDeadTrader: Npc_ClearInventory(Trader); B_CreateAmbientInv(Trader);
			if (Enabled && TraderDeathInv && SlfSymbol && TraderSymbol)
			{
				SlfSymbol->offset = 0;
				TraderArmed = true;
			}

			return OriginalNpcClearInventory ? OriginalNpcClearInventory() : 0;
		}

		static bool HookExternal(const char* name, ExternalFunc hook, ExternalFunc& original)
		{
			zCPar_Symbol* sym = parser->GetSymbol(name);
			if (!sym)
				return false;

			int current = sym->single_intdata;
			int ours = reinterpret_cast<int>(hook);
			if (current == 0 || current == ours)
				return false;

			original = reinterpret_cast<ExternalFunc>(current);
			sym->single_intdata = ours;
			return true;
		}

		static void EnsureHlpRandomHooked()
		{
			bool changed = HookExternal("HLP_RANDOM", &Hlp_Random_Hooked, OriginalHlpRandom);
			changed |= HookExternal("NPC_CLEARINVENTORY", &Npc_ClearInventory_Hooked, OriginalNpcClearInventory);

			if (changed || !SlfSymbol)
			{
				SlfSymbol = parser->GetSymbol("B_CREATEAMBIENTINV.SLF");
				SelfSymbol = parser->GetSymbol("SELF");
				TraderSymbol = parser->GetSymbol("B_CLEARDEADTRADER.TRADER");
				TraderArmed = false;
				ResolveGuildValues();
			}
		}
	}

	namespace FixedAmbientInv
	{
		// NPC instance finished without calling B_CreateAmbientInv: run the
		// guild's B_CreateAmbientInv_<GUILD>(set) ourselves (it fills SELF).
		static void AddMissingAmbientInv(oCNpc* npc)
		{
			const GuildRule* rule = FindRule(npc);
			if (!rule || !rule->addMissing || !SelfSymbol)
				return;

			int set = 0;
			if (!TryGetForcedSet(npc, set))
				return;

			std::string funcName = std::string("B_CREATEAMBIENTINV_") + (rule->iniKey + 4);
			int funcIndex = parser->GetIndex(funcName.c_str());
			if (funcIndex < 0)
				return;

			int savedSelf = SelfSymbol->offset;
			SelfSymbol->offset = reinterpret_cast<int>(npc);
			parser->CallFunc(funcIndex, set);
			SelfSymbol->offset = savedSelf;
		}
	}

	// ------------------------------------------------------------------
	// oCNpc::InitByScript -- runs the NPC instance (and B_CreateAmbientInv)
	// ------------------------------------------------------------------
	void __fastcall oCNpc_InitByScript(oCNpc* self, void* vtable, int instance, int savegame);
	auto Hook_oCNpc_InitByScript = Union::CreateHook(SIGNATURE_OF(&oCNpc::InitByScript), &oCNpc_InitByScript, Union::HookType::Hook_Detours);
	void __fastcall oCNpc_InitByScript(oCNpc* self, void* vtable, int instance, int savegame)
	{
		using namespace FixedAmbientInv;

		LoadSettings();
		EnsureHlpRandomHooked();

		zCPar_Symbol* slf = SlfSymbol;
		int savedSlf = 0;
		if (slf)
		{
			savedSlf = slf->offset;
			slf->offset = 0;
		}

		NpcStack.push_back({ self, slf, false });
		Hook_oCNpc_InitByScript(self, vtable, instance, savegame);
		bool ambientCalled = NpcStack.back().handled;
		NpcStack.pop_back();

		if (!ambientCalled && !savegame)
			AddMissingAmbientInv(self);

		// Leave the parameter as it would be in vanilla if it was not used.
		if (slf && slf->offset == 0)
			slf->offset = savedSlf;
	}

	// ------------------------------------------------------------------
	// oCGame::CallScriptStartup -- runs STARTUP_<WORLD> on first visit
	// ------------------------------------------------------------------
	void __fastcall oCGame_CallScriptStartup(oCGame* self, void* vtable);
	auto Hook_oCGame_CallScriptStartup = Union::CreateHook(SIGNATURE_OF(&oCGame::CallScriptStartup), &oCGame_CallScriptStartup, Union::HookType::Hook_Detours);
	void __fastcall oCGame_CallScriptStartup(oCGame* self, void* vtable)
	{
		using namespace FixedAmbientInv;

		LoadSettings();
		EnsureHlpRandomHooked();

		bool previousAllowed = StartupWorldAllowed;
		StartupWorldAllowed = IsCurrentWorldAllowed();
		StartupDepth++;

		Hook_oCGame_CallScriptStartup(self, vtable);

		StartupDepth--;
		StartupWorldAllowed = previousAllowed;
	}

#endif // ENGINE == Engine_G2A
}
